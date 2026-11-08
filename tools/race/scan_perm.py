"""Search the whole window for 8-element arrays (any stride) that are a
permutation of 0..7 or 1..8 in attract samples (python3.14 + numpy)."""
from winlib import *
import collections, sys, numpy as np
d = sys.argv[1] if len(sys.argv) > 1 else '/tmp/m64ctl/play'
lo, hi = (int(sys.argv[2]), int(sys.argv[3])) if len(sys.argv) > 3 else (300, 6400)
NC = int(sys.argv[4]) if len(sys.argv) > 4 else 8
ws = [w for w in list_wins(d) if lo <= w[0] <= hi]
mats = [np.frombuffer(load_win(p).d, dtype=np.uint8) for _, p in ws]
strides = sorted(set(list(range(1, 0x81)) + [0x90,0xA0,0xB0,0xC0,0xD0,0xE0,0xF0,0x100,0x14C,0x200,0x3B8,0x808]))
res = collections.Counter()
for size, dt in ((1, '>u1'), (2, '>u2'), (4, '>u4')):
    for s in strides:
        if s % size: continue
        for m in mats:
            N = len(m) - s * (NC-1) - size
            N -= N % size
            vals = [m[k*s: k*s + N].view(dt).astype(np.int64) for k in range(NC)]
            V = np.sort(np.stack(vals), axis=0)
            ok = np.all(V == np.arange(NC)[:, None], axis=0) | np.all(V == np.arange(1, NC+1)[:, None], axis=0)
            for j in np.nonzero(ok)[0]:
                res[(WIN_BASE + j * size, s, size)] += 1
print(len(ws), 'samples')
for k, c in res.most_common(60):
    if c >= len(ws) // 4:
        print('0x%08X stride 0x%X size %d : %d samples' % (k[0], k[1], k[2], c))
