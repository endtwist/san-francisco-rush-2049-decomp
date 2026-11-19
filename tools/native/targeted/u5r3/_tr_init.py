import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800AAB3C, 'sym': b'_tr_init', 'ret': 'v'}
FLAG = 0x8011EA10
STATIC_LTREE = 0x801249F0
STATIC_DTREE = 0x80124E70


def seeds(D):
    out = []
    n = 0
    for done in (0, 1, 7):
        for k in range(6):
            n += 1
            rng = random.Random(n)
            w = dfl.state(rng)
            # the tables the first call builds hold old words; the extra-bit tables are the ROM constants it reads
            for a in range(dfl.LENCODE, dfl.LENCODE + 256, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for a in range(dfl.DISTCODE, dfl.DISTCODE + 512, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for a in range(dfl.BASE_LENGTH, dfl.BASE_LENGTH + 116, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for a in range(dfl.BASE_DIST, dfl.BASE_DIST + 120, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for a in range(STATIC_LTREE, STATIC_LTREE + 288 * 4, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for a in range(STATIC_DTREE, STATIC_DTREE + 30 * 4, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for i in range(29):
                dfl.put(w, dfl.EXTRA_L + 4 * i, dfl.XL[i])
            for i in range(30):
                dfl.put(w, dfl.EXTRA_D + 4 * i, dfl.XD[i])
            w[FLAG] = done
            for d, (tree, extra, base, elems, mx) in enumerate(((STATIC_LTREE, dfl.EXTRA_L, 257, 286, 15), (STATIC_DTREE, dfl.EXTRA_D, 0, 30, 15), (0, dfl.EXTRA_BL, 0, 19, 7))):
                for i, v in enumerate((tree, extra, base, elems, mx)):
                    w[0x8011E9D4 + 20 * d + 4 * i] = v
            out.append({'args': [dfl.S], 'words': w, 'kids': []})
    return out
