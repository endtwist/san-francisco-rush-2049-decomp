"""Shared helpers of the round 5 U9 seed specs (libc and os shims): byte runs over the u8 block `lang_data` (0x8019D500, 12896 bytes, mapped in the model)
and the word dictionaries the seeds hand to seed_cases.py. Entry words only; the reference records the result."""

BASE = 0x8019D500
SIZE = 12896


class Bytes:
    """byte image of a region at entry: put() sets bytes, words() gives the big-endian words (whole words, unset bytes zero) that cover them"""

    def __init__(self):
        self.b = {}

    def put(self, a, data):
        for i, v in enumerate(data):
            self.b[a + i] = v & 0xFF

    def words(self):
        ws = {}
        for a in self.b:
            ws.setdefault(a & ~3, 0)
        for w in ws:
            v = 0
            for k in range(4):
                v = (v << 8) | self.b.get(w + k, 0)
            ws[w] = v
        return ws


def junk(rnd, n, nonzero=False):
    return [rnd.randrange(1 if nonzero else 0, 256) for _ in range(n)]
