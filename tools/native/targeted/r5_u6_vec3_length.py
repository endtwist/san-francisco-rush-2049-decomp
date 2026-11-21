"""Seeds for vec3_length (0x8008B3C8), the one converted function the harness reported as NOSRC (the built-in table of hand_adapters.c registers a
hand port of the same address; the registry entry of the file itself is what these seeds name, origin 'g'). The argument is the address of three
floats (a shadow-stack address, a global address, an address in the middle of a heap range); the call returns sqrtf((x*x + y*y) + z*z). Components:
zero, signs, ones, large (overflow to infinity), tiny (underflow of the squares), mixed magnitudes where the order of the additions shows
(1e8, 1 and -1e8-style cancellations are impossible in a sum of squares, but 1e8 and 1 against 1 and 1e8 are not), infinities, NaNs of both signs, and
denormals. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x8008B3C8, 'sym': b'vec3_length', 'ret': 'f', 'sp': 0x8081A000}


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(_):
    vals = [0.0, -0.0, 1.0, -1.0, 2.0, 0.5, 3.0, 4.0, 1e8, 1e-8, 1e19, 3.0e38, 1.0e-23, 1.0e-45, float('inf'), float('-inf'), float('nan'), 123.456, -7.25,
            16777216.0, 16777217.0, 0.1]
    out = []
    for i, x in enumerate(vals):
        for j, y in enumerate((0.0, 1.0, -2.5, 1e19, 3.0, 1e-8, float('inf'))):
            for k, z in enumerate((0.0, 4.0, 1e19, -1e-23, float('nan'))):
                if (i + 3 * j + 5 * k) % 3:
                    continue
                for base in (0x8081A100, 0x80123450):
                    out.append({'args': [base], 'words': {base: fb(x), base + 4: fb(y), base + 8: fb(z)}})
    # the three squares in different orders of magnitude: (a + b) + c differs from a + (b + c)
    for a, b, c in ((1e8, 1.0, 1.0), (1.0, 1.0, 1e8), (1.0, 1e8, 1.0), (3e19, 4e19, 1e10), (1e-8, 1e-8, 1.0), (1.0, 1e-3, 1e-3), (16777216.0, 1.0, 1.0), (1.0, 1.0, 16777216.0)):
        for perm in ((a, b, c), (c, a, b), (b, c, a)):
            out.append({'args': [0x8081A200], 'words': {0x8081A200: fb(perm[0]), 0x8081A204: fb(perm[1]), 0x8081A208: fb(perm[2])}})
    return out
