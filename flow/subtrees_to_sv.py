#!/usr/bin/env python3
# subtrees_to_sv.py OUT: every SUBTREE unit of OUT/partition.json from its original SV (tools/unit_from_sv.py) with the
# instance's elaborated parameters (OUT/inst_params.json, tools/inst_params.py; 2026-11-29 generalizes the fp LAT/MODE table).
# Retyped variants (tools/retype_variants.py: _q<n>, _i2f/_fma/_fmisc, _v<n>) map back to their SV module. Glue units stay
# netlist-derived. Prints the class list to rebuild.
import json, os, re, subprocess, sys
O = sys.argv[1]; P = json.load(open(O + '/partition.json')); um = json.load(open(O + '/uv/unit_modules.json'))
IP = json.load(open(O + '/inst_params.json'))
svmods = {os.path.basename(f)[:-3] for f in os.listdir('flat') if f.endswith('.sv')}
done = []
for u in P:
    if u['kind'] != 'subtree': continue
    top = um[u['path']]; t = u['type']
    base = t if t in svmods else re.sub(r'_(q\d+|v\d+|i2f|fma|fmisc)$', '', t)
    prm = ['%s=%s' % kv for kv in IP.get(u['path'], {}).items()]
    r = subprocess.run([sys.executable, 'tools/unit_from_sv.py', base, top, O + '/uv'] + prm, capture_output=True, text=True)
    if r.returncode: print('FAILED', top, r.stderr[-300:]); continue
    done.append(top)
print('%d subtree units from SV' % len(done)); open(O + '/sv_units.txt', 'w').write('\n'.join(done) + '\n')
