"""Seeds for records_merge_player (0x800C734C): `entry` is a word holding the owner; the owner's word +44 is the save slot, whose first word is the
profile data; the data's five saved times of (track t, class c) are at data + 144 + 96 t + 20 c (floats; the first four bytes of each 96-byte track
row belong to something else), the global top-5 times at the same offsets from 0x80150F8C, the owner table at 0x80151690 + 60 t + 20 c. The
recorded calls never put a saved time equal to a table time, so the `src < times` comparison is never taken at equality: these seeds do, for the
first and a later slot, with an empty slot (0.0) and a slower one, for the first and the last track/class, and with 0, 1 and 5 saved times.
Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800C734C, 'sym': b'', 'ret': 'v'}

ENTRY, OWNER, SLOT, DATA = 0x80300000, 0x80300100, 0x80300200, 0x80300400
BEST, OWNERS = 0x80150F8C, 0x80151690


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def seeds(D):
    out = []
    base = {ENTRY: OWNER, OWNER + 44: SLOT, SLOT: DATA}
    for t, c in ((0, 0), (0, 2), (11, 0), (11, 2), (5, 1)):
        for saved, table in (([5.0, 0, 0, 0, 0], [5.0, 6.0, 0, 0, 0]), ([5.0, 7.0, 0, 0, 0], [5.0, 7.0, 8.0, 0, 0]), ([6.0, 0, 0, 0, 0], [5.0, 6.0, 0, 0, 0]),
                             ([4.0, 0, 0, 0, 0], [5.0, 6.0, 0, 0, 0]), ([0, 0, 0, 0, 0], [5.0, 6.0, 0, 0, 0]), ([6.0, 0, 0, 0, 0], [0, 0, 0, 0, 0]),
                             ([1.0, 2.0, 3.0, 4.0, 5.0], [1.0, 2.0, 3.0, 4.0, 5.0]), ([1.0, 2.0, 3.0, 4.0, 5.0], [9.0, 9.0, 9.0, 9.0, 9.0]),
                             ([9.0, 9.0, 9.0, 9.0, 9.0], [1.0, 2.0, 3.0, 4.0, 5.0]), ([5.0, 6.0, 0, 0, 0], [5.0, 6.0, 7.0, 0, 0]),
                             ([3.0, 3.0, 0, 0, 0], [3.0, 3.0, 0, 0, 0]), ([2.0, 0, 0, 0, 0], [3.0, 3.0, 3.0, 3.0, 3.0]), ([-1.0, 0, 0, 0, 0], [3.0, 0, 0, 0, 0])):
            w = dict(base)
            for k in range(5):
                w[DATA + 144 + 96 * t + 20 * c + 4 * k] = fb(saved[k])
                w[BEST + 96 * t + 20 * c + 4 * k] = fb(table[k])
                w[OWNERS + 60 * t + 20 * c + 4 * k] = 0x80500000 + 0x40 * k
            out.append({'args': [ENTRY], 'words': w, 'kids': []})
    for entry_words in ({ENTRY: 0}, {ENTRY: OWNER, OWNER + 44: 0}, {ENTRY: OWNER, OWNER + 44: SLOT, SLOT: 0}):
        out.append({'args': [ENTRY], 'words': dict(entry_words), 'kids': []})
    return out
