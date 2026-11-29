#!/bin/bash
# unit check of one model on every instance of its type: check.sh NAME [TESTS (default: all dumps)] [MAX_CYCLES]
# -> per instance and test one line; last line "NAME: n runs, k failing"
cd "$(dirname "$0")"; DUMP=${DUMP:-$(cd ../dump_chip && pwd)}; N=$1; T=${2:-$(ls $DUMP | tr '\n' ' ')}; MAX=${3:-}
./build_check.sh $N || exit 1
insts=$(python3 -c "import json,sys; print(' '.join(json.load(open('units_io.json'))[sys.argv[1]]['instances']))" $N)
n=0; bad=0
for t in $T; do for i in $insts; do
  r=$(bin/check_$N $DUMP/$t/$i.uio.zst $MAX | tail -1); n=$((n+1))
  case "$r" in *" 0 failing") ;; *) bad=$((bad+1));; esac
  echo "  $t $i: $r"
done; done
echo "$N: $n runs, $bad failing"
[ $bad = 0 ]
