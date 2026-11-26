#!/usr/bin/env python3
"""tools/native/record_calls.py -- record calls of the ported functions over the 22 G-ram sessions, for tools/native/diffcheck.

  tools/native/record_calls.py [--fn NAME_OR_ADDR,...] [--sets modes,playthru,pak] [--only a,b] [-j N]
                               [--max N] [--words N] [--out DIR] [--build DIR] [--tree DIR] [--fresh]

Builds the headless runner with PP_CALLREC=1 (game/runtime/pp_registry.c: the per-call recorder) in its own build
directory, plays the sessions of tools/refactor/gram.py (the modes scripts, the playthrough scripts, the Controller Pak
scripts: 22 sessions) and writes <out>/<session>/<ROM addr>.dcc, one file per function per session. Recordings come
from running the game on the extracted resources, so they derive from the ROM: they never go in the repository.

  --fn      only these functions (names or ROM addresses). Without it every ported function is recorded.
  --max     calls recorded per function per session: the first three, then at powers of two (default 16)
  --words   a call that touches more than this many 32-bit words is dropped (default 65536)
  --out     default $DC_CASES, else $TMPDIR/native-cases
  --build   default $DC_BUILD/rec, else $TMPDIR/native-diffcheck-build/rec
  --fresh   delete the session directories first (a recording is appended otherwise)
  --tree    the tree to record from. Default: the REFERENCE tree, the one diffcheck --perturb uses (--ref-rev REV, default the merge base of
            HEAD and main, exported into <build>/ref-<rev> with the recorder commits applied; tools/native/dc.py ref_tree). The recorded callee
            log is the registry calls of the original code: the switched tree makes its calls directly and logs none. A tree whose code
            already carries the recorder can be named (game, a path).
A function the game never calls in any session has no file: diffcheck says so (NOCASES).
"""
import argparse, concurrent.futures as cf, os, re, shutil, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/refactor'))
import gram  # noqa: E402

TMP = os.environ.get('TMPDIR', '/tmp').rstrip('/')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--fn'); ap.add_argument('--sets', default='modes,playthru,pak'); ap.add_argument('--only')
    ap.add_argument('-j', type=int, default=5); ap.add_argument('--max', type=int, default=16)
    ap.add_argument('--words', type=int, default=65536)
    ap.add_argument('--out', default=os.environ.get('DC_CASES') or os.path.join(TMP, 'native-cases'))
    ap.add_argument('--build', default=os.path.join(os.environ.get('DC_BUILD') or os.path.join(TMP, 'native-diffcheck-build'), 'rec'))
    ap.add_argument('--tree', default=None); ap.add_argument('--ref-rev'); ap.add_argument('--fresh', action='store_true')
    a = ap.parse_args()
    sys.path.insert(0, HERE)
    import dc
    if a.tree:
        tree = os.path.realpath(a.tree if os.path.isabs(a.tree) else os.path.join(ROOT, a.tree))
    else:
        tree = dc.ref_tree(argparse.Namespace(ref_tree=None, ref_rev=a.ref_rev, build=os.path.dirname(os.path.abspath(a.build))))
    fns = ''
    if a.fn:
        idx = dc.Index(dc.tree_path(None))        # names and addresses: the switched tree's manifest, the level table
        addrs = []
        for s in a.fn.split(','):
            try:
                addrs += [t.addr for t in dc.resolve(idx, s)]
            except dc.NoSource:
                # a hand port of a built-in table (boot_adapters.c, hand_adapters.c): the recorder works on the address;
                # only diffcheck needs a source for it
                if not re.fullmatch(r'(0x)?[0-9A-Fa-f]{8}', s):
                    raise
                addrs.append(int(s, 16))
        fns = ','.join('%08X' % x for x in addrs)
    out = os.path.abspath(a.out)
    build = os.path.abspath(a.build)
    os.makedirs(build, exist_ok=True)
    env = dict(os.environ, PP_CALLREC='1', GC_TREE=tree, GC_BUILD_DIR=build)
    # the runner is built by the script of the tree's own repo root when it has one (the reference tree: its stand-in root carries the reference
    # revision's tools/playable/run and run.c, whose source list names the files that tree has), else by this checkout's
    run = os.path.join(os.path.dirname(tree), 'tools/playable/run')
    if not os.path.isfile(run):
        run = os.path.join(ROOT, 'tools/playable/run')
    r = subprocess.run([run, '--build-only'], capture_output=True, text=True, env=env)
    if r.returncode:
        sys.exit('record_calls: runner build failed\n' + (r.stdout + r.stderr)[-3000:])
    binp = r.stdout.strip().splitlines()[-1]
    res = gram.resources(build)
    sess = gram.sessions(a.sets.split(','))
    if a.only:
        want = set(a.only.split(','))
        sess = [s for s in sess if s[1] in want]
    os.makedirs(out, exist_ok=True)

    def one(s):
        kind, name, args = s
        d = os.path.join(out, name)
        if a.fresh and os.path.isdir(d):
            shutil.rmtree(d)
        os.makedirs(d, exist_ok=True)
        if os.path.exists(os.path.join(d, 'drops.tsv')):
            os.unlink(os.path.join(d, 'drops.tsv'))
        e = dict(os.environ, PP_STUB_QUIET='1', PP_CALLREC_DIR=d, PP_CALLREC_MAX=str(a.max), PP_CALLREC_WORDS=str(a.words))
        if fns:
            e['PP_CALLREC_FN'] = fns
        cmd = [binp, '--resources', res, '--other', os.path.join(gram.PLAY, 'other_lanes.txt')] + list(args) + ['--timeout', '1800']
        t0 = time.time()
        with open(os.path.join(d, 'run.log'), 'w') as lo, open(os.path.join(d, 'run.err'), 'w') as le:
            p = subprocess.run(cmd, stdout=lo, stderr=le, env=e)
        end = ''
        for l in open(os.path.join(d, 'run.log')):
            if l.startswith(('SUMMARY', 'DIED', 'TIMEOUT')):
                end = l.split()[0]
        stats = ''
        for l in open(os.path.join(d, 'run.err')):
            if l.startswith('PP_CALLREC:'):
                stats = l.strip()[11:]
        dp = os.path.join(d, 'drops.tsv')       # the calls the recorder dropped (pp_registry.c: function, reason), one line each
        if os.path.exists(dp):
            import collections
            cnt = collections.Counter(tuple(l.split()[:2]) for l in open(dp) if l.strip())
            stats = (stats + ' ' if stats else '') + 'dropped %d calls: %s' % (sum(cnt.values()), ', '.join('%s %s x%d' % (a, r, n) for (a, r), n in cnt.most_common(12)))
        return name, p.returncode, end, stats, time.time() - t0, len([f for f in os.listdir(d) if f.endswith('.dcc')])

    bad = 0
    with cf.ThreadPoolExecutor(a.j) as ex:
        for name, rc, end, stats, dt, nf in ex.map(one, sess):
            print('%-16s rc %d %-8s %4d functions %5.0fs  %s' % (name, rc, end or 'end?', nf, dt, stats), flush=True)
            bad += rc != 0
    tot = sum(1 for _ in {f for dp, dn, fn in os.walk(out) for f in fn if f.endswith('.dcc')})
    sz = sum(os.path.getsize(os.path.join(dp, f)) for dp, dn, fn in os.walk(out) for f in fn if f.endswith('.dcc'))
    print('recorded %d functions in %s (%.1f MB)' % (tot, out, sz / 1e6))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
