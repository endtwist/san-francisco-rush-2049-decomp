"""tools/native/road_palette_index.py [RESOURCES_DIR] -- the palette index car_draw_cb's palette_pick takes from every road polygon: Car.sound_flags[w] = CollPoly.cnt (cnt & 0x7FF when cnt & 0x30),
palette_pick reads (flags & 0xF800) >> 11. Per road resource: the counts header (six big-endian u16), the polygon table (24-byte CollPoly
records after the segments (132 bytes) and grid cells (20 bytes): road_tables_init), and the maximum index over its polygons. A palette has 26
words (venue_palettes): the proof of render/car_draw_cb.c palette_pick rests on every maximum being below 26."""
import collections
import glob
import os
import struct
import sys

RES = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../Rush2049-Mac/Resources/data/res')
worst = 0
for f in sorted(glob.glob(os.path.join(RES, '1[3-5][0-9]_road_*.bin'))):
    b = open(f, 'rb').read()
    c = struct.unpack('>6H', b[:12])
    polys = 16 + c[0] * 132 + c[1] * 20
    verts = polys + c[2] * 24
    items = verts + c[3] * 8
    end = items + c[4] * 32 + c[5]
    idx = collections.Counter()
    for k in range(c[2]):
        typ, cnt = struct.unpack('>HH', b[polys + 24 * k: polys + 24 * k + 4])
        flags = cnt & 0x7FF if cnt & 0x30 else cnt
        idx[(flags & 0xF800) >> 11] += 1
    print('%-28s counts %s size %d (tables end %d) polys %d  max index %d  indices %s' % (os.path.basename(f), c, len(b), end, c[2], max(idx), dict(sorted(idx.items()))))
    worst = max(worst, max(idx))
print('largest index over the roads: %d (palette words 26)' % worst)
sys.exit(0 if worst < 26 else 1)
