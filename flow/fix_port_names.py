#!/usr/bin/env python3
"""fix_port_names.py IN.json OUT.json: units_io.json with '[' and ']' in port names replaced by '_' (C++ field names)."""
import json, re, sys
U = json.load(open(sys.argv[1])); fix = lambda s: re.sub(r'[\[\]]', '_', s)
for u in U.values():
    for k in ('in', 'out'):
        for e in u[k]: e[0] = fix(e[0])
    u['loc'] = {fix(k): v for k, v in u['loc'].items()}
json.dump(U, open(sys.argv[2], 'w'), indent=1); print(len(U), 'model types')
