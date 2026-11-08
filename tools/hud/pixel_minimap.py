#!/usr/bin/env python3
"""Pixel check of the decompiled minimap rasteriser against an emulator screenshot (doc 049).
Usage: pixel_minimap.py <full RDRAM dump> <rice screenshot png> [out.ppm [dx dy]]
Renders the 0x80109468 texture (python twin of gamecore/hud/hud.c, itself byte-validated) at the
element's x/y (320x240 HUD coords, x2 for 640x480) and classifies each texel's screen pixel."""
import sys, struct, zlib, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from minimap_model import run
def png_rgb(path):
    b = open(path, "rb").read(); assert b[:8] == b"\x89PNG\r\n\x1a\n"
    o = 8; idat = b""; W = H = 0
    while o < len(b):
        n = struct.unpack(">I", b[o:o+4])[0]; t = b[o+4:o+8]; c = b[o+8:o+8+n]; o += 12 + n
        if t == b"IHDR": W, H, bd, ct = struct.unpack(">IIBB", c[:10])
        elif t == b"IDAT": idat += c
    bpp = 3 if ct == 2 else 4
    raw = zlib.decompress(idat); stride = W * bpp; out = bytearray(); prev = bytearray(stride); p = 0
    for y in range(H):
        f = raw[p]; line = bytearray(raw[p+1:p+1+stride]); p += 1 + stride
        for i in range(stride):
            a = line[i-bpp] if i >= bpp else 0; up = prev[i]; c = prev[i-bpp] if i >= bpp else 0
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + up) & 255
            elif f == 3: line[i] = (line[i] + (a + up) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(up - c), abs(a - c), abs(a + up - 2*c)
                pr = a if pa <= pb and pa <= pc else (up if pb <= pc else c)
                line[i] = (line[i] + pr) & 255
        out += line; prev = line
    return W, H, bpp, out
d = open(sys.argv[1], "rb").read()
if d[0x400:0x404] != bytes.fromhex("3c088003"): d = b"".join(d[i:i+4][::-1] for i in range(0, len(d), 4))
w = lambda a: struct.unpack(">I", d[a & 0x7FFFFF:(a & 0x7FFFFF) + 4])[0]
h = lambda a: struct.unpack(">h", d[a & 0x7FFFFF:(a & 0x7FFFFF) + 2])[0]
obj = 0x801475D0; W = w(0x801161C4); tex = run(d, W, d[0x140A04])
ox, oy = h(obj + 0xE), h(obj + 0x10)
DX, DY = (int(sys.argv[4]), int(sys.argv[5])) if len(sys.argv) > 5 else (0, 0)   # screen-px placement offset (sprite draw not decompiled)
SW, SH, bpp, img = png_rgb(sys.argv[2]); sx = SW / 320.0; sy = SH / 240.0
def lum(x, y):
    i = (y * SW + x) * bpp; return 0.299*img[i] + 0.587*img[i+1] + 0.114*img[i+2]
stats = {0: [], 0xD: [], 0xE: []}
for r in range(W):
    for c in range(W):
        rt = W - 1 - r      # DL texrect at 0x80125D78: t0 = 63.0, dtdy = -1.0 (vertical flip)
        b = tex[rt * W // 2 + c // 2]; nib = (b >> 4) if c % 2 == 0 else (b & 15)
        X = int((ox + c + 0.5) * sx) + DX; Y = int((oy + r + 0.5) * sy) + DY
        stats.setdefault(nib, []).append(lum(X, Y))
for k in sorted(stats):
    v = stats[k]
    if v: print("texel %X: n=%4d mean screen luminance %.1f" % (k, len(v), sum(v)/len(v)))
road = stats[0xE]; bg = stats[0]
thr = (sum(road)/len(road) + sum(bg)/len(bg)) / 2
acc_road = sum(1 for v in road if v > thr) / len(road); acc_bg = sum(1 for v in bg if v <= thr) / len(bg)
print("threshold %.1f: road texels bright %.1f%%, empty texels not-bright %.1f%%" % (thr, 100*acc_road, 100*acc_bg))
if len(sys.argv) > 3:   # side-by-side crop: emulator | decomp texture (E=white, D=grey)
    cw, ch = int(W*sx), int(W*sy); X0, Y0 = int(ox*sx) + DX, int(oy*sy) + DY
    with open(sys.argv[3], "wb") as f:
        f.write(b"P6 %d %d 255\n" % (cw*2+4, ch))
        for y in range(ch):
            row = bytearray()
            for x in range(cw):
                i = ((Y0+y) * SW + X0 + x) * bpp; row += img[i:i+3]
            row += b"\xff\x00\xff" * 4
            for x in range(cw):
                c = int(x / sx); r = W - 1 - int(y / sy); b = tex[r * W // 2 + c // 2]; nib = (b >> 4) if c % 2 == 0 else (b & 15)
                row += {0xE: b"\xe0\xe0\xe0", 0xD: b"\x60\x60\x60"}.get(nib, b"\x10\x10\x30")
            f.write(row)
    print("wrote", sys.argv[3])
