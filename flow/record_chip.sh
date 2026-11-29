#!/bin/bash
# record_chip.sh TB OUTDIR PROG...: core_tb with testbench-side recording (SOC_TB_IOREC, tb/core/iorec_chip.h) on gate programs
# (names as in gate/gate_rtl.txt), in parallel -> OUTDIR/<prog>/chip.io, run.log; prints cycles vs the RTL reference
cd "$(dirname "$0")/.."; TB=$1; OUT=$2; shift 2
for p in "$@"; do
  read ref rel prog < <(grep "/$p.bin" gate/gate_rtl.txt | head -1)
  mkdir -p "$OUT/$p"
  ( cd "$OUT/$p" && SOC_TB_IOREC=chip.io perl -e 'alarm 1800; exec @ARGV' "$TB" "$prog" $(( ref * 3 + 20000 )) > run.log 2>&1
    c=$(grep -a sim-time run.log | head -1 | sed -n 's/.*= \([0-9]*\), committed.*/\1/p'); echo "$p: cycles $c ref $ref $([ "$c" = "$ref" ] && echo OK || echo MISMATCH)" ) &
done; wait
