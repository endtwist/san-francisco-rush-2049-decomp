"""Seeds for mat3_scale_rows (0x800FD754) with every element of the source matrix non-zero and three different scale factors (fix round 1, group G10: the mutant
`i < 3` to `i <= 3` survived the recorded calls, whose source matrices are the identity: the extra pass writes src[1][0] * sx over dst[1][0], which only differs when
src[1][0] is not 0). The matrices are the two the recorded calls use (the source in the data the game reads, the destination in a heap block).
Entry only; the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn mat3_scale_rows --spec tools/native/targeted/fix1_g10_mat3_scale_rows.py
"""
import struct

TEMPLATE = {'addr': 0x800FD754, 'sym': b'mat3_scale_rows', 'ret': 'v', 'sp': 0x80B6A000}
SRC, DST = 0x8011418C, 0x803B6A18


def bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    mats = [
        [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0],
        [0.5, -0.25, 0.125, 0.75, 1.5, -2.5, 3.5, 0.0, -1.0],
        [0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0],
    ]
    scales = [(0.6, 0.4, 0.4), (2.0, 3.0, 5.0), (1.0, 1.0, 1.0), (-1.0, 0.5, 4.0), (0.0, 1.0, 2.0)]
    for m in mats:
        for sx, sy, sz in scales:
            words = {SRC + 4 * k: bits(m[k]) for k in range(9)}
            for k in range(10):
                words[DST + 4 * k] = bits(100.0 + k)
            out.append({'args': [SRC, DST, ('f', bits(sx)), ('f', bits(sy)), ('f', bits(sz))], 'words': words})
    return out
