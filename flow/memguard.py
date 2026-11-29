#!/usr/bin/env python3
# memguard.py GB CMD...: run CMD (own process group), kill it if the group's RSS exceeds GB; prints peak GB and seconds to stderr
import os, signal, subprocess, sys, time
lim = float(sys.argv[1]); t0 = time.time(); peak = 0.0; why = ''
p = subprocess.Popen(sys.argv[2:], start_new_session=True)
while p.poll() is None:
    time.sleep(2)
    r = subprocess.run(['ps', '-A', '-o', 'pgid=,rss='], capture_output=True, text=True).stdout.split('\n')
    g = sum(int(l.split()[1]) for l in r if l.strip() and int(l.split()[0]) == p.pid) / 2**20; peak = max(peak, g)
    if g > lim: why = 'MEMGUARD: killed above %.0f GB' % lim; os.killpg(p.pid, signal.SIGKILL); p.wait(); break
print('%s peak %.1f GB, %.0f s' % (why or 'memguard: ok', peak, time.time() - t0), file=sys.stderr)
sys.exit(p.returncode if not why else 137)
