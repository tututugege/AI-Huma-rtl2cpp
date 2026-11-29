#!/usr/bin/env python3
"""inst_params.py TREE.json PARTITION.json OUT.json (2026-11-29): elaborated parameter values of every SUBTREE unit instance,
read from Verilator --json-only of soc_top (the netlist drops them). Path 'chip.u_soc_top.X' = soc_top's cell X; generate
blocks are walked as name prefixes. OUT: {unit path: {PARAM: SV literal}} for the GPARAMs of the instance's module."""
import json, re, sys
T = json.load(open(sys.argv[1])); P = json.load(open(sys.argv[2]))
mods = {}
def collect(n):
    if isinstance(n, dict):
        if n.get('type') == 'MODULE': mods[n['addr']] = n
        for v in n.values(): collect(v)
    elif isinstance(n, list):
        for v in n: collect(v)
collect(T)
byname = {m['name']: m for m in mods.values()}
inst = {}
def walk(stmts, mod_prefix, blk):
    for s in stmts or []:
        if not isinstance(s, dict): continue
        if s.get('type') == 'CELL':
            p = mod_prefix + '.' + blk + s['name']; m = mods.get(s.get('modp'))
            if m is not None: inst[p] = m; walk(m.get('stmtsp'), p, '')
        elif s.get('type') in ('BEGIN', 'GENBLOCK', 'GENFOR', 'GENIF', 'GENCASE'):
            nm = s.get('name') or ''
            walk(s.get('stmtsp') or s.get('itemsp') or [], mod_prefix, blk + (nm + '.' if nm else ''))
            for k in ('elsesp', 'thensp', 'genforp', 'stmtsp'):
                pass
        else:
            for k, v in s.items():
                if isinstance(v, list) and k.endswith('sp') and k != 'stmtsp': pass
top = byname.get('soc_top') or next(m for m in mods.values() if m.get('origName') == 'soc_top')
walk(top.get('stmtsp'), 'chip.u_soc_top', '')
def lit(c):
    n = c[0]['name'] if c else None
    return n
out = {}; miss = []
for u in P:
    if u['kind'] != 'subtree': continue
    p = re.sub(r'\[(\d+)\]', r'[\1]', u['path']); m = inst.get(p)
    if m is None: miss.append(p); continue
    out[u['path']] = {s['name']: lit(s.get('valuep')) for s in m.get('stmtsp') or [] if isinstance(s, dict) and s.get('type') == 'VAR' and s.get('varType') == 'GPARAM' and s.get('valuep')}
json.dump(out, open(sys.argv[3], 'w'), indent=1)
print('%d subtree instances with parameters, %d not found%s' % (len(out), len(miss), (': ' + ' '.join(miss[:5])) if miss else ''))
if miss: print('known paths like:', [k for k in inst if 'isu' in k][:8])
