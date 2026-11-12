#!/opt/homebrew/bin/python3.13
"""Validate tools/xtrack/road_convert.py on arcade TE TRACK1 against the N64 ROM's own track1
road resource (docs/093-n64-road-format.md sec. 4). Ground truth: arcade TRACK1 and N64 track1 are the same course.

    validate_track1.py [--chd sf2049-chd/sf2049te.chd] [--out /tmp/xtrack-val]

Steps (the raw arcade roaddat goes to a temporary directory outside the repo and is deleted):
  1. convert arcade TRACK1 -> OUT/track1_conv.bin; N64 track1 with only its quadtree rebuilt
     -> OUT/track1_requad.bin (control for the synthesized quadtree)
  2. segments: per field, |N64 - converted| over the N64 segments whose origin equals an arcade
     PATH origin and whose successor does too ("forward pairs": same p0 -> p1 on both)
  3. polygons / vertices: shared polygons and vertices
  4. ground query (the decompiled 0x800C6AA0, bit-exact vs the ROM) on both resources:
     a) centre-band road points of the shared segments, b) points on every drivable N64 poly
Prints a report; writes OUT/validate_track1.json.
"""
import argparse, json, os, subprocess, sys, tempfile
import numpy as np
from scipy.spatial import cKDTree

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, 'tools', 'arcade'))
import n64road as R
import road_convert as RC

N64_T1 = os.path.join(ROOT, 'Rush2049-Mac/Resources/data/res/139_road_TRACK1.bin')
DATA = os.path.join(ROOT, 'Rush2049-Mac/Resources/data/code/gamecode/data_8010FD80.bin')
NAMES = ['origin.x', 'origin.y', 'origin.z'] + ['frame%d' % i for i in range(9)] + \
        ['ve.x', 've.y', 've.z', 'vl.x', 'vl.y', 'vl.z', 'vr.x', 'vr.y', 'vr.z'] + R.SEG_FIELDS[5:]


def build_ground_cmp(bdir):
    exe = os.path.join(bdir, 'ground_cmp')
    subprocess.run(['cc', '-std=c11', '-O2', '-ffp-contract=off', '-I' + os.path.join(ROOT, 'gamecore/track'), '-o', exe,
                    os.path.join(HERE, 'ground_cmp.c'), os.path.join(ROOT, 'gamecore/track/track_collision.c'),
                    os.path.join(ROOT, 'gamecore/track/track_mem.c'), '-lm'], check=True, timeout=300)
    return exe


def ground(exe, road, pts):
    inp = ''.join('%.4f %.4f %.4f\n' % tuple(p) for p in pts)
    out = subprocess.run([exe, DATA, road], input=inp, capture_output=True, text=True, timeout=600).stdout
    a = np.array([[float(x) for x in l.split()] for l in out.splitlines()])
    return dict(hit=a[:, 0] > 0, surf=a[:, 1].astype(int), h=a[:, 3], up=a[:, 7:10])


def gstats(A, B):
    both = A['hit'] & B['hit']
    dh = np.abs(A['h'] - B['h'])[both]
    na = A['up'][both] / np.linalg.norm(A['up'][both], axis=1, keepdims=True)
    nb = B['up'][both] / np.linalg.norm(B['up'][both], axis=1, keepdims=True)
    ang = np.degrees(np.arccos(np.clip((na * nb).sum(1), -1, 1)))
    return dict(points=int(len(A['h'])), ground_a=int(A['hit'].sum()), ground_b=int(B['hit'].sum()), both=int(both.sum()),
                dh_exact=float((dh == 0).mean()), dh_lt_1_32=float((dh < 1 / 32).mean()), dh_lt_0_5=float((dh < .5).mean()),
                dh_lt_2=float((dh < 2).mean()), dh_median=float(np.median(dh)), dh_p99=float(np.percentile(dh, 99)),
                normal_deg_median=float(np.median(ang)), normal_deg_p99=float(np.percentile(ang, 99)),
                normal_lt_1deg=float((ang < 1).mean()), surf_equal=float((A['surf'][both] == B['surf'][both]).mean()))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--chd', default=os.path.join(ROOT, 'sf2049-chd', 'sf2049te.chd'))
    ap.add_argument('--out', default='/tmp/xtrack-val')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    import fsys
    with tempfile.TemporaryDirectory() as tmp:
        fs = fsys.Fsys(a.chd)
        fid, h = fs.lookup('/TRACKS/TRACK1/roaddat.rom')
        p = os.path.join(tmp, 'roaddat.rom'); fs.extract(h, p)
        block = RC.parse_blocks(open(p, 'rb').read())[0]
    conv, crep = RC.convert(block)
    open(os.path.join(a.out, 'track1_conv.bin'), 'wb').write(conv)
    n64b = open(N64_T1, 'rb').read()
    req, _ = RC.requadtree(n64b)
    open(os.path.join(a.out, 'track1_requad.bin'), 'wb').write(req)
    rep = dict(converter={k: v for k, v in crep.items() if k != 'poly_source_surface'})
    r, c = R.parse(n64b), R.parse(conv)
    rep['n64_header'], rep['conv_header'] = r['header'], c['header']

    # 2. segments
    S = r['segs']; C = np.array([RC.convert_path(x) for x in block['paths']])
    d, j = cKDTree(C[:, 0:3]).query(S[:, 0:3])
    m = d < 0.01
    fwd = [i for i in range(len(S) - 1) if m[i] and m[i + 1] and j[i + 1] == j[i] + 1]
    D = np.abs(S[fwd] - C[j[fwd]])
    rep['segments'] = dict(n64=len(S), arcade=len(C), origin_equal=int(m.sum()), forward_pairs=len(fwd),
                           fields={NAMES[k]: dict(max=float(D[:, k].max()), p99=float(np.percentile(D[:, k], 99)))
                                   for k in range(33)})
    # 3. polygons / vertices
    WR, WC = R.world_polys(r), R.world_polys(c)
    tree = cKDTree(np.concatenate(WC))
    dv = tree.query(np.concatenate(WR))[0]
    cc = np.array([w.mean(0) for w in WC]); rc = np.array([w.mean(0) for w in WR])
    dd, jj = cKDTree(cc).query(rc)
    same = [(i, int(jj[i])) for i in range(len(WR)) if dd[i] < 0.1 and len(WR[i]) == len(WC[jj[i]])
            and cKDTree(WC[jj[i]]).query(WR[i])[0].max() < 0.1]
    fl_eq = sum(r['polys']['flags'][i] == c['polys']['flags'][k] for i, k in same)
    rep['polygons'] = dict(n64=len(WR), conv=len(WC), n64_verts_within_0_1ft=float((dv < .1).mean()),
                           n64_verts_within_1_32ft=float((dv < 1 / 32).mean()), same_polygon_0_1ft=len(same),
                           same_polygon_flags_equal=int(fl_eq))
    # 4. ground query
    exe = build_ground_cmp(a.out)
    rng = np.random.default_rng(2)
    pts = []
    for i in fwd:
        o = S[i, 0:3]; M = S[i, 3:12].reshape(3, 3); L = np.linalg.norm(S[i + 1, 0:3] - o)
        for _ in range(6):
            pts.append(o + M[0] * rng.uniform(-0.45, 0.45) * 2 * S[i, 21] + M[2] * rng.uniform(0, 1) * L + [0, 2.0, 0])
    rep['ground_road'] = {}
    G = {v: ground(exe, f, pts) for v, f in (('real', N64_T1), ('requad', os.path.join(a.out, 'track1_requad.bin')),
                                             ('conv', os.path.join(a.out, 'track1_conv.bin')))}
    rep['ground_road'] = dict(requad=gstats(G['real'], G['requad']), conv=gstats(G['real'], G['conv']))
    pts2 = []
    for i, w in enumerate(WR):
        if (r['polys']['flags'][i] & 15) in (5, 6, 15):
            continue
        for _ in range(3):
            t = rng.integers(1, len(w) - 1); u, v = rng.random(2)
            if u + v > 1: u, v = 1 - u, 1 - v
            pts2.append(w[0] + u * (w[t] - w[0]) + v * (w[t + 1] - w[0]) + [0, 2.0, 0])
    G2 = {v: ground(exe, f, pts2) for v, f in (('real', N64_T1), ('requad', os.path.join(a.out, 'track1_requad.bin')),
                                               ('conv', os.path.join(a.out, 'track1_conv.bin')))}
    rep['ground_all_drivable'] = dict(requad=gstats(G2['real'], G2['requad']), conv=gstats(G2['real'], G2['conv']))
    json.dump(rep, open(os.path.join(a.out, 'validate_track1.json'), 'w'), indent=1, default=int)
    print(json.dumps({k: v for k, v in rep.items() if k != 'segments'}, indent=1, default=int))
    print('segments:', {k: v for k, v in rep['segments'].items() if k != 'fields'})
    for k, v in rep['segments']['fields'].items():
        print('  %-8s max %.3g  p99 %.3g' % (k, v['max'], v['p99']))


if __name__ == '__main__':
    main()
