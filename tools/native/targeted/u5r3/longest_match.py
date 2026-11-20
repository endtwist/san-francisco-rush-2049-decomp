import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800AA224, 'sym': b'longest_match', 'ret': 'i'}


def seeds(D):
    out = []
    n = 0
    for alpha in (1, 2, 4, 256):
        for strstart in (300, 700, 1024, 1300, 1700):
            for good, nice, chain in ((8, 32, 32), (4, 16, 16), (32, 258, 256), (258, 258, 2), (2, 2, 1)):
                for prevlen in (2, 3, 9, 100):
                    for look in (5, 40, 258, 300):
                        n += 1
                        rng = random.Random(n)
                        w = dfl.state(rng)
                        wsize = 1024
                        dfl.fld(w, 'w_size', wsize)
                        dfl.fld(w, 'w_mask', wsize - 1)
                        dfl.fld(w, 'window', dfl.WIN)
                        dfl.fld(w, 'prev', dfl.PREV)
                        dfl.fld(w, 'strstart', strstart)
                        dfl.fld(w, 'prev_length', prevlen)
                        dfl.fld(w, 'good_match', good)
                        dfl.fld(w, 'nice_match', nice)
                        dfl.fld(w, 'max_chain_length', chain)
                        dfl.fld(w, 'lookahead', look)
                        dfl.fld(w, 'match_start', rng.randint(0, 2000))
                        data = [rng.randrange(alpha) for _ in range(2048)]
                        if alpha > 1:
                            # copy an earlier stretch so long matches exist
                            src = rng.randint(1, strstart - 270)
                            for k in range(270):
                                data[strstart + k] = data[src + k]
                        for i in range(0, 2048, 4):
                            dfl.put(w, dfl.WIN + i, (data[i] << 24) | (data[i + 1] << 16) | (data[i + 2] << 8) | data[i + 3])
                        for i in range(wsize):
                            dfl.put(w, dfl.PREV + 2 * i, rng.randint(0, i) if i else 0, 2)
                        cur = rng.randint(1, strstart - 1)
                        out.append({'args': [dfl.S, cur], 'words': w, 'kids': []})
    return out
