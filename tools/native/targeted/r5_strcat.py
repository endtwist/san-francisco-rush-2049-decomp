"""Seeds for strcat (0x800A4770): destination and source strings of length 0 up to 600 (both empty, only one empty, both long) over every pair of byte
alignments of the u8 block lang_data, junk after the destination's terminator (overwritten by the appended string and its NUL), the source's bytes
1..255 (the signed range included), a destination that ends at the last byte of the block. The ranges never overlap (outside the domain: the
original loops). Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L

TEMPLATE = {'addr': 0x800A4770, 'sym': b'strcat', 'ret': 'i', 'sp': 0x8081A000}


def seeds(_):
    rnd = random.Random(0x4770)
    out = []

    def one(d, dlen, s, slen):
        m = L.Bytes()
        m.put(d - 3, L.junk(rnd, 3, True))
        m.put(d, L.junk(rnd, dlen, True))
        m.put(d + dlen, [0])
        m.put(d + dlen + 1, L.junk(rnd, slen + 6))
        m.put(s - 3, L.junk(rnd, 3, True))
        m.put(s, L.junk(rnd, slen, True))
        m.put(s + slen, [0])
        m.put(s + slen + 1, L.junk(rnd, 5))
        out.append({'args': [d, s], 'words': m.words(), 'kids': []})

    for dlen in (0, 1, 2, 3, 4, 5, 8, 17, 100, 600):
        for slen in (0, 1, 2, 3, 4, 5, 9, 33, 600):
            for da in range(4):
                for sa in (0, 1, 2, 3):
                    if (dlen, slen) in ((600, 600),) and (da + sa) % 3:
                        continue
                    one(L.BASE + 100 + da, dlen, L.BASE + 2000 + sa, slen)
    for dlen, slen in ((3, 4), (0, 0), (5, 0)):
        one(L.BASE + 2000, dlen, L.BASE + 100, slen)          # source below the destination
    m = L.Bytes()
    d = L.BASE + L.SIZE - 4
    m.put(d, [7, 7, 7, 0])
    m.put(L.BASE + 50, [0])
    out.append({'args': [d, L.BASE + 50], 'words': m.words(), 'kids': []})
    for v in (1, 0x7F, 0x80, 0xFF):
        m = L.Bytes()
        m.put(L.BASE + 300, [9, 0, 5, 5, 5, 5, 5, 5])
        m.put(L.BASE + 500, [v, v, v, 0])
        out.append({'args': [L.BASE + 300, L.BASE + 500], 'words': m.words(), 'kids': []})
    return out
