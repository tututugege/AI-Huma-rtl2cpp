#!/bin/bash
# isolated speed of one model: replays 20k cycles of bench-median through cycle()+seq(), min of 5 runs, ns/cycle
# (net of loading inputs). A guide: the chip-level A/B decides.  speed.sh NAME
cd "$(dirname "$0")"; DUMP=${DUMP:-$(cd ../dump_chip && pwd)}; N=$1; mkdir -p bin
clang++ -std=c++20 -O3 -march=native -I. -DMODEL=$N -include $N.h unittime.cpp -o bin/time_$N lib/fp_soft.o lib/softfloat.a 2> bin/time_$N.err || { echo "BUILD FAILED"; exit 1; }
i=$(python3 -c "import json,sys;print(json.load(open('units_io.json'))[sys.argv[1]]['instances'][0])" $N)
for k in 1 2 3 4 5; do bin/time_$N $DUMP/dhrystone/$i.uio.zst 20000 2>/dev/null | cut -d' ' -f2; done | sort -n | head -1 | sed "s/^/$N: /; s/$/ ns\/cycle (isolated, net)/"
