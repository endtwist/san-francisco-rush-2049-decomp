"""Seeds for OverlapTarget (0x8010C448) and car_proximity_test (0x8010C6C8): the comparisons taken exactly on their boundary. The sessions
give gaps and heights nowhere near them. The car sits at the origin of the world, the point/target at (-4, py, 0) and the radius is
0.5, so (radius + 3.5)^2 = 16 = dx^2: the gap is exactly 0. OverlapTarget also tests the height difference against -2 and 18.
Entry only; the reference records the result (seed_cases.py)."""
import struct

DONE_A = 0x8014AA38              # word of cars[0].done_a (byte +2 of the word at 0x8014AA38)
CAR_POS = 0x80152820             # game_car[0].pos
S = 0x8081A000
SLOT, POINT, RADIUS, OUT = S + 0x10, S + 0x20, S + 0x40, S + 0x50


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def one(car_y, px, py, pz, radius, out, done=1):
    words = {DONE_A: done << 8, CAR_POS: fb(0.0), CAR_POS + 4: fb(car_y), CAR_POS + 8: fb(0.0), SLOT: 0,
             POINT: fb(px), POINT + 4: fb(py), POINT + 8: fb(pz), RADIUS: fb(radius)}
    return {'args': [SLOT, POINT, RADIUS, OUT if out else 0], 'words': words, 'kids': []}


def seeds_overlap(D):
    out = []
    for dy in (-2.0, -1.9921875, -2.0078125, 17.9921875, 18.0, 18.0078125, 0.0):
        for px in (-4.0, -3.9921875, -4.0078125):
            out.append(one(dy, px, 0.0, 0.0, 0.5, True))
    out.append(one(0.0, -4.0, 0.0, 0.0, 0.5, False))
    out.append(one(0.0, -4.0, 0.0, 0.0, 0.5, True, done=0))
    return out


def seeds_proximity(D):
    out = []
    for px in (-4.0, -3.9921875, -4.0078125):
        for py in (0.0, 1.0):
            for pz in (0.0, 2.0):
                out.append(one(0.0, px, py, pz, 0.5, True))
    out.append(one(0.0, -4.0, 0.0, 0.0, 0.5, False))
    out.append(one(0.0, -4.0, 0.0, 0.0, 0.5, True, done=0))
    return out
