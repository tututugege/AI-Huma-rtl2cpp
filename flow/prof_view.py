#!/usr/bin/env python3
"""Per-unit profile of the zero-copy tile (rtl_vlasm.py --compose --view), 2026-11-28: every statement of comb() and
tick() that names a unit member m_<inst> is wrapped with the arm64 virtual counter (cntvct_el0: a few ns per read, 24 MHz
on Apple, accumulated over the run so the coarse tick averages out). Output at exit: R2M_PROF (default tile_prof.txt),
"inst comb_ticks tick_ticks" plus the counter frequency on the first line.
usage: prof_view.py tile_view.h OUT/tile_view.h"""
import os, re, sys
S = open(sys.argv[1]).read()
units = []
def wrap(body, kind):
    out = []
    for l in body.split('\n'):
        m = re.search(r'\bm_(\w+)\.', l)
        if not m: out.append(l); continue
        u = m.group(1)
        if os.environ.get('PROF_BY_PHASE'):   # key = unit:phase (ph_state/ph_k/ph_next/seq/copy)
            ph = re.search(r'::(ph_\w+)\(', l); u += ':' + (ph.group(1) if ph else ('seq' if '.seq()' in l else 'copy' if 'DArrSync' in l else 'other'))
        if u not in units: units.append(u)
        out.append('    { const uint64_t t0_ = prof_now(); %s prof_%s[%d] += prof_now() - t0_; }' % (l.strip(), kind, units.index(u) if u in units else 0))
    return '\n'.join(out)
for fn, kind in (('comb', 'c'), ('tick', 'e')):
    a = S.index('  void %s() {' % fn); a = S.index('\n', a) + 1; b = S.index('\n  }\n', a)
    S = S[:a] + wrap(S[a:b], kind) + S[b:]
N = len(units)
hdr = ('inline uint64_t prof_now() { uint64_t v; asm volatile("mrs %%0, cntvct_el0" : "=r"(v)); return v; }\n'
       'inline uint64_t prof_c[%d], prof_e[%d];\n'
       'struct ProfDump { ~ProfDump() { const char* n[%d] = {%s}; uint64_t f; asm volatile("mrs %%0, cntfrq_el0" : "=r"(f));\n'
       '  FILE* o = std::fopen(std::getenv("R2M_PROF") ? std::getenv("R2M_PROF") : "tile_prof.txt", "w"); if (!o) return; std::fprintf(o, "# freq %%llu\\n", (unsigned long long)f);\n'
       '  for (int i = 0; i < %d; i++) std::fprintf(o, "%%s %%llu %%llu\\n", n[i], (unsigned long long)prof_c[i], (unsigned long long)prof_e[i]); std::fclose(o); } };\n'
       'inline ProfDump prof_dump;\n') % (N, N, N, ', '.join('"%s"' % u for u in units), N)
S = S.replace('struct Tile {', '#include <cstdio>\n#include <cstdlib>\n' + hdr + 'struct Tile {', 1)
open(sys.argv[2], 'w').write(S)
print('%d units instrumented -> %s' % (N, sys.argv[2]))
