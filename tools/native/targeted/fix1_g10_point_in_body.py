"""Seeds for PointInBody (0x800CEC8C) with the point exactly on every limit of the box (fix round 1, group G10: the mutants `<` to `<=` of the four x and z tests and the
two y tests survived the recorded calls, whose points are never on a limit). The box: x from -2 to 2 (BODYR_3_x, BODYR_0_x), z from -3 to 3 (BODYR_3_z, BODYR_0_z), y from -1
to the third argument (2.5). Each of the three coordinates takes a value below, on and above each limit and one inside, the others inside.
Entry only; the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn PointInBody --spec tools/native/targeted/fix1_g10_point_in_body.py
"""
import struct

TEMPLATE = {'addr': 0x800CEC8C, 'sym': b'PointInBody', 'ret': 'i', 'sp': 0x8082D1C8}
CAR, POINT = 0x8014B260, 0x8082D1E0
X_MAX, X_MIN, Z_MAX, Z_MIN, YMAX = 2.0, -2.0, 3.0, -3.0, 2.5


def bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    xs = [X_MIN - 0.5, X_MIN, 0.0, X_MAX, X_MAX + 0.5]
    ys = [-1.5, -1.0, 0.5, YMAX, YMAX + 0.5]
    zs = [Z_MIN - 0.5, Z_MIN, 0.0, Z_MAX, Z_MAX + 0.5]
    combos = []
    for x in xs:
        combos.append((x, 0.5, 0.0))
    for y in ys:
        combos.append((0.0, y, 0.0))
    for z in zs:
        combos.append((0.0, 0.5, z))
    combos += [(X_MAX, YMAX, Z_MAX), (X_MIN, -1.0, Z_MIN), (X_MAX, -1.0, Z_MIN), (X_MIN, YMAX, Z_MAX)]
    for (x, y, z) in combos:
        words = {CAR + 244: bits(X_MAX), CAR + 280: bits(X_MIN), CAR + 252: bits(Z_MAX), CAR + 288: bits(Z_MIN),
                 POINT: bits(x), POINT + 4: bits(y), POINT + 8: bits(z)}
        out.append({'args': [CAR, POINT, ('f', bits(YMAX))], 'words': words})
    return out
