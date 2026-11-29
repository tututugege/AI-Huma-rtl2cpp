#!/usr/bin/env python3
"""A unit from its ORIGINAL SV instead of the netlist (2026-11-28): for units whose netlist Verilog explodes (memories and
tables written bit by bit: dcache_arr 149 MB, bpu_spec 224 MB -> 30 GB Verilator). Only for units instantiated with
default parameters. Writes flat/<TOP>.sv (packed-port wrapper, netlist bit order: element 0 most significant) and
UVDIR/<TOP>.v (includes: packages, the unit's module subtree, the wrapper); the netlist file is renamed *.netlist.
usage: unit_from_sv.py TYPE TOP UVDIR [P=V ...]   (instance parameters, e.g. LAT=2 MODE=1)"""
import glob, os, re, subprocess, sys
T, TOP, UV = sys.argv[1:4]; PARAMS = sys.argv[4:]
mods = {os.path.basename(f)[:-3] for f in glob.glob('flat/*.sv')}
def kids(m):
    s = re.sub(r'//[^\n]*', '', open('flat/%s.sv' % m).read())
    return {x for x in re.findall(r'^\s*(\w+)\s*(?:#|\w+\s*\()', s, re.M) if x in mods and x != m}
seen, st = [], [T]
while st:
    m = st.pop()
    if m in seen: continue
    seen.append(m); st += sorted(kids(m))
svf = next(f for f in subprocess.run(['bash', 'scripts/rtl_files.sh', '.'], cwd='rtl', capture_output=True, text=True).stdout.split() if os.path.basename(f) == T + '.sv')
r = subprocess.run([sys.executable, 'tools/mk_packwrap.py', 'rtl/' + svf, T, TOP, '--msb-first'] + sum([['--param', x] for x in PARAMS], []), capture_output=True, text=True)
if r.returncode: sys.exit(r.stderr)
pk = [p for p in subprocess.run(['bash', 'scripts/rtl_files.sh', '.'], cwd='rtl', capture_output=True, text=True).stdout.split() if p.endswith('_pkg.sv')]
L = ['// r2m unit %s (%s) from the ORIGINAL SV (tools/unit_from_sv.py)' % (TOP, T)] + ['`include "%s"' % os.path.abspath('rtl/' + p) for p in pk]
L += ['`include "%s"' % os.path.abspath('flat/%s.sv' % m) for m in seen] + ['`include "%s"' % os.path.abspath('flat/%s.sv' % TOP)]
v = os.path.join(UV, TOP + '.v')
if os.path.exists(v) and not open(v).readline().startswith('// r2m unit'): os.rename(v, v + '.netlist')
open(v, 'w').write('\n'.join(L) + '\n')
print('%s: %s from SV, modules %s' % (TOP, T, ' '.join(seen)))
