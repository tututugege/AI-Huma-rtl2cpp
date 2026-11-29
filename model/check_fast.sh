#!/bin/bash
# unit check under the speed contract: (1) outputs persist across cycles (no poisoning: a model may leave an output
# unwritten when its value does not change, as in the composed chip), (2) payloads listed in gen/<NAME>_relax.h are not
# compared while their reference valid is 0. Everything else exact, every cycle.  check_fast.sh NAME [TESTS] [MAX]
# With no explicit TESTS, discover tests containing dumps for this unit.
cd "$(dirname "$0")"; DUMP=${DUMP:-$(cd ../dump_chip && pwd)}; N=$1; T=${2:-$(ls "$DUMP")}; MAX=${3:-}
mkdir -p bin; clang++ -std=c++20 -O2 -I. -DMODEL=$N -DRELAX_OUT -DPERSIST -include $N.h -include gen/${N}_relax.h unitcheck.cpp -o bin/fcheck_$N lib/fp_soft.o lib/softfloat.a 2> bin/$N.ferr || { echo "BUILD FAILED $N"; head -20 bin/$N.ferr; exit 1; }
insts=$(python3 -c "import json,sys; print(' '.join(json.load(open('units_io.json'))[sys.argv[1]]['instances']))" $N)
n=0; bad=0
for t in $T; do
  if [ -z "${2:-}" ]; then
    # Sparse corpora may have tests recorded only for other unit types.
    # Once any instance is present, still require all of this unit's instances.
    found=0
    for i in $insts; do
      if [ -e "$DUMP/$t/$i.uio.zst" ]; then found=1; break; fi
    done
    if [ "$found" = 0 ]; then
      echo "  $t: skipped (no $N dumps)"
      continue
    fi
  fi
  for i in $insts; do
    r=$(bin/fcheck_$N "$DUMP/$t/$i.uio.zst" $MAX | tail -1); n=$((n+1))
    case "$r" in *" 0 failing") ;; *) bad=$((bad+1));; esac
    echo "  $t $i: $r"
  done
done
if [ "$n" = 0 ]; then
  echo "No dumps found for $N in $DUMP" >&2
  exit 1
fi
echo "$N: $n runs, $bad failing"
[ $bad = 0 ]
