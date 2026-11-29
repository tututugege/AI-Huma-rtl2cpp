#!/usr/bin/env python3
"""The route's two design assumptions, checked on a hierarchical netlist (rtl_netlist.sh output) (2026-11-25):
  1. ONE clock: every clocked cell ($dff/$sdff/... and memory ports) is clocked, through module ports, instance
     connections, clock gates (black boxes in GATES, out <- in) and constant-select muxes, from one root;
  2. SYNCHRONOUS reset: no async-reset/async-load flip-flop ($adff, $aldff, $dffsr, ...); rtl_syncreset.py rewrites them.
Writes OUT.json {"clock_ports": {instance path: {port: root}}}: every 1-bit port carrying the clock, so a tool knows a
unit's clock inputs without following pass-throughs itself. Exits 1 if an assumption does not hold.
usage: rtl_clocks.py NETLIST.json TOP OUT.json [GATE=EICG_wrapper:in:out ...]"""
import json, sys, collections
D = json.load(open(sys.argv[1]))['modules']; TOP = sys.argv[2]; outf = sys.argv[3]
GATES = {'EICG_wrapper': ('in', 'out')}
for g in sys.argv[4:]:
    t, i, o = g.split('=', 1)[1].split(':'); GATES[t] = (i, o)
inst = {}   # instance path -> (module key, parent path, cell name in the parent)
isbb = lambda t: t in D and str(D[t].get('attributes', {}).get('blackbox', '0')).strip('0') != ''
stack = [(TOP, next(k for k in D if k == TOP or k.split('$')[0] == TOP), None, None)]
while stack:
    path, k, pp, cn = stack.pop(); inst[path] = (k, pp, cn)
    for c2, c in D[k]['cells'].items():
        if c['type'] in D and not isbb(c['type']): stack.append((path + '.' + c2, c['type'], path, c2))
CLOCKED = {'$dff': 'CLK', '$adff': 'CLK', '$sdff': 'CLK', '$dffe': 'CLK', '$adffe': 'CLK', '$sdffe': 'CLK', '$sdffce': 'CLK',
           '$aldff': 'CLK', '$aldffe': 'CLK', '$dffsr': 'CLK', '$dffsre': 'CLK', '$memwr': 'CLK', '$memwr_v2': 'CLK', '$memrd': 'CLK',
           '$memrd_v2': 'CLK', '$mem': 'WR_CLK', '$mem_v2': 'WR_CLK'}
drv = {}   # module key -> {bit: (kind, ...)}
for k, M in D.items():
    d = {}
    for p, pd in M['ports'].items():
        if pd['direction'] == 'input':
            for i, b in enumerate(pd['bits']):
                if isinstance(b, int): d[b] = ('port', p, i)
    for cn, c in M['cells'].items():
        pdirs = {pn: pd['direction'] for pn, pd in D[c['type']]['ports'].items()} if c['type'] in D else c.get('port_directions', {})
        for pn, dirn in pdirs.items():
            if dirn != 'output': continue
            for i, b in enumerate(c['connections'].get(pn, [])):
                if isinstance(b, int): d[b] = ('cell', cn, pn, i)
    drv[k] = d
def sel_const(path, b):   # the constant value of a select bit (through ports), or None
    if isinstance(b, str): return b
    r, _ = root(path, b)
    return r[6:] if r.startswith('const:') else None
memo = {}
def root(path, bit, gated=()):
    key = (path, bit)
    if key in memo: return memo[key]
    k = inst[path][0]; d = drv[k].get(bit)
    if d is None: r = ('const-or-undriven', gated)
    elif d[0] == 'port':
        _, pp, cn = inst[path]
        if pp is None: r = ('top-input:%s' % d[1], gated)
        else:
            b = D[inst[pp][0]]['cells'][cn]['connections'][d[1]][d[2]]
            r = root(pp, b, gated) if isinstance(b, int) else ('const:%s' % b, gated)
    else:
        _, cn, pn, i = d; c = D[k]['cells'][cn]; t = c['type']
        isbb = t in D and str(D[t].get('attributes', {}).get('blackbox', '0')).strip('0') != ''
        tb = t.split('$')[0]
        if tb in GATES and pn == GATES[tb][1]:
            b = c['connections'][GATES[tb][0]][0]; r = root(path, b, gated + ('%s.%s' % (path, cn),)) if isinstance(b, int) else ('const', gated)
        elif isbb: r = ('source:%s.%s.%s' % (path, cn, pn), gated)   # (black box cell path . output port)
        elif t in D:   # a child module: into its output port
            b = D[t]['ports'][pn]['bits'][i]; r = root(path + '.' + cn, b, gated)
        elif t in GATES and pn == GATES[t][1]:
            b = c['connections'][GATES[t][0]][0]; r = root(path, b, gated + ('%s.%s' % (path, cn),)) if isinstance(b, int) else ('const', gated)
        elif t == '$mux' and sel_const(path, c['connections']['S'][0]) is not None:   # constant select: follow the chosen input
            b = c['connections']['B' if sel_const(path, c['connections']['S'][0]) == '1' else 'A'][i]
            r = root(path, b, gated) if isinstance(b, int) else ('const:%s' % b, gated)
        elif t.startswith('$'): r = ('logic:%s %s.%s' % (t, path, cn), gated)
        else: r = ('source:%s.%s' % (path, cn), gated)
    memo[key] = r; return r
sys.setrecursionlimit(100000)
dom = {}; kinds = collections.Counter()
for path, (k, pp, cn0) in inst.items():
    M = D[k]; cnt = collections.Counter()
    for cn, c in M['cells'].items():
        pin = CLOCKED.get(c['type'])
        if not pin or pin not in c['connections']: continue
        if c['type'].startswith('$memrd') and not str(c.get('parameters', {}).get('CLK_ENABLE', '1')).strip('0'): continue   # async read port
        b = c['connections'][pin][0]
        r, g = root(path, b) if isinstance(b, int) else ('const', ())
        name = r + (' via ' + ','.join(g) if g else '')
        cnt[name] += 1; kinds[name] += 1
    if cnt: dom[path] = dict(cnt)
# clock-carrying ports: every 1-bit port (of every instance, and the outputs of black-box cells) driven by one of the
# roots above, so a tool can tell a unit's clock inputs without following pass-throughs itself
used = {n.split(' via ')[0] for n in kinds}
ports = collections.defaultdict(dict)
for path, (k, pp, cn0) in inst.items():
    for p, pd in D[k]['ports'].items():
        if len(pd['bits']) != 1 or not isinstance(pd['bits'][0], int): continue
        r, _ = root(path, pd['bits'][0]) if pd['direction'] == 'input' or True else (None, ())
        if r in used: ports[path][p] = r
    for cn, c in D[k]['cells'].items():
        if c['type'] in D and isbb(c['type']):
            for pn, b in c['connections'].items():
                if len(b) == 1 and isinstance(b[0], int):   # (inputs: the parent's net; outputs: the black box's own)
                    r, _ = root(path, b[0])
                    if r in used: ports[path + '.' + cn][pn] = r
json.dump({'clock_ports': ports}, open(outf, 'w'), indent=1)
print('clocked cells by clock root:')
for n, c in kinds.most_common(): print('  %7d  %s' % (c, n))
ASYNC = {'$adff', '$adffe', '$aldff', '$aldffe', '$dffsr', '$dffsre'}
asy = collections.Counter(k.split('$')[0] for path, (k, pp, cn0) in inst.items() for c in D[k]['cells'].values() if c['type'] in ASYNC)
ok = True
if len(used) != 1: print('ASSUMPTION BROKEN: %d clock roots (one expected): %s' % (len(used), sorted(used))); ok = False
if asy: print('ASSUMPTION BROKEN: async-reset flip-flops (run rtl_syncreset.py on the RTL): %s' % dict(asy)); ok = False
print('one clock, synchronous reset: %s' % ('ok' if ok else 'NO'))
sys.exit(0 if ok else 1)
