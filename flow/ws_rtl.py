#!/usr/bin/env python3
"""Workspace RTL for GPT (2026-11-28): WS/rtl/ (original SV files, copied) and WS/rtl_files.json {model: [files]} plus
WS/units_info.json {model: {kind, path(s), type, absorbed, cut: [[instance, type]]}} for the task texts.
usage: ws_rtl.py OUT WS"""
import glob, json, os, re, shutil, subprocess, sys
O, WS = sys.argv[1:3]; os.makedirs(WS + '/rtl', exist_ok=True)
P = json.load(open(O + '/partition.json')); U = json.load(open(WS + '/units_io.json'))
D = json.load(open(O + '/chip_s.json'))['modules']; mod = {k.split('$', 1)[1]: k for k in D if '$' in k}
files = subprocess.run(['bash', 'scripts/rtl_files.sh', '.'], cwd='rtl', capture_output=True, text=True).stdout.split()
src = {os.path.basename(f)[:-3]: 'rtl/' + f for f in files}
pk = [os.path.basename(f) for f in files if f.endswith('_pkg.sv')]
def types_below(m):   # SV module types under a netlist module (recursively)
    out, st = [], [m]
    while st:
        x = st.pop()
        b = x.split('$')[0]
        if b not in out: out.append(b)
        st += [c['type'] for c in D[x]['cells'].values() if c['type'] in D]
    return out
IP = json.load(open(O + '/inst_params.json')) if os.path.exists(O + '/inst_params.json') else {}
info, rf = {}, {}
for u in P:
    m = mod.get(u['path']) or u['path']; t = u['type']; base = m.split('$')[0]
    name = t + ('_glue' if u['kind'] == 'glue' else '')
    if name not in U: continue
    if u['kind'] == 'glue':
        ab = set(u.get('absorbed', []))
        ts = [base] + [x for cn, c in D[m]['cells'].items() if c['type'] in D and cn in ab for x in types_below(c['type'])]
        cut = [[cn, c['type'].split('$')[0]] for cn, c in D[m]['cells'].items() if c['type'] in D and cn not in ab]
    else:
        ts = types_below(m); cut = []
    ts = [x for i, x in enumerate(ts) if x in src and x not in ts[:i]]
    fl = pk + [os.path.basename(src[x]) for x in ts]
    for x in ts: shutil.copy(src[x], WS + '/rtl/')
    rf[name] = fl
    e = info.setdefault(name, dict(kind=u['kind'], type=base, paths=[], absorbed=sorted(u.get('absorbed', [])), cut=cut, sv_types=ts))
    e['paths'].append(u['path'].replace('chip.u_soc_top', 'soc_top'))
    if IP.get(u['path']): e['params'] = IP[u['path']]   # elaborated instance parameters (tools/inst_params.py)
for p in pk: shutil.copy(next('rtl/' + f for f in files if f.endswith('/' + p)), WS + '/rtl/')
json.dump(rf, open(WS + '/rtl_files.json', 'w'), indent=1); json.dump(info, open(WS + '/units_info.json', 'w'), indent=1)
print('%d models, %d SV files in %s/rtl' % (len(rf), len(os.listdir(WS + '/rtl')), WS))
