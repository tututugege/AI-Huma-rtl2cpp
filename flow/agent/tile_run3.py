#!/usr/bin/env python3
"""Sealed tile run (v3 workspace, copied from tile_run.py 2026-11-25): one model, agents under sandbox-exec (sandbox_profile.py; readable: the workspace and the recorded
RTL traces), N in parallel, largest task first. After each agent an independent check (the task's checks, run here,
outside the sandbox); on failure one fix round with the failing output.
usage: tile_run.py MODEL WORKSPACE RUNDIR [N]   (tasks: RUNDIR/tasks.json) -> RUNDIR/results.jsonl, progress.txt"""
import json, os, subprocess, sys, time, threading, queue
from pathlib import Path
P = Path(__file__).resolve().parent; R = P.parents[1]
model, ws, rd = sys.argv[1], Path(sys.argv[2]).resolve(), Path(sys.argv[3]).resolve(); N = int(sys.argv[4]) if len(sys.argv) > 4 else 10
TR = [os.environ['DUMPS']]   # the unit dumps (recorded from the full RTL, flow/dump_units.sh)
sb = rd / 'sandbox.sb'; sb.write_text(subprocess.run([sys.executable, str(P / 'sandbox_profile.py'), str(ws), str(rd)] + TR, capture_output=True, text=True).stdout)
tasks = json.load(open(rd / 'tasks.json'))
done = {json.loads(l)['name'] for l in open(rd / 'results.jsonl')} if (rd / 'results.jsonl').exists() else set()
env = dict(os.environ, MAXTOK='65536'); lock = threading.Lock()
def log(m):
    with lock, open(rd / 'progress.txt', 'a') as f: f.write(time.strftime('%H:%M:%S ') + m + '\n')
def agent(name, text, wall):
    tf = rd / (name + '.task.txt'); tf.write_text(text); t0 = time.time()
    r = subprocess.run(['sandbox-exec', '-f', str(sb), str(P / 'venv/bin/python'), str(P / 'run_unit.py'), name, str(tf), str(rd / (name + '.json')),
                        '--model', model, '--steps', '250', '--wall', str(wall), '--workflow', str(P / os.environ.get('WORKFLOW', 'workflow_v3.md')), '--cwd', str(ws)],
                       env=env, capture_output=True, text=True)
    try: info = json.loads((r.stdout.strip().splitlines() or ['{}'])[-1])
    except Exception: info = {'exit': 'crash', 'tail': (r.stdout + r.stderr)[-500:]}
    info['wall_s'] = round(time.time() - t0); return info
def check(t):
    outs = []; ok = True
    for c in t['checks']:
        r = subprocess.run(['bash', '-c', c], cwd=ws, capture_output=True, text=True, timeout=3600)
        tail = '\n'.join((r.stdout + r.stderr).strip().splitlines()[-8:]); outs.append('$ ' + c + '\n' + tail)
        last = (r.stdout.strip().splitlines() or [''])[-1]
        if 'BUILD FAIL' in r.stdout + r.stderr or not last.endswith(' 0 failing') and ' 0 failing' not in last: ok = False
    return ok, '\n'.join(outs)
def work():
    while True:
        try: t = q.get_nowait()
        except queue.Empty: return
        log('start ' + t['name']); t0 = time.time()
        a1 = agent(t['name'], t['text'], 3600); ok, out = check(t); rec = {'name': t['name'], 'types': t['types'], 'agent1': a1, 'check1_ok': ok}
        if not ok:
            log('fix   ' + t['name'])
            a2 = agent(t['name'] + '_fix', t['text'] + '\n\nAn earlier attempt left your files in place, but the independent check fails:\n' + out[-3500:] +
                       '\nFix the models (do not start over unless needed) and rerun the checks until every one reports 0 failing.', 1800)
            ok, out = check(t); rec['agent2'] = a2
        rec.update(ok=ok, total_s=round(time.time() - t0), check_out=out[-2000:])
        with lock, open(rd / 'results.jsonl', 'a') as f: f.write(json.dumps(rec) + '\n')
        log('end   %s ok=%s %ds' % (t['name'], ok, rec['total_s']))
q = queue.Queue()
for t in sorted([t for t in tasks if t['name'] not in done], key=lambda t: -t['rtl_lines']): q.put(t)
log('run %s: %d tasks, %d workers' % (model, q.qsize(), N)); (rd / 'start.txt').write_text(str(int(time.time())))
th = [threading.Thread(target=work) for _ in range(N)]
for x in th: x.start()
for x in th: x.join()
(rd / 'end.txt').write_text(str(int(time.time()))); log('all done')
