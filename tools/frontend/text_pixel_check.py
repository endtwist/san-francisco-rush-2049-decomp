#!/usr/bin/env python3
"""Pixel check of decompiled draw output vs an emulator screenshot.

Reads the differential harness's verbose call log (stdin) for one draw
function, takes every draw_text(x, y, str) call (N64 320x240 UI space) plus
the colour state in effect, and checks in the emulator capture (640x480 RGB,
mupen64plus READ_SCREEN, bottom-up) that the rendered glyphs of that string
start at screen column 2*x within the row band of 2*y.

Glyph detector: the menu font is drawn silver/white (R,G,B all > 0x60,
low saturation) on blue or dark pills. Strings drawn in colour 0x16
(gold-on-yellow highlight) and strings drawn off-screen are reported SKIP.
usage: fe_diff -v <scenario> | text_pixel_check.py <shot.raw[.gz]> [tol_px]
exit 0 if every checked string matches within tol (default 2 px @640).
"""
import sys, re, gzip
W, H = 640, 480
path = sys.argv[1]
tol = int(sys.argv[2]) if len(sys.argv) > 2 else 2
raw = (gzip.open(path, 'rb') if path.endswith('.gz') else open(path, 'rb')).read()
def px(x, y):
    o = ((H - 1 - y) * W + x) * 3
    return raw[o], raw[o + 1], raw[o + 2]
def glyph(x, y):
    if not (0 <= x < W and 0 <= y < H): return False
    r, g, b = px(x, y)
    return r > 0x60 and g > 0x60 and b > 0x60 and max(r, g, b) - min(r, g, b) < 0x40
color = 1; font = 10; calls = []
for line in sys.stdin:
    m = re.search(r'call ([0-9A-F]{8}) (\S+)\s+a=([0-9A-F]{8}),([0-9A-F]{8}),([0-9A-F]{8})', line)
    if not m: continue
    tgt, a0, a1, a2 = m.group(1), int(m.group(3), 16), int(m.group(4), 16), int(m.group(5), 16)
    if tgt == '800B74A0': color = a0
    elif tgt == '800B7360': color = 1
    elif tgt == '800B42F0': font = a0
    elif tgt == '800B71D4':
        x = a0 - 0x10000 if a0 & 0x8000 else a0 & 0xFFFF
        y = a1 - 0x10000 if a1 & 0x8000 else a1 & 0xFFFF
        calls.append((x, y, color, font))
bad = 0; checked = 0
for (x, y, col, fnt) in calls:
    if col == 0x16 or x < 0 or y < 0 or x >= 320 or y >= 240:
        print(f'SKIP draw_text({x},{y}) colour {col:#x}'); continue
    band = range(2 * y + 6, 2 * y + 24)
    first = None
    for cx in range(max(0, 2 * x - 6), min(W, 2 * x + 30)):
        if sum(1 for ry in band if glyph(cx, ry)) >= 2:
            first = cx; break
    checked += 1
    ok = first is not None and abs(first - 2 * x) <= tol
    bad += not ok
    print(f'{"OK  " if ok else "BAD "} draw_text({x},{y}): expect col {2*x}, glyphs start at {first}')
print(f'{checked} strings checked, {bad} mismatched')
sys.exit(1 if bad or checked == 0 else 0)
