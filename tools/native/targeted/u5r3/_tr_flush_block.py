import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl
import dfl2

TEMPLATE = {'addr': 0x800A99C8, 'sym': b'_tr_flush_block', 'ret': 'i'}
LIT = 1024


def code_tables():
    """zlib's length_code[256] and dist_code[512] as _tr_init builds them"""
    lc = [0] * 256
    dc = [0] * 512
    length = 0
    for code in range(28):
        for _ in range(1 << dfl.XL[code]):
            lc[length] = code
            length += 1
    lc[length - 1] = 28
    dist = 0
    for code in range(16):
        for _ in range(1 << dfl.XD[code]):
            dc[dist] = code
            dist += 1
    dist >>= 7
    for code in range(16, 30):
        for _ in range(1 << (dfl.XD[code] - 7)):
            dc[256 + dist] = code
            dist += 1
    return lc, dc


LC, DC = code_tables()


def block(w, rng, mode, last_lit, level):
    """last_lit symbols in l_buf / d_buf and the frequencies a tally of them leaves; returns the stored length"""
    lf = [0] * 573
    df = [0] * 61
    lf[256] = 1
    total = 0
    for i in range(last_lit):
        if mode == 'random':
            dist, lc = 0, rng.randint(0, 255)
        elif mode == 'lits':
            dist, lc = 0, min(255, int(rng.expovariate(0.08)))
        elif mode == 'matches':
            dist, lc = rng.randint(1, 4000), rng.randint(0, 255)
        else:
            dist, lc = (0, rng.randint(32, 127)) if rng.random() < 0.6 else (rng.randint(1, 900), rng.randint(0, 40))
        dfl.put(w, dfl.PEND + LIT + 2 * i, dist, 2)
        dfl.put(w, dfl.PEND + 3 * LIT + i, lc, 1)
        if dist == 0:
            lf[lc] += 1
            total += 1
        else:
            d = dist - 1
            lf[LC[lc] + 257] += 1
            df[DC[d] if d < 256 else DC[256 + (d >> 7)]] += 1
            total += lc + 3
    for i in range(286):
        dfl.put(w, dfl.S + dfl.OFF['dyn_ltree'] + 4 * i, lf[i], 2)
        dfl.put(w, dfl.S + dfl.OFF['dyn_ltree'] + 4 * i + 2, rng.randint(0, 600), 2)
    for i in range(30):
        dfl.put(w, dfl.S + dfl.OFF['dyn_dtree'] + 4 * i, df[i], 2)
        dfl.put(w, dfl.S + dfl.OFF['dyn_dtree'] + 4 * i + 2, rng.randint(0, 600), 2)
    return total


def seeds(D):
    out = []
    n = 0
    for mode in ('random', 'lits', 'matches', 'mixed'):
        for last_lit in (0, 1, 3, 12, 60, 300):
            for level in (0, 1, 6):
                for eof in (0, 1):
                    for buf_kind in (0, 1):
                        n += 1
                        rng = random.Random(n)
                        w = dfl.state(rng)
                        dfl.zlib_tables(w)
                        for i in range(256):
                            dfl.put(w, dfl.LENCODE + i, LC[i], 1)
                        for i in range(512):
                            dfl.put(w, dfl.DISTCODE + i, DC[i], 1)
                        dfl2.descriptors(w)
                        dfl2.static_trees(w)
                        dfl.fld(w, 'pending_buf', dfl.PEND)
                        dfl.fld(w, 'd_buf', dfl.PEND + LIT)
                        dfl.fld(w, 'l_buf', dfl.PEND + 3 * LIT)
                        dfl.fld(w, 'lit_bufsize', LIT)
                        dfl.fld(w, 'last_lit', last_lit)
                        dfl.fld(w, 'level', level)
                        dfl.fld(w, 'pending', rng.randint(0, 40))
                        valid = rng.choice((0, 3, 8, 9, 14, 15))
                        dfl.fld(w, 'bi_valid', valid)
                        dfl.fld(w, 'bi_buf', rng.randint(0, 0xFFFF) & ((1 << valid) - 1), 2)
                        dfl.fld(w, 'compressed_len', rng.randint(0, 100000))
                        dfl.fld(w, 'last_eob_len', rng.randint(0, 20))
                        dfl.fld(w, 'opt_len', 0)
                        dfl.fld(w, 'static_len', 0)
                        dfl.fld(w, 'matches', rng.randint(0, 50))
                        stored = block(w, rng, mode, last_lit, level)
                        for a in range(dfl.WIN, dfl.WIN + min(stored, 1500) + 8, 4):
                            w[a] = rng.randint(0, 0xFFFFFFFF)
                        out.append({'args': [dfl.S, dfl.WIN if buf_kind else 0, min(stored, 1500), eof], 'words': w, 'kids': []})
    return out
