#!/usr/bin/env python3
"""Top-down plot of instance placements in TRACKS/[DEV/]<slot>/worlds.rom.

worlds.rom (reversed): instance records, each = name (NUL-terminated, padded),
a 3x3 float rotation matrix, a float position, then index/flags.  Records are
found by scanning for orthonormal 3x3 matrices; the following 3 floats are the
position.  Plotted as (pos[0], -pos[2]) i.e. x right, -z up, with the slot's
dpath.rom drawn on top as (x, y) after the axis mapping found to align them.
usage: worlds_plot.py <chd> <out.png> [--dev]
"""
import math, os, struct, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fsys
from dpath_plot import read_dpath
from PIL import Image, ImageDraw


def read_worlds(d):
    out = []
    o = 0
    while o + 48 <= len(d):
        m = struct.unpack_from('<12f', d, o)
        r = [m[0:3], m[3:6], m[6:9]]
        ok = all(math.isfinite(x) for x in m)
        if ok:
            ok = all(abs(sum(a * a for a in row) - 1) < 1e-3 for row in r) and \
                 abs(sum(r[0][i] * r[1][i] for i in range(3))) < 1e-3 and \
                 all(abs(x) < 1e5 for x in m[9:12])
        if ok:
            out.append(m[9:12]); o += 48
        else:
            o += 4
    return out


def main():
    chd, outp = sys.argv[1], sys.argv[2]
    dev = 'DEV/' if '--dev' in sys.argv else ''
    fs = fsys.Fsys(chd)
    tmp = tempfile.mkdtemp()
    W = 400
    img = Image.new('RGB', (W * 4, W * 2 + 30), 'white'); dr = ImageDraw.Draw(img)
    dr.text((8, 2 * W + 10), '%s TRACKS/%s<slot>/worlds.rom instance positions (blue, x right / -z up) + dpath (red)' %
            (os.path.basename(chd), dev), fill=(0, 0, 0))
    for k in range(8):
        slot = 'TRACK%d' % (k + 1)
        ox, oy = (k % 4) * W, (k // 4) * W
        dr.rectangle([ox, oy, ox + W - 1, oy + W - 1], outline=(170, 170, 170))
        try:
            fid, h = fs.lookup('/TRACKS/%s%s/worlds.rom' % (dev, slot))
        except KeyError:
            dr.text((ox + 5, oy + 5), slot + ' (no worlds.rom)', fill=(0, 0, 0)); continue
        f = os.path.join(tmp, 'w'); fs.extract(h, f); d = open(f, 'rb').read()
        P = [(p[0], -p[2]) for p in read_worlds(d)]
        try:
            fid, h = fs.lookup('/TRACKS/%s%s/dpath.rom' % (dev, slot)); fs.extract(h, f)
            D = [(x, y) for x, y, z in read_dpath(open(f, 'rb').read())]
        except KeyError:
            D = []
        if not P:
            dr.text((ox + 5, oy + 5), slot + ' no instances', fill=(0, 0, 0)); continue
        xs = [p[0] for p in P]; ys = [p[1] for p in P]
        s = (W - 30) / max(max(xs) - min(xs), max(ys) - min(ys), 1)
        cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
        T = lambda x, y: (ox + W / 2 + (x - cx) * s, oy + W / 2 - (y - cy) * s)
        for x, y in P:
            X, Y = T(x, y); dr.ellipse([X - 1.5, Y - 1.5, X + 1.5, Y + 1.5], fill=(30, 30, 200))
        if len(D) > 1:
            dr.line([T(x, y) for x, y in D], fill=(220, 0, 0), width=1)
        dr.text((ox + 5, oy + 5), '%s inst=%d span %.0fx%.0f' % (slot, len(P), max(xs) - min(xs), max(ys) - min(ys)), fill=(0, 0, 0))
    img.save(outp)


if __name__ == '__main__':
    main()
