#!/opt/homebrew/bin/python3.13
"""Query points for tools/xtrack/ground_cmp: K random interior points of every drivable
poly (type not 5 / 6 / 15) of an N64 road resource, lifted UP ft (N64 world).
    ground_points.py ROAD.bin OUT.txt [K=3] [UP=2] [SEED=1]"""
import sys, os
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import n64road as R

def main():
    road, out = sys.argv[1], sys.argv[2]
    K = int(sys.argv[3]) if len(sys.argv) > 3 else 3
    up = float(sys.argv[4]) if len(sys.argv) > 4 else 2.0
    rng = np.random.default_rng(int(sys.argv[5]) if len(sys.argv) > 5 else 1)
    r = R.parse(open(road, 'rb').read())
    P = r['polys']; W = R.world_polys(r)
    rows = []
    for i, p in enumerate(W):
        if (P['flags'][i] & 15) in (5, 6, 15):
            continue
        for _ in range(K):
            t = rng.integers(1, len(p) - 1)
            a, b = rng.random(2)
            if a + b > 1: a, b = 1 - a, 1 - b
            q = p[0] + a * (p[t] - p[0]) + b * (p[t + 1] - p[0])
            rows.append((q[0], q[1] + up, q[2], i))
    with open(out, 'w') as f:
        for x, y, z, i in rows:
            f.write('%.4f %.4f %.4f\n' % (x, y, z))
    np.save(out + '.src.npy', np.array([r_[3] for r_ in rows]))
    print(len(rows), 'points')

main()
