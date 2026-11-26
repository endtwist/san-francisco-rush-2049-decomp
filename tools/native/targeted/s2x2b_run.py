#!/usr/bin/env python3
"""s2x2b_run.py SPEC.py OUT.dcc REF_TREE BUILD TMP -- runs seed_cases.py for a spec whose seeds are reference images (s2x2b_lib), one image per run
(S2X2B_IMAGE=k, --merge after the first), so only one image's words are in memory at a time. The spec lists its images in IMAGES and selects with
s2x2b_lib.selected(IMAGES). DC_PERTURB_NOMERGE=1: the records keep the words the reference touched, not the whole image."""
import importlib.util
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
spec_path, out, ref, build, tmp = sys.argv[1:6]
s = importlib.util.spec_from_file_location('spec', spec_path)
m = importlib.util.module_from_spec(s)
s.loader.exec_module(m)
addr = m.TEMPLATE['addr']
n = len(m.IMAGES)
for f in (out, out + '.regen.tsv'):
    if os.path.exists(f):
        os.unlink(f)
tot = 0
for k in range(n):
    env = dict(os.environ, S2X2B_IMAGE=str(k), DC_PERTURB_NOMERGE='1', SEED_CASES_QUIET='1')
    cmd = [sys.executable, os.path.join(HERE, 'seed_cases.py'), '--cases', os.path.dirname(os.path.dirname(os.path.abspath(out))), '--ref-tree', ref,
           '--dc-tree', 'game', '--fn', '0x%08X' % addr, '--spec', spec_path, '--out', out, '--build', build, '--tmp', tmp, '-t', '10']
    if k and os.path.exists(out):
        cmd.append('--merge')
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    last = [l for l in (r.stdout + r.stderr).splitlines() if l.startswith('seed_cases:') or l.startswith('  REFREAL')]
    print('%2d/%d %s rc=%d %s' % (k + 1, n, str(m.IMAGES[k]).split('dumps/')[-1], r.returncode, ' | '.join(x.strip()[:220] for x in last)), flush=True)
