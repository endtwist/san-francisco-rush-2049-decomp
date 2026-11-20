"""Seeds for profile_car_parts_default_set (0x800C760C): no session calls it (profile_init has a private copy). Cars 0..12 and 13 (outside the
13 cars: the original reads past the tables, the native code faults), over default tables of byte values (negative ones among them) and two float
tables whose value * 100 - 75 is a small signed byte. The twelve profile_car_part_set calls are the declared log (registry calls of the original).
Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800C760C, 'sym': b'game/save/profile_car_parts_default_set.c', 'ret': 'v', 'sp': 0x8081A538}
SET = 0x800C7578
H = 0x80300000
BYTE_TABLES = [0x8011103C, 0x80111080, 0x8011119C, 0x80111230, 0x8011128C, 0x80111604, 0x80111648, 0x8011168C, 0x8011157C, 0x801115C0]
F_TABLES = [0x801112DC, 0x801113E0]


def put8(w, a, v):
    wa = a & ~3
    sh = 24 - 8 * (a & 3)
    w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)


def seeds(D):
    import struct
    out = []
    for salt in range(3):
        w = {}
        vals = {}
        for t, base in enumerate(BYTE_TABLES):
            for c in range(14):
                v = (c * 37 + t * 11 + salt * 53 + 5) & 0xFF
                if salt == 2:
                    v = (v & 0x7F) | 0x80 if (c + t) % 2 else v & 0x7F
                put8(w, base + c, v)
                vals[(t, c)] = v - 256 if v >= 128 else v
        fvals = {}
        for t, base in enumerate(F_TABLES):
            for c in range(14):
                f = 0.5 + ((c * 7 + t * 3 + salt * 5) % 11) * 0.1
                w[base + 4 * c] = struct.unpack('>I', struct.pack('>f', f))[0]
                fvals[(t, c)] = f
        for car in (0, 1, 5, 12, 13):
            kids = []
            if car < 13:
                for field in range(12):
                    if field < 10:
                        v = vals[(field, car)]
                    else:
                        f32 = struct.unpack('f', struct.pack('f', fvals[(field - 10, car)]))[0]
                        v = int(struct.unpack('f', struct.pack('f', struct.unpack('f', struct.pack('f', f32 * 100.0))[0] - 75.0))[0])
                    kids.append(D.kid(SET, [H, car, field, v & 0xFFFFFFFF]))
            out.append({'args': [H, car], 'words': dict(w), 'kids': kids})
    return out
