#!/usr/bin/env python3
"""survey_all.py OUTDIR DUMP... — run rt/survey (built in $GC_BUILD_DIR/ported)
over each dump with every game function as a zero-arg root; writes
OUTDIR/<sha12>.tsv per dump + OUTDIR/index.json {sha12: path}. Keeps ok=0
roots (discover.py drops them)."""
import concurrent.futures, gzip, hashlib, json, os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../../../..'))
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gcb-cov1')), 'ported')
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
table = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
addrs = os.path.join(out, 'addrs.txt')
open(addrs, 'w').write('\n'.join('%08X' % v['addr'] for v in table.values()) + '\n')
budget = os.environ.get('SURVEY_BUDGET', '3000000')
def key(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    if len(d) != 0x800000: return None
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d); b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]; d = bytes(b)
    return hashlib.sha256(d).hexdigest()[:12]
idx_p = os.path.join(out, 'index.json')
idx = json.load(open(idx_p)) if os.path.exists(idx_p) else {}
todo = []
for p in sys.argv[2:]:
    k = key(p)
    if not k: continue
    if k in idx and os.path.exists(os.path.join(out, k + '.tsv')): continue
    idx[k] = p; todo.append((k, p))
def run(kp):
    k, p = kp
    r = subprocess.run([os.path.join(B, 'survey'), p, addrs, budget], capture_output=True, text=True)
    open(os.path.join(out, k + '.tsv'), 'w').write(r.stdout)
    return k, p
with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
    for k, p in ex.map(run, todo): print('surveyed', k, p, flush=True)
json.dump(idx, open(idx_p, 'w'), indent=1)
