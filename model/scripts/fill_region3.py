#!/usr/bin/env python3
"""Put code into one marked region of a skeleton-v3 model (<Name>.h in the workspace root), replacing what the region
held; the frame and the region's generated comment lines are kept.
usage: fill_region3.py NAME registers|tmp|helpers|state|ph0|ph1|...|next|care FILE   (FILE '-': stdin)"""
import sys
from pathlib import Path
N, region, src = sys.argv[1], sys.argv[2], sys.argv[3]
fixed = {'registers': 'YOUR REGISTERS', 'tmp': 'YOUR PER-CYCLE VALUES', 'helpers': 'YOUR HELPERS', 'state': 'YOUR STATE OUTPUTS',
         'next': 'YOUR NEXT STATE', 'care': 'OPTIONAL care rule', 'observe': 'YOUR OBSERVATIONS'}
key = fixed.get(region) or ('YOUR PHASE %s OUTPUTS' % region[2:] if region.startswith('ph') and region[2:].isdigit() else None)
if not key: sys.exit('unknown region %s' % region)
f = Path(__file__).resolve().parents[1] / (N + '.h')
lines = f.read_text().split('\n')
try: b = next(i for i, l in enumerate(lines) if l.strip().startswith('// >>> ' + key))
except StopIteration: sys.exit('%s has no region %s (see its phases in %s.h)' % (N, region, N))
e = next(i for i, l in enumerate(lines) if i > b and l.strip().startswith('// <<<'))
keep = [l for l in lines[b + 1:e] if l.strip().startswith('//   ') or (region == 'care' and l.strip().startswith('// static void care'))]
body = (sys.stdin.read() if src == '-' else Path(src).read_text()).rstrip('\n').split('\n')
f.write_text('\n'.join(lines[:b + 1] + keep + body + lines[e:]))
print('%s: %s region now %d lines' % (N, region, len(body)))
