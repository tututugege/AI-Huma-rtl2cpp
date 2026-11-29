#!/bin/bash
# accept_speed.sh CAND_WS UNIT...  (2026-11-28) chip-level acceptance of a speed round, greedy in the given order.
# The accepted set starts as wsc (ws_acc/); a candidate model is kept only if the zero-copy C++ chip (core_tb) stays
# exact on all gate programs (gate/gate_rtl.txt, RTL cycles) and coremark's interleaved min over ROUNDS runs improves
# by more than 1.5%.  Log: accept/accept.log; result: accept/ws_acc, accept/build_acc/core_tb.
cd "$(dirname "$0")/.."; H=$PWD; C=$(cd "$1" && pwd); shift; ROUNDS=${ROUNDS:-3}; A=$H/accept; mkdir -p $A
P=$(grep coremark gate/gate_rtl.txt | head -1 | awk '{print $3}')
M=$(python3 -c "import json;print(','.join(json.load(open('wsc/units_io.json'))))")
build() {   # WS OUT: zero-copy tile + shim + core_tb
  python3 tools/memguard.py 25 python3 ../../scripts/rtl_vlasm.py chip2/chip_s.json chip2/contract.json chip2/uv chip2/uv chip $2/view \
    --unit-modules=chip2/uv/unit_modules.json --models=$1:$M --compose --view > $2.gen.log 2>&1 || return 1
  python3 tools/gen_model_top.py build_v2syn/obj/Vsoc_top.h $2/view/tile_view.h $2/top --view > /dev/null || return 1
  WSI=$1 TOP_DIR=$2/top TILE_DIR=$2/view bash tools/build_model_tb.sh $2 | grep -q 'build=0'
}
tm() { /usr/bin/time -p $1 $P 700000 2>&1 | awk '/^real/{print $2}'; }
if [ ! -x $A/build_acc/core_tb ]; then
  rsync -a --exclude bin wsc/ $A/ws_acc/; build $A/ws_acc $A/build_acc || { echo "baseline build failed"; exit 1; }
fi
for U in "$@"; do
  if cmp -s $C/$U.h $A/ws_acc/$U.h; then echo "$U: unchanged by the agent" | tee -a $A/accept.log; continue; fi
  rm -rf $A/ws_cand $A/build_cand; rsync -a --exclude bin $A/ws_acc/ $A/ws_cand/; cp $C/$U.h $A/ws_cand/$U.h; [ -f $C/gen/${U}_views.h ] && cp $C/gen/${U}_views.h $A/ws_cand/gen/
  build $A/ws_cand $A/build_cand || { echo "$U: chip build failed" | tee -a $A/accept.log; continue; }
  g=$(bash tools/run_gate.sh $A/build_cand/core_tb gate/gate_rtl.txt $A/gate_cand 8)
  echo "$g" | grep -q "PASS 75 " || { echo "$U: NOT exact in the chip ($g) -> rejected" | tee -a $A/accept.log; continue; }
  a=9e9; b=9e9
  for r in $(seq $ROUNDS); do x=$(tm $A/build_acc/core_tb); y=$(tm $A/build_cand/core_tb); a=$(python3 -c "print(min($a,$x))"); b=$(python3 -c "print(min($b,$y))"); done
  pct=$(python3 -c "print(round(100*($a-$b)/$a,1))")
  if python3 -c "import sys; sys.exit(0 if $b < $a * ${THRESH:-0.985} else 1)"; then
    cp $A/ws_cand/$U.h $A/ws_acc/$U.h; [ -f $A/ws_cand/gen/${U}_views.h ] && cp $A/ws_cand/gen/${U}_views.h $A/ws_acc/gen/; rm -rf $A/build_acc; mv $A/build_cand $A/build_acc
    echo "$U: kept, coremark $a -> $b s (-$pct%)" | tee -a $A/accept.log
  else echo "$U: rejected, coremark $a -> $b s ($pct% gain)" | tee -a $A/accept.log; fi
done
echo "accepted chip: coremark $(tm $A/build_acc/core_tb) s" | tee -a $A/accept.log
