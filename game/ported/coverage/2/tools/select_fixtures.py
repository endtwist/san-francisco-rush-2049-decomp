#!/usr/bin/env python3
"""select_fixtures.py — choose which new emulator captures become checked-in
fixtures (coverage/2/fixtures/*.bin.gz). Greedy set cover over the survey
reach sets (discover2.py cache): repo fixtures and variants are free (always
available); each pick maximises the number of (target, dump) pairs still
below K distinct dumps per target, with a bonus for targets nothing free
reaches. /tmp/m64ctl dumps are NOT counted as free (they are optional in
test.sh), so the selection stands on its own.
  select_fixtures.py [--k 3] [--max 20] [--write]   (DUMPS from $PP_EXTRA_DUMPS)
  --write: gzip the picks into coverage/2/fixtures/ (keeping their basenames)
"""
import gzip, hashlib, json, os, shutil, sys

HERE = os.path.dirname(os.path.abspath(__file__)); COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../..'))
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gamecore-build')), 'ported')
sys.path.insert(0, HERE)
import discover2  # noqa


def opt(n, d):
    return int(sys.argv[sys.argv.index(n) + 1]) if n in sys.argv else d


def main():
    k, mx = opt('--k', 3), opt('--max', 20)
    budget = opt('--budget', 50000000)
    table = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
    man = json.load(open(os.path.join(ROOT, 'gamecore/ported/gen/manifest.json')))['functions']
    targets = {n for n, r in man.items() if r.get('compiles') and r.get('subsystem') in discover2.GROUPS}
    by_addr = {v['addr']: n for n, v in table.items()}
    cache = os.path.join(B, 'cov2', 'survey_cache')
    reach = {}
    for p, kind in discover2.candidate_dumps():
        key = hashlib.sha1(('%s:%d:%d' % (p, os.path.getmtime(p), budget)).encode()).hexdigest()
        f = os.path.join(cache, key + '.tsv')
        if not os.path.exists(f):
            continue
        s = set()
        for line in open(f):
            q = line.rstrip('\n').split('\t')
            if len(q) > 3 and q[3]:
                for e in q[3].split(','):
                    t = by_addr.get(int(e.split(':')[0], 16))
                    if t in targets:
                        s.add(t)
        reach[p] = (kind, s)
    have = {t: 0 for t in targets}
    for p, (kind, s) in reach.items():
        if kind in ('fixture', 'variant'):
            for t in s:
                have[t] += 1
    free_none = {t for t, c in have.items() if c == 0}
    cand = {p: s for p, (kind, s) in reach.items() if kind in ('extra', 'cov2')}
    picks = []
    while len(picks) < mx:
        best, bg = None, 0
        for p, s in cand.items():
            g = sum((3 if t in free_none and have[t] == 0 else 1) for t in s if have[t] < k)
            if g > bg:
                best, bg = p, g
        if not best:
            break
        picks.append((best, bg, sorted(t for t in cand[best] if have[t] < k)))
        for t in cand.pop(best):
            have[t] += 1
    for p, g, ts in picks:
        print('%-40s gain %3d  %s' % (os.path.basename(p), g, ' '.join(ts)[:150]))
    still = sorted(t for t in free_none if have[t] == 0)
    print('targets reached by nothing (free or picked): %d' % len(still))
    if '--write' in sys.argv:
        os.makedirs(os.path.join(COV, 'fixtures'), exist_ok=True)
        for p, g, ts in picks:
            dst = os.path.join(COV, 'fixtures', os.path.basename(p).replace('.bin', '') + '.bin.gz')
            d = discover2.read_dump(p)
            with gzip.open(dst, 'wb', 9) as f:
                f.write(d)
            print('wrote', dst, os.path.getsize(dst))


if __name__ == '__main__':
    main()
