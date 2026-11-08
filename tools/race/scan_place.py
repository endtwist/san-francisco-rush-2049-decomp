"""Scan the per-car struct (0x808 stride, 8 cars) for fields whose 8 values
form a permutation (place candidates) in the attract windows."""
from winlib import *
import collections
ws = list_wins('/tmp/m64ctl/play')
ws = [w for w in ws if 300 <= w[0] <= 6400]
hits = collections.Counter(); changes = collections.Counter()
prev = {}
for fr, p in ws:
    m = load_win(p)
    for off in range(0, 0x808):
        for kind, n in (('b', 1), ('h', 2), ('w', 4)):
            if off % n: continue
            f = {'b': m.u8, 'h': m.u16, 'w': m.u32}[kind]
            v = tuple(f(car(i) + off) for i in range(8))
            if sorted(v) in (list(range(8)), list(range(1, 9))):
                hits[(off, kind)] += 1
                if prev.get((off, kind)) not in (None, v): changes[(off, kind)] += 1
                prev[(off, kind)] = v
print(len(ws), 'samples')
for k, c in hits.most_common(30):
    print('car+0x%03X %s perm in %d samples, changed %d' % (k[0], k[1], c, changes[k]))
