#!/usr/bin/env python3
"""Phase contract of a partitioned design, from the RTL netlist alone (2026-11-25, "the clean route": no sv2cpp).

Inputs: a hierarchical yosys JSON netlist (scripts/rtl_netlist.sh: yosys-slang --keep-hierarchy, one module per instance,
named Type$path) and a partition (scripts/rtl_partition.py --json: units, each a whole subtree or a 'glue' = a parent's own
logic plus the small children it absorbs).

1. Ports. Every instance port is one signal, keyed "path:port". A subtree unit's inputs/outputs are its instance ports. A
   glue unit at path P owns P's own logic: its inputs are P's input ports and the outputs of P's non-absorbed children;
   its outputs are P's output ports and the inputs of those children.
2. Per unit, combinational dependencies output <- inputs, bit-precise through the netlist (flip-flops cut, an
   asynchronous memory read is ADDR/EN -> DATA, bitwise / mux / pmux / add lanes bit by bit), reported per port.
3. One static schedule of the whole design: nodes are (unit, output port); a node depends on the units that drive its
   inputs. List scheduling in topological order: a node joins the earliest phase group of its unit placed after all
   its predecessors' groups, else opens a new group at the end. Outputs without input dependencies form the unit's
   'state' group (first in every cycle). Every unit's phase functions are then called once per cycle in the global
   order, and each input is ready from the first of its unit's phases after its producer.
Writes OUT/contract.json:
  order: [[unit, "S" | k], ...]                          global call order of phase groups
  units: {unit: {kind, path, type, phases: K, out: {port: "S" | k}, in: {port: k | "late"}}}
         (port names relative to the unit: own ports "port", a glue's child ports "child.port")
and prints a summary (phases per unit, the order length, any cycle).
usage: rtl_contract.py NETLIST.json PARTITION.json OUT_DIR"""
import collections, json, sys
from pathlib import Path
sys.setrecursionlimit(1000000)
import os
D = json.load(open(sys.argv[1]))['modules']; P = json.load(open(sys.argv[2])); out_dir = Path(sys.argv[3]); out_dir.mkdir(parents=True, exist_ok=True)
# CONTRACT_FLATTEN=T1,T2 (2026-11-28): inline the whole subtree of every module of these types into it (bit-precise
# dependencies through its children, which otherwise count per child PORT: AI-Huma's exu_ctrl joins its lanes in vector ports
# of its children, which made a false unit-level cycle). Dependencies only: the inlined netlist is not written anywhere.
def _flatten(m):
    import copy
    M = D[m]; nxt = [1 + max([b for pd in M['ports'].values() for b in pd['bits'] if isinstance(b, int)] +
                             [b for c in M['cells'].values() for v in c['connections'].values() for b in v if isinstance(b, int)] + [1])]
    cells = {}
    def inline(mod, prefix, bmap):
        for cn, c in D[mod]['cells'].items():
            con = {k: [bmap.setdefault(b, None) if False else (b if isinstance(b, str) else bmap.get(b) or _fresh(bmap, b)) for b in v] for k, v in c['connections'].items()}
            if c['type'] in D and not str(D[c['type']].get('attributes', {}).get('blackbox', '0')).strip('0'):
                cm = D[c['type']]; sub = {}
                # a child bit on two ports (a pass-through, `assign out = in`): the input's parent net drives the output's
                # parent net through a buffer (2026-11-28: without it the output's parent net had no driver -> lost deps)
                for pn, pd in sorted(cm['ports'].items(), key=lambda x: x[1]['direction'] != 'input'):
                    for i, b in enumerate(pd['bits']):
                        if not (isinstance(b, int) and i < len(con.get(pn, []))): continue
                        pb = con[pn][i]
                        if b in sub and sub[b] != pb and not isinstance(pb, str):
                            cells['%s%s.$passthru_%s_%d' % (prefix, cn, pn, i)] = {'type': '$pos', 'port_directions': {'A': 'input', 'Y': 'output'},
                                                                              'connections': {'A': [sub[b]], 'Y': [pb]}, 'parameters': {}}
                        elif b not in sub: sub[b] = pb
                inline(c['type'], prefix + cn + '.', sub)
            else:
                cells[prefix + cn] = dict(c, connections=con)
    def _fresh(bmap, b):
        bmap[b] = nxt[0]; nxt[0] += 1; return bmap[b]
    top = {}
    for pd in M['ports'].values():
        for b in pd['bits']:
            if isinstance(b, int): top[b] = b
    inline(m, '', top)
    D[m] = dict(M, cells=cells)
for _t in [x for x in os.environ.get('CONTRACT_FLATTEN', '').split(',') if x]:
    for _m in [k for k in D if k.split('$')[0] == _t]: _flatten(_m)

FF = {'$dff', '$adff', '$sdff', '$sdffe', '$sdffce', '$dffe', '$adffe', '$dffsr', '$dffsre', '$aldff', '$aldffe', '$dlatch'}
SKIP = FF | {'$memwr_v2', '$check', '$print', '$assert', '$assume', '$cover', '$meminit_v2'}
BITWISE = {'$and', '$or', '$xor', '$xnor', '$not', '$pos', '$buf', '$neg', '$mux'}
mod_of_path = {k.split('$', 1)[1]: k for k in D if '$' in k}
def module(path):
    if path in mod_of_path: return mod_of_path[path]
    return next(k for k in D if k == path or k.split('$')[0] == path)   # the top
def children(m):   # [(instance name, module key)]
    return [(cn, c['type']) for cn, c in D[m]['cells'].items() if c['type'] in D]

def comb_edges(m, boundary):
    """bit -> list of source bits of module m; children in `boundary` are not entered (their outputs are sources,
    their inputs sinks); other children by their port deps (recursively, full subtree)."""
    M = D[m]; drv = collections.defaultdict(list)
    for cn, c in M['cells'].items():
        t = c['type']; con = c['connections']; pdir = c.get('port_directions', {})
        if t in SKIP: continue
        if t in D:
            if cn in boundary: continue
            for op, ins in port_deps(t).items():
                srcs = [b for ip in ins for b in con.get(ip, []) if isinstance(b, int)]
                pn = ('port', m, cn, op); drv[pn] = srcs   # (child port: one shared node)
                for b in con.get(op, []):
                    if isinstance(b, int): drv[b].append(pn)
            continue
        if t == '$memrd_v2':
            if set(c['parameters'].get('CLK_ENABLE', '0')) - {'0'}: continue
            srcs = [b for k in ('ADDR', 'EN') for b in con.get(k, []) if isinstance(b, int)]
            for b in con.get('DATA', []):
                if isinstance(b, int): drv[b].extend(srcs)
            continue
        ins = [k for k, d in pdir.items() if d == 'input']; outs = [k for k, d in pdir.items() if d == 'output']
        if t in BITWISE:
            for i, b in enumerate(con.get('Y', [])):
                if not isinstance(b, int): continue
                for k in ins:
                    v = con[k]
                    if k == 'S': drv[b].extend(x for x in v if isinstance(x, int))
                    elif i < len(v) and isinstance(v[i], int): drv[b].append(v[i])
            continue
        if t in ('$pmux', '$bmux'):
            Y = con.get('Y', []); W = len(Y); A = con.get('A', []); B = con.get('B', []); S = [x for x in con.get('S', []) if isinstance(x, int)]
            cases = [A] + [B[j:j + W] for j in range(0, len(B), W)] if t == '$pmux' else [A[j:j + W] for j in range(0, len(A), W)]
            sn = ('sel', m, cn); drv[sn] = S   # 2026-11-28: the select bits as one shared node (was copied per output bit)
            for i, b in enumerate(Y):
                if isinstance(b, int): drv[b].append(sn); drv[b].extend(v[i] for v in cases if i < len(v) and isinstance(v[i], int))
            continue
        if t in ('$add', '$sub'):
            A = con.get('A', []); B = con.get('B', [])
            for i, b in enumerate(con.get('Y', [])):
                if isinstance(b, int): drv[b].extend(x for x in A[:i + 1] + B[:i + 1] if isinstance(x, int))
            continue
        srcs = [b for k in ins for b in con.get(k, []) if isinstance(b, int)]
        vn = ('cell', m, cn); drv[vn] = srcs   # 2026-11-28: one shared node per whole-cell dependency (was all input bits copied
        for k in outs:                         #   per output bit: O(out x in), 30+ GB on AI-Huma's array reads); same dependencies
            for b in con.get(k, []):
                if isinstance(b, int): drv[b].append(vn)
    return drv

import os
LOOPS = collections.Counter()   # CONTRACT_LOOPS=1 (2026-11-28): a loop inside one unit (e.g. two absorbed children with a
                                # real combinational loop) is cut where it closes and counted; a dependency lost by the cut
                                # shows up in rtl_vlasm.py (inputs not ready are garbage), so the assembly check still guards it
SOLVE_CTX = ['?']
def solve(drv, label):   # label: bit -> source name (or None); returns memoized bit -> frozenset(source names)
    memo = {}; ctx = SOLVE_CTX[0]
    def dep(b, on):
        if b in memo: return memo[b]
        if b in on:
            if os.environ.get('CONTRACT_LOOPS'): LOOPS[ctx] += 1; return frozenset()
            raise RuntimeError('combinational loop at bit %s in %s' % (b, ctx))
        on.add(b); r = set()
        if b in label: r.add(label[b])
        for s in drv.get(b, ()): r |= dep(s, on)
        on.discard(b); memo[b] = frozenset(r); return memo[b]
    return lambda b: dep(b, set())

_pd = {}
def port_deps(m):   # whole subtree: output port -> set(input ports)
    if m in _pd: return _pd[m]
    M = D[m]; drv = comb_edges(m, set())
    label = {b: p for p, pd in M['ports'].items() if pd['direction'] == 'input' for b in pd['bits'] if isinstance(b, int)}
    SOLVE_CTX[0] = m; dep = solve(drv, label); r = {}
    for p, pd in M['ports'].items():
        if pd['direction'] == 'output': r[p] = set().union(*[dep(b) for b in pd['bits'] if isinstance(b, int)]) if pd['bits'] else set()
    _pd[m] = r; return r

# ---- units and their port deps -------------------------------------------------------------------------------------
units = {}   # name -> {kind, path, type, ins: {local port: key}, outs: {local port: key}, deps: {out local: set(in local)}}
glue_paths = {u['path'] for u in P if u['kind'] == 'glue'}
for u in P:
    path = u['path']; m = u['type'] if u['kind'] == 'external' else module(path); M = D[m]   # (a black box: its port-only module)
    own_in = {p: '%s:%s' % (path, p) for p, pd in M['ports'].items() if pd['direction'] == 'input'}
    own_out = {p: '%s:%s' % (path, p) for p, pd in M['ports'].items() if pd['direction'] == 'output'}
    if u['kind'] in ('subtree', 'external'):
        alias = {}
        if u.get('whole'):   # (rtl_partition.py --whole: a forced big subtree; an output that IS one input, bit for bit, is a pure wire)
            ib = {tuple(pd['bits']): p for p, pd in M['ports'].items() if pd['direction'] == 'input' and pd['bits'] and all(isinstance(b, int) for b in pd['bits'])}
            for p, pd in M['ports'].items():
                if pd['direction'] == 'output' and tuple(pd['bits']) in ib: alias[p] = ib[tuple(pd['bits'])]
        units[path] = dict(kind=u['kind'], path=path, type=u['type'], ins=own_in, outs=own_out, deps=port_deps(m), alias=alias); continue
    absorbed = set(u.get('absorbed', [])); kids = [(cn, t) for cn, t in children(m) if cn not in absorbed]
    ins = dict(own_in); outs = dict(own_out); label = {}
    for p, pd in M['ports'].items():
        if pd['direction'] == 'input':
            for b in pd['bits']:
                if isinstance(b, int): label[b] = p
    sinks = {}; sink_full = {}   # child input local name -> bits
    for cn, t in kids:
        c = M['cells'][cn]
        for k, d in c['port_directions'].items():
            loc = '%s.%s' % (cn, k); key = '%s.%s:%s' % (path, cn, k)
            if d == 'output':
                ins[loc] = key
                for b in c['connections'].get(k, []):
                    if isinstance(b, int): label[b] = loc
            else:
                outs[loc] = key; full = c['connections'].get(k, []); sinks[loc] = [b for b in full if isinstance(b, int)]; sink_full[loc] = full
    drv_g = comb_edges(m, {cn for cn, _ in kids}); SOLVE_CTX[0] = m + " (glue)"; dep = solve(drv_g, label); deps = {}
    bit_in = {}   # bit -> glue input local name (a bit that IS an input bit, before any logic)
    for p, pd in M['ports'].items():
        if pd['direction'] == 'input':
            for b in pd['bits']:
                if isinstance(b, int): bit_in[b] = p
    for cn, t in kids:
        for k, d in M['cells'][cn]['port_directions'].items():
            if d == 'output':
                for b in M['cells'][cn]['connections'].get(k, []):
                    if isinstance(b, int): bit_in[b] = '%s.%s' % (cn, k)
    src_bits = {p: pd['bits'] for p, pd in M['ports'].items() if pd['direction'] == 'input'}
    for cn, t in kids:
        for k, d in M['cells'][cn]['port_directions'].items():
            if d == 'output': src_bits['%s.%s' % (cn, k)] = M['cells'][cn]['connections'].get(k, [])
    def wire_of(bits):   # the one input these bits ARE, exactly: every bit, in order, no constants, no slicing; else None
        if not bits or any(not isinstance(b, int) or b not in bit_in for b in bits): return None
        srcs = {bit_in[b] for b in bits}
        if len(srcs) != 1: return None
        w = srcs.pop()
        return w if list(src_bits.get(w, [])) == list(bits) else None
    for p, pd in M['ports'].items():
        if pd['direction'] == 'output': deps[p] = set().union(set(), *[dep(b) for b in pd['bits'] if isinstance(b, int)])
    for loc, bits in sinks.items(): deps[loc] = set().union(set(), *[dep(b) for b in bits])
    alias = {}
    for p, pd in M['ports'].items():
        if pd['direction'] == 'output':
            w = wire_of(pd['bits'])
            if w: alias[p] = w
    for loc, bits in sink_full.items():
        w = wire_of(bits)
        if w: alias[loc] = w
    units[path] = dict(kind='glue', path=path, type=u['type'], ins=ins, outs=outs, deps=deps, alias=alias)

# ---- global graph and list scheduling -------------------------------------------------------------------------------
producer = {}   # signal key -> (unit, local out)
for un, U in units.items():
    for loc, key in U['outs'].items(): producer[key] = (un, loc)
# pure wires through a glue (a glue output that is one glue input unchanged) are aliases, not computed outputs:
# the consumer reads the original producer's value (zero-copy wiring), and the alias takes no phase
def resolve(key, seen=()):
    pk = producer.get(key)
    if not pk or key in seen: return pk
    un, loc = pk; a = units[un].get('alias', {}).get(loc)
    return resolve(units[un]['ins'][a], seen + (key,)) if a else pk
n_alias = sum(len(U.get('alias', {})) for U in units.values())
for U in units.values():
    for loc in U.get('alias', {}): U['deps'][loc] = set()   # (kept as a node with no inputs: never waits, never waited for)
nodes = [(un, o) for un, U in units.items() for o in U['outs']]
pred = {n: set() for n in nodes}
for un, U in units.items():
    for o, ins in U['deps'].items():
        for i in ins:
            pk = resolve(U['ins'][i])
            if pk: pred[(un, o)].add(pk)   # (no producer: a top input or a constant -> ready at the start)
# topological order (Kahn), cycle report
indeg = {n: len(pred[n]) for n in nodes}; succ = collections.defaultdict(list)
for n, ps in pred.items():
    for p in ps: succ[p].append(n)
ready = collections.deque(sorted(n for n in nodes if not indeg[n])); topo = []
while ready:
    n = ready.popleft(); topo.append(n)
    for s in succ[n]:
        indeg[s] -= 1
        if not indeg[s]: ready.append(s)
if len(topo) != len(nodes):
    left = [n for n in nodes if indeg[n]]
    print('CYCLE: %d nodes in or behind combinational cycles, e.g. %s' % (len(left), left[:8]))
    # 2026-11-28: print each strongly connected component (unit.port nodes) and one shortest cycle in it
    L_ = set(left); idx = {}; low = {}; st = []; on = set(); sccs = []; c_ = [0]
    sys.setrecursionlimit(1000000)
    def sc(v):
        idx[v] = low[v] = c_[0]; c_[0] += 1; st.append(v); on.add(v)
        for w in succ[v]:
            if w not in L_: continue
            if w not in idx: sc(w); low[v] = min(low[v], low[w])
            elif w in on: low[v] = min(low[v], idx[w])
        if low[v] == idx[v]:
            comp = []
            while True:
                w = st.pop(); on.discard(w); comp.append(w)
                if w == v: break
            if len(comp) > 1 or v in pred[v]: sccs.append(comp)
    for v in sorted(L_):
        if v not in idx: sc(v)
    short = lambda n: '%s.%s' % (n[0].split('.')[-1], n[1])
    for comp in sccs:
        cs = set(comp); best = None
        for s0 in comp[:20]:   # BFS shortest cycle through s0
            prev = {s0: None}; q = collections.deque([s0]); hit = None
            while q and hit is None:
                v = q.popleft()
                for w in succ[v]:
                    if w == s0: hit = v; break
                    if w in cs and w not in prev: prev[w] = v; q.append(w)
            if hit is not None:
                cyc = [hit]
                while prev[cyc[-1]] is not None: cyc.append(prev[cyc[-1]])
                cyc = cyc[::-1]
                if best is None or len(cyc) < len(best): best = cyc
        print('SCC of %d nodes (units: %s)' % (len(comp), ' '.join(sorted({n[0].split('.')[-1] for n in comp}))))
        if best: print('  shortest cycle: ' + ' -> '.join(short(n) for n in best) + ' -> ' + short(best[0]))
    sys.exit(1)
# list scheduling: groups in one global list; a node joins the earliest group of its unit after all predecessors' groups
# and not below its lower bound. Instances of one type must get the same phase per output (one model class per type):
# lb = the latest phase any instance of the type gave that output; reschedule until stable.
def schedule(lb):
    groups = []; gpos = {}; node_group = {}; nphase = collections.Counter()
    for n in topo:
        un, o = n
        if not units[un]['deps'].get(o):
            node_group[n] = (un, 'S'); continue
        after = max([gpos[node_group[p]] for p in pred[n] if node_group[p][1] != 'S'] + [-1])
        # state groups run first in every cycle: a predecessor in a state group imposes nothing
        cand = [g for g in groups if g[0] == un and gpos[g] > after and g[1] >= lb.get(n, 0)]
        if cand: g = min(cand, key=lambda g: gpos[g])
        else:
            k = max(nphase[un], lb.get(n, 0)); g = (un, k); nphase[un] = k + 1; gpos[g] = len(groups); groups.append(g)
        node_group[n] = g
    return groups, gpos, node_group, nphase
by_type = collections.defaultdict(list)
for un, U in units.items(): by_type[(U['type'], U['kind'])].append(un)
# Types whose instances cannot share phases (the uniform iteration keeps moving them, 2026-11-26 XiangShan: LoadUnit,
# StoreUnit, ...) get one frame per instance: frame name TYPE__i<k> (a model class per instance, same RTL).
frame = {un: None for un in units}
def uniform(by_type, iters=50):
    lb = {}; moved = collections.Counter()
    for it in range(iters):
        groups, gpos, node_group, nphase = schedule(lb)
        new = dict(lb)
        for key, insts in by_type.items():
            if len(insts) < 2: continue
            for o in units[insts[0]]['outs']:
                ks = [node_group[(un, o)][1] for un in insts]
                if any(k == 'S' for k in ks): continue
                for un in insts:
                    v = max(new.get((un, o), 0), max(ks))
                    if v != new.get((un, o), 0) and it >= iters - 10: moved[key] += 1
                    new[(un, o)] = v
        if new == lb: return lb, None
        lb = new
    return lb, moved
if '--no-uniform' in sys.argv: lb = {}
else:
    while True:
        lb, moved = uniform(by_type)
        if moved is None: break
        for key in moved:
            insts = by_type.pop(key)
            for k, un in enumerate(insts): frame[un] = '%s__i%d' % (key[0], k); by_type[(frame[un], key[1])] = [un]
        print('per-instance frames for %d types (phases differ between instances): %s' % (len(moved), ', '.join(sorted(k[0] for k in moved))))
groups, gpos, node_group, nphase = schedule(lb)
order = [[un, 'S'] for un in units] + [[un, k] for un, k in groups]
contract = {'order': order, 'units': {}}
for un, U in units.items():
    out_ph = {o: ('S' if node_group[(un, o)][1] == 'S' else node_group[(un, o)][1]) for o in U['outs']}
    in_ph = {}
    for i, key in U['ins'].items():
        pk = resolve(key)
        if not pk or node_group[pk][1] == 'S': in_ph[i] = 0; continue
        pg = gpos[node_group[pk]]
        mine = [k for (u2, k) in groups if u2 == un and gpos[(u2, k)] > pg]
        in_ph[i] = min(mine) if mine else 'late'
    contract['units'][un] = dict(kind=U['kind'], path=U['path'], type=U['type'], phases=nphase[un], **({'frame': frame[un]} if frame[un] else {}), out=out_ph, alias=U.get('alias', {}), **{'in': in_ph})
for insts in by_type.values():   # one frame per type: an input is ready at the latest phase over the instances
    if len(insts) < 2: continue
    rank = lambda v: 10 ** 6 if v == 'late' else v
    for i in contract['units'][insts[0]]['in']:
        v = max((contract['units'][un]['in'][i] for un in insts), key=rank)
        for un in insts: contract['units'][un]['in'][i] = v
json.dump(contract, open(out_dir / 'contract.json', 'w'), indent=1)
# 2026-11-28: unit-to-unit edges (consumer unit, its input, producer unit, producer's output) for traffic analysis
json.dump([[un, i, pk[0], pk[1]] for un, U in units.items() for i in U['ins'] for pk in [resolve(U['ins'][i])] if pk],
          open(out_dir / 'edges.json', 'w'))
json.dump({un: {o: sorted(v) for o, v in U['deps'].items()} for un, U in units.items()}, open(out_dir / 'deps.json', 'w'))   # same-cycle output -> inputs (for checks, skeletons)
ks = collections.Counter(nphase[un] for un in units)
if LOOPS: print('loops cut inside units (CONTRACT_LOOPS): ' + ', '.join('%s x%d' % kv for kv in LOOPS.most_common()))
print('%d glue outputs are pure wires (aliases)' % n_alias)
print('%d units, %d output ports, %d phase groups in the order (+%d state groups); phases per unit: %s' % (
    len(units), len(nodes), len(groups), len(units), dict(sorted(ks.items()))))
for un in units:
    if nphase[un] >= 2: print('  %-50s %-30s %d phases' % (un, units[un]['type'], nphase[un]))
