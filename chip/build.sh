#!/bin/bash
# build.sh OUT: the C++ AI-Huma chip from this repository's models (no regeneration): AI-Huma-rtl's own testbench (core_tb,
# DDR via DRAMsim3, peripherals, semihosting) with the Verilated soc_top replaced by the composed models (-DR2M_MODEL).
#   env RTL           AI-Huma-rtl checkout at rtl/fe-2ahead 387d7e1 with ../patches/ai-huma-rtl-tb.patch applied
#       AI_HUMA_ROOT  AI-Huma checkout (trace-model: DRAMsim3) as AI-Huma-rtl's tb/core/build.sh needs it
#       VERILATOR_DIR Verilator 5.x (the testbench uses its runtime types)       PGO=0: plain -O3 (default: PGO + LTO)
# The compiler flags and libraries are those of the RTL testbench: it is built once with SYNTHESIS (OUT/build_syn).
set -e; CM=$(cd "$(dirname "$0")/.." && pwd); O=$(mkdir -p "${1:?usage: build.sh OUT}" && cd "$1" && pwd); : "${RTL:?}"
export PATH="${VERILATOR_DIR:+$VERILATOR_DIR:}$PATH"
[ -f "$O/build_syn/obj/Vsoc_top.mk" ] || (cd "$RTL" && JOBS=8 CORE_OUT=$O/build_syn CORE_VOPT="+define+SYNTHESIS" bash tb/core/build.sh > $O/build_syn.log 2>&1)
[ -f "$CM/model/lib/fp_soft.o" ] || bash "$CM/model/build_lib.sh" "$CM/model/lib"
F=; L=; [ "${PGO:-1}" = 1 ] && F="-flto -fprofile-instr-use=$CM/chip/chip.profdata -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date" && L=-flto
RTL=$RTL MK=$O/build_syn/obj/Vsoc_top.mk TOP_DIR=$CM/chip TILE_DIR=$CM/chip WSI=$CM/model XF="$F" XLF="$L" bash "$CM/flow/build_model_tb.sh" "$O/chip"
ls -la "$O/chip/core_tb"
