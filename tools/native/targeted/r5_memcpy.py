"""Seeds for memcpy (0x80007C68): n = 0 up to 1000 over every pair of byte alignments of the u8 block lang_data; separate ranges (a gap of 0, 1 and
more bytes either way: the thunk's no-overlap branch), ranges that overlap by 1 .. n (the thunk's shared-buffer branch: a copy to a higher address
repeats the first bytes, a copy to a lower address moves them), dst == src, dst - src and src - dst exactly n - 1, n and n + 1. Entry only;
the reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L

TEMPLATE = {'addr': 0x80007C68, 'sym': b'memcpy', 'ret': 'i', 'sp': 0x8081A000}


def seeds(_):
    rnd = random.Random(0x7C68)
    out = []
    lo = L.BASE + 64

    def one(dst, src, n):
        m = L.Bytes()
        a = min(dst, src) - 4
        b = max(dst, src) + n + 4
        m.put(a, L.junk(rnd, b - a))
        out.append({'args': [dst, src, n], 'words': m.words(), 'kids': []})

    for n in (0, 1, 2, 3, 4, 5, 8, 9, 16, 33, 100, 257, 1000):
        for da in range(4):
            for sa in range(4):
                one(lo + 2000 + da, lo + sa, n)      # separate, dst above
                one(lo + da, lo + 2000 + sa, n)      # separate, dst below
    for n in (1, 2, 3, 4, 5, 7, 8, 9, 16, 33, 100):
        for d in sorted({0, 1, 2, 3, 4, 5, n - 1, n, n + 1, n + 2, n // 2}):
            if d < 0:
                continue
            for al in (0, 1, 2, 3):
                one(lo + al + d, lo + al, n)          # dst above src by d
                one(lo + al, lo + al + d, n)          # dst below src by d
    for n in (0, 1, 4, 9):
        one(lo + 40, lo + 40, n)
    one(L.BASE, L.BASE + 100, 50)
    one(L.BASE + L.SIZE - 60, L.BASE + L.SIZE - 200, 60)
    one(L.BASE + L.SIZE - 200, L.BASE + 10, 200)
    return out
