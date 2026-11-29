#!/bin/bash
# flow.sh STEP: AI-Huma RTL -> cycle-exact C++ model (the method of README.md), one step at a time, in $WORK.
#   env  RTL           AI-Huma-rtl checkout (rtl/fe-2ahead + patches/ai-huma-rtl-tb.patch applied)        (required)
#        WORK          working directory                                                              (default ./work)
#        VERILATOR_DIR Verilator 5.x bin dir for the RTL testbenches; YOSYS (yosys) and SLANG_SO (yosys-slang plugin)
#        AI_HUMA_ROOT  AI-Huma checkout with trace-model (DRAMsim3) for the testbench build
#        TTG_PROGS     built gate programs (AI-Huma-rtl scripts/build_progs.sh), LLM_API_BASE / API_KEY / LLM_MODEL for agents
#   steps, in order:
#     setup     WORK layout (rtl, flat/, tools), packed chip wrapper (soc_top, clk_cpu tied to clk)
#     netlist   yosys-slang netlist of the chip (SYNTHESIS, keep hierarchy)                          ~4 min, ~10 GB
#     partition clock check, partition by RTL lines, parameter variants as separate types           ~3 min
#     contract  phase contract (comb phases per unit, the order across units)                        ~1 min
#     units     unit RTL (subtrees from the original SV, glue from the netlist) + Verilator assembly ~20 min
#     reftb     RTL reference testbench (SYNTHESIS) and the gate's reference cycles                  ~5 min
#     dumps     chip recordings + unit dumps from the full RTL (VPI)                                 ~15 min
#     selfcheck replay the chip recordings through the unit assembly (contract check, optional)
#     ws        the agents' workspace (skeletons, typed port views, guide, RTL files, tasks)
#     agents    one LLM agent per model type, sandboxed, checked independently                        ~20 min
#     chip      zero-copy composition, Vsoc_top shim, C++ chip testbench (PGO+LTO), gate
set -eo pipefail
CM=$(cd "$(dirname "$0")/.." && pwd); F=$CM/flow; WORK=${WORK:-$PWD/work}; mkdir -p "$WORK"; cd "$WORK"
: "${RTL:?set RTL to the AI-Huma-rtl checkout}"; export PATH="${VERILATOR_DIR:+$VERILATOR_DIR:}$PATH"
G="python3 $F/memguard.py 30"; SLANGF="--allow-use-before-declare -Wno-error=index-oob -Wno-index-oob --unroll-limit=10000000"
case "$1" in
setup)
  ln -sfn "$RTL" rtl; ln -sfn "$F" tools; mkdir -p flat rec gate chip
  for f in $(cd rtl && bash scripts/rtl_files.sh .); do ln -sf ../rtl/$f flat/$(basename $f); done
  python3 tools/mk_packwrap.py rtl/rtl/core/soc_top/soc_top.sv soc_top chip --tie clk_cpu=clk --msb-first ;;
netlist)
  FILES="$( (cd rtl && bash scripts/rtl_files.sh .) | sed "s|^|$WORK/rtl/|" | tr '\n' ' ') $WORK/flat/chip.sv"
  ${YOSYS:-yosys} -m "${SLANG_SO:?set SLANG_SO to yosys-slang slang.so}" -q -p "read_slang --keep-hierarchy --top chip -D SYNTHESIS $SLANGF $FILES; hierarchy -top chip; proc; opt_clean; setattr -unset src; setattr -mod -unset src; write_json chip/chip.json" > chip/netlist.log 2>&1
  python3 tools/strip_json.py chip/chip.json chip/chip_s.json ;;
partition)
  python3 tools/rtl_clocks.py chip/chip_s.json chip chip/clocks.json | tail -1
  PART_LOOPS=1 $G python3 tools/rtl_partition.py chip/chip_s.json chip --lines flat 2500 300 --absorb-names lp_core:u_ldq,u_stq,u_wb,u_rp bpu:u_arrays,u_eval --json chip/partition.json > chip/partition.txt
  grep -E 'units$' chip/partition.txt | head -1; python3 tools/retype_variants.py chip/partition.json
  sed -i '' 's/"isu_iq_v\([0-9]\)"/"isu_iq_q\1"/' chip/partition.json   # issue queues: variant number = QID
  mkdir -p chip/vj; verilator --json-only -DSYNTHESIS -Wno-fatal -Wno-lint -Wno-style --top-module soc_top --Mdir chip/vj $( (cd rtl && bash scripts/rtl_files.sh .) | sed "s|^|$WORK/rtl/|") > chip/vj/log 2>&1
  $G python3 tools/inst_params.py chip/vj/Vsoc_top.tree.json chip/partition.json chip/inst_params.json ;;
contract)
  CONTRACT_FLATTEN=exu_ctrl $G python3 tools/rtl_contract.py chip/chip_s.json chip/partition.json chip > chip/contract.txt
  grep -E 'units,|loops cut|^SCC' chip/contract.txt | cut -c1-200 ;;
units)
  $G python3 tools/units_from_netlist.py chip/chip.json chip/partition.json chip/uv 4 | tail -1
  echo '// (no SV glue files: netlist-derived units)' > chip/uv/_none.sv; python3 tools/subtrees_to_sv.py chip | tail -1
  $G python3 tools/rtl_vlasm.py chip/chip_s.json chip/contract.json chip/uv chip/uv chip chip/vlasm --unit-modules=chip/uv/unit_modules.json | tail -1
  sed -i '' 's/xargs -P 8/xargs -P 3/' chip/vlasm/build.sh; $G bash chip/vlasm/build.sh > chip/vlasm/build.out 2>&1 || true; grep FAILED chip/vlasm/build.out || true
  python3 tools/fix_port_names.py chip/vlasm/units_io.json chip/units_io.json ;;
reftb)
  python3 tools/gen_iorec_cpp.py chip/chip_s.json flat/chip.sv rtl/tb/core/iorec_chip.h
  (cd rtl && JOBS=8 CORE_OUT=$WORK/build_syn CORE_VOPT="+define+SYNTHESIS" $G bash tb/core/build.sh > $WORK/build_syn.log 2>&1)
  # reference cycles = this RTL's own (cap: 2x the cycles in the list)
  awk -v P="${TTG_PROGS:?}" -v D="$WORK/rtl/programs" '{p = ($2 ~ /^tests\//) ? P "/" $2 : D "/" $2; print $1 * 2, $2, p}' $CM/results/gate_programs.txt > gate/gate_cap.txt
  bash tools/run_gate.sh $WORK/build_syn/obj/core_tb gate/gate_cap.txt gate/ref_run 8
  python3 - <<'PY'
rows = {l.split()[1]: l.split() for l in open('gate/gate_cap.txt')}; out = []
for l in open('gate/ref_run/summary.txt'):
    f = l.split()
    if f[0] == 'DIFF': k = next(r for r in rows if r.endswith('/' + f[1] + '.bin')); out.append('%s %s %s' % (f[2], k, rows[k][2]))
open('gate/gate_rtl.txt', 'w').write('\n'.join(out) + '\n'); print(len(out), 'programs, reference cycles of this RTL')
PY
  ;;
dumps)
  P6="crc32 fd-matmul dhrystone itt-dispatch timer-mmio coremark"
  bash tools/record_chip.sh $WORK/build_syn/obj/core_tb rec $P6
  python3 tools/gen_urec.py chip/vlasm/units_io.json rtl/tb/core/urec_vpi.h
  (cd rtl && JOBS=8 CORE_OUT=$WORK/build_urec CORE_COPT="-O1 -DR2M_UREC" CORE_VOPT="+define+SYNTHESIS --vpi --public-flat-rw" $G bash tb/core/build.sh > $WORK/build_urec.log 2>&1)
  bash tools/dump_units.sh $P6 ;;
selfcheck)
  for p in crc32 fd-matmul dhrystone itt-dispatch timer-mmio coremark; do (cd rec/$p && ASM_NOJUNK=1 ../../chip/vlasm/asm chip.io 60000 | tail -1 | sed "s/^/$p: /"); done ;;
ws)
  W=$WORK/wsc; mkdir -p $W/gen $W/scripts $W/docs $W/lib $W/scratch
  cp chip/units_io.json chip/deps.json $W/; cp $CM/model/{unitcheck.cpp,unittime.cpp,check.sh,check_fast.sh,build_check.sh,speed.sh,llmcpp3_rt.h,llmcpp_darr.h,fp_soft.h} $W/
  cp $CM/model/scripts/*.py $W/scripts/; cp $CM/docs/AGENT_GUIDE.md $W/docs/
  bash $CM/model/build_lib.sh $W/lib
  $G python3 tools/ws_rtl.py chip $W | tail -1; cp flat/chip.sv $W/rtl/
  python3 -c "import json;R=json.load(open('$W/rtl_files.json'));R['chip_glue']+=['chip.sv'];json.dump(R,open('$W/rtl_files.json','w'),indent=1)"
  cd $W; for n in $(python3 -c "import json;print(' '.join(json.load(open('units_io.json'))))"); do
    printf '#pragma once\n// exact contract: no payload is relaxed\ninline void %s_relax(const %s_Out&, %s_Out&, %s_Care&) {}\n' $n $n $n $n > gen/${n}_relax.h; done
  python3 -c "import json;print('\n'.join(json.load(open('units_io.json'))))" | xargs -P 4 -I{} sh -c 'python3 ../tools/port_views.py . {} > scratch/pv_{}.log 2>&1'
  python3 scripts/rtl_skel3.py units_io.json deps.json . | tail -1   # skeletons (after the views: the frame includes them)
  python3 ../tools/make_tasks.py . ../chip/tasks.json ;;
agents)
  mkdir -p runs; cp chip/tasks.json runs/tasks.json
  DUMPS=$WORK/dump_chip python3 tools/agent/tile_run3.py "${LLM_MODEL:?}" $WORK/wsc $WORK/runs ${AGENTS:-8}; tail -3 runs/progress.txt ;;
chip)
  M=$(python3 -c "import json;print(','.join(json.load(open('wsc/units_io.json'))))")
  $G python3 tools/rtl_vlasm.py chip/chip_s.json chip/contract.json chip/uv chip/uv chip chip/view --unit-modules=chip/uv/unit_modules.json --models=$WORK/wsc:$M --compose --view | tail -1
  python3 tools/gen_model_top.py build_syn/obj/Vsoc_top.h chip/view/tile_view.h chip/modeltop_v --view --msb-first | tail -1
  WSI=$WORK/wsc bash tools/build_model_tb.sh build_view; bash tools/run_gate.sh $WORK/build_view/core_tb gate/gate_rtl.txt gate/view 8
  # PGO (trained on every gate program except coremark) + LTO
  WSI=$WORK/wsc XF=-fprofile-instr-generate XLF=-fprofile-instr-generate bash tools/build_model_tb.sh build_pgogen
  mkdir -p pgo; rm -f pgo/*.profraw; grep -v coremark gate/gate_rtl.txt > pgo/train.txt
  LLVM_PROFILE_FILE=$WORK/pgo/p%p.profraw bash tools/run_gate.sh $WORK/build_pgogen/core_tb pgo/train.txt pgo/run 8 > /dev/null
  xcrun llvm-profdata merge -o pgo/chip.profdata pgo/*.profraw
  WSI=$WORK/wsc XF="-flto -fprofile-instr-use=$WORK/pgo/chip.profdata -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date" XLF=-flto bash tools/build_model_tb.sh build_fast
  bash tools/run_gate.sh $WORK/build_fast/core_tb gate/gate_rtl.txt gate/fast 8 ;;
*) sed -n 2,22p "$0" ;;
esac
