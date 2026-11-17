#!/usr/bin/env python3
"""tools/port2/loop/pick.py — pick, per function, the candidate the oracle
says is behaviourally identical to the ROM.

For every candidate index k: build an oracle over $W2_BUILD/cand/<k>/*.c
(game/tests/oracle_loop/Makefile, SRCDIR=cand/<k>), run it on
game/tests/oracle_loop/test/cases.txt, keep report_<k>.tsv. Then per function:
first PASS candidate; else (no PASS) the candidate with the most passing
differentials (recorded as FAIL with its divergence); UNTESTED -> first
candidate that transformed. Writes game/tests/oracle_loop/choice.txt, except
lines marked `override` (hand fixes) which are kept.

  pick.py [-f NAME,NAME]   (restrict the oracle runs)
"""
import csv, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import gen as G   # noqa: E402

ROOT = G.ROOT


def registry(d, names, addr):
    names = sorted(names, key=lambda n: addr[n])
    reg = ['#include "pp_rt.h"'] + ['extern const PPPortInfo pp_info_%s;' % n for n in names]
    reg += ['const PPPortInfo *const pp_registry[] = {'] + ['    &pp_info_%s,' % n for n in names]
    reg += ['    0 };', 'const int pp_registry_count = %d;' % len(names)]
    open(os.path.join(d, 'registry.c'), 'w').write('\n'.join(reg) + '\n')


def run_k(k, flt, addr):
    d = os.path.join(G.BUILD, 'cand', str(k))
    names = [f[:-2] for f in os.listdir(d) if f.endswith('.c') and f != 'registry.c']
    if not names:
        return None
    registry(d, names, addr)
    b = os.path.join(G.BUILD, 'candbuild', str(k))
    srcs = ' '.join(n + '.c' for n in names) + ' registry.c'
    r = subprocess.run(['make', '-s', '-C', G.OUT, '-j8', 'oracle', 'BUILD=' + b, 'SRCDIR=' + d,
                        'W2_SRCS=' + srcs], capture_output=True, text=True)
    if r.returncode:
        sys.exit('build k=%d failed:\n%s' % (k, r.stderr[-2000:]))
    rep = os.path.join(G.BUILD, 'report_%d.tsv' % k)
    env = dict(os.environ, ROOT=ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'))
    cmd = [os.path.join(b, 'oracle'), os.path.join(G.OUT, 'test/cases.txt'), '-a',
           os.path.join(ROOT, 'game/tests/oracle_loop/test/ipa_maps.txt'), '-s',
           os.path.join(ROOT, 'game/tests/oracle_loop/test/os_stubs.txt'), '-r', rep, '-q']
    if flt:
        cmd += ['-f', flt]
    out = subprocess.run(cmd, capture_output=True, text=True, env=env).stdout
    open(os.path.join(G.BUILD, 'oracle_%d.log' % k), 'w').write(out)
    return {row['name']: row for row in csv.DictReader(open(rep), delimiter='\t')}


def main():
    flt = sys.argv[sys.argv.index('-f') + 1] if '-f' in sys.argv else None
    fns = G.worklist()
    addr = {f['name']: f['addr'] for f in fns}
    kmax = max(len(f['cands']) for f in fns)
    reps = {}
    for k in range(kmax):
        r = run_k(k, flt, addr)
        if r is not None:
            reps[k] = r
            print('k=%d: %s' % (k, ' '.join('%s=%s' % (n, v['verdict']) for n, v in sorted(r.items())
                                             if v['verdict'] != 'UNTESTED')))
    old = G.read_choice()
    res = json.load(open(os.path.join(G.BUILD, 'cands.json')))
    have = {}
    for r in res:
        if 'file' in r:
            have.setdefault(r['name'], []).append(r['k'])
    lines = ['# game/tests/oracle_loop/choice.txt — chosen source per function (tools/port2/loop/pick.py).',
             '# NAME K VERDICT pass/total  [note]   K = candidate index in tools/port2/batches/loop.txt;',
             '# K=override: hand fix in overrides/NAME.c (kept by pick.py); K=- : no usable C yet.']
    summary = {}
    for f in fns:
        n = f['name']
        if old.get(n) == 'override' or os.path.exists(os.path.join(G.OVR, n + '.c')):
            lines.append('%s override' % n)
            continue
        ks = sorted(have.get(n, []))
        if not ks:
            lines.append('%s - NOCAND' % n)
            continue
        best = None
        for k in ks:
            row = reps.get(k, {}).get(n)
            if not row:
                continue
            p, t = int(row['diff_pass']), int(row['diff_total'])
            key = (row['verdict'] == 'PASS', p - (t - p), -k)
            if t and (best is None or key > best[0]):
                best = (key, k, row['verdict'], p, t, row['note'])
        if best is None:
            lines.append('%s %d UNTESTED 0/0' % (n, ks[0]))
            summary[n] = 'UNTESTED'
        else:
            _, k, v, p, t, note = best
            lines.append('%s %d %s %d/%d %s' % (n, k, v, p, t, '' if v == 'PASS' else '# ' + note))
            summary[n] = v
    open(os.path.join(G.OUT, 'choice.txt'), 'w').write('\n'.join(lines) + '\n')
    from collections import Counter
    print(Counter(summary.values()))


if __name__ == '__main__':
    main()
