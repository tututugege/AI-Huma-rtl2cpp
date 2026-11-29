#!/usr/bin/env python3
"""iorec2uio.py UNITS_IO.json UREC_DIR OUT_DIR [MAX_CYCLES] (2026-11-29): unit dumps straight from the full RTL. The VPI recorder
(tools/gen_urec.py, core_tb -DR2M_UREC, SOC_TB_UREC=DIR) writes one text file per unit instance (TOP<path>.iorec.io:
"# port width ...", one line per cycle, hex MSB first); this rewrites each into the dump the unit checks read
(OUT/<unit path>.uio.zst: uint32 magic 'UIO3', words in, words out; per cycle the inputs then the outputs in units_io.json
order, each port as little-endian 32-bit words). Replaces replaying chip.io through the unit Verilator assembly."""
import json, os, subprocess, sys
U = json.load(open(sys.argv[1])); src, out = sys.argv[2], sys.argv[3]; maxc = int(sys.argv[4]) if len(sys.argv) > 4 else -1
os.makedirs(out, exist_ok=True)
model = {i: m for m, u in U.items() for i in u['instances']}
done = 0
for fn in sorted(os.listdir(src)):
    if not fn.endswith('.iorec.io'): continue
    path = 'chip' + fn[len('TOP'):-len('.iorec.io')]
    if path not in model: print('  skip (no model):', path); continue
    u = U[model[path]]; f = open(os.path.join(src, fn)); h = f.readline().split()[1:]
    col = {h[2 * k]: k for k in range(len(h) // 2)}
    loc = u['loc']; ports = u['in'] + u['out']
    idx = []
    for c, w, _ in ports:
        k = col.get(loc.get(c, c), col.get(c))
        if k is None: sys.exit('%s: port %s (%s) not recorded' % (path, c, loc.get(c)))
        idx.append((k, (w + 31) // 32, w))
    nin = sum((w + 31) // 32 for _, w, _ in u['in']); nout = sum((w + 31) // 32 for _, w, _ in u['out'])
    z = subprocess.Popen(['zstd', '-q', '-1', '-T2', '-f', '-o', os.path.join(out, path + '.uio.zst')], stdin=subprocess.PIPE)
    z.stdin.write((0x334f4955).to_bytes(4, 'little') + nin.to_bytes(4, 'little') + nout.to_bytes(4, 'little'))
    n = 0
    for line in f:
        if maxc >= 0 and n >= maxc: break
        v = line.split()
        if not line.endswith('\n') or len(v) != len(col): break   # (a recording cut off mid-line)
        b = bytearray()
        for k, nw, w in idx: b += (int(v[k], 16) & ((1 << w) - 1)).to_bytes(nw * 4, 'little')
        z.stdin.write(b); n += 1
    z.stdin.close(); z.wait(); done += 1
print('%d unit dumps -> %s' % (done, out))
