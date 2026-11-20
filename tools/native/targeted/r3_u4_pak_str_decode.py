"""Seeds for pak_str_decode (0x800A1644): code strings of length 0, 1, 2, 5, 16, 31 and 32 (33 is the native fault: the original ran past its 32-byte staging area), with
trailing codes 0 and 15 (dropped), embedded 0 codes (become 15), codes above 65 (the wide form, 0xFF marker and two bytes a character) and below (the narrow
form), over a table of 256 distinct halfwords. The input and the output are words of the caller's frame. Entry only; the reference records the result
(seed_cases.py)."""

TEMPLATE = {'addr': 0x800A1644, 'sym': b'game/save/pak_str_decode.c', 'ret': 'v', 'sp': 0x8081A538}
TABLE, IN, OUT = 0x8011EAEC, 0x8081A600, 0x8081A700


def put8(w, a, v):
    wa = a & ~3
    sh = 24 - 8 * (a & 3)
    w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)


def seeds(D):
    out = []
    shapes = {
        'plain': lambda n: [(3 + 5 * i) % 60 + 1 for i in range(n)],
        'trail': lambda n: [(3 + 5 * i) % 60 + 1 for i in range(max(n - 3, 0))] + [0, 15, 0][:min(n, 3)],
        'embedded': lambda n: [0 if i % 3 == 1 else (7 + 5 * i) % 60 + 1 for i in range(n)],
        'wide': lambda n: [(3 + 5 * i) % 60 + (60 if i % 4 == 2 else 1) for i in range(n)],
        'allzero': lambda n: [0] * n,
        'edge65': lambda n: [65 if i % 2 == 0 else 66 for i in range(n)],
    }
    for n in (0, 1, 2, 5, 16, 31, 32):
        for name, f in shapes.items():
            for salt in range(2):
                w = {}
                for k in range(128):
                    w[TABLE + 4 * k] = ((((2 * k) * 7 + salt * 3 + 1) & 0xFFFF) << 16) | (((2 * k + 1) * 7 + salt * 3 + 1) & 0xFFFF)
                codes = f(n)
                if salt == 1:
                    codes = [(c + 1) if (c and c != 15 and i % 5 == 0) else c for i, c in enumerate(codes)]
                for i, c in enumerate(codes):
                    put8(w, IN + i, c)
                w[OUT] = 0xCCCCCCCC
                out.append({'args': [OUT, IN, n], 'words': w, 'kids': []})
    return out
