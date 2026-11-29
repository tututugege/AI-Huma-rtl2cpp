#!/usr/bin/env python3
"""Rough readability numbers of a model's written regions (2026-11-28): lines of code, comment lines, numeric literals
other than 0/1 (magic numbers), port reads through the generated views (<Name>_v::), and port bit-offset reads (a
port field passed together with a numeric offset).  usage: readability.py FILE.h [FILE.h ...]"""
import re, sys
print('%-28s %6s %8s %7s %9s %10s' % ('file', 'code', 'comments', 'magic', 'view_uses', 'raw_offset'))
for f in sys.argv[1:]:
    inside = False; code = com = magic = views = raw = 0
    for l in open(f):
        s = l.strip()
        if s.startswith('// >>>'): inside = True; continue
        if s.startswith('// <<<'): inside = False; continue
        if not inside or not s: continue
        if s.startswith('//'): com += 1; continue
        code += 1
        if '//' in s: com += 1; s = s[:s.index('//')]
        magic += len([x for x in re.findall(r'(?<![\w.])(0x[0-9a-fA-F]+|\d+)(?:u|ull|ll|ul)?\b', s) if x not in ('0', '1')])
        views += len(re.findall(r'\w+_v::', s))
        raw += len(re.findall(r'\bin\.\w+\s*,\s*[^)]*\d', s))
    print('%-28s %6d %8d %7d %9d %10d' % (f[-28:], code, com, magic, views, raw))
