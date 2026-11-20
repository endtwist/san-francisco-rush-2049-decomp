import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800AA028, 'sym': b'_tr_tally', 'ret': 'i'}
LENCODE = 0x80152468
DISTCODE = 0x80152260
EXTRA_D = 0x8011E8FC
DEXTRA = (0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13)


def tables(w, rng):
    for lc in range(256):
        dfl.put(w, LENCODE + lc, min(28, lc // 9 + (lc % 3)), 1)
    for d in range(512):
        dfl.put(w, DISTCODE + d, rng.randint(0, 29), 1)
    for i, e in enumerate(DEXTRA):
        dfl.put(w, EXTRA_D + 4 * i, e)


def seeds(D):
    out = []
    n = 0
    for dist in (0, 0, 1, 2, 255, 256, 257, 300, 32768):
        for lc in (0, 1, 7, 255):
            for level in (1, 2, 3, 9):
                for last_lit in (0, 5, 1022, 4095, 4096 - 1):
                    for lit_bufsize in (1024, 4096, 5120):
                        if last_lit >= lit_bufsize or (last_lit & 4095) and last_lit > 1023 and level > 2 and False:
                            continue
                        n += 1
                        if n % 4 and not (last_lit == 4095 and level > 2):      # every fourth combination, and every boundary one (the 4096-symbol block test)
                            continue
                        rng = random.Random(n)
                        w = dfl.state(rng)
                        tables(w, rng)
                        dfl.fld(w, 'pending_buf', dfl.PEND)
                        dfl.fld(w, 'd_buf', dfl.PEND + lit_bufsize)
                        dfl.fld(w, 'l_buf', dfl.PEND + 3 * lit_bufsize)
                        dfl.fld(w, 'level', level)
                        dfl.fld(w, 'last_lit', last_lit)
                        dfl.fld(w, 'lit_bufsize', lit_bufsize)
                        dfl.fld(w, 'matches', rng.randint(0, last_lit + 1))
                        dfl.fld(w, 'strstart', rng.randint(0, 100000))
                        dfl.fld(w, 'block_start', rng.randint(-1000, 50000))
                        if last_lit & 4095 == 0 or True:
                            for i in range(30):
                                dfl.put(w, dfl.S + dfl.OFF['dyn_dtree'] + 4 * i, rng.randint(0, 40), 2)
                        out.append({'args': [dfl.S, dist, lc], 'words': w, 'kids': []})
    return out
