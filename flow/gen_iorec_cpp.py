#!/usr/bin/env python3
"""gen_iorec_cpp.py CHIP_S.json CHIP.sv OUT.h (2026-11-28, saved 2026-11-29): chip-boundary recorder for core_tb (SOC_TB_IOREC),
ports in the order of the netlist module chip; unpacked soc_top ports (packed by the wrapper) element 0 in the most significant bits (as the --msb-first wrapper)."""
import json, re, sys
D = json.load(open(sys.argv[1]))['modules']
M = D['chip'] if 'chip' in D else D[[k for k in D if k.split('$')[0] == 'chip'][0]]
ports = [(p, pd['direction'], len(pd['bits'])) for p, pd in M['ports'].items()]
src = open(sys.argv[2]).read()
unp = {m.group(2): m.group(1) for m in re.finditer(r'logic \[\(+(\w+)\)+\*\$bits\([^)]*\)-1:0\] (\w+)', src)}
L = ['// generated: chip-boundary port recorder in the testbench (no bind into the RTL). One line per cycle, hex MSB first,',
     '// ports in the order of the netlist module chip (tools/gen_iorec_cpp.py); unpacked soc_top ports packed, element 0 in the most significant bits (as the --msb-first wrapper).',
     '#pragma once', '#include <cstdio>', '#include <cstdint>',
     'static inline void ior_hex(FILE* f, const uint32_t* w, int bits) { int nd = (bits + 3) / 4; for (int d = nd - 1; d >= 0; d--) fputc("0123456789abcdef"[(w[d / 8] >> (4 * (d % 8))) & 15], f); fputc(\' \', f); }',
     'template <class T> static inline void ior_put(uint32_t* w, int at, int bits, const T& v) { for (int b = 0; b < bits; b++) if ((v >> b) & 1) w[(at + b) / 32] |= 1u << ((at + b) % 32); }',
     'template <std::size_t N> static inline void ior_put(uint32_t* w, int at, int bits, const VlWide<N>& v) { for (int b = 0; b < bits; b++) if ((v[b / 32] >> (b % 32)) & 1) w[(at + b) / 32] |= 1u << ((at + b) % 32); }',
     'static inline void iorec_chip(FILE* f, Vsoc_top* t) {', '  static uint32_t w[4096];']
hdr = []
for p, d, wd in ports:
    hdr.append('%s %d' % (p, wd)); L.append('  for (int i = 0; i < %d; i++) w[i] = 0;' % ((wd + 31) // 32))
    if p == 'clk': L.append('  w[0] = 1;')
    elif p in unp: L.append('  { const int ew = %d / (int)t->%s.size(); for (std::size_t i = 0; i < t->%s.size(); i++) ior_put(w, (int)(t->%s.size() - 1 - i) * ew, ew, t->%s[i]); }' % (wd, p, p, p, p))
    else: L.append('  ior_put(w, 0, %d, t->%s);' % (wd, p))
    L.append('  ior_hex(f, w, %d);' % wd)
L += ['  fputc(\'\\n\', f);', '}', 'static const char* IOREC_CHIP_HEADER = "# %s";' % ' '.join(hdr)]
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')
print(len(ports), 'ports; unpacked:', list(unp))
