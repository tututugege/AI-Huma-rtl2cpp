#!/usr/bin/env python3
"""retype_variants.py PARTITION.json (2026-11-29, fe-2ahead): instances of one SV type built with different parameters (seen as
different cell counts in the per-instance netlist) become separate model types. fp_pipe_unit keeps its readable names
(i2f / fma / fmisc by unit index, tools/retype_fp.py); any other type gets _v0, _v1, ... in order of first appearance."""
import json, re, sys
from collections import defaultdict
P = json.load(open(sys.argv[1])); fp = {0: 'i2f', 1: 'i2f', 2: 'fma', 3: 'fmisc', 4: 'fma', 5: 'fmisc', 7: 'fmisc'}
cells = defaultdict(list)
for u in P: cells[u['type']].append(u['cells'])
for t, cs in cells.items():
    vs = list(dict.fromkeys(cs))
    if len(vs) < 2: continue
    for u in P:
        if u['type'] != t: continue
        m = re.search(r'g_unit\[(\d+)\]\.g_pipe\.u_fp$', u['path'])
        u['type'] = '%s_%s' % (t, fp[int(m.group(1))]) if t == 'fp_pipe_unit' and m else '%s_v%d' % (t, vs.index(u['cells']))
    print('%s: %d variants' % (t, len(vs)))
json.dump(P, open(sys.argv[1], 'w'), indent=1)
