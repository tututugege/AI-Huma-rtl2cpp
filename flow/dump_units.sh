#!/bin/bash
# dump_units.sh PROG...: unit dumps straight from the full RTL (2026-11-29): VPI recorder tb (build_urec, tools/gen_urec.py
# from units_io.json) -> urec/<p>/*.iorec.io -> dump_chip/<p>/*.uio.zst (tools/iorec2uio.py); at most 60k cycles each
cd "$(dirname "$0")/.."
for p in "$@"; do
  ( read ref rel prog < <(grep "/$p.bin" gate/gate_rtl.txt | head -1); rm -rf urec/$p; mkdir -p urec/$p
    cd urec/$p && t0=$(date +%s) && SOC_TB_UREC=$PWD perl -e 'alarm 3600; exec @ARGV' ../../build_urec/obj/core_tb $prog 60000 > run.log 2>&1
    cd ../.. && python3 tools/iorec2uio.py chip/vlasm/units_io.json urec/$p dump_chip/$p 64000 > urec/$p/conv.log 2>&1
    echo "$p: $(( $(date +%s)-t0 ))s $(tail -1 urec/$p/conv.log)" ) &
done; wait
