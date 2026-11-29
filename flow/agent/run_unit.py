#!/usr/bin/env python3
"""Run one rtl2model unit task with mini-SWE-agent (v2) on an OpenAI-compatible endpoint; the trajectory (every response
with its usage) goes to OUT.json. usage: run_unit.py NAME TASK_FILE OUT.json [--model M] [--steps N] [--wall S]"""
import argparse, os, sys, time, json, yaml
from pathlib import Path
from minisweagent import package_dir
from minisweagent.agents.default import DefaultAgent
from minisweagent.environments.local import LocalEnvironment
from minisweagent.models.litellm_model import LitellmModel
ap = argparse.ArgumentParser(); ap.add_argument('name'); ap.add_argument('task'); ap.add_argument('out')
ap.add_argument('--model', required=True)   # model id at the OpenAI-compatible endpoint LLM_API_BASE
ap.add_argument('--steps', type=int, default=250); ap.add_argument('--wall', type=int, default=3600)
ap.add_argument('--workflow', default=None)
ap.add_argument('--cwd', default=str(Path(__file__).resolve().parent / 'ws'))
a = ap.parse_args()
cfg = yaml.safe_load((package_dir / 'config' / 'mini.yaml').read_text())
agent_cfg = {k: v for k, v in cfg['agent'].items() if k in ('system_template', 'instance_template')}
if a.workflow:   # replace mini's SWE-bench workflow (reproduce an issue, fix it) with the task's own one
    t = agent_cfg['instance_template']; i = t.index('## Recommended Workflow'); j = t.index('## Command Execution Rules')
    agent_cfg['instance_template'] = t[:i] + Path(a.workflow).read_text() + '\n' + t[j:]
model = LitellmModel(model_name='openai/' + a.model, cost_tracking='ignore_errors',
                     observation_template=cfg['model']['observation_template'], format_error_template=cfg['model']['format_error_template'],
                     model_kwargs={'api_base': os.environ['LLM_API_BASE'], 'api_key': os.environ['API_KEY'],
                                   'max_tokens': int(os.environ.get('MAXTOK', '16384')), 'drop_params': True, 'timeout': 300, 'num_retries': 3})
env = LocalEnvironment(cwd=a.cwd, timeout=1500, env=cfg['environment']['env'])
agent = DefaultAgent(model, env, **agent_cfg, step_limit=a.steps, cost_limit=0, wall_time_limit_seconds=a.wall, output_path=Path(a.out))
t0 = time.time()
try:
    res = agent.run(Path(a.task).read_text())
except Exception as e:
    res = {'exit_status': type(e).__name__, 'error': str(e)}
print(json.dumps({'name': a.name, 'wall_s': round(time.time() - t0, 1), 'exit': res.get('exit_status'), 'calls': agent.n_calls}))
