#!/usr/bin/env python3
"""sandbox-exec profile for one agent: it may read only its own workspace, the agent runtime and the extra paths given
(e.g. recorded RTL traces); the rest of the repository (models, docs, other workspaces, git) and ~/.claude are
unreadable. Directory entries of the workspace's ancestors are readable (path resolution) but not their files.
usage: sandbox_profile.py WORKSPACE RUNDIR [EXTRA_READABLE_DIR...] > profile.sb"""
import sys, os
P = os.path.dirname(os.path.abspath(__file__)); R = os.environ.get('SANDBOX_ROOT', os.path.dirname(os.path.dirname(P)))   # the repository: unreadable except the paths below
ws, rd, extra = sys.argv[1], sys.argv[2], sys.argv[3:]
anc = set()
for p in [ws, rd] + extra:
    p = os.path.dirname(p)
    while p.startswith(R) and p != R: anc.add(p); p = os.path.dirname(p)
anc.add(R)
print('(version 1)\n(allow default)')
print('(deny file-read-data (subpath "%s") (subpath "%s") (subpath "/private/tmp"))' % (R, os.path.expanduser('~/.claude')))   # /tmp: other runs' scratch files
print('(allow file-read-data %s)' % ' '.join('(literal "%s")' % a for a in sorted(anc)))   # directories only (path resolution)
print('(allow file-read-data %s %s)' % (' '.join('(subpath "%s")' % d for d in [ws, rd, P + '/venv'] + extra),
      ' '.join('(literal "%s")' % f for f in [P + '/run_unit.py', P + '/workflow_unit.md', P + '/workflow_module.md', P + '/workflow_skeleton.md', P + '/workflow_skeleton2.md', P + '/workflow_unc2.md', P + '/workflow_fix.md', P + '/workflow_v3.md', P + '/workflow_cov.md', P + '/workflow_lean.md'])))
