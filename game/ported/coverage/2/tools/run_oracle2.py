#!/usr/bin/env python3
"""run_oracle2.py — run the STOCK gamecore/ported oracle (unmodified ROM-vs-C
differential) over coverage-group-2 case files, sharded by function across
CPUs, and merge the per-function report.

  run_oracle2.py [--cov] [--o2] [--jobs N] [--only NAME,NAME] CASEFILE... -> $B/cov2/report.tsv, oracle.log
  --cov  use the coverage-instrumented oracle ($GC_COV_BUILD_DIR/ported/oracle,
         built with -fprofile-instr-generate -fcoverage-mapping by build.sh) and
         write $B/cov2/cov.profdata (merged) for linecov.py.
--o2   use oracle2 (tools/oracle2/build.sh: stock oracle + patch=/pre=/regs=/stopat=/
       inject=/ignore= case ops, held-back ports registered) with -K (also compare the
       caller stack frames above sp+48) and -D; writes report_*_o2.tsv.
Environment: GC_BUILD_DIR (oracle build), GC_COV_BUILD_DIR, ROOT, M64CTL.
"""
import concurrent.futures, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../..'))
P = os.path.join(ROOT, 'gamecore/ported')
TMP = os.environ.get('TMPDIR', '/tmp')
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(TMP, 'gamecore-build')), 'ported')
BC = os.path.join(os.environ.get('GC_COV_BUILD_DIR', os.path.join(TMP, 'gamecore-build-cov')), 'ported')


def main():
    a = sys.argv[1:]
    cov = '--cov' in a
    if cov:
        a.remove('--cov')
    o2 = '--o2' in a          # oracle2 (stock + patch=/pre= + held-back ports), needed for cases_pert.txt
    if o2:
        a.remove('--o2')
    jobs = os.cpu_count() or 4
    if '--jobs' in a:
        i = a.index('--jobs'); jobs = int(a[i + 1]); del a[i:i + 2]
    only = None
    if '--only' in a:
        i = a.index('--only'); only = set(a[i + 1].split(',')); del a[i:i + 2]
    out = os.path.join(B, 'cov2')
    os.makedirs(out, exist_ok=True)
    merged = os.path.join(out, 'cases_all.txt')
    lines, cost = [], {}
    for f in a:
        for l in open(f):
            if l.strip() and not l.startswith('#'):
                lines.append(l.rstrip('\n').replace('${COV2VAR}', os.path.join(B, 'cov2', 'variants')))
                n = l.split()[1]
                cost[n] = cost.get(n, 0) + (8 if l.startswith('capture') else 1)
    if only:
        cost = {n: c for n, c in cost.items() if n in only}
    open(merged, 'w').write('\n'.join(lines) + '\n')
    # greedy balance shards by case cost
    shards = [[] for _ in range(jobs)]
    load = [0] * jobs
    for n, c in sorted(cost.items(), key=lambda x: -x[1]):
        k = load.index(min(load)); shards[k].append(n); load[k] += c
    shards = [s for s in shards if s]
    exe = os.path.join(BC if cov else B, 'cov2/oracle2/oracle2' if o2 else 'oracle')
    env = dict(os.environ, ROOT=ROOT)

    def run(k):
        e = dict(env)
        if cov:
            e['LLVM_PROFILE_FILE'] = os.path.join(out, 'prof_%d.profraw' % k)
        r = subprocess.run([exe, merged, '-k', os.path.join(P, 'known_failures.txt'), '-a',
                            os.path.join(P, 'test/ipa_maps.txt'), '-r', os.path.join(out, 'rep_%d.tsv' % k),
                            '-f', ','.join(shards[k]), '-q', '-v'] + (['-K', '-D'] if o2 else []),
                           capture_output=True, text=True, env=e)
        return k, r.stdout + r.stderr
    logs = {}
    with concurrent.futures.ThreadPoolExecutor(len(shards)) as ex:
        for k, log in ex.map(run, range(len(shards))):
            logs[k] = log
    tag = ('cov' if cov else 'plain') + ('_o2' if o2 else '')
    open(os.path.join(out, 'oracle_%s.log' % tag), 'w').write(''.join(logs[k] for k in sorted(logs)))
    hdr, rows = None, []
    for k in range(len(shards)):
        f = os.path.join(out, 'rep_%d.tsv' % k)
        ls = open(f).read().splitlines()
        hdr = ls[0]; rows += ls[1:]
    rows.sort(key=lambda r: r.split('\t')[1])
    open(os.path.join(out, 'report_%s.tsv' % tag), 'w').write(hdr + '\n' + '\n'.join(rows) + '\n')
    if cov:
        profs = [os.path.join(out, f) for f in os.listdir(out) if f.endswith('.profraw')]
        subprocess.run(['xcrun', 'llvm-profdata', 'merge', '-sparse', '-o', os.path.join(out, 'cov.profdata')] + profs,
                       check=True)
        for p in profs:
            os.remove(p)
    from collections import Counter
    c = Counter(r.split('\t')[3] for r in rows)
    print('%s: %d functions in shard set: %s -> %s' % (tag, len(rows), dict(c), os.path.join(out, 'report_%s.tsv' % tag)))


if __name__ == '__main__':
    main()
