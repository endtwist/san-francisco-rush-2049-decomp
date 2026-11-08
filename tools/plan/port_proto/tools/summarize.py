#!/usr/bin/env python3
"""summarize.py — print the numbers REPORT.md quotes, from the JSON outputs of
port_all.py, run_oracle.py (selection and ALL) and mutate.py."""
import collections, json, os

P = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def load(n):
    p = os.path.join(P, n)
    return json.load(open(p)) if os.path.exists(p) else {}


t = load('functable.json')
pa = load('port_all.json')
sel = load('oracle_results.json')
al = load('oracle_all_results.json')
mu = load('mutation_results.json')
am = {l.split()[0]: l.split()[1] for l in open(os.path.join(P, 'argmaps.txt')) if l.strip() and not l.startswith('#')}

print('== transform over all byte-matched functions')
n = len(pa)
by = collections.Counter()
for k, v in pa.items():
    g = 'group' if v['group'] else 'single'
    by[g, 'n'] += 1
    by[g, 'bytes'] += v['size']
    if v.get('compiles'):
        by[g, 'ok'] += 1
        by[g, 'okbytes'] += v['size']
for g in ('single', 'group'):
    print('  %-6s %d/%d functions transform+compile unaided (%d/%d bytes)' % (g, by[g, 'ok'], by[g, 'n'], by[g, 'okbytes'], by[g, 'bytes']))
print('  total  %d/%d' % (sum(1 for v in pa.values() if v.get('compiles')), n))

print('== oracle, every matched function with a real capture context (ALL)')
c = collections.Counter()
for k, v in al.items():
    grp = v['source'].endswith('group.json')
    flags = t[k]['lock']['flagset'].split()[1]
    key = ('group' if grp else 'single') + flags
    c[key, 'n'] += 1
    st = v['oracle']
    if st == 'PASS' and k in am:
        st = 'PASS-argmap'
    c[key, st] += 1
    c['all', st] += 1
    c['all', 'n'] += 1
    c['all', st + '_bytes'] += v['size']
    c['all', 'bytes'] += v['size']
for key in sorted({k for k, _ in c}):
    print('  %-10s n=%-4d PASS=%-4d PASS-with-argmap=%-3d FAIL=%-3d NOT-BUILT=%d' % (
        key, c[key, 'n'], c[key, 'PASS'], c[key, 'PASS-argmap'], c[key, 'FAIL'], c[key, 'NOT-BUILT']))
print('  bytes: PASS %d, PASS-argmap %d, of %d' % (c['all', 'PASS_bytes'], c['all', 'PASS-argmap_bytes'], c['all', 'bytes']))
d = sum(v.get('diff_total', 0) for v in al.values())
dp = sum(v.get('diff_pass', 0) for v in al.values())
print('  differentials: %d/%d pass' % (dp, d))
bc = [tuple(map(int, v['branch_cov'].split('/'))) for v in al.values() if v.get('branch_cov') and v['oracle'] == 'PASS']
print('  branch coverage of PASSing ports by real inputs: %d/%d = %.0f%%' % (
    sum(a for a, b in bc), sum(b for a, b in bc), 100.0 * sum(a for a, b in bc) / max(1, sum(b for a, b in bc))))
print('  still failing:', ' '.join(sorted(k for k, v in al.items() if v['oracle'] == 'FAIL')))
print('  not built:', ' '.join(sorted(k for k, v in al.items() if v['oracle'] == 'NOT-BUILT')))

print('== selection')
for k, v in sel.items():
    m = mu.get(k, {})
    print('  %-24s %-13s %5d unaided=%s oracle=%s %s/%s ctx=%s br=%s mut=%s/%s exec-mut=%s/%s' % (
        k, v['category'], v['size'], v['transform_unaided'], v['oracle'], v.get('diff_pass'), v.get('diff_total'),
        v.get('contexts'), v.get('branch_cov'), m.get('killed'), m.get('mutants'), m.get('covered_killed'), m.get('covered_mutants')))
