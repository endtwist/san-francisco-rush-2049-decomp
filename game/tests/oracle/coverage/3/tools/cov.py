#!/usr/bin/env python3
"""cov.py — run the coverage-instrumented oracle (oracle3cov, tools/build.sh)
over case files and report, per ported function, the oracle verdict and which
lines of its generated C body the oracle's differentials EXECUTED.

  cov.py OUT.json CASEFILE [CASEFILE ...] [-f NAME,NAME...] [--per-case]

Only the function under test runs as C in a differential (isolation: every
other ported function runs as ROM code), so a line of pp_NAME's body in its
generated file is executed exactly when one of NAME's own differentials ran
it; one oracle run therefore gives every function's executed lines.
Coverable lines = lines llvm-cov maps in the function's ported code (pp_NAME
plus the same-file callee copies embedded before it, which only run as part
of NAME's differentials).
Env: COV3_BUILD (default /tmp/m64-cov3/build/ported), ROOT, M64CTL.
"""
import csv, json, os, re, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evalcases

HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))          # gamecore/ported
ROOT = os.path.abspath(os.path.join(P, '../..'))
B = os.environ.get('COV3_BUILD', '/tmp/m64-cov3/build/ported')
LLVM_COV = subprocess.run(['xcrun', '-f', 'llvm-cov'], capture_output=True, text=True).stdout.strip()
PROFDATA = subprocess.run(['xcrun', '-f', 'llvm-profdata'], capture_output=True, text=True).stdout.strip()


def body_range(path, name):
    src = open(path).read()
    i = src.find(' pp_%s(' % name, src.find('mechanically ported'))
    if i < 0:
        i = src.find(' pp_%s(' % name)
    j = src.find('\nPPRet pp_thunk_%s' % name)
    return src[:i].count('\n') + 1, src[:j].count('\n') + 1


def lcov_lines(prof, files):
    out = subprocess.run([LLVM_COV, 'export', '-format=lcov', '-instr-profile', prof,
                          os.path.join(B, 'oracle3cov')] + files, capture_output=True, text=True).stdout
    res, cur = {}, None
    for line in out.splitlines():
        if line.startswith('SF:'):
            cur = os.path.realpath(line[3:]); res[cur] = {}
        elif line.startswith('DA:') and cur:
            ln, cnt = line[3:].split(',')[:2]
            res[cur][int(ln)] = int(cnt)
    return res


def run(casefiles, names, tag):
    man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
    tmp = tempfile.mkdtemp(prefix='cov3_', dir='/tmp/m64-cov3')
    cf = os.path.join(tmp, 'cases.txt')
    with open(cf, 'w') as f:
        for c in casefiles:
            f.write(open(c).read() + '\n')
    rep = os.path.join(tmp, 'report.tsv')
    env = dict(os.environ, ROOT=os.environ.get('ROOT', ROOT), LLVM_PROFILE_FILE=os.path.join(tmp, 'p-%p.profraw'))
    r = subprocess.run([os.path.join(B, 'oracle3cov'), cf, '-k', os.path.join(P, 'known_failures.txt'),
                        '-a', os.path.join(P, 'test/ipa_maps.txt'), '-A', os.path.join(P, 'coverage/3/capture_maps.txt'), '-r', rep, '-q', '-S', '-f', ','.join(names)],
                       capture_output=True, text=True, env=env)
    open(os.path.join(tmp, 'oracle.log'), 'w').write(r.stdout + r.stderr)
    raws = [os.path.join(tmp, x) for x in os.listdir(tmp) if x.endswith('.profraw')]
    prof = os.path.join(tmp, 'all.profdata')
    subprocess.run([PROFDATA, 'merge', '-sparse', '-o', prof] + raws, check=True)
    files = [evalcases.code_range(n)[0] for n in names if n in man]
    lines = lcov_lines(prof, files)
    verdict = {row['name']: row for row in csv.DictReader(open(rep), delimiter='\t')}
    out = {}
    for n in names:
        rec = man.get(n)
        if not rec:
            continue
        path, lo, hi = evalcases.code_range(n)
        da = {l: c for l, c in lines.get(path, {}).items() if lo <= l <= hi}
        v = verdict.get(n, {})
        out[n] = {'subsystem': rec['subsystem'], 'file': rec['file'], 'body': [lo, hi],
                  'verdict': v.get('verdict', 'UNTESTED'), 'diff_pass': int(v.get('diff_pass', 0) or 0),
                  'diff_total': int(v.get('diff_total', 0) or 0), 'invalid': int(v.get('invalid', 0) or 0),
                  'coverable': len(da), 'executed': sorted(l for l, c in da.items() if c),
                  'unexecuted': sorted(l for l, c in da.items() if not c)}
    tail = r.stdout[r.stdout.find('functions:'):] if 'functions:' in r.stdout else r.stdout[-400:]
    return out, tail, tmp


def main():
    a = sys.argv[1:]
    names = None
    if '-f' in a:
        i = a.index('-f'); names = a[i + 1].split(','); del a[i:i + 2]
    out, cases = a[0], a[1:]
    if names is None:
        names = [l.strip() for l in open(os.path.join(HERE, '../functions.txt')) if l.strip()]
    res, tail, tmp = run(cases, names, 'all')
    json.dump(res, open(out, 'w'), indent=0)
    ex = sum(1 for r in res.values() if r['executed'])
    cl = sum(r['coverable'] for r in res.values()); el = sum(len(r['executed']) for r in res.values())
    print(tail.strip())
    print('functions with >=1 executed line: %d/%d; lines executed %d/%d (%.1f%%); work dir %s' % (
        ex, len(res), el, cl, 100.0 * el / max(cl, 1), tmp))


if __name__ == '__main__':
    main()
