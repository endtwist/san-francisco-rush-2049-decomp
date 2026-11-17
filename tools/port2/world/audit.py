#!/usr/bin/env python3
"""audit.py — guard against vacuous PASSes. Runs the batch oracle (built by
game/tests/oracle_world/test.sh) verbosely and records per function: differentials,
how many of them the ROM reference actually changed RDRAM in, bytes changed, and
distinct ROM instruction counts (paths). A void function whose REF never writes
RDRAM on any context passes even as an empty stub, so status.py does not count it
as validated (see data/rejected.json for candidates refused on that ground).
Writes data/effect.json."""
import collections, json, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen  # noqa: E402

def main():
    exe = os.path.join(gen.BUILD, 'make', 'oracle')
    env = dict(os.environ, ROOT=gen.ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'))
    out = subprocess.run([exe, os.path.join(gen.OUT, 'test', 'cases.txt'), '-v', '-a',
                          os.path.join(gen.OUT, 'test', 'ipa_maps.txt')], capture_output=True, text=True, env=env).stdout
    s = collections.defaultdict(lambda: {'diffs': 0, 'writing': 0, 'bytes': 0, 'paths': set()})
    for m in re.finditer(r'^  (?:PASS|FAIL) (\w+)[(<].*?REF ok \((\d+) instr, (\d+) bytes changed\)', out, re.M):
        v = s[m.group(1)]
        v['diffs'] += 1; v['writing'] += int(m.group(3)) > 0; v['bytes'] += int(m.group(3)); v['paths'].add(int(m.group(2)))
    res = {n: dict(v, paths=len(v['paths'])) for n, v in s.items()}
    json.dump(res, open(os.path.join(gen.DATA, 'effect.json'), 'w'), indent=1, sort_keys=True)
    for n, v in sorted(res.items()):
        print('%-24s diffs=%d writing=%d bytes=%d paths=%d' % (n, v['diffs'], v['writing'], v['bytes'], v['paths']))

if __name__ == '__main__':
    main()
