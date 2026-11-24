"""Seeds for memchr (0x80002730): count 0 and 1 up to 4096 at every byte alignment of the u8 block lang_data; the searched byte first, in the middle, last,
past the count (no match) and absent; the byte value 0, 1, 0x7F, 0x80, 0xFF, a value above 255 whose low byte is in the data (never matches: the
original compares the byte with the unsigned word), 0x80000000 | byte, 0xFFFFFFFF; a repeated byte (the first one is returned). A negative count is
outside the domain (the original runs past memory). Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L

TEMPLATE = {'addr': 0x80002730, 'sym': b'memchr', 'ret': 'i', 'sp': 0x8081A000}


def seeds(_):
    rnd = random.Random(0x2730)
    out = []

    def one(a, data, c, count):
        m = L.Bytes()
        m.put(a - 2, L.junk(rnd, 2))
        m.put(a, data)
        m.put(a + len(data), L.junk(rnd, 4))
        out.append({'args': [a, c, count], 'words': m.words(), 'kids': []})

    for n in (0, 1, 2, 3, 4, 5, 7, 8, 9, 16, 17, 100, 255, 256, 257, 1000, 4096):
        for al in range(4):
            a = L.BASE + 16 + al + 4 * rnd.randrange(0, 30)
            tgt = rnd.choice([b for b in range(1, 255) if b not in (0x7F, 0x80)])
            base = [b for b in L.junk(rnd, n) if b != tgt]
            base = (base + [tgt ^ 1 if tgt ^ 1 else 2] * n)[:n]
            for pos in {0, n // 2, n - 1, n, n + 1}:
                if pos < 0:
                    continue
                data = list(base) + [1, 2, 3]
                if pos < len(data):
                    data[pos] = tgt
                for count in {n, max(n - 1, 0), n + 1, pos, pos + 1}:
                    if 0 <= count <= len(data) + 2:
                        one(a, data, tgt, count)
    for c in (0, 1, 0x7F, 0x80, 0xFF, 0x100, 0x101, 0x17F, 0x180, 0x1FF, 0x80000000, 0x80000041, 0xFFFFFFFF, 0xFFFFFF41, 0x41, 0x141):
        for al in range(4):
            a = L.BASE + 400 + al
            lo = c & 0xFF
            data = [9, 8, lo, 7, lo, 6, 0, 5, 0xFF, 0x80, 0x7F, 1]
            for count in (0, 1, 2, 3, 4, 5, 12):
                one(a, data, c, count)
    one(L.BASE + L.SIZE - 4, [1, 2, 3, 4], 4, 4)
    one(L.BASE, [4, 1, 2, 3], 4, 4)
    one(L.BASE, [4, 4, 4, 4], 4, 4)
    return out
