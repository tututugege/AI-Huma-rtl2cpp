#!/usr/bin/env python3
"""Check a phase contract without any LLM (2026-11-25, the clean route; SV-route step "unit-level Verilator assembly"):
every unit of the partition becomes its own Verilator model (a subtree unit: its SV module; a glue unit: the cut-out
<Type>__glue of scripts/rtl_glue_sv.py), and a C++ top runs them in the contract's global order on a recorded run of the
top module (scripts/rtl_iorec.py), comparing the top's outputs every cycle.
Per cycle: every unit's state group, then the phase groups in order. Before a group, the unit gets the inputs ready at
that phase (contract 'in'); every other input is GARBAGE (random each cycle), so an output that depends on an input not
yet ready shows up as a mismatch. After the group only the outputs of that phase (contract 'out') are copied out.
Pure-wire glue outputs (contract 'alias') are read from their source. Then the top's outputs are compared with the
recording, all inputs are set to their final values, and every unit gets the rising edge.
Writes OUT/build.sh (Verilator --cc per unit type, one link) and OUT/asm.cpp; run OUT/asm REC.io [MAX_CYCLES].
usage: rtl_vlasm.py NETLIST.json CONTRACT.json GLUE_DIR RTL_DIR TOP OUT_DIR [MEMS.v ...]"""
import json, re, sys
from pathlib import Path
D = json.load(open(sys.argv[1]))['modules']; C = json.load(open(sys.argv[2])); glue_dir = Path(sys.argv[3]).resolve()
rtl = Path(sys.argv[4]).resolve(); TOP = sys.argv[5]; out = Path(sys.argv[6]); out.mkdir(parents=True, exist_ok=True)
mems = [str(Path(x).resolve()) for x in sys.argv[7:] if not x.startswith('--')]
# --models=WS:NAME,NAME,...: these unit types run as their skeleton-v3 C++ models (WS/<NAME>.h), called exactly as the
# composed tile calls them; every other unit stays its Verilator model (a closed-loop check of the models)
mws, mnames = None, set()
for x in sys.argv[7:]:
    if x.startswith('--models='): mws, n = x[len('--models='):].split(':', 1); mws = str(Path(mws).resolve()); mnames = set(n.split(','))
# Assumptions (2026-11-25): ONE clock and SYNCHRONOUS reset (rtl_clocks.py checks both; rtl_syncreset.py rewrites
# async-reset flops). --clocks=CLOCKS.json gives the clock-carrying ports (through pass-throughs and gates), so a
# unit's clock inputs are known without guessing from names.
OBS = next((json.load(open(x.split('=', 1)[1])) for x in sys.argv if x.startswith('--obs=')), {})   # rtl_obs.py: {unit: [[field, width], ...]}
CLKJ = next((json.load(open(x.split('=', 1)[1])) for x in sys.argv if x.startswith('--clocks=')), {})
CP = CLKJ.get('clock_ports', {})
G = json.load(open(glue_dir / 'glue_units.json'))
mod_of_path = {k.split('$', 1)[1]: k for k in D if '$' in k}
def module(path):
    u = C['units'].get(path)
    if u and u['kind'] == 'external': return u['type']   # (a black box: its port-only module)
    return mod_of_path.get(path) or next(k for k in D if k == path or k.split('$')[0] == path)
CLOCKS = {'clock', 'clk'}
U = C['units']; safe = lambda s: re.sub(r'\W', '_', s)
# unit -> verilator class, port widths (local name -> width), SV port name of a local name
vclass, widths, svname = {}, {}, {}
UMOD = next((json.load(open(x.split('=', 1)[1])) for x in sys.argv if x.startswith('--unit-modules=')), {})   # {unit path: Verilog module}
UPAR = next((json.load(open(x.split('=', 1)[1])) for x in sys.argv if x.startswith('--unit-params=')), {})   # --unit-params=FILE: {unit path: {param: value}}
cls_params = {}
for un, u in U.items():
    m = module(un); M = D[m]; T = m.split('$')[0]
    sv = G[un]['module'] if u['kind'] == 'glue' else UMOD.get(un, T)   # --unit-modules (netlist-derived unit RTL)
    vclass[un] = 'V' + safe(sv) if u['kind'] != 'external' else 'Vx_' + safe(un)   # (externals: per instance, parameters differ)
    if un in UPAR:   # --unit-params (2026-11-28): instance parameters the netlist dropped -> one class per parameter set
        vclass[un] += '__' + '_'.join('%s%s' % (k, safe(str(v))) for k, v in sorted(UPAR[un].items()))
        cls_params[vclass[un]] = UPAR[un]
    w = {p: len(pd['bits']) for p, pd in M['ports'].items()}
    gl = G.get(un, {}).get('locs', {})   # (netlist-derived glue: port name -> contract local name "child.port")
    if u['kind'] == 'glue':
        for n, x in list(G[un]['new_in'].items()) + list(G[un]['new_out'].items()):
            if gl: w[gl[n]] = x
            else: c, p = n.split('__', 1); w['%s.%s' % (c, p)] = x
    widths[un] = w; svname[un] = {loc: loc.replace('.', '__').replace('__', '___05F') for loc in w}   # (Verilator escapes '__' as '___05F')
    for n, loc in gl.items(): svname[un][loc] = n.replace('__', '___05F')
# signal storage: one slot per (unit, local output) of a producer, and per top input
slots, nwords = {}, [0]
def slot(key, width):
    if key not in slots: slots[key] = (nwords[0], width); nwords[0] += (width + 31) // 32
    return slots[key][0]
producer = {}
for un, u in U.items():
    for loc in u['out']: producer['%s:%s' % (un, loc) if '.' not in loc else '%s.%s:%s' % ((un,) + tuple(loc.rsplit('.', 1)))] = (un, loc)   # (rsplit: a child name may hold dots, e.g. generate paths)
def key_of(un, loc):   # the signal key of a unit's local port (as rtl_contract.py names it)
    if '.' in loc: c, p = loc.rsplit('.', 1); return '%s.%s:%s' % (un, c, p)
    return '%s:%s' % (un, loc)
# input keys of a unit: own ports -> the parent's view; recompute like rtl_contract (own input "path:port", child output "path.child:port")
top_in = {p for p, pd in D[module(TOP)]['ports'].items() if pd['direction'] == 'input'}
prod = {}
for un, u in U.items():
    for loc in u['out']: prod[key_of(un, loc)] = (un, loc)
def resolve(key, seen=()):   # -> the slot key holding this signal: a producer's "unit:port", or "TOPIN:port" for a top input
    if key.startswith(TOP + ':') and key[len(TOP) + 1:] in top_in: return 'TOPIN:' + key[len(TOP) + 1:]
    pk = prod.get(key)
    if not pk or key in seen: return None
    un, loc = pk; a = U[un].get('alias', {}).get(loc)
    return resolve(key_of(un, a), seen + (key,)) if a else key
top_ports = {p: (len(pd['bits']), pd['direction']) for p, pd in D[module(TOP)]['ports'].items()}
L = ['// generated by scripts/rtl_vlasm.py -- contract check by a unit-level Verilator assembly', '#include <cstdio>', '#include <cstdlib>',
     '#include <cstdint>', '#include <cstring>', '#include <string>', '#include <vector>', '#include "verilated.h"', 'double sc_time_stamp() { return 0; }']
for cls in sorted(set(vclass.values())): L.append('#include "%s.h"' % cls)
L += ['static uint32_t W[@NWORDS@];', 'static uint64_t rng = 88172645463325252ull;',
      'static inline uint32_t garbage() { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (uint32_t)rng; }',
      'template <class T> static inline void put(T& d, const uint32_t* w, int bits) { uint64_t v = w[0]; if (bits > 32) v |= (uint64_t)w[1] << 32; d = (T)v; }',
      'template <std::size_t N> static inline void put(VlWide<N>& d, const uint32_t* w, int) { for (std::size_t i = 0; i < N; i++) d[i] = w[i]; }',
      'template <class T> static inline void get(const T& s, uint32_t* w, int bits) { uint64_t v = (uint64_t)s; w[0] = (uint32_t)v; if (bits > 32) w[1] = (uint32_t)(v >> 32); }',
      'template <std::size_t N> static inline void get(const VlWide<N>& s, uint32_t* w, int) { for (std::size_t i = 0; i < N; i++) w[i] = s[i]; }',
      'template <class T> static inline void junk(T& d, int bits) { uint32_t w[2] = {garbage(), garbage()}; if (bits < 64) { if (bits <= 32) { w[1] = 0; if (bits < 32) w[0] &= (1u << bits) - 1; } else w[1] &= (1u << (bits - 32)) - 1; } put(d, w, bits); }   // (masked to the port width: Verilator relies on it, e.g. to drop array bounds checks)',
      'template <std::size_t N> static inline void junk(VlWide<N>& d, int bits) { for (std::size_t i = 0; i < N; i++) d[i] = garbage(); if (bits % 32) d[N - 1] &= (1u << (bits % 32)) - 1; }',
      'static int nojunk = 0, reps = 1;', 'static void mask(uint32_t* w, int bits) { int n = (bits + 31) / 32; if (bits % 32) w[n - 1] &= (1u << (bits % 32)) - 1; }']
inst = {un: 'u_' + safe(un) for un in U}
model_of_early = lambda un: U[un].get('frame') or U[un].get('type', module(un).split('$')[0]) + ('_glue' if U[un]['kind'] == 'glue' else '')   # (frame: a per-instance frame, rtl_contract.py)
for un in U: L.append('static %s* %s;' % (vclass[un], inst[un]))
if mnames:
    L.insert(L.index('#include "verilated.h"') + 1, '#include "llmcpp3_rt.h"')
    for n in sorted(mnames): L.append('#include "%s.h"' % n)
    for un in U:
        if model_of_early(un) in mnames: L.append('static %s m_%s;' % (model_of_early(un), safe(un)))
# top inputs live in slots too
for p, (w, d) in top_ports.items():
    if d == 'input': slot('TOPIN:' + p, w)
for un, u in U.items():
    for loc in u['out']:
        if loc in widths[un]: slot(key_of(un, loc), widths[un][loc])
for un_, taps in OBS.items():   # observation taps: extra outputs of the unit's SV, outside the contract
    for n_, w_ in taps: widths[un_][n_] = w_; svname[un_][n_] = n_.replace('__', '___05F'); slot('OBS:%s:%s' % (un_, n_), w_)
nosrc = []
def in_slot(un, loc):
    k = resolve(key_of(un, loc))
    if k and k in slots: return slots[k][0]
    nosrc.append('%s:%s' % (un, loc)); return None
# clock ports of a unit: 'clock', and every input that resolves to the top's clock (e.g. the CSR's io_ungated_clock)
def clock_root(un, loc):   # the clock root (--clocks) of a clock-carrying port (None for data)
    if '.' in loc: c, p = loc.rsplit('.', 1); return CP.get(un + '.' + c, {}).get(p)
    return CP.get(un, {}).get(loc)
def clock_out(un, loc):   # an output that only passes a clock on (not a black box's own data clock)
    r = clock_root(un, loc); return bool(r) and r != 'source:%s.%s' % (un, loc)
def clocks_of(un):
    if CP: return sorted(loc for loc in U[un]['in'] if loc in widths[un] and clock_root(un, loc))   # (--clocks: from the tracer, through pass-throughs)
    c = [loc for loc in U[un]['in'] if '.' not in loc and (loc in CLOCKS or resolve(key_of(un, loc)) == 'TOPIN:clock') and loc in widths[un]]
    if 'clock' in widths[un] and 'clock' not in c: c.append('clock')
    return sorted(c)
# group functions
fn_seen = set()
cname = lambda loc: re.sub(r'[\[\]]', '_', loc.replace('.', '__'))   # (2026-11-28: generate indices -> valid C++ names)
model_of = {un: model_of_early(un) for un in U}
def io_of(un):   # the model's ports: (ins [(loc, width, phase or 'late')], outs [(loc, width, phase or 'S')]), sorted
    u = U[un]; ck = set(clocks_of(un)); al = u.get('alias', {})
    outs = sorted((loc, widths[un][loc], ph) for loc, ph in u['out'].items() if loc not in al and loc in widths[un] and loc.split('.')[-1] not in CLOCKS and loc not in ck and not clock_out(un, loc))
    P = sorted({ph for _, _, ph in outs if ph != 'S'})
    def eff(r):
        if r == 'late': return 'late'
        return next((p for p in P if p >= r), 'late')
    ins = sorted((loc, widths[un][loc], eff(r)) for loc, r in u['in'].items() if loc in widths[un] and loc not in ck and loc.split('.')[-1] not in CLOCKS)
    return ins, outs, P
def gen_model_group(un, k):   # a unit run as its v3 model
    name = 'g_%s_%s' % (safe(un), k); m = 'm_' + safe(un); T = model_of[un]; ins, outs, P = io_of(un); body = []
    fill = lambda ph: ['  llmcpp::load(W + %d, %d, %s.in.%s);' % (in_slot(un, l), w, m, cname(l)) for l, w, e in ins if e == ph and in_slot(un, l) is not None]
    if k == 'S': body += ['  %s.t = %s::Tmp{}; %s::ph_state(%s.q, %s.t, %s.out);' % (m, T, T, m, m, m)]
    elif k == 'E': body += (['  if (!(%s)) return;   // (gated clock)' % gate_of(un)] if gate_of(un) else []) + fill('late') + ['  { llmcpp::DArrSync s_; %s.d = %s.q; }' % (m, m), '  %s::ph_next(%s.in, %s.q, %s.t, %s.d);' % (T, m, m, m, m), '  %s.seq();' % m]
    else: body += fill(k) + ['  %s::ph_%d(%s.in, %s.q, %s.t, %s.out);' % (T, k, m, m, m, m)]
    if k != 'E':
        for l, w, ph in outs:
            if ph == k: body.append('  llmcpp::store(%s.out.%s, W + %d, %d);' % (m, cname(l), slots[key_of(un, l)][0], w))
    L.append('static void %s() {' % name); L.extend(body); L.append('}')
    return name
# Gated clocks (2026-11-26, XiangShan: ClockGate is an ordinary module absorbed into a glue): a unit whose clock input
# resolves to another unit's output (not the top clock) gets its edge only when that output is 1 at the producer's
# posedge eval (the gate's latched enable). Producers' edges run first (edges: gated units last).
GATES = next((json.load(open(x.split('=', 1)[1])) for x in sys.argv if x.startswith('--gates=')), None)   # top/gate_taps.py: {unit: [producer, TE tap, E tap]}
def gate_of(un):   # -> the C++ condition for this unit's clock edge, or None (ungated)
    if GATES is not None:
        g = GATES.get(un)
        return '(W[%d] | W[%d]) & 1' % (slots['OBS:%s:%s' % (g[0], g[1])][0], slots['OBS:%s:%s' % (g[0], g[2])][0]) if g else None
    for c in clocks_of(un):
        k = resolve(key_of(un, c))
        if k and not k.startswith('TOPIN:') and k in prod:
            pu, pl = prod[k]
            if pl in svname[pu]: return '%s->%s' % (inst[pu], svname[pu][pl])
            sys.exit('%s: gated clock %s from %s.%s, which has no port' % (un, c, pu, pl))
    return None
def gen_group(un, k):
    if model_of[un] in mnames: return gen_model_group(un, k)
    u = U[un]; name = 'g_%s_%s' % (safe(un), k); m = inst[un]; body = []
    for loc, rp in sorted(u['in'].items()):
        if loc in CLOCKS or loc.split('.')[-1] in CLOCKS or loc in clocks_of(un): continue
        w = widths[un].get(loc); s = in_slot(un, loc)
        if w is None: continue
        ready = rp != 'late' and (k == 'E' or (k != 'S' and rp <= k))
        if k == 'E' or ready:
            if s is None: continue
            body.append('  put(%s->%s, W + %d, %d);' % (m, svname[un][loc], s, w))
        elif s is not None: body.append('  if (nojunk) put(%s->%s, W + %d, %d); else junk(%s->%s, %d);' % (m, svname[un][loc], s, w, m, svname[un][loc], w))
        else: body.append('  junk(%s->%s, %d);' % (m, svname[un][loc], w))
    if k == 'E':
        ck = clocks_of(un)   # (a purely combinational unit: nothing to clock)
        g = gate_of(un)
        if g: body.insert(0, '  if (!(%s)) return;   // (gated clock: no edge while the gate is closed)' % g)
        if ck: body += ['  %s->eval();   // (settle with the final inputs while the clock is low: latches, e.g. a clock gate\'s enable)' % m, ' '.join('%s->%s = 1;' % (m, svname[un][c]) for c in ck) + ' %s->eval(); ' % m + ' '.join('%s->%s = 0;' % (m, svname[un][c]) for c in ck)]
    else:
        body.append('  %s->eval();' % m)
        for loc, ph in sorted(u['out'].items()):
            if loc in u.get('alias', {}): continue
            if (k == 'S') != (ph == 'S') or (k != 'S' and ph != k): continue
            if loc.split('.')[-1] in CLOCKS or key_of(un, loc) not in slots or clock_out(un, loc): continue
            s = slots[key_of(un, loc)][0]; w = widths[un][loc]
            body.append('  get(%s->%s, W + %d, %d); mask(W + %d, %d);' % (m, svname[un][loc], s, w, s, w))
    L.append('static void %s() {' % name); L.extend(body); L.append('}')
    return name
def gen_observe(un):   # the taps with the final inputs, before the clock edge
    name = 'o_%s' % safe(un); body = []
    if model_of[un] in mnames:
        m = 'm_' + safe(un); T = model_of[un]; ins, outs, P = io_of(un)
        body += ['  llmcpp::load(W + %d, %d, %s.in.%s);' % (in_slot(un, l), w, m, cname(l)) for l, w, e in ins if in_slot(un, l) is not None]
        body += ['  %s::observe(%s.in, %s.q, %s.t, %s.obs);' % (T, m, m, m, m)] + ['  llmcpp::store(%s.obs.%s, W + %d, %d);' % (m, n, slots['OBS:%s:%s' % (un, n)][0], w) for n, w in OBS[un]]
    else:
        m = inst[un]
        for loc in sorted(U[un]['in']):
            w = widths[un].get(loc); s_ = in_slot(un, loc)
            if w is None or s_ is None or loc in clocks_of(un) or loc.split('.')[-1] in CLOCKS: continue
            body.append('  put(%s->%s, W + %d, %d);' % (m, svname[un][loc], s_, w))
        body.append('  %s->eval();' % m)
        body += ['  get(%s->%s, W + %d, %d); mask(W + %d, %d);' % (m, svname[un][n], slots['OBS:%s:%s' % (un, n)][0], w, slots['OBS:%s:%s' % (un, n)][0], w) for n, w in OBS[un]]
    L.append('static void %s() {' % name); L.extend(body); L.append('}')
    return name
obs_calls = [gen_observe(un) for un in OBS]
L.append('static void observe_all() {' + ''.join(' %s();' % c for c in obs_calls) + ' }')
calls = []
for un in U: calls.append(gen_group(un, 'S'))
for un, k in C['order']:
    if k != 'S': calls.append(gen_group(un, k))
edges = [gen_group(un, 'E') for un in sorted(U, key=lambda u: gate_of(u) is not None)]
print('%d units with a gated clock' % sum(gate_of(u) is not None for u in U))
# top outputs: the slot of the top's own output (or its alias source)
outs = [(p, w) for p, (w, d) in top_ports.items() if d == 'output']
tops = [(p, w, slots[resolve(key_of(TOP, p))][0]) for p, w in outs]
order_ports = list(top_ports.items())
# per-unit check (ASM_UNITREC=DIR ASM_INST=<instance path of TOP in the RTL run>): every unit's own outputs vs its RTL recording
ucheck = []
for un, u in U.items():
    for loc in u['out']:
        if '.' in loc or loc in CLOCKS: continue
        k = resolve(key_of(un, loc))
        if k in slots: ucheck.append((un, loc, slots[k][0], widths[un][loc]))
    for loc in u['in']:
        if '.' in loc or loc in clocks_of(un) or un == TOP: continue
        k = resolve(key_of(un, loc))
        if k in slots: ucheck.append((un, loc, slots[k][0], widths[un][loc]))
L += ['struct UC { const char* unit; const char* port; int slot, width; };', 'static const UC UCHK[] = {']
L += ['  {"%s", "%s", %d, %d},' % x for x in ucheck] + ['};', 'static const int NUCHK = %d;' % len(ucheck)]
L += [r"""
#include <map>
struct RecFile { FILE* f = nullptr; std::map<std::string, int> col; std::vector<std::string> cur; };
static std::map<std::string, RecFile> recs;
static RecFile* rec_of(const char* dir, const char* inst, const char* unit) {
  auto it = recs.find(unit); if (it != recs.end()) return it->second.f ? &it->second : nullptr;
  RecFile& r = recs[unit]; std::string u(unit); const char* top = "@TOP@";
  std::string path = std::string(dir) + "/" + inst + u.substr(std::strlen(top)) + ".iorec.io";
  r.f = std::fopen(path.c_str(), "r"); if (!r.f) return nullptr;
  static char hl[1 << 16]; if (!std::fgets(hl, sizeof hl, r.f)) { r.f = nullptr; return nullptr; }
  char* q = hl + 1; int i = 0; char name[512]; int w, n;
  while (std::sscanf(q, " %511s %d%n", name, &w, &n) == 2) { r.col[name] = i++; q += n; }
  return &r;
}
static bool rec_next(RecFile& r) {
  static char ln[1 << 18]; if (!std::fgets(ln, sizeof ln, r.f)) return false;
  r.cur.clear(); char* p = ln; while (*p && *p != '\n') { while (*p == ' ') p++; char* q = p; while (*q && *q != ' ' && *q != '\n') q++; r.cur.emplace_back(p, q - p); p = q; }
  return true;
}
static bool eq_hex(const std::string& h, const uint32_t* w, int bits) {
  int nw = (bits + 31) / 32;
  for (int j = 0; j < nw; j++) { int e = (int)h.size() - 8 * j; int b = e - 8 < 0 ? 0 : e - 8;
    uint32_t v = e > 0 ? (uint32_t)std::strtoul(h.substr(b, e - b).c_str(), nullptr, 16) : 0; if (v != w[j]) return false; }
  return true;
}
static long first_bad = -1; static int nbad_units = 0; static std::map<std::string, long> unit_bad;
static void unit_check(const char* dir, const char* inst, long cyc) {
  std::map<std::string, bool> stepped;
  for (int i = 0; i < NUCHK; i++) {
    RecFile* r = rec_of(dir, inst, UCHK[i].unit); if (!r) continue;
    if (!stepped[UCHK[i].unit]) { stepped[UCHK[i].unit] = true; if (!rec_next(*r)) { r->f = nullptr; continue; } }
    auto c = r->col.find(UCHK[i].port); if (c == r->col.end() || c->second >= (int)r->cur.size()) continue;
    if (!eq_hex(r->cur[c->second], W + UCHK[i].slot, UCHK[i].width) && !unit_bad.count(std::string(UCHK[i].unit) + ":" + UCHK[i].port)) {
      unit_bad[std::string(UCHK[i].unit) + ":" + UCHK[i].port] = cyc;
      if (nbad_units++ < 100000) std::printf("unit mismatch cycle %ld: %s : %s model %08x rtl %s\n", cyc, UCHK[i].unit, UCHK[i].port, W[UCHK[i].slot], r->cur[c->second].c_str());
    }
  }
}
""".replace('@TOP@', TOP)]
# ---- unit I/O spec (one per model type; the skeletons and unit checks use the same field order) and the dump ----
iospec = {}
for un, u in U.items():
    name = model_of[un]; ins, outs, P = io_of(un)
    spec = dict(kind=u['kind'], type=module(un).split('$')[0], phases=P, obs=OBS.get(un, []), loc={cname(l): l for l, _, _ in ins + outs}, out=[[cname(l), w, ph] for l, w, ph in outs], **{'in': [[cname(l), w, ph] for l, w, ph in ins]})
    if name in iospec:
        if {k: v for k, v in iospec[name].items() if k != 'instances'} != spec: sys.exit('%s: instances with different I/O contracts (%s)' % (name, un))
        iospec[name]['instances'].append(un)
    else: iospec[name] = dict(spec, instances=[un])
    u['_io'] = (ins, outs)
json.dump(iospec, open(out / 'units_io.json', 'w'), indent=1)
L += ['static const char* dump_dir = nullptr; static long dump_max = -1;']
L += ['static bool want(const char* un) {   // ASM_DUMP_UNITS: comma-separated unit paths (default: all)',
      '  const char* f = getenv("ASM_DUMP_UNITS"); if (!f) return true; std::string s = std::string(",") + f + ","; return s.find(std::string(",") + un + ",") != std::string::npos; }']
for un, u in U.items():
    ins, outs = u['_io']
    L.append('static FILE* df_%s;' % safe(un))
L.append('static void unit_dump() {')
L.append('  static uint32_t buf[1 << 16]; int n = 0; (void)n;')
for un, u in U.items():
    ins, outs = u['_io']; f = 'df_%s' % safe(un)
    nin = sum((w + 31) // 32 for _, w, _ in ins); nout = sum((w + 31) // 32 for _, w, _ in outs) + sum((w + 31) // 32 for _, w in OBS.get(un, []))
    L.append('  if (!want("%s")) goto skip_%s;' % (un, safe(un)))
    L.append('  if (!%s) { std::string p = "zstd -q -1 -T2 -f -o " + std::string(dump_dir) + "/%s.uio.zst"; %s = popen(p.c_str(), "w"); uint32_t h[3] = {0x334f4955u, %du, %du}; std::fwrite(h, 4, 3, %s); }' % (f, un, f, nin, nout, f))
    L.append('  n = 0;')
    for loc, w, _ in ins:
        sl = in_slot(un, loc); nw = (w + 31) // 32
        L.append('  std::memcpy(buf + n, W + %d, %d); n += %d;' % (sl, nw * 4, nw) if sl is not None else '  std::memset(buf + n, 0, %d); n += %d;' % (nw * 4, nw))
    for loc, w, _ in outs:
        nw = (w + 31) // 32
        L.append('  std::memcpy(buf + n, W + %d, %d); n += %d;' % (slots[key_of(un, loc)][0], nw * 4, nw))
    for n_, w_ in OBS.get(un, []):   # observation taps after the outputs
        L.append('  std::memcpy(buf + n, W + %d, %d); n += %d;' % (slots['OBS:%s:%s' % (un, n_)][0], ((w_ + 31) // 32) * 4, (w_ + 31) // 32))
    L.append('  std::fwrite(buf, 4, n, %s);' % f)
    L.append('  skip_%s:;' % safe(un))
L.append('}')
L.append('static void dump_close() {' + ' '.join('if (df_%s) pclose(df_%s);' % (safe(un), safe(un)) for un in U) + ' }')
L += ['static const char* NAMES[] = {%s};' % ', '.join('"%s"' % p for p, _ in order_ports),
      'int main(int argc, char** argv) {',
      '  Verilated::commandArgs(argc, argv); Verilated::assertOn(false);   // (assertions are not behavior; garbage inputs trip them)',
      '  dump_dir = getenv("ASM_DUMP"); if (getenv("ASM_DUMP_MAX")) dump_max = atol(getenv("ASM_DUMP_MAX"));',
      '  if (getenv("ASM_NOJUNK")) nojunk = 1; if (getenv("ASM_REPS")) reps = atoi(getenv("ASM_REPS"));']
for un in U: L.append('  %s = new %s;%s' % (inst[un], vclass[un], ''.join(' %s->%s = 0;' % (inst[un], svname[un][c]) for c in clocks_of(un))))
MAXW = max(4, max((w + 31) // 32 for p, (w, d) in order_ports))   # (words per recorded port: the widest port)
L += ['  FILE* f = std::fopen(argv[1], "r"); if (!f) { std::perror(argv[1]); return 2; }',
      '  long maxc = argc > 2 ? std::atol(argv[2]) : -1; static char line[1 << 20]; long cyc = 0, bad = 0;',
      '  if (!std::fgets(line, sizeof line, f)) return 2;   // header',
      '  while (std::fgets(line, sizeof line, f) && (maxc < 0 || cyc < maxc)) {',
      '    char* p = line; static uint32_t v[%d][%d];' % (len(order_ports), MAXW),
      '    for (int i = 0; i < %d; i++) { while (*p == \' \') p++; char* q = p; while (*q && *q != \' \' && *q != \'\\n\') q++;' % len(order_ports),
      '      std::string h(p, q - p); for (int j = 0; j < %d; j++) {' % MAXW + '  int e = (int)h.size() - 8 * j; int b = e - 8 < 0 ? 0 : e - 8;',
      '        v[i][j] = e > 0 ? (uint32_t)std::strtoul(h.substr(b, e - b).c_str(), nullptr, 16) : 0; } p = q; }']
for i, (p, (w, d)) in enumerate(order_ports):
    if d == 'input' and p not in CLOCKS: L.append('    std::memcpy(W + %d, v[%d], %d * 4);' % (slots['TOPIN:' + p][0], i, (w + 31) // 32))
L += ['    for (int r = 0; r < reps; r++) {'] + ['    %s();' % c for c in calls] + ['    }']
idx = {p: i for i, (p, _) in enumerate(order_ports)}
for p, w, s in tops:
    if p in CLOCKS: continue
    L.append('    if (std::memcmp(W + %d, v[%d], %d * 4)) { if (bad++ < 10) std::printf("cycle %%ld: %s model %%08x rtl %%08x\\n", cyc, W[%d], v[%d][0]); }' % (s, idx[p], (w + 31) // 32, p, s, idx[p]))
L += ['    if (getenv("ASM_UNITREC")) unit_check(getenv("ASM_UNITREC"), getenv("ASM_INST"), cyc);']
L += ['    observe_all();', '    if (dump_dir && (dump_max < 0 || cyc < dump_max)) unit_dump();']
L += ['    %s();' % e for e in edges]
L += ['    cyc++;', '  }',
      '  if (dump_dir) dump_close();',
      '  std::printf("%ld cycles, %ld output mismatches -> %s\\n", cyc, bad, bad ? "FAIL" : "ok");', '  return bad ? 1 : 0;', '}']

(out / 'asm.cpp').write_text('\n'.join(L).replace('@NWORDS@', str(max(nwords[0], 1))) + '\n')
# build script
B = ['#!/bin/bash', '# Verilator --cc per unit type, then one link (generated by scripts/rtl_vlasm.py)', 'set -e; cd "$(dirname "$0")"',
     'VL=$(verilator --getenv VERILATOR_ROOT)/include', 'mkdir -p vl', 'build() {   # SV module, class',
     '  verilator --cc -O3 -Wno-fatal -Wno-WIDTH -Wno-UNOPTFLAT -Wno-LATCH -Wno-MULTIDRIVEN -Wno-DECLFILENAME -Wno-UNUSEDSIGNAL -Wno-PINCONNECTEMPTY -Wno-UNDRIVEN -Wno-IMPORTSTAR -Wno-UNUSEDPARAM \\',
     '    +define+STOP_COND=0 +define+SYNTHESIS --x-assign fast --x-initial fast --top-module $1 --prefix $2 $(cat vl/$2.params 2>/dev/null) -Mdir vl/$2 -y %s %s %s/*.sv $(ls %s/$1.sv %s/$1.v 2>/dev/null) > vl/$2.log 2>&1 || { echo "verilator FAILED $1"; tail -5 vl/$2.log; exit 1; }' % (rtl, ' '.join(mems), glue_dir, rtl, rtl),
     '  make -s -C vl/$2 -f $2.mk $2__ALL.a VM_PARALLEL_BUILDS=1 OPT_FAST=-O2 CXX=clang++ > vl/$2.make.log 2>&1 || { echo "make FAILED $1"; tail -5 vl/$2.make.log; exit 1; }', '}', 'export -f build']
pairs = sorted({(G[un]['module'] if U[un]['kind'] == 'glue' else UMOD.get(un, module(un).split('$')[0]), vclass[un]) for un in U})
def _gparams_raw(un):   # one Verilator option per line; a string parameter keeps its double quotes
    par, cn = un.rsplit('.', 1); ps = D[module(par)]['cells'][cn].get('parameters', {})
    return '\n'.join('-G%s=%d' % (k, int(v, 2)) if v and set(v) <= {'0', '1'} else '-G%s="%s"' % (k, v) for k, v in ps.items())
ext_cls = {vclass[un]: un for un in U if U[un]['kind'] == 'external'}
for cls_, pv in cls_params.items():   # parameter files of the --unit-params classes (read by build())
    (out / 'vl').mkdir(exist_ok=True); (out / 'vl' / (cls_ + '.params')).write_text('\n'.join('-G%s=%s' % kv for kv in sorted(pv.items())) + '\n')
B.append('printf "%s\\n" ' + ' '.join('"%s %s"' % p for p in pairs if p[1] not in ext_cls) + ' | xargs -P 8 -L1 bash -c \'build "$0" "$1"\'')
for sv_, cls_ in pairs:   # external units: their instance's parameters (e.g. a plusarg reader's DEFAULT)
    if cls_ in ext_cls:
        (out / 'vl').mkdir(exist_ok=True); (out / 'vl' / (cls_ + '.params')).write_text(_gparams_raw(ext_cls[cls_]) + '\n')
        B.append('build %s %s' % (sv_, cls_))
B += ['clang++ -std=c++20 -O1 -I$VL -I$VL/vltstd ' + ('-I%s ' % mws if mws else '') + ' '.join('-Ivl/%s' % c for _, c in pairs) + ' asm.cpp ' + ' '.join('vl/%s/%s__ALL.a' % (c, c) for _, c in pairs) +
      ' $VL/verilated.cpp $VL/verilated_threads.cpp -o asm 2> link.log || { tail -20 link.log; exit 1; }', 'echo built asm']
(out / 'build.sh').write_text('\n'.join(B) + '\n')
if nosrc: print('WARNING: %d unit inputs without a source (left unconnected): %s' % (len(nosrc), ' '.join(sorted(set(nosrc))[:20])))
print('%d units (%d model classes), %d words of signals, %d group calls + %d edges per cycle' % (len(U), len(pairs), nwords[0], len(calls), len(edges)))

# ---- --compose: the tile from its v3 models alone, no Verilator (every unit type must be in --models) -------------------
# Wiring is direct: a model's input field is assigned from its producer's output field (aliases resolved to the original
# producer) right before the phase that first reads it. Per cycle: every ph_state, the phase groups in the contract's
# global order, the tile outputs, then every ph_next and seq. Writes OUT/tile.h (struct Tile) and OUT/tile_replay.cpp.
if '--compose' in sys.argv:
    missing = sorted({model_of[un] for un in U} - mnames)
    if missing: sys.exit('--compose: no model for %s' % ', '.join(missing))
    def ctype(w): return 'uint8_t' if w <= 8 else 'uint16_t' if w <= 16 else 'uint32_t' if w <= 32 else 'uint64_t' if w <= 64 else 'llmcpp::u128' if w <= 128 else 'llmcpp::BV<%d>' % w
    mv = {un: 'm_' + safe(un) for un in U}
    def src(un, loc):
        k = resolve(key_of(un, loc))
        if k is None: return None
        if k.startswith('TOPIN:'): return '0' if k[6:] in CLOCKS else 'in.' + k[6:]   # (a clock as data, e.g. a tied clk_cpu: not a model input)
        pu, pl = prod[k]; return '%s.out.%s' % (mv[pu], cname(pl))
    tin = [(p, w) for p, (w, d) in top_ports.items() if d == 'input' and p not in CLOCKS]
    tout = [(p, w) for p, (w, d) in top_ports.items() if d == 'output']
    H = ['// generated by scripts/rtl_vlasm.py --compose: %s from its skeleton-v3 models, no Verilator' % TOP, '#pragma once', '#include "llmcpp3_rt.h"']
    H += ['#include "%s.h"' % n for n in sorted(mnames)]
    H += ['struct Tile {', '  struct In {'] + ['    %s %s{};' % (ctype(w), p) for p, w in tin] + ['  };', '  struct Out {'] + ['    %s %s{};' % (ctype(w), p) for p, w in tout] + ['  };']
    H += ['  In in; Out out;'] + ['  %s %s;' % (model_of[un], mv[un]) for un in U]
    def fills(un, ph):
        ins, _, _ = io_of(un); R = []
        for l, w, e in ins:
            if e != ph: continue
            s = src(un, l)
            if s: R.append('    %s.in.%s = %s;' % (mv[un], cname(l), s))
        return R
    H += ['  void comb() {   // the cycle\'s combinational part: every ph_state and phase with the current in -> out (repeatable)']
    for un in U: H.append('    %s.t = {}; %s::ph_state(%s.q, %s.t, %s.out);' % (mv[un], model_of[un], mv[un], mv[un], mv[un]))
    for un, k in C['order']:
        if k == 'S': continue
        ins, outs_, P = io_of(un)
        if k not in P: continue
        H += fills(un, k) + ['    %s::ph_%d(%s.in, %s.q, %s.t, %s.out);' % (model_of[un], k, mv[un], mv[un], mv[un], mv[un])]
    for p, w in tout: H.append('    out.%s = %s;' % (p, src(TOP, p)))
    H += ['  }', '  void edge() {   // the clock edge (after comb() with the final inputs)']
    for un in U:
        H += fills(un, 'late') + ['    { llmcpp::DArrSync s_; %s.d = %s.q; }' % (mv[un], mv[un]),
              '    %s::ph_next(%s.in, %s.q, %s.t, %s.d);' % (model_of[un], mv[un], mv[un], mv[un], mv[un]), '    %s.seq();' % mv[un]]
    H += ['  }', '  void step() { comb(); edge(); }   // one cycle: in -> out, then the clock edge', '};', '']
    (out / 'tile.h').write_text('\n'.join(H))
    # replay: the recording parsed into words first (not timed), then the timed loop: load inputs, step, compare outputs
    nin = sum((w + 31) // 32 for _, w in tin); nout = sum((w + 31) // 32 for _, w in tout)
    idx = {p: i for i, (p, _) in enumerate(order_ports)}
    R = ['// generated by scripts/rtl_vlasm.py --compose: replay a recording of %s through the composed tile, timed' % TOP,
         '#include <chrono>', '#include <string>', '#include <vector>', '#include <cstdlib>', '#include "tile.h"',
         'static void hexw(const std::string& h, uint32_t* w, int bits) { int n = (bits + 31) / 32; for (int j = 0; j < n; j++) { int e = (int)h.size() - 8 * j; int b = e - 8 < 0 ? 0 : e - 8; w[j] = e > 0 ? (uint32_t)std::strtoul(h.substr(b, e - b).c_str(), nullptr, 16) : 0; } }',
         'int main(int argc, char** argv) {',
         '  FILE* f = std::fopen(argv[1], "r"); if (!f) { std::perror(argv[1]); return 2; }',
         '  static char line[1 << 20]; std::vector<uint32_t> I, O; long n = 0;',
         '  if (!std::fgets(line, sizeof line, f)) return 2;',
         '  while (std::fgets(line, sizeof line, f)) {',
         '    std::vector<std::string> c; char* p = line; while (*p && *p != \'\\n\') { while (*p == \' \') p++; char* q = p; while (*q && *q != \' \' && *q != \'\\n\') q++; c.emplace_back(p, q - p); p = q; }',
         '    size_t i0 = I.size(), o0 = O.size(); I.resize(i0 + %d); O.resize(o0 + %d); int k = 0;' % (nin, nout)]
    o = 0
    for p, w in tin: R.append('    hexw(c[%d], I.data() + i0 + %d, %d);' % (idx[p], o, w)); o += (w + 31) // 32
    o = 0
    for p, w in tout: R.append('    hexw(c[%d], O.data() + o0 + %d, %d);' % (idx[p], o, w)); o += (w + 31) // 32
    R += ['    (void)k; n++;', '  }', '  static Tile t; long bad = 0, first = -1; uint32_t got[%d];' % max(nout, 1),
          '  auto t0 = std::chrono::steady_clock::now();', '  for (long c = 0; c < n; c++) {', '    const uint32_t* w = I.data() + c * %d;' % nin]
    o = 0
    for p, w in tin: R.append('    llmcpp::load(w + %d, %d, t.in.%s);' % (o, w, p)); o += (w + 31) // 32
    R.append('    t.step();')
    o = 0
    for p, w in tout: R.append('    llmcpp::store(t.out.%s, got + %d, %d);' % (p, o, w)); o += (w + 31) // 32
    R += ['    if (std::memcmp(got, O.data() + c * %d, %d)) { if (first < 0) first = c; bad++; }' % (nout, nout * 4), '  }',
          '  double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();',
          '  std::printf("%ld cycles, %ld mismatching cycles (first %ld) -> %s; %.3f s, %.1f ns/cycle\\n", n, bad, first, bad ? "FAIL" : "ok", s, 1e9 * s / n);',
          '  return bad ? 1 : 0;', '}']
    (out / 'tile_replay.cpp').write_text('\n'.join(R) + '\n')
    (out / 'build_tile.sh').write_text('#!/bin/bash\ncd "$(dirname "$0")"; clang++ -std=c++20 -O3 -march=native -I%s tile_replay.cpp -o tile_replay 2> tile_build.log || { tail -20 tile_build.log; exit 1; }; echo built tile_replay\n' % mws)
    print('composed tile: %d models, %d lines in tile.h' % (len(U), len(H)))

# ---- --compose --view: zero-copy wiring. Every unit instance's outputs are a global value struct g_out_<inst>; its
# inputs are a VIEW: In_k are empty structs whose static reference members name the producers' output fields (aliases
# resolved), so nothing is copied. Static members are per type, so each instance gets its own copy of its model, with
# only the type names changed (N -> N__<inst>, N_In* -> the instance's views); the logic is the model's text, untouched.
# Writes OUT/tile_view.h (struct Tile, same interface as tile.h) and OUT/tile_view_replay.cpp.
if '--compose' in sys.argv and '--view' in sys.argv:
    V = ['// generated by scripts/rtl_vlasm.py --compose --view: %s from its skeleton-v3 models, zero-copy wiring' % TOP, '#pragma once', '#include "llmcpp3_rt.h"']
    V += ['#include "gen/%s_ports.h"' % n for n in sorted(mnames)]
    V += ['#include "gen/%s_views.h"' % n for n in sorted(mnames) if (Path(mws) / 'gen' / (n + '_views.h')).exists()]   # (typed port views, tools/port_views.py)
    V += ['struct TileIn {'] + ['  %s %s{};' % (ctype(w), p) for p, w in tin] + ['};', 'inline TileIn g_in;']
    for un in U: V.append('inline %s_Out g_out_%s;' % (model_of[un], safe(un)))
    for un in OBS: V.append('inline %s_Obs g_obs_%s;   // observation taps' % (model_of[un], safe(un)))
    def vsrc(un, loc):
        k = resolve(key_of(un, loc))
        if k is None: return None
        if k.startswith('TOPIN:'): return None if k[6:] in CLOCKS else 'g_in.' + k[6:]   # (a clock as data reads zero, as in the copy tile)
        pu, pl = prod[k]; return 'g_out_%s.%s' % (safe(pu), cname(pl))
    V.append('inline const uint64_t g_zero[4] = {};')
    for un in U:
        ins, outs_, P = io_of(un); ns = 'v_' + safe(un); prev = None; V.append('namespace %s {' % ns)
        def fields(lst):
            R = []
            for l, w, e in lst:
                s = vsrc(un, l)
                R.append('  static inline const %s& %s = %s;' % (ctype(w), cname(l), s) if s else '  static inline const %s& %s = *reinterpret_cast<const %s*>(g_zero);' % (ctype(w), cname(l), ctype(w)))
            return R
        for p in P:
            V += ['struct In_%d%s {' % (p, ' : %s' % prev if prev else '')] + fields([f for f in ins if f[2] == p]) + ['};']; prev = 'In_%d' % p
        V += ['struct In%s {' % (' : %s' % prev if prev else '')] + fields([f for f in ins if f[2] == 'late']) + ['};', '}']
        N = model_of[un]; NN = '%s__%s' % (N, safe(un)); src_h = (Path(mws) / (N + '.h')).read_text()
        body = src_h[src_h.index('struct %s {' % N):]
        body = re.sub(r'\b%s_In(_\d+)?\b' % re.escape(N), lambda m: '%s::In%s' % (ns, m.group(1) or ''), body)
        body = re.sub(r'\b%s\b(?!_)' % re.escape(N), NN, body)
        V.append(body)
    V += ['struct Tile {', '  TileIn& in = g_in;', '  struct Out {'] + ['    %s %s{};' % (ctype(w), p) for p, w in tout] + ['  };', '  Out out;']
    V += ['  %s__%s %s;' % (model_of[un], safe(un), mv[un]) for un in U]
    V += ['  void step() { comb(); tick(); }', '  void comb() {   // inputs -> outputs (pure: may run several times per cycle)']
    go = lambda un: 'g_out_' + safe(un)
    for un in U: V.append('    %s.t = {}; %s__%s::ph_state(%s.q, %s.t, %s);' % (mv[un], model_of[un], safe(un), mv[un], mv[un], go(un)))
    for un, k in C['order']:
        if k == 'S': continue
        ins, outs_, P = io_of(un)
        if k in P: V.append('    %s__%s::ph_%d(%s.in, %s.q, %s.t, %s);' % (model_of[un], safe(un), k, mv[un], mv[un], mv[un], go(un)))
    for un in OBS: V.append('    %s__%s::observe(%s.in, %s.q, %s.t, g_obs_%s);' % (model_of[un], safe(un), mv[un], mv[un], mv[un], safe(un)))
    for p, w in tout: V.append('    out.%s = %s;' % (p, vsrc(TOP, p)))
    V += ['  }', '  void tick() {   // the clock edge, after comb() with the final inputs']
    for un in U:   # (a gated unit (--gates): its edge only when the producer's observed gate enable TE|E is 1)
        g = GATES.get(un) if GATES else None
        body = ['{ llmcpp::DArrSync s_; %s.d = %s.q; }' % (mv[un], mv[un]), '%s__%s::ph_next(%s.in, %s.q, %s.t, %s.d);' % (model_of[un], safe(un), mv[un], mv[un], mv[un], mv[un]), '%s.seq();' % mv[un]]
        if g: V += ['    if ((g_obs_%s.%s | g_obs_%s.%s) & 1) {   // gated clock' % (safe(g[0]), g[1], safe(g[0]), g[2])] + ['      ' + b for b in body] + ['    }']
        else: V += ['    ' + b for b in body]
    V += ['  }', '};', '']
    (out / 'tile_view.h').write_text('\n'.join(V))
    (out / 'tile_view_replay.cpp').write_text((out / 'tile_replay.cpp').read_text().replace('#include "tile.h"', '#include "tile_view.h"'))
    with open(out / 'build_tile.sh', 'a') as f:
        f.write('clang++ -std=c++20 -O3 -march=native -I%s tile_view_replay.cpp -o tile_view_replay 2> tile_view_build.log || { tail -20 tile_view_build.log; exit 1; }; echo built tile_view_replay\n' % mws)
    print('zero-copy tile: %d lines in tile_view.h' % len(V))

# ---- --compose --view --shards=N (2026-11-26, XiangShan: one TU with 458 model copies does not compile in reasonable
# time): the same zero-copy tile split into translation units. tile_common.h holds TileIn, every g_out_/g_obs_ global
# (C++17 inline) and the per-unit wrapper declarations; shard_<k>.cpp holds some units' views, model copies, instances
# and wrappers (s_ = ph_state, p<k>_ = ph_k, o_ = observe, n_ = ph_next + seq); tile_view.h keeps struct Tile, whose
# comb()/tick() call the wrappers in the global order (gated units' edges under their gate enable). build_shards.sh
# compiles the shards in parallel.
SH = next((int(x.split('=', 1)[1]) for x in sys.argv if x.startswith('--shards=')), 0)
if '--compose' in sys.argv and '--view' in sys.argv and SH:
    T = ['// generated by scripts/rtl_vlasm.py --compose --view --shards: shared declarations', '#pragma once', '#include "llmcpp3_rt.h"']
    T += ['#include "gen/%s_ports.h"' % n for n in sorted(mnames)]
    T += ['struct TileIn {'] + ['  %s %s{};' % (ctype(w), p) for p, w in tin] + ['};', 'inline TileIn g_in;', 'inline const uint64_t g_zero[4] = {};']
    for un in U: T.append('inline %s_Out g_out_%s;' % (model_of[un], safe(un)))
    for un in OBS: T.append('inline %s_Obs g_obs_%s;' % (model_of[un], safe(un)))
    for un in U:
        ins, outs_, P = io_of(un); s = safe(un)
        T.append('void s_%s(); void n_%s();%s%s' % (s, s, ''.join(' void p%d_%s();' % (p, s) for p in P), ' void o_%s();' % s if un in OBS else ''))
    (out / 'tile_common.h').write_text('\n'.join(T) + '\n')
    units = list(U); per = (len(units) + SH - 1) // SH
    for k in range(SH):
        S_ = ['// generated by scripts/rtl_vlasm.py --shards: units %d..%d' % (k * per, min(len(units), (k + 1) * per) - 1), '#include "tile_common.h"']
        for un in units[k * per:(k + 1) * per]:
            ins, outs_, P = io_of(un); ns = 'v_' + safe(un); prev = None; s = safe(un); S_.append('namespace %s {' % ns)
            def fields(lst):
                R = []
                for l, w, e in lst:
                    src_ = vsrc(un, l)
                    R.append('  static inline const %s& %s = %s;' % (ctype(w), cname(l), src_) if src_ else '  static inline const %s& %s = *reinterpret_cast<const %s*>(g_zero);' % (ctype(w), cname(l), ctype(w)))
                return R
            for p in P:
                S_ += ['struct In_%d%s {' % (p, ' : %s' % prev if prev else '')] + fields([f for f in ins if f[2] == p]) + ['};']; prev = 'In_%d' % p
            S_ += ['struct In%s {' % (' : %s' % prev if prev else '')] + fields([f for f in ins if f[2] == 'late']) + ['};', '}']
            N = model_of[un]; NN = '%s__%s' % (N, s); src_h = (Path(mws) / (N + '.h')).read_text()
            body = src_h[src_h.index('struct %s {' % N):]
            body = re.sub(r'\b%s_In(_\d+)?\b' % re.escape(N), lambda m: '%s::In%s' % (ns, m.group(1) or ''), body)
            body = re.sub(r'\b%s\b(?!_)' % re.escape(N), NN, body)
            S_ += [body, 'static %s m_%s;' % (NN, s),
                   'void s_%s() { m_%s.t = {}; %s::ph_state(m_%s.q, m_%s.t, g_out_%s); }' % (s, s, NN, s, s, s)]
            S_ += ['void p%d_%s() { %s::ph_%d(m_%s.in, m_%s.q, m_%s.t, g_out_%s); }' % (p, s, NN, p, s, s, s, s) for p in P]
            if un in OBS: S_.append('void o_%s() { %s::observe(m_%s.in, m_%s.q, m_%s.t, g_obs_%s); }' % (s, NN, s, s, s, s))
            S_.append('void n_%s() { { llmcpp::DArrSync s_; m_%s.d = m_%s.q; } %s::ph_next(m_%s.in, m_%s.q, m_%s.t, m_%s.d); m_%s.seq(); }' % (s, s, s, NN, s, s, s, s, s))
        (out / ('shard_%d.cpp' % k)).write_text('\n'.join(S_) + '\n')
    V = ['// generated by scripts/rtl_vlasm.py --compose --view --shards: struct Tile over the shards (link shard_*.o)', '#pragma once', '#include "tile_common.h"']
    V += ['struct Tile {', '  TileIn& in = g_in;', '  struct Out {'] + ['    %s %s{};' % (ctype(w), p) for p, w in tout] + ['  };', '  Out out;']
    V += ['  void step() { comb(); tick(); }', '  void comb() {']
    V += ['    s_%s();' % safe(un) for un in U]
    for un, k in C['order']:
        if k == 'S': continue
        ins, outs_, P = io_of(un)
        if k in P: V.append('    p%d_%s();' % (k, safe(un)))
    V += ['    o_%s();' % safe(un) for un in OBS]
    V += ['    out.%s = %s;' % (p, vsrc(TOP, p)) for p, w in tout]
    V += ['  }', '  void tick() {']
    for un in U:
        g = GATES.get(un) if GATES else None
        V.append('    if ((g_obs_%s.%s | g_obs_%s.%s) & 1) n_%s();   // gated clock' % (safe(g[0]), g[1], safe(g[0]), g[2], safe(un)) if g else '    n_%s();' % safe(un))
    V += ['  }', '};', '']
    (out / 'tile_view.h').write_text('\n'.join(V))
    (out / 'build_shards.sh').write_text('#!/bin/bash\n# generated: compile the tile shards in parallel -> shards.a\nset -e; cd "$(dirname "$0")"; : > shards.log\n'
        'ls shard_*.cpp | xargs -P ${JOBS:-8} -I{} sh -c \'clang++ -std=c++20 -O3 -march=native -I%s -I. -c {} -o {}.o 2>> shards.log || { echo "FAILED {}"; exit 1; }\'\n'
        'ar rcs shards.a shard_*.cpp.o; echo built shards.a\n' % mws)
    print('sharded tile: %d shards, %d units each' % (SH, per))

# ---- --export=SPEC.json (2026-11-26, XiangShan lockstep): read-only access to chosen unit ports in the composed chip.
# SPEC: {"NAME": [unit path, local port], ...}; writes OUT/tile_export.h with `#define X_NAME (<the producer field>)`
# (an input resolves to its producer's output field, like the view wiring; an output is the unit's own g_out_ field).
EXP = next((json.load(open(x.split('=', 1)[1])) for x in sys.argv if x.startswith('--export=')), None)
if EXP is not None and '--compose' in sys.argv and '--view' in sys.argv:
    E = ['// generated by scripts/rtl_vlasm.py --export: chip signals for a harness (read-only)', '#pragma once', '#include "tile_common.h"' if SH else '#include "tile_view.h"']
    for name, (un, loc) in EXP.items():
        if loc in U[un]['out'] and loc not in U[un].get('alias', {}): e = 'g_out_%s.%s' % (safe(un), cname(loc))
        else: e = vsrc(un, loc)
        if e is None: sys.exit('--export %s: %s.%s has no source' % (name, un, loc))
        E.append('#define X_%s (%s)' % (name, e))
    (out / 'tile_export.h').write_text('\n'.join(E) + '\n'); print('exported %d signals -> tile_export.h' % len(EXP))
