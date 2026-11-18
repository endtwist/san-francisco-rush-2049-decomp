#!/usr/bin/env python3
"""tools/loaders/run_sessions.py -- the native-loader acceptance run over the 22 gate sessions.

Builds the capture runner (tools/loaders/build_runner.sh, GC_BUILD_DIR required), plays the same sessions
as tools/refactor/gram.py (modes, playthrough, Controller Pak scripts) and collects the NLRES lines the hook
prints: for every resource the game loaded, whether the native loader's serialized result equals the bytes the
game's loader left in RDRAM. Prints the per-format and per-resource coverage table.

  tools/loaders/run_sessions.py [--only a,b] [--sets modes,playthru,pak] [-j N] [--work DIR] [--summary-only]

Exit 0 iff every load of every session verified.
"""
import argparse, collections, concurrent.futures as cf, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/refactor'))
import gram  # noqa: E402


def build():
    r = subprocess.run([os.path.join(HERE, 'build_runner.sh')], capture_output=True, text=True)
    if r.returncode:
        sys.exit('build failed:\n' + r.stderr[-3000:])
    return r.stdout.strip().splitlines()[-1]


def run_one(binp, res, work, item):
    kind, name, args = item
    out = os.path.join(work, name)
    env = dict(os.environ, PP_STUB_QUIET='1', NL_SESSION=name, NL_LOG=out + '.nl')
    for k in ('BOOT_PFS_TRACE', 'PLAYTHRU_TRACE'):
        env.pop(k, None)
    cmd = [binp, '--resources', res, '--other', os.path.join(gram.PLAY, 'other_lanes.txt')] + list(args) + ['--timeout', '1800']
    with open(out + '.log', 'w') as lo, open(out + '.err', 'w') as le:
        r = subprocess.run(cmd, stdout=lo, stderr=le, env=env)
    end = ''
    for l in open(out + '.log'):
        if l.startswith(('SUMMARY', 'DIED', 'TIMEOUT')):
            end = l.split()[0]
    return name, r.returncode, end


def parse(path):
    rows = []
    try:
        for l in open(path):
            if not l.startswith('NLRES '):
                continue
            t = l.rstrip('\n').split(' ', 11)
            # NLRES session id slot base size f3= f5= flags= mirror= format result detail
            rows.append(dict(session=t[1], id=int(t[2]), slot=int(t[3]), base=t[4], size=t[5], fmt=t[10],
                             ok=t[11].startswith('OK'), detail=t[11][3:] if t[11].startswith('OK') else t[11][5:],
                             raw=l))
    except OSError:
        pass
    return rows


def parse2(path):
    rows = []
    try:
        for l in open(path):
            if l.startswith('NLSTAGE2 '):
                t = l.rstrip('\n').split(' ', 3)
                ok = ' OK' in l and ' FAIL' not in l
                rows.append(dict(session=t[1], what=t[2], ok=ok, line=l.rstrip('\n')))
    except OSError:
        pass
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--only')
    ap.add_argument('--sets', default='modes,playthru,pak')
    ap.add_argument('-j', type=int, default=5)
    ap.add_argument('--work', default=os.path.join(os.environ.get('TMPDIR', '/tmp'), 'nlrun'))
    ap.add_argument('--summary-only', action='store_true', help='do not run, read the logs in --work')
    a = ap.parse_args()
    os.makedirs(a.work, exist_ok=True)
    items = gram.sessions(set(a.sets.split(',')))
    if a.only:
        want = set(a.only.split(','))
        items = [i for i in items if i[1] in want]
    if not a.summary_only:
        binp = build()
        res = gram.resources(a.work)
        with cf.ThreadPoolExecutor(a.j) as ex:
            for name, rc, end in ex.map(lambda i: run_one(binp, res, a.work, i), items):
                print('session %-14s rc=%d %s' % (name, rc, end), flush=True)
    rows = []
    for _, name, _ in items:
        rows += parse(os.path.join(a.work, name + '.nl'))
    summarize(rows)
    rows2 = []
    for _, name, _ in items:
        rows2 += parse2(os.path.join(a.work, name + '.nl'))
    summarize2(rows2)
    bad = [r for r in rows if not r['ok']] + [r for r in rows2 if not r['ok']]
    sys.exit(1 if bad or not rows else 0)


def summarize2(rows):
    by = collections.OrderedDict()
    for r in rows:
        by.setdefault(r['what'], []).append(r)
    print()
    print('%-18s %6s %6s %6s  %s' % ('second stage', 'checks', 'ok', 'fail', 'first failure'))
    for k, rs in by.items():
        ok = sum(1 for r in rs if r['ok'])
        first = next((r for r in rs if not r['ok']), None)
        print('%-18s %6d %6d %6d  %s' % (k, len(rs), ok, len(rs) - ok, first['line'][9:150] if first else ''))


def summarize(rows):
    by_id = collections.OrderedDict()
    for r in sorted(rows, key=lambda r: r['id']):
        by_id.setdefault(r['id'], []).append(r)
    print()
    print('%-4s %-12s %6s %6s %6s  %s' % ('id', 'format', 'loads', 'ok', 'fail', 'sessions / first failure'))
    byfmt = collections.defaultdict(lambda: [0, 0, 0, set()])
    for i, rs in by_id.items():
        ok = sum(1 for r in rs if r['ok'])
        fl = len(rs) - ok
        sess = sorted({r['session'] for r in rs})
        first = next((r for r in rs if not r['ok']), None)
        print('%-4d %-12s %6d %6d %6d  %s%s' % (i, rs[0]['fmt'], len(rs), ok, fl, ','.join(sess) if len(sess) < 4 else '%d sessions' % len(sess),
                                              ('   FIRST FAIL ' + first['session'] + ': ' + first['detail']) if first else ''))
        f = byfmt[rs[0]['fmt']]
        f[0] += len(rs); f[1] += ok; f[2] += 1; f[3].add(i)
    print()
    print('%-12s %6s %6s %9s' % ('format', 'loads', 'ok', 'resources'))
    for k, (n, ok, _, ids) in sorted(byfmt.items()):
        print('%-12s %6d %6d %9d' % (k, n, ok, len(ids)))
    print('total loads %d, verified %d, failed %d, distinct resources %d' % (len(rows), sum(1 for r in rows if r['ok']),
                                                                             sum(1 for r in rows if not r['ok']), len(by_id)))


if __name__ == '__main__':
    main()
