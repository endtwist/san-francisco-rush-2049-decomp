"""Seeds for code_bits_read (0x800DC57C): no session calls it. The bit stream (length word 0x801170EC, cursor 0x801170F4, buffer 0x8012E618,
32 bytes) read for 0, 1, 5, 17, 32 and 33 bits from cursors 0, 3, 8, 13 and 200, with a stream length equal to the end of the read (success),
one short (the failure that leaves the destination untouched) and longer. Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800DC57C, 'sym': b'game/save/code_bits_read.c', 'ret': 'i', 'sp': 0x8081A538}
LEN, CUR, BUF, DST = 0x801170EC, 0x801170F4, 0x8012E618, 0x8081A600


def seeds(D):
    out = []
    for n in (0, 1, 5, 17, 32, 33):
        for cur in (0, 3, 8, 13, 200):
            for kind in range(3):
                length = [cur + n, cur + n - 1, 256][kind]
                w = {LEN: (length & 0xFFFF) << 16, CUR: cur << 16, DST: 0xDEADBEEF}
                for i in range(8):
                    w[BUF + 4 * i] = (0x9E3779B1 * (i + 1 + n) + cur * 0x10001) & 0xFFFFFFFF
                out.append({'args': [DST, n], 'words': w, 'kids': []})
    return out
