"""Seeds for viewport_scale (0x800A7508): no session calls it. Arguments: the scale factors x and y (floats). The view count is the byte at 0x80146204 (the
other three bytes of its word are neighbours the call must leave alone); each of the first nviews view records (72 bytes from 0x8017A510) holds a pointer to a
clip rectangle (four halfwords: left, top, right, bottom) at +4 and the floats w (+36), h (+40), nearz (+44), farz (+48). The rectangle's left and right are
multiplied by x, top and bottom by y (through the u32 conversion of the original: a negative product gives 0xFFFFFFFF, stored as 0xFFFF), w and nearz by x,
h and farz by y. The seeds take 0 to 4 views (the table holds 4), the seven clip rectangles of the model (0x80149870, 0x80149B00 .. 0x80149B78) in several
assignments, two views sharing one rectangle (scaled twice), rectangle values 0, 1, 255, 320, 480, 32768 and 65535 with factors 1, 0.5, 2, 0, negative, one step
around integers (a product just below an integer truncates down), 1e-5 and 30000; records past the count (rectangles and floats must stay as they were), and
floats with fractions, negative and zero in the four float fields. Products whose integer conversion leaves the s32 range (the reference stops: a floating point
fault) are outside the domain; so is a count above 4 (the native table has four records). Entry only; the reference records the result (seed_cases.py)."""
import random
import struct

TEMPLATE = {'addr': 0x800A7508, 'sym': b'camera/viewport_scale.c', 'ret': 'v', 'sp': 0x8081A000}
NVIEWS = 0x80146204
REC = 0x8017A510
RECTS = [0x80149870, 0x80149B00, 0x80149B20, 0x80149B40, 0x80149B58, 0x80149B68, 0x80149B78]


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def bf(b):
    return struct.unpack('>f', struct.pack('>I', b & 0xFFFFFFFF))[0]


def seeds(D):
    rnd = random.Random(2049)
    vals = [0, 1, 255, 320, 480, 32768, 65535, 640, 240, 7]
    floats = [0.0, 1.0, -1.0, 0.5, 2.5, -3.25, 100.0, 0.1, 1e-3, 320.0, 1234.5678, -0.0]
    facs = [(1.0, 1.0), (0.5, 2.0), (2.0, 0.5), (0.0, 1.0), (1.0, 0.0), (-1.0, 1.0), (1.0, -1.0), (1.5, 0.75), (1e-5, 3e-5), (0.333333, 0.666667),
            (3.5, 7.25), (30000.0, 30000.0), (2.0, 2.0), (640.0 / 320.0, 480.0 / 240.0), (bf(fb(0.5) + 1), bf(fb(0.5) - 1)), (bf(fb(2.0) - 1), bf(fb(3.0) - 1)),
            (0.99999994, 1.0000001), (-0.5, -2.0), (1.0, 16.0)]
    out = []
    n = 0
    for nv in (0, 1, 2, 3, 4, 2, 3, 4, 4, 1):
        for x, y in facs:
            n += 1
            words = {NVIEWS: (nv << 24) | 0x00A5C3E1}
            assign = list(range(7))
            rnd.shuffle(assign)
            if n % 7 == 0 and nv >= 2:
                assign[1] = assign[0]          # two views on one rectangle
            for i in range(4):
                rec = REC + 72 * i
                rect = RECTS[assign[i]]
                words[rec + 4] = rect
                words[rec + 8] = 0xC0DE0000 + i         # neighbours of the scaled fields: left alone
                words[rec + 12] = fb(1.0 + i)
                words[rec + 52] = fb(2.0 + i)
                words[rec + 64] = 0x11223300 + i
                words[rec + 36] = fb(floats[rnd.randrange(len(floats))])
                words[rec + 40] = fb(floats[rnd.randrange(len(floats))])
                words[rec + 44] = fb(floats[rnd.randrange(len(floats))])
                words[rec + 48] = fb(floats[rnd.randrange(len(floats))])
            for rect in RECTS:
                h = [vals[rnd.randrange(len(vals))] for _ in range(4)]
                words[rect] = (h[0] << 16) | h[1]
                words[rect + 4] = (h[2] << 16) | h[3]
            out.append({'args': [('f', fb(x)), ('f', fb(y))], 'words': words})
    return out
