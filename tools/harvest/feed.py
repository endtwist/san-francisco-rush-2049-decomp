#!/usr/bin/env python3
"""feed.py — turn a shard's entry captures into gating oracle cases (docs/080).

  feed.py --shard NAME [--names a,b] [--runs r1,r2] [--keep K] [--jobs J] [--prune]

Input: dumps/harvest10/NAME/<session>/cap/manifest.tsv (capture.py) and the shard's
function table tools/harvest/shards/NAME.tsv (oracle part per function).
Per function, each capture becomes a candidate `entry` line
    entry FN ${ROOT}/dumps/harvest10/NAME/<s>/cap/FN_k.bin.gz ${ROOT}/.../FN_k.regs [args=MAP] [ignore=POKES]
judged by the part's own oracle, built in $GC_BUILD_DIR by the part's test.sh:
    wave1        $GCB/ported/oracle  (-a ipa_maps -A capture_maps: the -A map gives IPA args)
    wave2/<b>    $GCB/wave2-<b>/*/evidence/oracle with the batch's evidence opts.txt; args=
                 copied from the function's existing entry/capture lines (as newcaps.py does)
Baseline = the function's existing gating lines (the build's cases_all.txt). A candidate is
KEPT only if the ROM runs cleanly, the port agrees (every hit), and it adds evidence the
baseline (cases_all.txt + the shard's own earlier lines) lacks: ROM-written compared bytes (when none yet, or with new branch outcomes),
a new ROM branch outcome, a return value not seen before (pure functions: docs/080), or a
second dump; greedy, up to --keep (default 4) per function.
C != ROM is a FINDING: written to dumps/harvest10/NAME/findings.txt (never to a gating file)
for diagnosis; a port is fixed only through its overrides/ dir, with the ROM evidence.
Poked bytes (manifest `pokes`) are preconditions: ignore=ADDR:LEN on the line, so they
are never compared nor counted as written.
Output (one file per shard and part, no two shards share a file; gating, auto-globbed):
    game/tests/oracle/test/cases_gate_harvest_NAME.txt
    game/tests/oracle_<b>/test/cases_gate_harvest_NAME.txt
--prune deletes captures that no kept line and no finding uses (disk)."""
import argparse, glob, os, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
from worklist import read_tsv  # noqa: E402
import discrim  # noqa: E402

GCB = discrim.GCB
FNINFO = os.path.join(ROOT, 'tools/port/data/fninfo.tsv')


def part_env(part):
    """(oracle exe, opts, cases_all.txt, env, output case file dir)"""
    if part == 'wave1':
        B = os.path.join(GCB, 'ported')
        opts = ['-a', os.path.join(ROOT, 'game/tests/oracle/test/ipa_maps.txt'),
                '-A', os.path.join(ROOT, 'game/tests/oracle/test/capture_maps.txt'), '-z', FNINFO, '-q']
        return os.path.join(B, 'oracle'), opts, os.path.join(B, 'cases_all.txt'), {}, os.path.join(ROOT, 'game/tests/oracle/test')
    b = part.split('/')[1]
    ev = glob.glob(os.path.join(GCB, 'wave2-%s' % b, '*', 'evidence', 'oracle'))
    if not ev:
        return None
    E = os.path.dirname(ev[0])
    opts = [x for x in open(os.path.join(E, 'opts.txt')).read().split('\n') if x] + ['-z', FNINFO, '-q']
    env = {}
    for kv in open(os.path.join(E, 'env.txt')):
        k, _, v = kv.strip().partition('=')
        if v:
            env[k] = v
    return ev[0], opts, os.path.join(E, 'cases_all.txt'), env, os.path.join(ROOT, 'game/tests/oracle_' + b, 'test')


def expand(l, env):
    for k, v in [('${ROOT}', ROOT), ('${M64CTL}', env.get('M64CTL', os.environ.get('M64CTL', '/tmp/m64ctl'))),
                 ('${W2CAP}', env.get('W2CAP', os.environ.get('W2CAP', '/tmp/m64-w2/cap')))]:
        l = l.replace(k, v)
    return l


def oc(br):
    s = set()
    if br and br != '-':
        for x in br.split(','):
            k, c = int(x[:-1], 16), x[-1]
            if c in 'tb':
                s.add((k, 't'))
            if c in 'fb':
                s.add((k, 'f'))
    return s


MAX_IGNORE = 64     # game/runtime/oracle.c ORACLE_MAX_IGN (the oracle exits on more)


def ignore_ranges(pokes):
    """manifest pokes 'ADDR:LEN,..' (one per poke step, so the same bytes repeat when a script pokes
    them several times) -> the ignore= value: unique, sorted, overlapping / adjacent ranges merged."""
    rs = []
    for p in pokes.split(','):
        a, _, n = p.partition(':')
        if a and n:
            rs.append((int(a, 16) & 0x7FFFFF, int(n)))
    out = []
    for a, n in sorted(set(rs)):
        if out and a <= out[-1][0] + out[-1][1]:
            out[-1] = (out[-1][0], max(out[-1][1], a + n - out[-1][0]))
        else:
            out.append((a, n))
    if len(out) > MAX_IGNORE:
        sys.exit('feed.py: %d distinct poke ranges > oracle limit %d: %s' % (len(out), MAX_IGNORE, pokes))
    return ','.join('%08X:%d' % (0x80000000 | a, n) for a, n in out)


def run(exe, opts, env, cfile, name):
    # time limit inside the slot: waiting for a slot on a busy machine must not count
    r = subprocess.run(['sh', os.path.join(HERE, 'slot.sh'), 'timeout', '3600', exe, cfile, '-f', name, '-S'] + opts,
                       capture_output=True, text=True, env=dict(os.environ, ROOT=ROOT, **env))
    out = {}
    for l in r.stdout.splitlines():
        if l.startswith('SIG '):
            t = l.split()
            ext = dict(x.split('=', 1) for x in t[6:] if '=' in x)
            out.setdefault(int(t[1]), []).append((t[4], int(ext.get('chg', '0')), ext.get('br', '-'), ext.get('ret')))
    return out


def judge(job):
    name, part, cands, keepn, wd, shard = job
    pe = part_env(part)
    if not pe:
        return name, part, [], [], 'no evidence oracle for %s in %s (run its test.sh)' % (part, GCB)
    exe, opts, allc, env, cdir = pe
    os.makedirs(wd, exist_ok=True)
    base = []
    if os.path.exists(allc):
        base = [l.strip() for l in open(allc) if not l.startswith('#') and len(l.split()) > 2 and l.split()[1] == name]
    # the shard's own earlier lines count as baseline even when cases_all.txt predates them
    # (they are kept on write, so a re-feed only adds what they lack)
    own = os.path.join(cdir, 'cases_gate_harvest_%s.txt' % shard)
    if os.path.exists(own):
        seen = {expand(l.split('  #')[0].split(' #')[0].strip(), env) for l in base}
        for l in open(own):
            if l.startswith('#') or len(l.split()) < 3 or l.split()[1] != name:
                continue
            k = l.split('  #')[0].split(' #')[0].strip()
            if expand(k, env) not in seen:
                seen.add(expand(k, env))
                base.append(k)
    args = ''
    if part != 'wave1':
        for l in base:
            for tok in l.split('#')[0].split():
                if tok.startswith('args='):
                    args = tok
                    break
            if args:
                break
    have, dumps, rets, wrote = set(), set(), set(), False
    if base:
        bf = os.path.join(wd, 'base.txt')
        bl = discrim.bases(base)
        open(bf, 'w').write('\n'.join(expand(l, env) for l in bl) + '\n')
        for ln, hits in run(exe, opts, env, bf, name).items():
            for v, chg, br, ret in hits:
                if v == 'PASS':
                    have |= oc(br)
                    dumps.add(bl[ln - 1].split()[2])
                    wrote |= chg > 0
                    if ret is not None:
                        rets.add(ret)
    lines = []
    for c in cands:
        l = 'entry %s %s %s' % (name, c['bin'], c['regs'])
        if args:
            l += ' ' + args
        if c['pokes'] != '-':
            l += ' ignore=' + ignore_ranges(c['pokes'])
        l += '  # harvest10 %s %s phase=%s frame=%s hit=%s ra=0x%s%s' % (
            c['shard'], c['session'], c['phase'], c['frame'], c['hit'], c['ra'],
            ' poked(precondition)=' + c['pokes'] if c['pokes'] != '-' else '')
        lines.append(l)
    cf = os.path.join(wd, 'cands.txt')
    open(cf, 'w').write('\n'.join(expand(l, env) for l in lines) + '\n')
    res = run(exe, opts, env, cf, name)
    keep, finds = [], []
    for ln in sorted(res):
        hits = res[ln]
        line = lines[ln - 1]
        if any(h[0] == 'FAIL' for h in hits):
            finds.append(line)
            continue
        if not all(h[0] == 'PASS' for h in hits):
            continue
        got = set().union(*(oc(h[2]) for h in hits))
        chg = sum(h[1] for h in hits)
        rr = {h[3] for h in hits if h[3] is not None}
        d = line.split()[2]
        why = []
        if chg > 0 and (not wrote or got - have):
            why.append('ROM writes %d compared bytes' % chg)
        if got - have:
            why.append('%d new ROM branch outcomes' % len(got - have))
        if not wrote and chg == 0 and rr - rets:
            why.append('new return value %s' % ','.join(sorted(rr - rets)))
        if not why and len(dumps) < 2 and d not in dumps:
            why.append('agreeing context on a new dump')
        if why and len(keep) < keepn:
            keep.append(line.split('  #')[0] + '  # ' + '; '.join(why) + ' |' + line.split('  #', 1)[1])
            have |= got
            dumps.add(d)
            wrote |= chg > 0
            rets |= rr
    missing = sum(1 for ln in range(1, len(lines) + 1) if ln not in res)
    return name, part, keep, finds, '%d candidates, %d not run (REF invalid/skipped)' % (len(lines), missing)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--shard', required=True)
    ap.add_argument('--names', default='')
    ap.add_argument('--keep', type=int, default=4)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--prune', action='store_true')
    ap.add_argument('--runs', default='', help='only candidates of these runs (comma list of substrings of the '
                    'run path under the shard, e.g. race4p/run-20261111): a re-feed after one new session '
                    'judges only its captures; the baseline is unchanged')
    a = ap.parse_args()
    rows = {r['name']: r for r in read_tsv(os.path.join(HERE, 'shards', a.shard + '.tsv'))}
    want = set(a.names.split(',')) if a.names else None
    cands = {}
    sdir = os.path.join(ROOT, 'dumps/harvest10', a.shard)
    # every run: SESS/cap (first run) and SESS/run-*/cap (later runs, capture.run_dir) at any depth
    for man in sorted(glob.glob(os.path.join(sdir, '**', 'cap', 'manifest.tsv'), recursive=True)):
        sess = os.path.relpath(os.path.dirname(os.path.dirname(man)), sdir)
        if a.runs and not any(x in sess for x in a.runs.split(',')):
            continue
        for r in read_tsv(man):
            if r['name'].startswith('#') or r['name'] not in rows or (want and r['name'] not in want):
                continue
            rel = '${ROOT}/dumps/harvest10/%s/%s/cap/%s_%s' % (a.shard, sess, r['name'], r['k'])
            cands.setdefault(r['name'], []).append(dict(r, shard=a.shard, session=sess, bin=rel + '.bin.gz', regs=rel + '.regs'))
    wdb = os.path.join(ROOT, 'dumps/harvest10', a.shard, 'feed')
    jobs = [(n, rows[n]['part'], c, a.keep, os.path.join(wdb, n), a.shard) for n, c in sorted(cands.items())]
    print('feed %s: %d functions with captures, %d candidate lines' % (a.shard, len(jobs), sum(len(j[2]) for j in jobs)), flush=True)
    with ThreadPoolExecutor(a.jobs) as ex:
        res = list(ex.map(judge, jobs))
    per_file, allfinds, used = {}, [], set()
    old = {}
    for n, part, keep, finds, info in res:
        print('  %-32s %-13s kept %d, findings %d (%s)' % (n, part, len(keep), len(finds), info), flush=True)
        pe = part_env(part)
        if pe:
            per_file.setdefault(os.path.join(pe[4], 'cases_gate_harvest_%s.txt' % a.shard), {})[n] = keep
        allfinds += [(part, f) for f in finds]
        for l in keep + finds:
            for tok in l.split('  #')[0].split():
                used.add(tok)
    for path, byfn in per_file.items():
        # merge: every earlier line stays (entry lines of earlier rounds, hand-designed direct /
        # capture lines); a function fed this run gets its new kept lines appended (same case
        # line, comment ignored, never twice). Re-feeding never drops evidence.
        prev = {}
        if os.path.exists(path):
            for l in open(path):
                if l.startswith('#') or len(l.split()) < 3:
                    continue
                prev.setdefault(l.split()[1], []).append(l.rstrip('\n'))
        for n, keep in byfn.items():
            have = {l.split('  #')[0].strip() for l in prev.get(n, [])}
            for l in keep:
                if l.split('  #')[0].strip() not in have:
                    prev.setdefault(n, []).append(l)
        with open(path, 'w') as f:
            f.write('# GENERATED by tools/harvest/feed.py --shard %s (docs/080): real function-entry captures from\n'
                    '# the scripted sessions (dumps/harvest10/%s, local; lines SKIP without them). Gating.\n' % (a.shard, a.shard))
            for n in sorted(prev):
                for l in prev[n]:
                    f.write(l + '\n')
                    for tok in l.split('  #')[0].split():
                        used.add(tok)
        print('wrote %s (%d lines)' % (os.path.relpath(path, ROOT), sum(len(v) for v in prev.values())))
    fp = os.path.join(ROOT, 'dumps/harvest10', a.shard, 'findings.txt' if not (a.runs or a.names) else
                      'findings_%s.txt' % time.strftime('%Y%m%d-%H%M%S'))   # a partial feed never overwrites the full list
    with open(fp, 'w') as f:
        f.write('# C != ROM on a real entry capture (harvest10 feed, shard %s). Diagnose; never gating as-is.\n' % a.shard)
        for part, l in allfinds:
            f.write('%s\t%s\n' % (part, l))
    print('findings: %d -> %s' % (len(allfinds), os.path.relpath(fp, ROOT)))
    if a.prune:
        # a capture is in use if ANY harvest case file of any part / shard references it (not just
        # the files this run wrote), or a finding of this run does
        for cf in (glob.glob(os.path.join(ROOT, 'game/tests/oracle/test/cases_gate_harvest_*.txt')) +
                   glob.glob(os.path.join(ROOT, 'game/tests/oracle_*/test/cases_gate_harvest_*.txt'))):
            for l in open(cf):
                for tok in l.split('  #')[0].split():
                    used.add(tok)
        n = 0
        for b in glob.glob(os.path.join(sdir, '**', 'cap', '*.bin.gz'), recursive=True):
            rel = '${ROOT}/' + os.path.relpath(b, ROOT)
            if rel not in used:
                os.remove(b)
                n += 1
        print('pruned %d unused captures' % n)


if __name__ == '__main__':
    main()
