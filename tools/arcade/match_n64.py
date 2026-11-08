#!/usr/bin/env python3
"""Match each arcade course (drone path) against the N64 levels' geometry.

For every arcade path (dpath.rom per slot for each CHD, plus XPATH xpathN.rwm
for SE/TE) and every N64 level mesh (Rush2049-Mac/Sources/Resources/<lvl>_mesh.json,
read-only), try the 8 axis-aligned orientations (4 rotations x mirror) with
the scale fixed at 1 (both games use feet-sized units) and the translation that
best aligns bounding-box centres, then a small translation search.  Score =
share of path points that land on (dilated) N64 triangle coverage.
Writes match_n64.txt and match_n64.png.  Needs numpy + PIL (python3.13).
"""
import json, os, struct, sys, tempfile
import numpy as np
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fsys
from dpath_plot import read_dpath, read_xpath

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
RES = os.path.join(ROOT, 'Rush2049-Mac', 'Sources', 'Resources')
LEVELS = ['track%d' % i for i in range(1, 7)] + ['obstacle1'] + ['stunt%d' % i for i in range(1, 5)] + \
         ['battle%d' % i for i in range(1, 9)]
CELL = 10.0   # ft per raster cell


def raster(level):
    m = json.load(open(os.path.join(RES, level + '_mesh.json')))
    tris = np.array([[[p[0], -p[2]] for p in t['p']] for t in m['triangles']], dtype=np.float64)  # x east, north up
    lo = tris.reshape(-1, 2).min(0) - 200; hi = tris.reshape(-1, 2).max(0) + 200
    W, H = (((hi - lo) / CELL).astype(int) + 1)
    img = Image.new('L', (W, H), 0); dr = ImageDraw.Draw(img)
    for t in tris:
        q = [((x - lo[0]) / CELL, (hi[1] - y) / CELL) for x, y in t]
        dr.polygon(q, fill=255)
    a = np.array(img) > 0
    d = a.copy()                           # dilate by 1 cell (10 ft)
    for _ in range(1):
        e = d.copy()
        e[1:] |= d[:-1]; e[:-1] |= d[1:]; e[:, 1:] |= d[:, :-1]; e[:, :-1] |= d[:, 1:]
        d = e
    return dict(lo=lo, hi=hi, mask=d, img=img)


def orients(p):
    x, y = p[:, 0], p[:, 1]
    base = [np.c_[x, y], np.c_[-y, x], np.c_[-x, -y], np.c_[y, -x]]
    return [(k, b) for k, b in enumerate(base)] + [(k + 4, np.c_[-b[:, 0], b[:, 1]]) for k, b in enumerate(base)]


def score(pts, R):
    m = R['mask']; H, W = m.shape
    cx = ((pts[:, 0] - R['lo'][0]) / CELL).astype(int)
    cy = ((R['hi'][1] - pts[:, 1]) / CELL).astype(int)
    ok = (cx >= 0) & (cx < W) & (cy >= 0) & (cy < H)
    hit = np.zeros(len(pts), bool); hit[ok] = m[cy[ok], cx[ok]]
    return hit.mean()


def best_fit(path, R):
    best = (0, None, None)
    rc = (R['lo'] + R['hi']) / 2
    for k, p in orients(path):
        c = (p.min(0) + p.max(0)) / 2
        q0 = p - c + rc
        for dx in range(-600, 601, 100):
            for dy in range(-600, 601, 100):
                s = score(q0 + [dx, dy], R)
                if s > best[0]:
                    best = (s, k, q0 + [dx, dy])
    # refine
    s0, k, q = best
    if q is None:
        return best
    for dx in range(-90, 91, 30):
        for dy in range(-90, 91, 30):
            s = score(q + [dx, dy], R)
            if s > best[0]:
                best = (s, k, q + [dx, dy])
    return best


def arcade_paths():
    out = []
    tmp = tempfile.mkdtemp()
    for chd in ['sf2049', 'sf2049se', 'sf2049te']:
        fs = fsys.Fsys(os.path.join(ROOT, 'sf2049-chd', chd + '.chd'))
        for i in range(1, 9):
            for kind, path, rd in (('dpath', '/TRACKS/TRACK%d/dpath.rom' % i, read_dpath),
                                   ('DEVdpath', '/TRACKS/DEV/TRACK%d/dpath.rom' % i, read_dpath),
                                   ('xpath', '/XPATH/xpath%d.rwm' % i, read_xpath)):
                try:
                    fid, h = fs.lookup(path)
                except KeyError:
                    continue
                f = os.path.join(tmp, 'p.bin'); fs.extract(h, f)
                d = open(f, 'rb').read(); os.remove(f)
                pts = rd(d) if len(d) > 0x30 else []
                if len(pts) < 20:
                    continue
                a = np.array([(x, y) for x, y, z in pts])
                # drop teleport jumps between sub-paths (xpath files hold several)
                keep = np.r_[True, np.hypot(*np.diff(a, axis=0).T) < 200]
                out.append(('%s %s T%d' % (chd, kind, i), a[keep]))
    return out


def main():
    Rs = {l: raster(l) for l in LEVELS}
    paths = arcade_paths()
    lines, sheet = [], []
    for name, a in paths:
        res = sorted(((best_fit(a, Rs[l]), l) for l in LEVELS), key=lambda r: -r[0][0])
        (s, k, q), lvl = res[0]
        runner = '%s %.2f' % (res[1][1], res[1][0][0])
        line = '%-24s n=%4d span %5.0fx%5.0f  best %-9s %.2f (orient %d)  next %s' % (
            name, len(a), *(a.max(0) - a.min(0)), lvl, s, k, runner)
        print(line); lines.append(line)
        sheet.append((name, lvl, s, q))
    open(os.path.join(HERE, 'match_n64.txt'), 'w').write(
        '# arcade drone path vs N64 level geometry (fraction of path points on N64 road/geometry, 10 ft tolerance)\n'
        '# orient k: 0-3 = rotate k*90 deg CCW, 4-7 = same then mirror x\n' + '\n'.join(lines) + '\n')
    T = 260; cols = 6
    img = Image.new('RGB', (T * cols, T * ((len(sheet) + cols - 1) // cols)), 'white')
    for i, (name, lvl, s, q) in enumerate(sheet):
        R = Rs[lvl]
        base = R['img'].convert('RGB').point(lambda v: 220 if v == 0 else 120)
        dr = ImageDraw.Draw(base)
        pts = [((x - R['lo'][0]) / CELL, (R['hi'][1] - y) / CELL) for x, y in q]
        dr.line(pts, fill=(220, 0, 0), width=max(2, int(max(base.size) / 150)))
        base.thumbnail((T - 4, T - 24))
        ox, oy = (i % cols) * T, (i // cols) * T
        img.paste(base, (ox + 2, oy + 20))
        ImageDraw.Draw(img).text((ox + 2, oy + 2), '%s -> %s %.2f' % (name.replace('sf2049', ''), lvl, s), fill=(0, 0, 0))
    img.save(os.path.join(HERE, 'match_n64.png'))


if __name__ == '__main__':
    main()
