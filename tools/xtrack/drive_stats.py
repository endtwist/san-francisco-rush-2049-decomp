#!/opt/homebrew/bin/python3.13
"""Trajectory comparison for tools/xtrack/drive_cmp output (docs/094-xtrack-plan.md sec. 5).
    drive_stats.py LOG [ref=real]
For every variant vs the reference: per car, the position difference at chosen ticks, the
first tick with |dpos| > 1 ft and > 10 ft, distance driven, minimum y (fell out?)."""
import sys, collections
import numpy as np

rows = collections.defaultdict(dict)
for line in open(sys.argv[1]):
    if line.startswith('#') or not line.strip():
        continue
    f = line.split()
    v, t, c, x, y, z, sp, pl = f[:8]
    rd = float(f[8]) if len(f) > 8 else 0.0
    rows[v][(int(t), int(c))] = (float(x), float(y), float(z), float(sp), int(pl), rd)
ref = sys.argv[2] if len(sys.argv) > 2 else 'real'
R = rows[ref]
ticks = sorted({t for t, c in R}); cars = sorted({c for t, c in R})
for v in rows:
    if v == ref:
        continue
    V = rows[v]
    print('== %s vs %s' % (v, ref))
    for c in cars:
        d = []; drv = 0; prev = None; miny = 1e9; dist_ref = 0; pr = None
        for t in ticks:
            if (t, c) not in V or (t, c) not in R:
                continue
            a, b = np.array(R[(t, c)][:3]), np.array(V[(t, c)][:3])
            d.append((t, np.linalg.norm(a - b)))
            if prev is not None: drv += np.linalg.norm(b - prev)
            if pr is not None: dist_ref += np.linalg.norm(a - pr)
            prev, pr = b, a; miny = min(miny, b[1])
        d = np.array(d)
        f1 = d[d[:, 1] > 1, 0]; f10 = d[d[:, 1] > 10, 0]
        at = {t: d[d[:, 0] == t, 1][0] for t in (600, 1200, 1800, 2400, 3000, 3600) if (d[:, 0] == t).any()}
        tl = ticks[-1]
        print(' car %d%s: driven %.0f ft (ref %.0f), race dist at end %.0f (ref %.0f), first |d|>1ft t=%s, >10ft t=%s, min y %.1f, |d| at %s' % (
            c, ' (player)' if R[(ticks[0], c)][4] else '', drv, dist_ref, V[(tl, c)][5], R[(tl, c)][5],
            int(f1[0]) if len(f1) else '-', int(f10[0]) if len(f10) else '-', miny,
            ' '.join('%d:%.2f' % kv for kv in at.items())))
