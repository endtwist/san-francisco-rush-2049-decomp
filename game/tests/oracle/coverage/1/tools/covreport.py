#!/usr/bin/env python3
"""covreport.py OUT.json CASEFILE... — run the instrumented oracle
($GC_BUILD_DIR/cov1/oracle_cov, coverage/1/tools/build.sh) over the case files
(restricted to GROUP functions), merge the profile and write per-function line
and branch coverage of each pp_<name>:
  {name: {lines, lines_exec, exec_lines:[...], branches, br_true, br_false, br_both}}
Lines are source lines of gen/<GROUP>/<name>.c inside pp_<name>()."""
import json, os, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))
ROOT = os.path.abspath(os.path.join(P, '../..'))
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gcb-cov1'))
C = os.path.join(GCB, 'cov1')
GROUP = os.environ.get('GROUP', 'unknown')
man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
names = sorted(n for n, r in man.items() if r.get('subsystem') == GROUP and r.get('compiles'))

def run(out, casefiles):
    prof = tempfile.mkdtemp(prefix='cov1prof', dir=C)
    env = dict(os.environ, ROOT=ROOT, LLVM_PROFILE_FILE=os.path.join(prof, 'p%p.profraw'))
    jobs = []
    for i, cf in enumerate(casefiles):
        log = open(os.path.join(prof, 'oracle%d.log' % i), 'w')
        jobs.append(subprocess.Popen([os.path.join(C, 'oracle_cov'), cf, '-a', os.path.join(P, 'test/ipa_maps.txt'),
                                      '-k', os.path.join(P, 'known_failures.txt'), '-q', '-r', os.path.join(prof, 'r%d.tsv' % i),
                                      '-f', ','.join(names)], env=env, stdout=log, stderr=subprocess.STDOUT))
    for j in jobs: j.wait()
    raws = [os.path.join(prof, f) for f in os.listdir(prof) if f.endswith('.profraw')]
    pd = os.path.join(prof, 'all.profdata')
    subprocess.run(['xcrun', 'llvm-profdata', 'merge', '-sparse', '-o', pd] + raws, check=True)
    objs = open(os.path.join(C, 'covobjs.txt')).read().split()
    exp = subprocess.run(['xcrun', 'llvm-cov', 'export', '-format=text', '-instr-profile=' + pd,
                          os.path.join(C, 'oracle_cov')], capture_output=True, text=True, check=True).stdout
    data = json.loads(exp)['data'][0]
    res = {}
    for f in data['functions']:
        nm = f['name'].split(':')[-1]
        if not nm.startswith('pp_') or nm.startswith('pp_thunk_'): continue
        n = nm[3:]
        if n not in names: continue
        fn = f['filenames'][0]
        if not fn.endswith('/%s.c' % n): continue
        regs = [r for r in f['regions'] if r[5] == 0 and r[7] == 0]
        if not regs: continue
        lo = min(r[0] for r in regs); hi = max(r[2] for r in regs)
        lines, ex = [], []
        src = open(fn).read().split('\n')
        for ln in range(lo, hi + 1):
            cov = [r for r in regs if (r[0], r[1]) <= (ln, 10**6) and (r[2], r[3]) >= (ln, 0)]
            if not cov: continue
            text = src[ln - 1].strip() if ln - 1 < len(src) else ''
            if text in ('{', '}', '') or text.startswith('/*'): continue
            inner = max(cov, key=lambda r: (r[0], r[1]))
            lines.append(ln)
            if inner[4] > 0: ex.append(ln)
        br = f.get('branches', [])
        res[n] = {'count': f['count'], 'lines': len(lines), 'lines_exec': len(ex), 'exec_lines': ex,
                  'all_lines': lines, 'branches': len(br),
                  'br_both': sum(1 for b in br if b[4] > 0 and b[5] > 0),
                  'br_cov': sum((b[4] > 0) + (b[5] > 0) for b in br)}
    for n in names:
        res.setdefault(n, {'count': 0, 'lines': 0, 'lines_exec': 0, 'exec_lines': [], 'all_lines': [],
                           'branches': 0, 'br_both': 0, 'br_cov': 0})
    # oracle verdicts per case file
    verd = {}
    for i in range(len(casefiles)):
        for l in open(os.path.join(prof, 'r%d.tsv' % i)).read().splitlines()[1:]:
            f = l.split('\t')
            if f[0] not in names: continue
            v = verd.setdefault(f[0], [0, 0, 0])
            v[0] += int(f[4]); v[1] += int(f[5]) - int(f[4]); v[2] += int(f[11])
    for n in names:
        res[n]['diff_pass'], res[n]['diff_fail'], res[n]['invalid'] = verd.get(n, [0, 0, 0])
    json.dump(res, open(out, 'w'), indent=0)
    ex = sum(1 for v in res.values() if v['count'] > 0)
    L = sum(v['lines'] for v in res.values()); LE = sum(v['lines_exec'] for v in res.values())
    B = sum(2 * v['branches'] for v in res.values()); BC = sum(v['br_cov'] for v in res.values())
    print('%s: executed %d/%d functions; lines %d/%d; branch edges %d/%d' % (out, ex, len(names), LE, L, BC, B))

if __name__ == '__main__':
    run(sys.argv[1], [os.path.abspath(c) for c in sys.argv[2:]])
