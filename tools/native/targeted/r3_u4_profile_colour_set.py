"""Seeds for profile_colour_set (0x800CDCAC): every mode byte 0-8 and 255 (modes 0-3, 4, 5 and 6 have a block, the others do nothing), the colour equal to the stored
one and different, two data patterns. Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800CDCAC, 'sym': b'game/save/profile_colour_set.c', 'ret': 'v', 'sp': 0x8081A538}
# mode -> (checksum word, colour byte, checksummed bytes start, count, dirty length)
GROUP = {0: (72, 78, 76, 16, 20), 1: (72, 78, 76, 16, 20), 2: (72, 78, 76, 16, 20), 3: (72, 78, 76, 16, 20), 6: (92, 98, 96, 12, 16), 4: (108, 114, 112, 16, 20), 5: (128, 134, 132, 8, 12)}


def seeds(D):
    out = []
    for mode in (0, 1, 2, 3, 4, 5, 6, 7, 8, 255):
        for salt in (0, 1):
            for same in (True, False):
                w, nh = P.scene(salt=salt * 9 + mode, k=(mode + salt) % 16, port=salt, fil=(mode * 3 + salt) % 16, mode=mode)
                value = 0x5A
                kids = []
                if mode in GROUP:
                    s, c, a, n, d = GROUP[mode]
                    P.put(w, P.BLK + c, value if same else value ^ 0x81, 1)
                    if not same:
                        kids = P.marks(D, nh, s, d)
                out.append({'args': [P.H, value], 'words': w, 'kids': kids})
    return out
