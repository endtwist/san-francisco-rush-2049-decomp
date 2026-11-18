#!/bin/bash
# tools/refactor/record_access.sh -- the memory-access recorder over every G-ram session.
#   tools/refactor/record_access.sh [-j N] [--only a,b] [--out FILE]
# Builds the recording runner (PP_TRACE=1: game/runtime/pp_rt.h logs every pp_ld_* / pp_st_*, aggregated per
# running port in pp_registry.c), plays the 22 G-ram sessions (tools/refactor/gram.py's list) with it, and merges
# the per-session TSVs into tools/refactor/data/access_trace.tsv:
#   fn  addr  width  type  rw  count  sessions
# fn = ROM address of the running port (0 = outside any port), addr = RDRAM address (0xFFFFFFFF = shadow stack),
# type u/s/f, rw R/W. The v2 recorder (per source site: file:line:col, function, base addresses, heap allocation)
# is merged by site_trace.py into data/site_trace_raw.tsv.gz; python3 tools/refactor/site_trace.py joins it with the scan. Work dir: $TMPDIR/record-access (runner build, per-session TSVs and logs).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
exec python3 - "$HERE" "$@" <<'PY'
import argparse, concurrent.futures as cf, collections, os, sys, subprocess, time
here = sys.argv[1]; sys.argv = sys.argv[:1] + sys.argv[2:]
sys.path.insert(0, here)
import gram
ap = argparse.ArgumentParser()
ap.add_argument('-j', type=int, default=5)
ap.add_argument('--only')
ap.add_argument('--sets', default='modes,playthru,pak')
ap.add_argument('--out', default=os.path.join(here, 'data/access_trace.tsv'))
ap.add_argument('--work', default=os.path.join(os.environ.get('TMPDIR', '/tmp'), 'record-access'))
a = ap.parse_args()
work = os.path.abspath(a.work); os.makedirs(work, exist_ok=True)
os.environ['PP_TRACE'] = '1'
binp = gram.build_runner(os.path.join(gram.ROOT, 'game'), os.path.join(work, 'build'), os.path.join(work, 'build.log'))
res = gram.resources(work)
sess = gram.sessions(a.sets.split(','))
if a.only:
    want = set(a.only.split(',')); sess = [s for s in sess if s[1] in want]
out = os.path.join(work, 'out'); os.makedirs(out, exist_ok=True)
# PP_TRACE_OUT is per process: run sessions as separate processes with their own env
def one_env(s):
    kind, name, args = s
    p = os.path.join(out, name); t = p + '.trace.tsv'
    if os.path.exists(t): os.remove(t)
    env = dict(os.environ, PP_STUB_QUIET='1', PP_TRACE_OUT=t, PP_TRACE_SITE_OUT=p + '.site.tsv')
    cmd = [binp, '--resources', res, '--other', os.path.join(gram.PLAY, 'other_lanes.txt')] + list(args) + ['--timeout', '1800']
    ts = time.time()
    with open(p + '.log', 'w') as lo, open(p + '.err', 'w') as le:
        r = subprocess.run(cmd, stdout=lo, stderr=le, env=env)
    end = ''
    for l in open(p + '.log'):
        if l.startswith(('SUMMARY', 'DIED', 'TIMEOUT')): end = l.split()[0]
    return name, r.returncode, end, os.path.exists(t), time.time() - ts
agg = collections.defaultdict(lambda: [0, 0]); bad = 0
with cf.ThreadPoolExecutor(a.j) as ex:
    for name, rc, end, ok, dt in ex.map(one_env, sess):
        print('%-16s rc %d %-8s trace %s %.0fs' % (name, rc, end or 'end?', 'ok' if ok else 'MISSING', dt), flush=True)
        if not ok: bad += 1; continue
        for l in list(open(os.path.join(out, name + '.trace.tsv')))[1:]:
            f = l.rstrip('\n').split('\t'); k = tuple(f[:5]); agg[k][0] += int(f[5]); agg[k][1] += 1
os.makedirs(os.path.dirname(a.out), exist_ok=True)
with open(a.out, 'w') as o:
    o.write('fn\taddr\twidth\ttype\trw\tcount\tsessions\n')
    for k in sorted(agg, key=lambda k: (int(k[0], 16), int(k[1], 16), int(k[2]), k[3], k[4])):
        o.write('\t'.join(k) + '\t%d\t%d\n' % tuple(agg[k]))
if not a.only:
    import site_trace
    site_trace.merge([os.path.join(out, s[1] + '.site.tsv') for s in sess], os.path.join(here, 'data/site_trace_raw.tsv.gz'))
print('record_access: %d sessions, %d missing, %d unique rows -> %s (%d bytes)' % (len(sess), bad, len(agg), a.out, os.path.getsize(a.out)))
sys.exit(1 if bad else 0)
PY
