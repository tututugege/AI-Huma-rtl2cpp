#!/bin/bash
# run_gate.sh TB LIST OUTDIR [JOBS]: run core_tb on every program of LIST ("ref_cycles rel path" per line, gate/gate.txt),
# compare cycles with the reference; SOC_TB_COV_OUT per program when the tb has coverage.  -> OUTDIR/summary.txt
TB=$1; LIST=$2; OUT=$3; J=${4:-8}; mkdir -p "$OUT"
one() {
  ref=$1; rel=$2; p=$3; n=$(basename "$rel" .bin)
  SOC_TB_COV_OUT="$OUT/$n.cov.dat" perl -e 'alarm 3600; exec @ARGV' "$TB" "$p" $((ref * 3 + 20000)) > "$OUT/$n.log" 2>&1
  l=$(grep -a "sim-time" "$OUT/$n.log" | head -1); cyc=$(echo "$l" | sed -n 's/.*= \([0-9]*\), committed= \([0-9]*\).*/\1/p')
  if [ -z "$cyc" ] || echo "$l" | grep -q "NO EBREAK"; then echo "FAIL $n $l"; elif [ "$cyc" = "$ref" ]; then echo "PASS $n $cyc"; else echo "DIFF $n $cyc ref=$ref"; fi
}
export -f one; export OUT TB
t0=$(date +%s); xargs -P "$J" -L1 bash -c 'one $0 $1 $2' < "$LIST" | sort > "$OUT/summary.txt"
echo "$(basename "$OUT"): PASS $(grep -c '^PASS' "$OUT/summary.txt")  DIFF $(grep -c '^DIFF' "$OUT/summary.txt")  FAIL $(grep -c '^FAIL' "$OUT/summary.txt")  ($(( $(date +%s) - t0 )) s wall)"
