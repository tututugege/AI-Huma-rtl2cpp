#!/usr/bin/env python3
"""Typed views of a unit's packed ports (2026-11-28, readability without speed cost). The netlist flattens SV structs and
unpacked arrays into plain bit vectors, so a model reads fields by numeric offsets. This reads the unit's original SV
types (Verilator --json-only on the unit's RTL files) and writes gen/<TYPE>_views.h:
  - per packed struct type: a view struct with one inline accessor per field (constant offsets, no copies), nested
    structs as nested views, packed arrays with an index argument;
  - per unpacked-array or struct port: an accessor that returns the view of element k (element 0 in the most
    significant bits, row-major, as the netlist flattens it), and a writer view for outputs;
  - the integer localparams the unit's own SV files use, as constexpr constants (ROB_NUM, ...).
usage: port_views.py WS TYPE [TOP_MODULE]   (WS = workspace with rtl/ and rtl_files.json; TOP defaults to TYPE)"""
import json, os, re, subprocess, sys, tempfile
ws, ty = sys.argv[1], sys.argv[2]
RF = json.load(open(os.path.join(ws, 'rtl_files.json'))); UI = json.load(open(os.path.join(ws, 'units_info.json')))
UIO = json.load(open(os.path.join(ws, 'units_io.json')))[ty]
info = UI.get(ty) or UI.get(ty + '_glue') or {'kind': 'subtree', 'type': ty, 'cut': []}
files = RF[ty]
ALL = list(dict.fromkeys([f for v in RF.values() for f in v if f.endswith('_pkg.sv')] + [f for v in RF.values() for f in v if not f.endswith('_pkg.sv')]))
PW = {p[0]: p[1] for p in UIO['in'] + UIO['out']}   # the unit's real port widths (netlist)
N = {}
def load(top, fl):
    d = tempfile.mkdtemp()
    gp = ['-G%s=%s' % kv for kv in info.get('params', {}).items()] if top == info.get('type') and info.get('kind') == 'subtree' else []   # 2026-11-29: instance parameters
    r = subprocess.run(['verilator', '--json-only', '-DSYNTHESIS', '-Wno-fatal', '-Wno-lint', '-Wno-style', '--top-module', top, '--Mdir', d] + gp + fl,
                       cwd=os.path.join(ws, 'rtl'), capture_output=True, text=True)
    if r.returncode: print('  verilator failed for %s: %s' % (top, r.stderr.strip().splitlines()[-1][:200] if r.stderr.strip() else '?')); return None
    T = json.load(open(os.path.join(d, 'V%s.tree.json' % top)))
    def walk(n):
        if isinstance(n, dict):
            if 'addr' in n: N[n['addr']] = n
            for v in n.values(): walk(v)
        elif isinstance(n, list):
            for v in n: walk(v)
    N.clear(); walk(T); return N
def rng(s): a, b = map(int, s.split(':')); return a, b
def res(a):   # follow typedef/ref chains to the defining dtype
    n = N[a]
    while n['type'] in ('REFDTYPE', 'TYPEDEF', 'ENUMDTYPE') and (n.get('refDTypep') or n.get('dtypep')) not in (None, 'UNLINKED', n['addr']):
        n = N[n.get('refDTypep') or n['dtypep']]
    return n
def width(n):
    n = res(n['addr']); t = n['type']
    if t == 'BASICDTYPE':
        if 'range' in n: a, b = rng(n['range']); return abs(a - b) + 1
        return {'int': 32, 'integer': 32, 'byte': 8, 'shortint': 16, 'longint': 64}.get(n.get('keyword'), 1)
    if t == 'STRUCTDTYPE': return sum(width(N[m['refDTypep'] if m.get('refDTypep') not in (None, 'UNLINKED') else m['dtypep']]) for m in n['membersp'])
    if t == 'UNIONDTYPE': return max(width(N[m['refDTypep'] if m.get('refDTypep') not in (None, 'UNLINKED') else m['dtypep']]) for m in n['membersp'])
    if t == 'PACKARRAYDTYPE': a, b = rng(n['declRange'].strip('[]')); return (abs(a - b) + 1) * width(N[n['refDTypep']])
    sys.exit('width: %s' % t)
def cname(s): return re.sub(r'\W', '_', s.split('::')[-1])
views = {}   # struct name -> lines
def view_of(sn):   # emit a view for a packed struct (recursively), return its C++ name
    s = res(sn['addr']); nm = cname(s['name'] or 'anon_%s' % s['addr'].strip('()'))
    if nm in views: return nm
    views[nm] = None; L = ['struct %s {   // %s, %d bits (first field = most significant)' % (nm, s['name'], width(s)),
                           '  const uint64_t* w; unsigned o;   // the port words and the struct\'s bit 0 within them']
    W = ['struct %s_w {   // writer of %s' % (nm, nm), '  uint64_t* w; unsigned o;']
    for m in s['membersp']:
        md = N[m['refDTypep'] if m.get('refDTypep') not in (None, 'UNLINKED') else m['dtypep']]; mr = res(md['addr'])
        lsb = int(m.get('lsb') or 0); mw = width(md); f = cname(m['name'])
        if mr['type'] == 'STRUCTDTYPE':
            sub = view_of(mr); L.append('  %s %s() const { return {w, o + %d}; }' % (sub, f, lsb)); W.append('  %s_w %s() const { return {w, o + %d}; }' % (sub, f, lsb))
        elif mr['type'] == 'PACKARRAYDTYPE':
            ew = width(N[mr['refDTypep']]); a, b = rng(mr['declRange'].strip('[]')); lo = min(a, b)
            L.append('  uint64_t %s(unsigned i) const { return pv_get(w, o + %d + (i - %d) * %d, %d); }   // [%s] x %d bits' % (f, lsb, lo, ew, ew, mr['declRange'], ew))
            W.append('  void %s(unsigned i, uint64_t v) const { pv_put(w, o + %d + (i - %d) * %d, %d, v); }' % (f, lsb, lo, ew, ew))
        else:
            L.append('  uint64_t %s() const { return pv_get(w, o + %d, %d); }' % (f, lsb, mw) if mw <= 64 else '  // %s: %d bits at %d (wider than 64: use pv_get on parts)' % (f, mw, lsb))
            if mw <= 64: W.append('  void %s(uint64_t v) const { pv_put(w, o + %d, %d, v); }' % (f, lsb, mw))
    views[nm] = L + ['};'] + W + ['};']
    return nm
P = []; skipped = []; C = {}; E = []; seen = set()
def ports_of(top, prefix):
    mod = next((n for n in N.values() if n.get('type') == 'MODULE' and n.get('name') == top), None)
    if mod is None: return
    for v in mod.get('stmtsp', []):
        if v.get('type') != 'VAR' or not v.get('isPrimaryIO'): continue
        name = prefix + v['name']
        if name not in PW: continue
        dt = N[v['dtypep']]; un = 1; dims = []
        while dt['type'] == 'UNPACKARRAYDTYPE':   # nested unpacked dimensions: k is the row-major flat index
            a, b = rng(dt['declRange'].strip('[]')); dims.append(abs(a - b) + 1); un *= dims[-1]; dt = N[dt['refDTypep']]
        el = dt; er = res(el['addr'])
        if er['type'] != 'STRUCTDTYPE' and un == 1: continue
        ew = width(el)
        if ew * un != PW[name]: skipped.append('%s (SV %d x %d != %d)' % (name, un, ew, PW[name])); continue
        if er['type'] == 'STRUCTDTYPE':
            vn = view_of(er)
            P.append('// %s %s: %s %s, %d bits each, element 0 in the most significant bits (k = row-major flat index)' % (v['direction'].lower(), name, er['name'], ''.join('[%d]' % x for x in dims) or 'scalar', ew))
            P.append('template <class PortT> inline %s %s(const PortT& p, unsigned k = 0) { return {pv_words(p), (%d - 1 - k) * %d}; }' % (vn, name, un, ew))
            P.append('template <class PortT> inline %s_w %s_w(PortT& p, unsigned k = 0) { return {pv_words(p), (%d - 1 - k) * %d}; }' % (vn, name, un, ew))
        else:
            P.append('// %s %s: %s x %d bits, element 0 in the most significant bits' % (v['direction'].lower(), name, ''.join('[%d]' % x for x in dims), ew))
            P.append('template <class PortT> inline uint64_t %s(const PortT& p, unsigned k) { return pv_get(pv_words(p), (%d - 1 - k) * %d, %d); }' % (name, un, ew, ew))
            P.append('template <class PortT> inline void %s_set(PortT& p, unsigned k, uint64_t x) { pv_put(pv_words(p), (%d - 1 - k) * %d, %d, x); }' % (name, un, ew, ew))
def cval(c):
    m = re.match(r"(?:\d+)?'s?([hdb])([0-9a-fA-F_]+)$", c) or re.match(r'(\d+)$', c)
    if not m: return None
    if len(m.groups()) == 1: return int(m.group(1))
    return int(m.group(2).replace('_', ''), {'h': 16, 'd': 10, 'b': 2}[m.group(1)])
def consts(own):
    for n in N.values():
        if n.get('type') == 'VAR' and n.get('varType') in ('LPARAM', 'GPARAM') and n['name'] not in C and re.search(r'\b%s\b' % re.escape(n['name']), own):
            val = n.get('valuep')
            if isinstance(val, list) and val and val[0].get('type') == 'CONST':
                x = cval(val[0]['name'])
                if x is not None: C[n['name']] = x
        if n.get('type') == 'ENUMDTYPE' and n.get('name'):
            en = cname(n['name']); items = []; nxt = 0
            for it in n.get('itemsp', []):
                x = cval(it['valuep'][0]['name']) if it.get('valuep') else nxt
                if x is None: break
                items.append((it['name'], x)); nxt = x + 1
            if en in seen or not items or not (re.search(r'\b%s\b' % re.escape(en), own) or any(re.search(r'\b%s\b' % re.escape(i), own) for i, _ in items)): continue
            seen.add(en); E.append('namespace %s { enum : uint64_t { %s }; }   // %s' % (en, ', '.join('%s = %d' % (i, x) for i, x in items), n['name']))
own = ' '.join(open(os.path.join(ws, 'rtl', f)).read() for f in files if not f.endswith('_pkg.sv') and os.path.exists(os.path.join(ws, 'rtl', f)))
top = info['type']
if info['kind'] == 'subtree':
    if load(top, files): ports_of(top, ''); consts(own)
else:   # glue: the module's own ports (elaborated with every RTL file), then each cut child's ports as child__port
    if load(top, ALL): ports_of(top, ''); consts(own)
    for inst, ctype in info.get('cut', []):
        if load(ctype, ALL): ports_of(ctype, inst + '__')
H = ['// generated by tools/port_views.py: named views of the packed ports of %s (from its SV types). Every accessor is' % ty,
     '// inline with a constant offset: reading q.x via a view costs the same as the shift and mask written by hand.',
     '#pragma once', '#include <cstdint>', '#include "llmcpp3_rt.h"', 'namespace %s_v {' % ty,
     'template <int W> inline const uint64_t* pv_words(const llmcpp::BV<W>& b) { return b.w; }',
     'template <int W> inline uint64_t* pv_words(llmcpp::BV<W>& b) { return b.w; }',
     'inline const uint64_t* pv_words(const llmcpp::u128& b) { return reinterpret_cast<const uint64_t*>(&b); }',
     'inline uint64_t* pv_words(llmcpp::u128& b) { return reinterpret_cast<uint64_t*>(&b); }',
     'inline const uint64_t* pv_words(const uint64_t& b) { return &b; }', 'inline uint64_t* pv_words(uint64_t& b) { return &b; }',
     'inline uint64_t pv_get(const uint64_t* w, unsigned o, unsigned n) {   // bits [o, o+n), n <= 64',
     '  uint64_t v = w[o >> 6] >> (o & 63); if ((o & 63) + n > 64) v |= w[(o >> 6) + 1] << (64 - (o & 63));',
     '  return n == 64 ? v : v & ((1ull << n) - 1); }',
     'inline void pv_put(uint64_t* w, unsigned o, unsigned n, uint64_t v) {',
     '  const uint64_t m = n == 64 ? ~0ull : (1ull << n) - 1; v &= m; const unsigned s = o & 63;',
     '  w[o >> 6] = (w[o >> 6] & ~(m << s)) | (v << s);',
     '  if (s + n > 64) { const unsigned r = 64 - s; w[(o >> 6) + 1] = (w[(o >> 6) + 1] & ~(m >> r)) | (v >> r); } }']
H += ['// enums of the SV source (use as ' + 'NAME::ITEM)'] + E
H += ['// constants of the SV source'] + ['constexpr long long %s = %d;' % (k, v) for k, v in sorted(C.items()) if 0 <= v < 2**63]
import re as _re   # 2026-11-29: views in dependency order (a nested struct view before the view that returns it)
_done, _order = set(), []
def _emit(nm):
    if nm in _done: return
    _done.add(nm)
    for d in views:
        if d != nm and _re.search(r'\b%s(_w)? \w+\(' % _re.escape(d), '\n'.join(views[nm])): _emit(d)
    _order.append(nm)
for nm in views: _emit(nm)
for nm in _order: H += views[nm]
H += P + ['}  // namespace %s_v' % ty]
# 2026-11-29: the views read and write port words through a pointer type that may alias anything (a u128 port read as
# uint64_t words broke strict aliasing: the composed chip was wrong under -flto, right under -fno-strict-aliasing)
H = [x.replace('uint64_t*', 'pw*') for x in H]
H.insert(H.index('namespace %s_v {' % ty) + 1, 'typedef uint64_t pw __attribute__((may_alias));   // port word, alias-safe')
out = os.path.join(ws, 'gen', '%s_views.h' % ty); open(out, 'w').write('\n'.join(H) + '\n')
print('%s: %d struct views, %d port accessors, %d constants, %d enums%s -> %s' % (ty, len(views), sum(1 for p in P if p.startswith('template')) // 2, len(C), len(E), ('; skipped (width mismatch): ' + ', '.join(skipped)) if skipped else '', out))
