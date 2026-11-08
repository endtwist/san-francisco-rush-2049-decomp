#!/usr/bin/env python3
"""Top-down plot of every arcade track's drone path (TRACKS/<slot>/dpath.rom),
one panel per slot, for one CHD.  Needs PIL (use /opt/homebrew/bin/python3.13).

dpath.rom (reversed): u16 npoints, u16 0, u32 1, u32 0, u16 ?, u16 ?, u32 0, u32 0,
then npoints x 24-byte records {f32 x, f32 y, f32 z(up), f32 dist?, u32 2, u16 i, u16 j}
starting at 0x18; the file is zero-padded to 384000 bytes.
XPATH/xpath<N>.rwm (SE/TE, the drone paths those editions actually record/use):
records of 100 bytes after a variable-length header (0x29 in xpath1), {f32 x, f32 y(up), f32 z, ...}; zero-terminated.
xpath (x, z) corresponds to dpath (x, y).
usage: dpath_plot.py <chd> <out.png> [--xpath | --dev]   (--dev: TRACKS/DEV/<slot>)
"""
import os, struct, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fsys
from PIL import Image, ImageDraw


def read_dpath(data):
    n = struct.unpack_from('<H', data, 0)[0]
    pts = []
    for i in range(n):
        o = 0x18 + 24 * i
        if o + 24 > len(data):
            break
        x, y, z, w = struct.unpack_from('<4f', data, o)
        pts.append((x, y, z))
    return pts


def _xpath_start(data):
    """Header length varies with the number of sub-paths (u32 @8); pick the
    first offset whose 100-byte-strided float triples form a smooth path that
    spreads in both x and z (y is the small 'up' component)."""
    import math
    for o in range(0x10, 0x400):
        pts = []
        for k in range(60):
            q = o + 100 * k
            if q + 12 > len(data):
                break
            v = struct.unpack_from('<3f', data, q)
            if not all(math.isfinite(c) and abs(c) < 1e5 for c in v):
                break
            if pts and max(abs(v[i] - pts[-1][i]) for i in range(3)) > 150:
                break
            pts.append(v)
        if len(pts) < 60:
            continue
        span = [max(p[i] for p in pts) - min(p[i] for p in pts) for i in range(3)]
        if min(span[0], span[2]) > 50 and span[1] < 0.5 * (span[0] + span[2]):
            return o
    return None


def read_xpath(data):
    pts, o = [], _xpath_start(data)
    if o is None:
        return pts
    while o + 12 <= len(data):
        x, y, z = struct.unpack_from('<3f', data, o)
        if x == 0 and y == 0 and z == 0:
            break
        pts.append((x, z, y))
        o += 100
    return pts


def main():
    chd, out = sys.argv[1], sys.argv[2]
    use_x = '--xpath' in sys.argv
    dev = 'DEV/' if '--dev' in sys.argv else ''
    fs = fsys.Fsys(chd)
    tmp = tempfile.mkdtemp()
    panels = []
    for slot in ['TRACK%d' % i for i in range(1, 9)]:
        try:
            if use_x:
                fid, h = fs.lookup('/XPATH/xpath%s.rwm' % slot[5:])
            else:
                fid, h = fs.lookup('/TRACKS/%s%s/dpath.rom' % (dev, slot))
        except KeyError:
            continue
        p = os.path.join(tmp, 'd.bin')
        fs.extract(h, p)
        d = open(p, 'rb').read()
        os.remove(p)
        pts = (read_xpath(d) if use_x else read_dpath(d)) if len(d) > 0x30 else []
        panels.append((slot, pts))
    W = 400
    img = Image.new('RGB', (W * 4, W * 2 + 40), (255, 255, 255))
    dr = ImageDraw.Draw(img)
    dr.text((10, W * 2 + 15), os.path.basename(chd) + ('  drone paths (XPATH/xpathN.rwm), x right, z up' if use_x else '  drone paths (TRACKS/%s<slot>/dpath.rom), x right, y up' % dev), fill=(0, 0, 0))
    for k, (slot, pts) in enumerate(panels):
        ox, oy = (k % 4) * W, (k // 4) * W
        dr.rectangle([ox, oy, ox + W - 1, oy + W - 1], outline=(180, 180, 180))
        label = '%s  n=%d' % (slot, len(pts))
        if len(pts) >= 2:
            xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
            s = (W - 40) / max(max(xs) - min(xs), max(ys) - min(ys), 1)
            cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
            q = [(ox + W / 2 + (x - cx) * s, oy + W / 2 - (y - cy) * s) for x, y, z in pts]
            dr.line(q, fill=(200, 30, 30), width=2)
            dr.ellipse([q[0][0] - 4, q[0][1] - 4, q[0][0] + 4, q[0][1] + 4], fill=(0, 120, 0))
            label += '  span %.0f x %.0f' % (max(xs) - min(xs), max(ys) - min(ys))
        dr.text((ox + 6, oy + 6), label, fill=(0, 0, 0))
    img.save(out)
    for slot, pts in panels:
        print(slot, len(pts))


if __name__ == '__main__':
    main()
