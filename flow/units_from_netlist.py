#!/usr/bin/env python3
"""Unit RTL from the netlist, not from source text (2026-11-28, AI-Huma: hand-written SV with generate-instantiated children,
import/parameter headers and instance parameters defeats text surgery). For every unit of a partition:
  subtree: the unit's own instance module (parameters already elaborated) and its subtree, as Verilog;
  glue:    the parent's instance module with every cut child cell removed; each port of a cut child becomes a glue port
           (a child OUTPUT -> glue input <safe(child)>__<port>, a child INPUT -> glue output), absorbed children stay.
Modules are renamed to Verilog-safe names (U<k>_<Type> for the unit top, M<k>_<Type> below). Written with yosys
(read_json, write_verilog -noattr). Outputs, in OUTDIR:
  <top>.v per unit; unit_modules.json {unit path: top module}; glue_units.json (rtl_vlasm.py format + 'locs': port -> contract local name)
usage: units_from_netlist.py NET.json PARTITION.json OUTDIR [JOBS=4] [ONLY=top1,top2]   ($bwmux mapped: write_verilog leaves it as an instance; memories collected: one array per memory, not one write per bit)"""
import json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
D = json.load(open(sys.argv[1]))['modules']; P = json.load(open(sys.argv[2])); out = Path(sys.argv[3]); out.mkdir(parents=True, exist_ok=True)
J = int(sys.argv[4]) if len(sys.argv) > 4 else 4
safe = lambda s: re.sub(r'\W', '_', s)
mod_of_path = {k.split('$', 1)[1]: k for k in D if '$' in k}
def module(path): return mod_of_path.get(path) or next(k for k in D if k == path or k.split('$')[0] == path)
CLOCKS = {'clock', 'clk'}
names = {}; cnt = [0]
def rename(m):   # stable Verilog-safe name per netlist module
    if m not in names: cnt[0] += 1; names[m] = 'M%d_%s' % (cnt[0], safe(m.split('$')[0]))
    return names[m]
def subtree(m, acc):
    if m in acc: return
    acc[m] = None
    for c in D[m]['cells'].values():
        if c['type'] in D: subtree(c['type'], acc)
jobs, umods, glue = [], {}, {}
for k, u in enumerate(P):
    path = u['path']; m = module(path); top = 'U%d_%s' % (k, safe(m.split('$')[0]))
    mods = {}
    M = json.loads(json.dumps(D[m]))   # (deep copy)
    if u['kind'] == 'glue':
        absorbed = set(u.get('absorbed', []))
        cut = [cn for cn, c in M['cells'].items() if c['type'] in D and cn not in absorbed]
        new_in, new_out, locs = {}, {}, {}
        for cn in cut:
            c = M['cells'].pop(cn); ct = D[c['type']]
            for p, pd in ct['ports'].items():
                bits = c['connections'].get(p, [])
                if not bits: continue
                if p in CLOCKS and pd['direction'] == 'input': continue   # (the harness clocks every unit)
                pn = '%s__%s' % (safe(cn), p); locs[pn] = '%s.%s' % (cn, p)
                # a child output drives nets of this module: they become a glue INPUT port; a child input reads nets: glue OUTPUT
                M['ports'][pn] = {'direction': 'input' if pd['direction'] == 'output' else 'output', 'bits': bits}
                (new_in if pd['direction'] == 'output' else new_out)[pn] = len(bits)
        glue[path] = dict(module=top, type=m.split('$')[0], absorbed=sorted(absorbed), new_in=new_in, new_out=new_out, locs=locs)
        for c in M['cells'].values():
            if c['type'] in D: subtree(c['type'], mods)
    else:
        for c in M['cells'].values():
            if c['type'] in D: subtree(c['type'], mods)
    J_ = {top: M}
    for sm in mods: J_[rename(sm)] = json.loads(json.dumps(D[sm]))
    for mm in J_.values():
        for c in mm['cells'].values():
            if c['type'] in D: c['type'] = rename(c['type'])
    with open(out / (top + '.json'), 'w') as f: json.dump({'modules': J_}, f)   # (written now: memory stays flat)
    del J_, M, mods
    jobs.append((path, top)); umods[path] = top
del D
def emit(job):
    path, top = job
    jf = out / (top + '.json')
    r = subprocess.run(['yosys', '-q', '-p', 'read_json %s; hierarchy -top %s; bwmuxmap; opt_mem; memory_collect; write_verilog -noattr %s' % (jf, top, out / (top + '.v'))], capture_output=True, text=True)
    jf.unlink()
    return path, top, r.returncode, (r.stdout + r.stderr)[-300:]
ONLY = set(sys.argv[5].split(',')) if len(sys.argv) > 5 else None
if ONLY:
    for path, top in jobs:
        if top not in ONLY: (out / (top + '.json')).unlink()
    jobs = [j for j in jobs if j[1] in ONLY]
bad = 0
with ThreadPoolExecutor(J) as ex:
    for path, top, rc, msg in ex.map(emit, jobs):
        if rc: bad += 1; print('FAILED %s (%s): %s' % (path, top, msg))
json.dump(umods, open(out / 'unit_modules.json', 'w'), indent=1); json.dump(glue, open(out / 'glue_units.json', 'w'), indent=1)
print('%d units written (%d glue), %d failed -> %s' % (len(jobs), len(glue), bad, out))
