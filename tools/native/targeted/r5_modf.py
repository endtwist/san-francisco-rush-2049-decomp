"""Seeds for modf (0x800028A0, double input, address of the integer part): every magnitude class (zero, -0, subnormal, below 1, ordinary, halves, the ulp-0.5 and
ulp-0.25 ranges around 2^51, 2^52 - 0.5, 2^52 and above, Inf, NaN, negative of each), integers (the `x - t == 1.0` correction), values just below an integer, and
the integer-part cell at every double alignment of the u8 block lang_data holding junk. Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L
import r5_u9_fmt_lib as F

TEMPLATE = {'addr': 0x800028A0, 'sym': b'modf', 'retk': 0x6764, 'sp': 0x8081A000}


def seeds(_):
    rnd = random.Random(0x28A0)
    out = []
    xs = [0.0, -0.0, 5e-324, -5e-324, 2.2250738585072014e-308, 1e-300, 0.25, 0.5, 0.75, 0.9999999999999999, 1.0, -1.0, 1.5, -1.5, 1.9999999999999998, 2.0, 2.5, 3.0,
          0.1, -0.1, 123.456, -123.456, 1e15, 1e15 + 0.5, 2251799813685247.5, 2251799813685248.0, 2251799813685248.5, 2251799813685249.25,
          4503599627370495.5, 4503599627370496.0, -4503599627370496.0, 4503599627370497.0, 9007199254740992.0, 1e300, -1e300, 1.7976931348623157e308,
          float('inf'), float('-inf'), float('nan'), -float('nan'),
          F.bits_d(0x7FF8000000000001), F.bits_d(0xFFF0000000000001), F.bits_d(0x7FEFFFFFFFFFFFFF)]
    for n in range(-5, 6):
        xs += [float(n), float(n) + 0.5, float(n) - 5e-17 * (1 if n else 0), float(n) + 1e-9]
    for n in (1, 7, 255, 65535, 1000000, 2 ** 31 - 1, 2 ** 31, 2 ** 32, 2 ** 40, 2 ** 51, 2 ** 52 - 1):
        for e in (0.0, 0.25, 0.5, 0.75, 0.999999, -0.25):
            xs += [n + e, -(n + e)]
    for _ in range(1500):
        xs.append(F.rd(rnd))
    for x in xs:
        a = L.BASE + 40 + 8 * rnd.randrange(0, 40)
        m = L.Bytes()
        m.put(a, L.junk(rnd, 8))
        out.append({'args': [('d', F.d_bits(x)), a], 'words': m.words(), 'kids': []})
    return out
