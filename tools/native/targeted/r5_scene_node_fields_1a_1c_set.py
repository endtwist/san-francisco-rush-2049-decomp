"""Seeds for scene_node_fields_1a_1c_set (0x800A79B8), round 5 U10. No session calls it. The function stores a halfword (offset 0x1A) and a word (offset 0x1C) in
the model record `index` (68-byte records at 0x8012E700, 600 of them). Entry only: the record's words around the two fields hold distinct values (so a store in the
wrong half or the wrong word shows), the index runs over both ends of the table and a spread of records, the halfword over zero, one, the sign boundary and the
largest and smallest values (and the high half set, which the store drops), the word over null, the none marker (all-ones) and addresses in the heap. The reference records the result
(seed_cases.py)."""
import random
import r5_u10_lib as L

TEMPLATE = {'addr': 0x800A79B8, 'sym': b'scene_node_fields_1a_1c_set', 'ret': 'v', 'sp': 0x8081A000}
MODELS = 0x8012E700


def seeds(D):
    out = []
    rng = random.Random(0x5A1A1C)
    halves = (0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234, 0xFFFF8000, 0x00012345, 0xABCD0001, 0x80000000)
    # the word is a pointer to a light record: null, the none marker, addresses of heap records (any other word is no object's address)
    words = (0, 0xFFFFFFFF, 0x80470100, 0x80470FF8, 0x80400000, 0x804FFFF0)
    idxs = (0, 1, 2, 3, 100, 299, 598, 599) + tuple(rng.randrange(600) for _ in range(8))
    for i in idxs:
        base = MODELS + 68 * i
        for h in halves:
            for w in words:
                words_in = {}
                for off in range(0x10, 0x30, 4):
                    words_in[base + off] = rng.getrandbits(32)
                out.append({'args': [i, h, w], 'words': words_in, 'kids': []})
    return L.thin(out, 200)
