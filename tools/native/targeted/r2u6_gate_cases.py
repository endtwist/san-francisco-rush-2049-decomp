"""Seeds for gate_cross_indices_update (0x800BA7C4): the mode paths the 22 sessions do not take (mode 0 and mode > 0; a recorded session only
calls it with a negative mode), the loop checkpoint wrap, the finish checkpoint. Entry only: the road is two descriptors (a type-1 route with
three points and a type-2 route), the gates sit at the origin; the callee log is what the function calls (gate_road_cross_find,
gate_route_cross_find, race_road_length); the reference records the result (seed_cases.py)."""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2u6_track_cases as T  # noqa: E402

HDR = 0x80151CE8
ROAD_GRAPH = 0x801407F8           # u8 branch_count (high byte), branches +4
ROAD = 0x80300000
PTS = 0x80301000
ROAD_FIND = 0x800BA61C
ROUTE_FIND = 0x800BA2B8
ROAD_LEN = 0x800BA00C


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    for mode in (-1, 0, 1, 2, 4, 7, 19):
        for count, loop, finish in ((1, 0, 0), (2, 0, 1), (3, 1, 2), (3, 2, 1), (4, 0, 3)):
            words = {HDR: (loop & 0xFFFF) | 0, HDR + 4: finish << 16, HDR + 8: count << 16, ROAD_GRAPH: 2 << 24, T.BRANCHES: ROAD}
            words[HDR] = loop                       # unk_0 = 0, loop_checkpoint = loop
            # road descriptors: [type 1, 3 points], [type 2, 3 points]; descriptor +10 count, +12 points
            for b, (kind, n) in enumerate(((1, 3), (2, 3))):
                a = ROAD + 16 * b
                words[a] = kind << 24
                words[a + 8] = n
                words[a + 12] = PTS
            for k, (x, z) in enumerate(((-5, 0), (5, 0), (50, 0))):
                words[PTS + 6 * k] = (x & 0xFFFF) << 16
                words[PTS + 6 * k + 4] = (z & 0xFFFF) << 16
            kids = []
            for i in range(count):
                rec = HDR + 80 * i
                words[rec + 12] = fb(0.0)
                words[rec + 16] = fb(0.0)
                words[rec + 20] = fb(0.0)
                words[rec + 24] = fb(1.0)
                words[rec + 28] = fb(0.0)
                words[rec + 32] = fb(0.0)
                words[rec + 36] = 100
                words[rec + 44] = (3 * i + 1) & 0xFFFF           # +46: slot 0 is the low half of the word at +44
                if mode < 0:
                    kids.append(D.kid(ROAD_FIND, [i], 3 * i + 1))
                    for j in range(1, 5):
                        kids.append(D.kid(ROUTE_FIND, [i, j - 1], 10 + j))
                elif mode == 0:
                    kids.append(D.kid(ROAD_FIND, [i], 3 * i + 1))
                else:
                    kids.append(D.kid(ROUTE_FIND, [i, mode - 1], 20 + i))
            for k in range(count):
                nxt = loop if k + 1 == count else k + 1
                kid = D.kid(ROAD_LEN, [3 * k + 1, 3 * nxt + 1], 0)
                kid['ret'] = (0, 0, fb(10.0 + 3.5 * k), 0)           # a float return: the third slot holds its bits
                kids.append(kid)
            out.append({'args': [mode], 'words': words, 'kids': kids, 'count': count, 'loop': loop})
    return out
