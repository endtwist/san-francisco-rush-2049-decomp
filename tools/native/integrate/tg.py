#!/usr/bin/env python3
"""run the seed specs (TEMPLATE + seeds) of tools/native/targeted through seed_cases.py; prints function addresses that got seeds."""
import concurrent.futures as cf, glob, os, re, subprocess, sys, importlib.util

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
CASES = '/tmp/native-r4-int/w/cases'
REF = '/tmp/native-r4-int/w/ref/game'
fn = {}
fnfile = {}
for l in open('/tmp/native-r4-int/w/fnlist.tsv'):
    p = l.rstrip('\n').split('\t')
    if len(p) >= 3:
        fn[p[0]] = int(p[1], 16)
        fnfile[p[2]] = (int(p[1], 16),)
specs = sorted(glob.glob(ROOT + '/tools/native/targeted/*.py') + glob.glob(ROOT + '/tools/native/targeted/*/*.py'))
jobs = []
for f in specs:
    b = os.path.basename(f)
    if b in ('dcc_lib.py', 'synth.py', 'synth_lib.py', 'seed_cases.py', '_nodes.py') or 'main' in open(f).read() and '__main__' in open(f).read():
        continue
    src = open(f).read()
    if 'def seeds(' not in src:
        continue
    m = re.search(r"^TEMPLATE\s*=\s*\{\s*'addr':\s*(0x[0-9A-Fa-f]+)", src, re.M)
    addr = int(m.group(1), 16) if m else None
    if addr is None:
        n = re.sub(r'^(r2_[Bb]\d+_|u4r2_|u5r2/|u6_|r2u6_)', '', b[:-3])
        addr = fn.get(n)
    if addr is None:
        print('SKIP (no function)', f)
        continue
    if any(x in b for x in ('AnimateDot', 'AnimateTach', 'AnimateRadar', 'AnimateWrongWay')):
        print('SKIP (60k seeds; the recorded cases run)', f)
        continue
    srcf = [x for x in fnfile if fnfile[x][0] == addr]
    dctree = False
    if srcf:
        hd = open(ROOT + '/' + srcf[0], errors='replace').read(6000)
        hd += ''.join(l for l in open(ROOT + '/tools/native/dc_headers.tsv') if l.startswith(srcf[0] + '\t'))     # the directives live in the sidecar
        dctree = 'dc-inline' in hd or 'dc-direct' in hd
    if '--dconly' in sys.argv and not dctree:
        continue
    if '--dconly' not in sys.argv and os.path.exists('%s/targeted/%08X.dcc' % (CASES, addr)) and os.path.getsize('%s/targeted/%08X.dcc' % (CASES, addr)) > 0 and '--redo' not in sys.argv:
        continue
    jobs.append((f, addr, dctree))


def run(j, merge=False):
    f, addr, dctree = j
    r = subprocess.run([sys.executable, ROOT + '/tools/native/targeted/seed_cases.py', '--cases', CASES, '--ref-tree', REF, '--fn', '0x%08X' % addr, '--spec', f]
                       + (['--dc-tree', 'game'] if dctree else []) + (['--merge'] if merge else []),
                       capture_output=True, text=True, cwd=ROOT)
    return f, addr, r.returncode, (r.stdout + r.stderr).strip().splitlines()[-1:] or ['']


def run_group(group):
    """the specs of one function (two lanes may each have written one, e.g. r5_controls.py and r5_U12_controls.py): one after the other, the first replaces
    targeted/<ADDR>.dcc and every later one adds its cases to it (seed_cases.py --merge), so no spec overwrites another and no two runs write the file at once"""
    return [run(j, merge=i > 0) for i, j in enumerate(group)]


groups = {}
for j in jobs:
    groups.setdefault(j[1], []).append(j)
with cf.ThreadPoolExecutor(2) as ex:
    for res in ex.map(run_group, groups.values()):
        for f, addr, rc, t in res:
            print('%-50s 0x%08X rc=%d %s' % (f.split('targeted/')[1], addr, rc, t[0][:200]), flush=True)
