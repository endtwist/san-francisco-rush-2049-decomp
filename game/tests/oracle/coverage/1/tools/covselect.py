#!/usr/bin/env python3
"""covselect.py BASECASES CANDIDATES OUT [JOBS] — coverage-guided selection.
For each function: its existing lines from BASECASES (already in the suite;
establish the baseline counter set) followed by its candidate lines; runs
$GC_BUILD_DIR/cov1/covtool in parallel (one process per function batch) and
writes to OUT the candidate lines that hit >=1 new C counter on a valid
differential (also any line with a failing differential: a finding)."""
import collections, os, subprocess, sys, tempfile, concurrent.futures
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))
ROOT = os.path.abspath(os.path.join(P, '../..'))
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gcb-cov1'))
C = os.path.join(GCB, 'cov1')

def lines_by_fn(path):
    d = collections.OrderedDict()
    if not path or not os.path.exists(path): return d
    for l in open(path):
        l = l.rstrip('\n')
        if not l.strip() or l.startswith('#'): continue
        d.setdefault(l.split()[1], []).append(l)
    return d

def main():
    base, cand, out = sys.argv[1], sys.argv[2], sys.argv[3]
    allvalid = '--all-valid' in sys.argv
    if allvalid: sys.argv.remove('--all-valid')   # keep every valid passing line (pre-filter for killselect)
    jobs = int(sys.argv[4]) if len(sys.argv) > 4 else (os.cpu_count() or 8)
    B, Cd = lines_by_fn(base), lines_by_fn(cand)
    fns = list(Cd)
    tmp = tempfile.mkdtemp(prefix='sel', dir=C)
    def work(i):
        chunk = fns[i::jobs]
        cf = os.path.join(tmp, 'c%d.txt' % i)
        tags = []
        with open(cf, 'w') as f:
            for n in chunk:
                for l in B.get(n, []): f.write(l + '\n'); tags.append(('B', l))
                for l in Cd[n]: f.write(l + '\n'); tags.append(('C', l))
        res, start = [], 0
        while start < len(tags):
            # restart after a host crash of covtool (a CAND or REF run killed the process):
            # the crashing line is recorded as CRASH and skipped; earlier same-function
            # lines are re-fed (tagged 'R') so the counter baseline is rebuilt.
            fn = tags[start][1].split()[1]
            pre = [t for t in tags[:start] if t[1].split()[1] == fn]
            with open(cf, 'w') as f:
                for _, l in pre + tags[start:]: f.write(l + '\n')
            r = subprocess.run([os.path.join(C, 'covtool'), cf, '-a', os.path.join(P, 'test/ipa_maps.txt')],
                               capture_output=True, text=True, env=dict(os.environ, ROOT=ROOT))
            sel = [l for l in r.stdout.splitlines() if l.startswith('SEL ')][len(pre):]
            for (kind, l), s in zip(tags[start:], sel):
                f = s.split(' | ')[0].split()
                res.append((kind, l, int(f[2]), int(f[3]), int(f[4]), int(f[5]), int(f[7]), int(f[8])))
            start += len(sel)
            if start < len(tags):
                print('CRASH (covtool rc=%d) on: %s' % (r.returncode, tags[start][1]), flush=True)
                res.append((tags[start][0], tags[start][1], 0, 0, 0, 0, -1, -1))
                start += 1
        return res
    kept, fails, stats = [], [], collections.Counter()
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for res in ex.map(work, range(jobs)):
            for kind, l, new, pa, fa, inv, cfl, wild in res:
                if kind != 'C': continue
                stats['cand'] += 1
                if cfl < 0: stats['crash'] += 1; continue
                if pa + fa == 0: stats['nohit_or_invalid'] += 1; continue
                synthetic = l.startswith('direct ')
                if synthetic and (wild or cfl):
                    # synthetic args that drive the ROM to unmapped addresses (mipsi drops
                    # the write / reads 0) or make the port fault: an artifact of the
                    # argument choice, not evidence about the port. Dropped, counted.
                    stats['artifact_wild_or_fault'] += 1; continue
                if fa:
                    stats['FAIL'] += 1; print('FAILING CANDIDATE:', l); fails.append(l)
                    continue
                if new > 0 or allvalid:
                    kept.append(l); stats['kept'] += 1
    order = {n: i for i, n in enumerate(fns)}
    kept.sort(key=lambda l: order[l.split()[1]])
    open(out, 'w').write('\n'.join(kept) + ('\n' if kept else ''))
    open(out + '.fail', 'w').write('\n'.join(fails) + ('\n' if fails else ''))
    print(dict(stats))

if __name__ == '__main__':
    main()
