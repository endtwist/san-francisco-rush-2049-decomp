"""Seeds for modff (0x80002A64): no session calls it. Arguments: a float and the address of the float that receives the integer part; the fraction is returned.
Every branch of the routine: |x| >= 2^23 (all integer: the input is stored, 0 returned; exactly 2^23, one step either side, the largest floats, +-infinity,
NaN), the rounding trick (|x| + 2^23 - 2^23 rounds to nearest: a fraction below .5 keeps t, above .5 and exactly .5 (ties to even, both parities) round up and
the routine steps back by one), the step back to zero for 0 < |x| < 1, the check x - t == 1.0 (arguments whose difference to the truncated integer reaches 1
because of the rounding, near integers from below), both signs (the sign of the integer part and of the fraction follow the input), zero and negative zero,
denormals and the smallest normals, and integers with fractions of every bit width up to 2^22. The integer part lands in the word the pointer names (two
different words in the heap block, with the neighbouring words untouched). Entry only; the reference records the result (seed_cases.py)."""
import random
import struct

TEMPLATE = {'addr': 0x80002A64, 'sym': b'runtime/shims/gen/modff.c', 'ret': 'f', 'sp': 0x8081A000}
BASE = 0x80300000


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def bf(b):
    return struct.unpack('>f', struct.pack('>I', b & 0xFFFFFFFF))[0]


def step(x, n):
    """x moved n float steps up in magnitude (n > 0) or down"""
    return bf(fb(x) + n)


def seeds(D):
    rnd = random.Random(2049)
    xs = [0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 0.25, 1.5, -1.5, 2.5, 3.5, -2.5, -3.5, 0.75, 0.999999, -0.999999, 1.0000001, 7.99999, 8.0, 123.456, -123.456,
          4194303.5, 4194304.5, 4194305.5, 8388607.0, 8388607.5, -8388607.5, 8388608.0, -8388608.0, step(8388608.0, 1), step(8388608.0, -1), 8388609.0,
          16777216.0, 1e10, -1e10, 3.4028235e38, -3.4028235e38, float('inf'), float('-inf'), float('nan'), 1e-45, -1e-45, 1.17549435e-38, 1e-20, 0.1, -0.1,
          step(0.5, 1), step(0.5, -1), step(1.0, -1), step(-1.0, -1), step(2.0, -1), step(100.0, -1), step(8388607.0, -1), step(3.0, -1), step(-3.0, -1),
          0.49999997, 0.50000006, 1.49999988, 2.49999976, 65535.5, 65536.25, -65536.75, 1048575.875, 33554431.0]
    for _ in range(40):
        m = rnd.choice((1, 2, 3, 6, 10, 15, 20, 22))
        xs.append(rnd.randrange(0, 1 << 23) / float(1 << m) * rnd.choice((1, -1)))
    out = []
    for k, x in enumerate(xs):
        for ip in (BASE + 0x40, BASE + 0x1F4):
            if k % 3 == 1 and ip == BASE + 0x1F4:
                continue
            out.append({'args': [('f', fb(x)), ip], 'words': {ip: 0xCAFEF00D, ip - 4: 0xA5A5A5A5, ip + 4: 0x5A5A5A5A}})
    return out
