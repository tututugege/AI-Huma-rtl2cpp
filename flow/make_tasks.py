#!/usr/bin/env python3
"""make_tasks.py WS OUT.json: one agent task per model type with outputs (2026-11-29). The text names the unit (subtree or glue
with its cut children), its instances and elaborated parameters, phases, ports and RTL files; checks = unit check against
the RTL dumps, frame check, lint, view check."""
import json, sys
ws = sys.argv[1]
U = json.load(open(ws + '/units_io.json')); I = json.load(open(ws + '/units_info.json')); R = json.load(open(ws + '/rtl_files.json'))
tasks = []
for n, u in sorted(U.items()):
    if not u['out']: continue
    i = I[n]; files = R[n]
    lines = sum(open(ws + '/rtl/' + f).read().count('\n') for f in files if not f.endswith('_pkg.sv'))
    kind = ('a subtree unit: the RTL module %s and everything below it' % i['type']) if i['kind'] == 'subtree' else \
           ('a glue unit: the RTL module %s without its cut children (%s); every other child is yours' % (i['type'], ', '.join('%s (%s)' % (c, t) for c, t in i['cut'])))
    prm = (' Instance parameters (elaborated): %s.' % ', '.join('%s=%s' % kv for kv in i['params'].items())) if i.get('params') else ''
    t = ('Your working directory is the root of a workspace (all paths below are relative to it). Work only inside it.\n\n'
         'Write the C++ model %s (file %s.h): %s. Instances in the chip: %s.%s\n'
         'Its phases: state, %s. Inputs: %d, outputs: %d. RTL files (under rtl/): %s.\n'
         'Read docs/AGENT_GUIDE.md first (including the speed rules and the readability rules R1-R4). gen/%s_views.h has named\n'
         'views of the packed ports, the SV constants and enums (namespace %s_v); the model already includes it.\n\n'
         'This unit is part of the composed AI-Huma chip simulator: make it exact first, then fast, and readable as you write it; '
         '`bash speed.sh %s` prints its isolated ns/cycle.\n') % (n, n, kind, ', '.join(i['paths']), prm, ', '.join(str(p) for p in u['phases']),
                                                                  len(u['in']), len(u['out']), ' '.join(files), n, n, n)
    tasks.append(dict(name=n, types=[n], rtl_lines=lines, text=t, checks=['bash check_fast.sh %s' % n,
        'python3 scripts/rtl_skel3.py units_io.json deps.json . --check %s' % n, 'python3 scripts/lint3.py %s' % n, 'python3 scripts/viewcheck3.py %s' % n]))
json.dump(tasks, open(sys.argv[2], 'w'), indent=1)
print('%d tasks; no outputs: %s' % (len(tasks), [n for n, u in U.items() if not u['out']]))
