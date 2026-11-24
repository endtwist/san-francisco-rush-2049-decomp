"""Shared builders of the round 5 U9 seeds for the formatting file runtime/shims/gen/vsprintf.c (vsprintf, modf, __ecvt_internal, __round_helper):
doubles of every magnitude and boundary, the constants the original reads from its data segment, and the byte image of a call inside the u8 block lang_data
(r5_u9_lib). Entry words only; the reference records the result (seed_cases.py)."""
import math
import struct
import r5_u9_lib as L

# words the original reads from the ROM data segment (strings of the formatting routine, the two float constants of the digit loops: gPerspFov 0.01
# and gPerspAspect 0.0001 of the model); the native code has them compiled in
ROD = [(0x8002D4D0, b'                '), (0x8002D4E0, b'0000000000000000'), (0x8002D4F0, b'Inf\0'), (0x8002D4F4, b'NaN\0'),
       (0x8002D4F8, b'0123456789abcdef\0'), (0x8002D50C, b'(null)\0'), (0x8002D514, b'0123456789ABCDEF\0'), (0x8002D528, b'0123456789abcdef\0'),
       (0x8002D53C, b'bug in vsprintf: bad base\0')]


def d_bits(d):
    return struct.unpack('>Q', struct.pack('>d', d))[0]


def bits_d(u):
    return struct.unpack('>d', struct.pack('>Q', u))[0]


def rodata():
    m = L.Bytes()
    for a, s in ROD:
        m.put(a, s)
    ws = m.words()
    b1, b2 = d_bits(0.01), d_bits(0.0001)
    ws[0x8002D6C0] = b1 >> 32
    ws[0x8002D6C4] = b1 & 0xFFFFFFFF
    ws[0x8002D6C8] = b2 >> 32
    ws[0x8002D6CC] = b2 & 0xFFFFFFFF
    return ws


def rd(rnd):
    """a double: ordinary values, boundaries, specials (the generator of r3_vsprintf_diff.c)"""
    k = rnd.randrange(20)
    sg = 1 if rnd.randrange(2) else -1
    if k == 16:
        return sg * (2251799813685248.0 + rnd.randrange(2000000) * 0.5 + rnd.randrange(2) * 0.25)
    if k == 17:
        return sg * math.nextafter(float(1 + rnd.randrange(100000)), 0.0)
    if k == 18:
        return sg * (4503599627370496.0 - rnd.randrange(4) * 0.5)
    if k == 19:
        return sg * (float(1 + rnd.randrange(1000)) + rnd.randrange(4) * 0.5)
    if k == 0:
        return 0.0
    if k == 1:
        return -0.0
    if k == 2:
        return bits_d(rnd.getrandbits(64))
    if k == 3:
        return float(rnd.randrange(2000000) - 1000000)
    if k == 4:
        return float(rnd.randrange(2000000) - 1000000) / 1000.0
    if k == 5:
        return rnd.randrange(100) + 0.5
    if k == 6:
        return 10.0 ** (rnd.randrange(60) - 30) * (1 + rnd.randrange(9))
    if k == 7:
        return 9.99999 + rnd.randrange(5) * 1e-6
    if k == 8:
        return 0.9999 + rnd.randrange(5) * 1e-5
    if k == 9:
        return sg * math.inf
    if k == 10:
        return math.nan
    if k == 11:
        return 10.0 ** (rnd.randrange(600) - 300)
    if k == 12:
        return 4503599627370496.0 + rnd.randrange(5) - 2.0
    if k == 13:
        return rnd.randrange(1000) / 8.0
    if k == 14:
        return 0.0001 * (1 + rnd.randrange(30)) / 7.0
    return (rnd.randrange(1000000) / 1000000.0 - 0.5) * 2000.0


def ru(rnd):
    k = rnd.randrange(8)
    if k == 0:
        return 0
    if k == 1:
        return 0xFFFFFFFF
    if k == 2:
        return 0x80000000
    if k == 3:
        return rnd.randrange(10)
    if k == 4:
        return 0xFFFF + rnd.randrange(3) - 1
    return rnd.getrandbits(32)
