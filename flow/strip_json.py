#!/usr/bin/env python3
# strip_json.py IN.json OUT.json: drop every module's "netnames" section from a yosys write_json file, streaming (constant
# memory). The partitioner / contract tools do not read netnames; they are most of the file.
import sys
skip = False
with open(sys.argv[1]) as f, open(sys.argv[2], 'w') as o:
    prev = None
    for l in f:
        if not skip and l.startswith('      "netnames": {'):
            skip = True
            if prev is not None and prev.rstrip().endswith(','): prev = prev.rstrip()[:-1] + '\n'   # (netnames is the last key)
            continue
        if skip:
            if l.startswith('      }'): skip = False
            continue
        if prev is not None: o.write(prev)
        prev = l
    if prev is not None: o.write(prev)
