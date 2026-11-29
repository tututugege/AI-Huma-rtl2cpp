#!/usr/bin/env python3
"""Automatic partitioner for rtl2model (prototype): from a hierarchical yosys JSON netlist (yosys-slang --keep-hierarchy,
proc, write_json; one module per instance, named Type$path), compute
  1. per instance: own cell count, subtree cell count, flip-flop bits, memories;
  2. per instance: combinational port dependencies (output port <- input ports), bit-precise for bitwise cells, a whole
     cell otherwise; flip-flops cut, an asynchronous memory read is ADDR/EN -> DATA, a child is its own port deps;
  3. per parent: combinational loops among siblings through the parent's own logic (instance-level SCCs);
  4. a partition into generation units under a size budget:
       a subtree within the budget is one unit (children absorbed: slots, SRAMs, arbiters, small queues);
       a larger parent becomes a 'glue' unit (its own logic + children below the tiny threshold) and its children recurse;
       siblings in one combinational SCC are reported (merge them, or the composer will need slices / fixed points).
usage: rtl_partition.py NETLIST.json TOP [--budget CELLS] [--tiny CELLS] [--json OUT] [--deps-of TYPE...] [--whole TYPE...] [--lines RTL_DIR L A] [--split TYPE...] [--absorb TYPE:A...]"""
from pathlib import Path
import json, sys, collections, re
sys.setrecursionlimit(1000000)
opt = lambda k, d: sys.argv[sys.argv.index(k) + 1] if k in sys.argv else d
D = json.load(open(sys.argv[1]))['modules']; TOP = sys.argv[2]
BUDGET = int(opt('--budget', '8000')); TINY = int(opt('--tiny', '60'))
top_mod = next(m for m in D if m == TOP or m.startswith(TOP + '$') or m.split('$')[0] == TOP and '$' not in m)

BITWISE = {'$and', '$or', '$xor', '$xnor', '$not', '$pos', '$buf', '$neg'}
FF = {'$dff', '$adff', '$sdff', '$sdffe', '$sdffce', '$dffe', '$adffe', '$dffsr', '$dffsre', '$aldff', '$aldffe', '$dlatch', '$adlatch', '$sr'}
def is_mod(t): return t in D
def base(m): return m.split('$')[0]
def path(m): return m.split('$', 1)[1] if '$' in m else m

import os
LOOPS = {}   # PART_LOOPS: module -> child output ports on a combinational loop
DEPS = {}   # module -> {out_port: set(in_ports)}
DEPSB = {}  # module -> {out_port: [per bit: frozenset((in_port, bit))]}  (bit-level, 2026-11-28: port-level child deps made false loops, AI-Huma exu)
def deps(m):
    if m in DEPS: return DEPS[m]
    M = D[m]; drv = collections.defaultdict(list)   # bit -> list of source bits (comb)
    inbit = {}
    for p, pd in M['ports'].items():
        if pd['direction'] == 'input':
            for b in pd['bits']:
                if isinstance(b, int): inbit[b] = p
    inbiti = {}
    for p, pd in M['ports'].items():
        if pd['direction'] == 'input':
            for i, b in enumerate(pd['bits']):
                if isinstance(b, int): inbiti[b] = (p, i)
    for cn, c in M['cells'].items():
        t = c['type']; con = c['connections']; pdir = c.get('port_directions', {})
        if t in FF or t in ('$memwr_v2', '$check', '$print', '$assert', '$assume', '$cover', '$meminit_v2'): continue
        if is_mod(t):
            if not os.environ.get('PART_BITDEPS'):   # default: port-level child dependencies (fast); PART_BITDEPS=1: bit-level (slow, ~30 GB on AI-Huma)
                cd = deps(t)
                for op, ins in cd.items():
                    srcs = [b for ip in ins for b in con.get(ip, []) if isinstance(b, int)]
                    for b in con.get(op, []):
                        if isinstance(b, int): drv[b].extend(srcs)
                continue
            deps(t)
            for op, per in DEPSB[t].items():
                ob = con.get(op, [])
                for i, ins in enumerate(per):
                    if i < len(ob) and isinstance(ob[i], int):
                        for ip, j in ins:
                            v = con.get(ip, [])
                            if j < len(v) and isinstance(v[j], int): drv[ob[i]].append(v[j])
            continue
        if t == '$memrd_v2':
            if set(c['parameters'].get('CLK_ENABLE', '0')) - {'0'}: continue   # synchronous read: registered
            srcs = [b for k in ('ADDR', 'EN') for b in con.get(k, []) if isinstance(b, int)]
            for b in con.get('DATA', []):
                if isinstance(b, int): drv[b].extend(srcs)
            continue
        outs = [k for k, d in pdir.items() if d == 'output']; ins = [k for k, d in pdir.items() if d == 'input']
        if t in BITWISE or t == '$mux':
            Y = con.get('Y', [])
            for i, b in enumerate(Y):
                if not isinstance(b, int): continue
                for k in ins:
                    v = con[k]
                    if k == 'S': drv[b].extend(x for x in v if isinstance(x, int))
                    elif i < len(v) and isinstance(v[i], int): drv[b].append(v[i])
            continue
        # bit-precise rules for the cells that are bitwise per lane (2026-11-25: whole-cell dependencies made false loops
        # through vectors, e.g. RSD's FetchStage): $pmux / $bmux lane i <- each case's lane i + the select; $add / $sub
        # bit i <- operand bits 0..i (carry)
        if t in ('$pmux', '$bmux'):
            Y = con.get('Y', []); W = len(Y); A = con.get('A', []); B = con.get('B', []); S = [x for x in con.get('S', []) if isinstance(x, int)]
            cases = [A] + ([B[j:j + W] for j in range(0, len(B), W)] if t == '$pmux' else [])
            if t == '$bmux': cases = [A[j:j + W] for j in range(0, len(A), W)]
            sn = ('sel', cn); drv[sn] = S   # (the select bits: one shared node)
            for i, b in enumerate(Y):
                if not isinstance(b, int): continue
                drv[b].append(sn); drv[b].extend(v[i] for v in cases if i < len(v) and isinstance(v[i], int))
            continue
        if t in ('$add', '$sub'):
            Y = con.get('Y', []); A = con.get('A', []); B = con.get('B', [])
            for i, b in enumerate(Y):
                if isinstance(b, int): drv[b].extend(x for x in A[:i + 1] + B[:i + 1] if isinstance(x, int))
            continue
        srcs = [b for k in ins for b in con.get(k, []) if isinstance(b, int)]
        vn = ('cell', cn)   # 2026-11-28: one shared node per whole-cell dependency (was a copy of all input bits per output bit:
        drv[vn] = srcs      #   O(out x in), 30+ GB on AI-Huma's array reads); same dependencies
        for k in outs:
            for b in con.get(k, []):
                if isinstance(b, int): drv[b].append(vn)
    memo = {}; ON = set(); STK = []
    def dep(b):   # set of input ports bit b depends on combinationally
        if b in memo: return memo[b]
        if b in ON:
            if os.environ.get('PART_LOOPS'):   # 2026-11-28: report every loop (module + the child ports on it) and cut it here
                cyc = STK[STK.index(b):]; LOOPS.setdefault(m, set())
                for cn2, c2 in M['cells'].items():
                    for k2, d2 in c2.get('port_directions', {}).items():
                        if d2 == 'output' and c2['type'] in D and any(x in cyc for x in c2['connections'].get(k2, [])): LOOPS[m].add('%s.%s' % (cn2, k2))
                return frozenset()
            cyc = STK[STK.index(b):]
            nm = {}
            for nn, nd in M.get('netnames', {}).items():
                for i, x in enumerate(nd['bits']):
                    if x in cyc and x not in nm: nm[x] = '%s[%d]' % (nn, i)
            drvc = {}
            for cn2, c2 in M['cells'].items():
                for k2, d2 in c2.get('port_directions', {}).items():
                    if d2 == 'output':
                        for x in c2['connections'].get(k2, []):
                            if x in cyc: drvc[x] = '%s(%s).%s' % (cn2, c2['type'].split('$')[0], k2)
            msg = '\n'.join('  %s  <- %s' % (nm.get(x, x), drvc.get(x, '?')) for x in cyc)
            raise RuntimeError('combinational loop in %s at bit %s:\n%s' % (m, b, msg))
        ON.add(b); STK.append(b); r = set()
        if b in inbiti: r.add(inbiti[b] if os.environ.get('PART_BITDEPS') else inbiti[b][0])
        for s in drv.get(b, ()): r |= dep(s)
        ON.discard(b); STK.pop(); memo[b] = frozenset(r); return memo[b]
    out = {}; outb = {}
    for p, pd in M['ports'].items():
        if pd['direction'] == 'output':
            per = [dep(b) if isinstance(b, int) else frozenset() for b in pd['bits']]
            out[p] = {(x if isinstance(x, str) else x[0]) for y in per for x in y}
            if os.environ.get('PART_BITDEPS'): outb[p] = per
    DEPS[m] = out; DEPSB[m] = outb; return out

def children(m): return [(cn, c['type']) for cn, c in D[m]['cells'].items() if is_mod(c['type'])]
OWN, SUB = {}, {}
def size(m):
    if m in SUB: return SUB[m]
    own = sum(1 for c in D[m]['cells'].values() if not is_mod(c['type']) and c['type'] not in ('$buf',))
    OWN[m] = own; SUB[m] = own + sum(size(t) for _, t in children(m)); return SUB[m]

def sibling_sccs(m):
    """instance-level comb loops among m's children through m's own logic: A -> B when an output of A that depends
    combinationally on A's inputs reaches (through m's own comb cells) an input of B that reaches B's outputs"""
    M = D[m]; kids = children(m)
    # nets driven by a child's output port (bit -> (child, port)); a child's input port bits
    drv_child = {}; kid_in = collections.defaultdict(list)
    for cn, t in kids:
        con = D[m]['cells'][cn]['connections']; cd = deps(t)
        for p, pd in D[t]['ports'].items():
            for b in con.get(p, []):
                if not isinstance(b, int): continue
                if pd['direction'] == 'output': drv_child[b] = (cn, p)
                else: kid_in[cn].append((p, b))
    # backward comb closure inside m (own cells only; children are boundaries)
    drv = collections.defaultdict(list)
    for cn, c in M['cells'].items():
        t = c['type']
        if is_mod(t) or t in FF or t.startswith('$mem') or t == '$check': continue
        con = c['connections']; pdir = c.get('port_directions', {})
        srcs = [b for k, d in pdir.items() if d == 'input' for b in con.get(k, []) if isinstance(b, int)]
        for k, d in pdir.items():
            if d == 'output':
                for b in con.get(k, []):
                    if isinstance(b, int): drv[b].extend(srcs)
    memo = {}
    def srcs_of(b, seen):
        if b in memo: return memo[b]
        if b in seen: return frozenset()
        seen.add(b); r = set()
        if b in drv_child: r.add(drv_child[b])
        for s in drv.get(b, ()): r |= srcs_of(s, seen)
        memo[b] = frozenset(r); return memo[b]
    # port-level graph: (child, in) -> (child, out) per the child's deps; (A, out) -> (B, in) through m's own comb logic
    G = collections.defaultdict(set); kd = dict(kids)
    for cn, t in kids:
        for o, ins in deps(t).items():
            for i in ins: G[(cn, 'i', i)].add((cn, 'o', o))
        for p, b in kid_in[cn]:
            for (a, ap) in srcs_of(b, set()): G[(a, 'o', ap)].add((cn, 'i', p))
    # Tarjan
    idx = {}; low = {}; st = []; on = set(); out = []; c = [0]
    def sc(v):
        idx[v] = low[v] = c[0]; c[0] += 1; st.append(v); on.add(v)
        for w in G[v]:
            if w not in idx: sc(w); low[v] = min(low[v], low[w])
            elif w in on: low[v] = min(low[v], idx[w])
        if low[v] == idx[v]:
            comp = []
            while True:
                w = st.pop(); on.discard(w); comp.append(w)
                if w == v: break
            if len(comp) > 1 or v in G[v]: out.append(sorted({x[0] for x in comp}))
    for v in list(G):
        if v not in idx: sc(v)
    return out

units = []
# Whole-chip rules (2026-11-25): a black box (simulation model, DPI) is an 'external' unit of its own, never absorbed;
# clock-network black boxes (--clock-cells: clock gates) are no unit at all. One clock and synchronous reset are
# assumed (rtl_clocks.py checks), so clock domains play no part in the partition.
isbb = lambda t: str(D[t].get('attributes', {}).get('blackbox', '0')).strip('0') != ''
CLOCK_CELLS = set()
if '--clock-cells' in sys.argv:
    for x in sys.argv[sys.argv.index('--clock-cells') + 1:]:
        if x.startswith('--'): break
        CLOCK_CELLS.add(x)
HASBB = {}
def has_bb(m):
    if m not in HASBB: HASBB[m] = any(isbb(t) and base(t) not in CLOCK_CELLS or not isbb(t) and has_bb(t) for _, t in children(m))
    return HASBB[m]
WHOLE = set()   # --whole TYPE...: keep these module types as one subtree unit regardless of the budget (clock gates inside are fine)
if '--whole' in sys.argv:
    for x in sys.argv[sys.argv.index('--whole') + 1:]:
        if x.startswith('--'): break
        WHOLE.add(x)
# --lines RTL_DIR L A (2026-11-27): difficulty = source lines of the DISTINCT module types in a subtree (entry counts do
# not matter: 10 and 1000 entries are the same code). A subtree of <= L lines is one unit; a bigger module is a glue that
# absorbs its children of <= A lines; --split TYPE...: never absorbed into the parent (its own unit). Replaces the cell budget when given.
LINES = None; SPLIT = set(); ABSORB = {}
# --absorb-names TYPE:inst1,inst2 ... (2026-11-28): a glue of TYPE also absorbs these child instances, whatever their size
# (merges chosen by traffic: AI-Huma lp_core takes u_ldq,u_stq,u_wb,u_rp; bpu takes u_arrays,u_eval)
ABSORB_NAMES = {}
if '--absorb-names' in sys.argv:
    for x in sys.argv[sys.argv.index('--absorb-names') + 1:]:
        if x.startswith('--'): break
        t, ns = x.split(':'); ABSORB_NAMES[t] = set(ns.split(','))   # --absorb TYPE:A ...: a per-glue absorb limit (review decisions)
if '--absorb' in sys.argv:
    for x in sys.argv[sys.argv.index('--absorb') + 1:]:
        if x.startswith('--'): break
        t, a = x.split(':'); ABSORB[t] = int(a)
if '--split' in sys.argv:
    for x in sys.argv[sys.argv.index('--split') + 1:]:
        if x.startswith('--'): break
        SPLIT.add(x)
if '--lines' in sys.argv:
    k = sys.argv.index('--lines'); _rtl = Path(sys.argv[k + 1]); LL, LA = int(sys.argv[k + 2]), int(sys.argv[k + 3])
    _nl = {f.stem: f.read_text().count('\n') for f in _rtl.glob('*.sv')}
    _ty = {}
    def types_of(m):
        if m not in _ty: _ty[m] = frozenset([base(m)]).union(*[types_of(t) for _, t in children(m) if not isbb(t)])
        return _ty[m]
    LINES = lambda m: sum(_nl.get(t, 0) for t in types_of(m))
def part(m, inst_path):
    if LINES is not None and not isbb(m):
        if (LINES(m) <= LL or base(m) in WHOLE) and not has_bb(m):
            units.append({'kind': 'subtree', 'path': inst_path, 'type': base(m), 'cells': SUB[m], 'lines': LINES(m), 'whole': True}); return
        la = ABSORB.get(base(m), LA)
        small = [(cn, t) for cn, t in children(m) if not isbb(t) and not has_bb(t) and (LINES(t) <= la or cn in ABSORB_NAMES.get(base(m), ())) and base(t) not in SPLIT]
        units.append({'kind': 'glue', 'path': inst_path, 'type': base(m), 'cells': OWN[m] + sum(SUB[t] for _, t in small),
                      'lines': _nl.get(base(m), 0) + sum(LINES(t) for _, t in small), 'absorbed': [cn for cn, _ in small], 'loops': sibling_sccs(m)})
        for cn, t in children(m):
            if (cn, t) not in small: part(t, inst_path + '.' + cn)
        return
    if not isbb(m) and base(m) in WHOLE and not has_bb(m):
        units.append({'kind': 'subtree', 'path': inst_path, 'type': base(m), 'cells': SUB[m], 'whole': True}); return
    if isbb(m):
        if base(m) not in CLOCK_CELLS: units.append({'kind': 'external', 'path': inst_path, 'type': base(m), 'cells': 0})
        return
    if size(m) <= BUDGET and not has_bb(m):
        units.append({'kind': 'subtree', 'path': inst_path, 'type': base(m), 'cells': SUB[m]}); return
    small = [(cn, t) for cn, t in children(m) if not isbb(t) and not has_bb(t) and SUB[t] < TINY]
    units.append({'kind': 'glue', 'path': inst_path, 'type': base(m), 'cells': OWN[m] + sum(SUB[t] for _, t in small),
                  'absorbed': [cn for cn, _ in small], 'loops': sibling_sccs(m)})
    for cn, t in children(m):
        if (cn, t) not in small: part(t, inst_path + '.' + cn)

size(top_mod); deps(top_mod)
if LOOPS:
    print('COMBINATIONAL LOOPS (child outputs on a loop, per parent module):')
    for m_, ps_ in LOOPS.items(): print('  %s: %s' % (m_, ' '.join(sorted(ps_))))
if '--deps-of' in sys.argv:
    for T in sys.argv[sys.argv.index('--deps-of') + 1:]:
        if T.startswith('--'): break
        ms = [m for m in D if base(m) == T]
        if not ms: print('no', T); continue
        for o, s in sorted(deps(ms[0]).items()): print('%s.%s <- %s' % (T, o, ', '.join(sorted(s)) or '(state only)'))
    sys.exit(0)
part(top_mod, base(top_mod))
print('%s: %d cells total, budget %d, tiny %d -> %d units' % (base(top_mod), SUB[top_mod], BUDGET, TINY, len(units)))
for u in units:
    extra = ''
    if u['kind'] == 'glue':
        extra = '  absorbs %d small children' % len(u['absorbed'])
        if u['loops']: extra += '  COMB LOOPS among children: %s' % u['loops']
    print('  %-7s %-58s %-32s %6d cells%s' % (u['kind'], u['path'], u['type'], u['cells'], extra))
td = deps(top_mod); so = sum(1 for s in td.values() if not s)
print('top outputs: %d, state-only %d' % (len(td), so))
if '--json' in sys.argv: json.dump(units, open(opt('--json', ''), 'w'), indent=1)
