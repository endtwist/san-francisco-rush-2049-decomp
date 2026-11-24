"""Seeds for guMtxF2L (0x800091E0): no session calls it (guOrtho and guPerspective call the file's own copy of it). The function turns a float matrix
into the fixed point RSP matrix of 16 words: each element times 65536 as an s32, the integer halves of a pair of elements in the first 8 words and
the fraction halves in the last 8. The seeds state the two addresses (the float matrix and the output block in the heap block; one output block
overlapping neither, one right behind the matrix, a word gap) and the 16 floats: the identity, small fractions and the values at the edges of the fixed
point range (+-32767.99, -32768; a value whose scaled form leaves the s32 range stops the reference with a floating point fault: outside the domain), negative elements (the sign bits of the halves),
elements whose scaled value is exactly an integer and one step either side, zero and negative zero, and every single element
position carrying a value the others do not (a swapped pair or index shows). Words next to the output block hold a pattern the call must leave alone.
Entry only; the reference records the result (seed_cases.py)."""
import random
import struct

TEMPLATE = {'addr': 0x800091E0, 'sym': b'runtime/shims/gen/guMtxF2L.c', 'ret': 'v', 'sp': 0x8081A000}
BASE = 0x80300000


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def step(x, n):
    b = struct.unpack('>I', struct.pack('>f', x))[0]
    return struct.unpack('>f', struct.pack('>I', (b + n) & 0xFFFFFFFF))[0]


def seeds(D):
    out = []
    rnd = random.Random(2049)
    # the domain: |element| * 65536 inside the s32 range (the reference stops on the conversion of anything else: R4300 Unimplemented Operation)
    edge = [0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 1.0 / 65536, -1.0 / 65536, 0.75 / 65536, 1.5 / 65536, 32767.99, -32767.99, 32767.5, -32768.0, 16384.0, -16384.0,
            step(32768.0, -1), step(-32768.0, -1), 1e-30, 0.3333333, -0.3333333, 123.456, -123.456, 255.5, -255.5, 256.0, 4096.25, -4096.25, 0.99999,
            -0.99999, 65535.0 / 65536, 65537.0 / 65536, step(1.0, 1), step(1.0, -1), step(-1.0, 1), step(-1.0, -1), 2.5, -2.5, 7.0 / 65536, -7.0 / 65536]
    mats = []
    mats.append([1.0 if i % 5 == 0 else 0.0 for i in range(16)])
    mats.append([float(i) for i in range(16)])
    mats.append([-(i + 1) / 7.0 for i in range(16)])
    for i in range(0, len(edge), 8):
        mats.append([edge[(i + k) % len(edge)] for k in range(16)])
    for v in edge:
        mats.append([v] * 16)
    for e in range(16):                  # one distinctive element in each position
        q = [0.0] * 16
        q[e] = 1.0 + e * 0.37 - 3.0
        mats.append(q)
    for _ in range(40):
        mats.append([rnd.choice((rnd.uniform(-4.0, 4.0), rnd.uniform(-32767.0, 32767.0), rnd.choice(edge))) for _ in range(16)])
    for k, mf in enumerate(mats):
        a = BASE + 0x40 * (k % 3)
        m = BASE + 0x100 + 0x80 * (k % 2) if k % 5 else a + 68
        words = {a + 4 * i: fb(v) for i, v in enumerate(mf)}
        for i in range(16):
            words[m + 4 * i] = (0xDEAD0000 + i * 0x101 + k) & 0xFFFFFFFF
        words[m - 4] = 0xA5A5A5A5
        words[m + 64] = 0x5A5A5A5A
        out.append({'args': [a, m], 'words': words})
    return out
