#!/usr/bin/env python3
"""Rules a model's regions must keep that the compiler cannot check: no casts (a phase must not reach inputs that are
not ready), no state outside Q (no static or global variables, no mutable, no thread_local: instances of one type must
not share state, and the frame must see all state), no includes, files, environment or asm.
usage: lint3.py NAME   -> "NAME lint: N problems, k failing" """
import re, sys
from pathlib import Path
N = sys.argv[1]; f = Path(__file__).resolve().parents[1] / (N + '.h')
lines = f.read_text().split('\n'); inside = False; bad = []
rules = [(r'\b(static_cast|reinterpret_cast|const_cast|dynamic_cast|bit_cast|memcpy|memmove)\b', 'cast or raw copy'),
         (r'\(\s*(const\s+)?\w*In\w*\s*[&*]\s*\)', 'C-style cast to an input type'),
         (r'\b(mutable|thread_local|volatile|extern|goto|asm|__asm__)\b', 'forbidden keyword'),
         (r'#\s*(include|define|pragma|if|undef)', 'preprocessor'),
         (r'\b(fopen|getenv|printf|fprintf|puts|std::cout|system|popen|rand|srand|time)\s*\(', 'I/O, environment or randomness'),
         (r'\bstatic\b(?!\s+(inline\b|constexpr\b|const\b))(?=[^;{]*[;=]\s*$|[^(]*$)', 'static variable (state outside Q)')]
for i, l in enumerate(lines, 1):
    s = l.strip()
    if s.startswith('// >>>'): inside = True; continue
    if s.startswith('// <<<'): inside = False; continue
    if not inside or s.startswith('//'): continue
    code = re.sub(r'//.*', '', l)
    for rx, why in rules:
        if re.search(rx, code): bad.append('%s.h:%d: %s: %s' % (N, i, why, s[:100]))
for b in bad[:30]: print(b)
print('%s lint: %d problems, %d failing' % (N, len(bad), 1 if bad else 0)); sys.exit(1 if bad else 0)
