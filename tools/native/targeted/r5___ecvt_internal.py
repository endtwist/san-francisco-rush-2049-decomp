"""Seeds for __ecvt_internal (0x80003C3C: number (double), prec, flags, sign cell, fmtch, start, end): every conversion character ('f' 'e' 'E' 'g' 'G'), the alternate-form
flag (8) set and clear, precision 0 up to 40 (vsprintf caps it at 39), numbers of every magnitude (zero, -0, below 1, the ones just under a power of ten and under one, integers,
2^52 and above up to 1e300, tiny ones that make the %g exponent form and the 0.0001 limit, negative of each); buffer of 348 bytes in the u8 block lang_data holding junk
with the first byte zero, sign cell 0x55. Inf and NaN are outside the domain (the callers test them before). Entry only; the reference records the result (seed_cases.py)."""
import math
import random
import r5_u9_lib as L
import r5_u9_fmt_lib as F

TEMPLATE = {'addr': 0x80003C3C, 'sym': b'__ecvt_internal', 'ret': 'i', 'sp': 0x8081A000}

BUF = L.BASE + 0x400
SIGN = L.BASE + 0x3F0
LEN = 348


def seeds(_):
    rnd = random.Random(0x3C3C)
    out = []
    rod = F.rodata()

    def mk(x, prec, flags, ch, junk_seed):
        r = random.Random(junk_seed)
        m = L.Bytes()
        buf = [0x40 + r.randrange(20) for _ in range(LEN + 4)]
        buf[0] = 0
        m.put(BUF, buf)
        m.put(SIGN, [0x55])
        w = m.words()
        w.update(rod)
        out.append({'args': [('d', F.d_bits(x)), prec, flags, SIGN, ord(ch), BUF, BUF + LEN], 'words': w, 'kids': []})

    specials = [0.0, -0.0, 1.0, -1.0, 0.5, 9.5, 9.99999, 0.9999, 0.99999999, 99.5, 99.99, 100.0, 999.9999, 1e5, 123456.789, 1e-4, 9.9e-5, 1.0001e-4, 0.0001, 0.00011, 1e-5,
                1e-10, 1.5, 2.5, 0.125, 1234.5678, 1e15, 4503599627370496.0, 1e22, 1e30, 1e100, 1e300, 5e-324, 2.2250738585072014e-308, 1e-300, 0.1, 0.01, 0.001, 0.015, 0.995,
                9.995, 0.05, 0.95, 19.99, 7.0, 12345678901234567890.0, 3.14159265358979, 2.718281828, 1e9, 2147483647.0, 4294967296.0]
    for x in specials:
        for xx in (x, -x):
            for ch in 'feEgG':
                for prec in (0, 1, 3, 6, 17, 25):
                    mk(xx, prec, rnd.choice((0, 8)), ch, rnd.getrandbits(30))
    for it in range(1500):
        x = F.rd(rnd)
        if math.isnan(x) or math.isinf(x):
            x = 1.5
        if abs(x) > 1e308:
            x = 1e300
        prec = rnd.randrange(40 if rnd.randrange(5) == 0 else 12)
        mk(x, prec, 8 if rnd.randrange(2) else 0, 'feEgG'[rnd.randrange(5)], rnd.getrandbits(30))
    return out
