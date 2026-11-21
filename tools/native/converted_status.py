#!/usr/bin/env python3
"""tools/native/converted_status.py -- tools/native/converted.tsv: every function the c2 lanes converted, with its diffcheck status.

  tools/native/converted_status.py DIFFCHECK_JSON

DIFFCHECK_JSON is the --json file of one `diffcheck --json F.json ...` run over the converted functions (recorded cases of the
unconverted ports, tree = this one). The lane of a function is the native/c2-* branch whose diff against native/core changes its
file. Status: PASS (all recorded cases), FAIL (cases failed), NOCASES (no session calls the function: unverified, not failed).
"""
import json, os, re, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
INFO = re.compile(r'PPPortInfo\s+pp_info_(\w+)\s*=\s*\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]+)u?')
LANES = ['audio-1', 'audio-2', 'battle-objects', 'cars-ai-camera', 'frontend-1', 'frontend-2', 'frontend-3', 'frontend-4', 'hud',
         'memory-math', 'musyx', 'physics', 'race', 'render', 'track']


def git(*a):
    return subprocess.run(['git', '-C', ROOT] + list(a), capture_output=True, text=True).stdout


def main():
    res = {x['addr']: x for x in json.load(open(sys.argv[1]))}
    lane_of = {}
    for l in LANES:
        for f in git('diff', '--name-only', 'native/core', 'native/c2-' + l, '--', 'game').split():
            if f.endswith('.c'):
                lane_of.setdefault(f, l)
    # round 1 lanes (native/r1-*): a file belongs to the first lane (batches before unblock tasks) whose diff against native/core changes it
    for b in sorted(git('branch', '--list', 'native/r1-*', '--format=%(refname:short)').split()):
        for f in git('diff', '--name-only', 'native/core', b, '--', 'game').split():
            if f.endswith('.c'):
                lane_of.setdefault(f, b[len('native/r1-'):])
    # round 2 lanes (native/r2-*, batches B before the unblock tasks U): the first lane that changes the file after the round 1 lanes
    for b in sorted(git('branch', '--list', 'native/r2-*', '--format=%(refname:short)').split()):
        for f in git('diff', '--name-only', 'native/core', b, '--', 'game').split():
            if f.endswith('.c'):
                lane_of.setdefault(f, b[len('native/'):])
    # round 3 lanes (native/r3-*): the same, after the round 2 lanes
    for b in sorted(git('branch', '--list', 'native/r3-*', '--format=%(refname:short)').split()):
        for f in git('diff', '--name-only', 'native/core', b, '--', 'game').split():
            if f.endswith('.c'):
                lane_of.setdefault(f, b[len('native/'):])
    # round 4 lanes (native/r4-*)
    for b in sorted(git('branch', '--list', 'native/r4-*', '--format=%(refname:short)').split()):
        for f in git('diff', '--name-only', 'native/core', b, '--', 'game').split():
            if f.endswith('.c'):
                lane_of.setdefault(f, b[len('native/'):])
    # round 5 lanes (native/r5-*, the conversion lanes B1..B4 and U1..U7; the test-case lanes U8..U12 add no functions)
    r5 = [b for b in sorted(git('branch', '--list', 'native/r5-*', '--format=%(refname:short)').split())
          if not re.match(r'native/r5-(U(8|9|10|11|12)-|integration)', b)]
    for b in r5 + ['r5-U1-render-chain-cont']:
        for f in git('diff', '--name-only', 'native/core', b, '--', 'game').split():
            if f.endswith('.c'):
                lane_of.setdefault(f, b[len('native/'):] if b.startswith('native/') else b)
    changed = git('diff', '--name-only', 'native/core', 'HEAD', '--', 'game').split()
    out = []
    for f in changed:
        if not f.endswith('.c') or f.startswith('game/native/') or not os.path.exists(os.path.join(ROOT, f)):
            continue
        s = open(os.path.join(ROOT, f), errors='replace').read()
        for m in INFO.finditer(s):
            addr = int(m.group(3), 16)
            r = res.get(addr)
            if r is None or r['status'] == 'NOTRUN':
                st, detail = 'NOTRUN', 'not run: the code phase builds only, the single test pass comes after it'
            elif r['status'] == 'PASS':
                st, detail = 'PASS', '%d cases' % r['cases']
            elif r['status'] == 'FAIL':
                st, detail = 'FAIL', '%d of %d cases failed' % (r['failed'], r['cases'])
            elif r['status'] == 'NOSRC':
                st, detail = 'NOSRC', 'no registry entry for diffcheck (a host function): compared with the unconverted port by its own targeted test'
            else:
                st, detail = r['status'], 'no call in the 22 sessions'
            out.append((m.group(2), f[5:], '0x%08X' % addr, lane_of.get(f, '?'), 'types.h' if 'native/types.h' in s else 'no emulated state', st, detail))
    out.sort(key=lambda x: (x[3], x[1], x[0]))
    with open(os.path.join(ROOT, 'tools', 'native', 'converted.tsv'), 'w') as f:
        f.write('function\tfile\trom\tlane\tkind\tdiffcheck\tdetail\n')
        for r in out:
            f.write('\t'.join(r) + '\n')
    import collections
    print(len(out), collections.Counter(r[5] for r in out))


if __name__ == '__main__':
    main()
