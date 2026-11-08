#!/usr/bin/env python3
"""callsites.py NAME [N] — every jal NAME in the game image with the N
instructions before it (argument setup), disassembled by mdis2's engine."""
import gzip, json, os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
t = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
d = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
a = t[sys.argv[1]]['addr']; N = int(sys.argv[2]) if len(sys.argv) > 2 else 10
for k, v in sorted(t.items(), key=lambda x: x[1]['addr']):
    for pc in range(v['addr'], v['addr'] + v['size'], 4):
        w = int.from_bytes(d[pc & 0x1FFFFFFF:(pc & 0x1FFFFFFF) + 4], 'big')
        if w >> 26 == 3 and (0x80000000 | ((w & 0x3FFFFFF) << 2)) == a:
            out = subprocess.run([sys.executable, os.path.join(HERE, 'mdis2.py'), '%08X' % v['addr']], capture_output=True, text=True).stdout.splitlines()
            i = next(j for j, l in enumerate(out) if l.startswith('%08X' % pc))
            print('--- in %s' % k); print('\n'.join(out[max(0, i - N):i + 2]))
