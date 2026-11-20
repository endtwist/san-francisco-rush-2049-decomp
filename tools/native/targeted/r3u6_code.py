"""Seeds of round 3, task U6 for code_string_encode (0x800DC3F8): the 22 sessions call it once.

The entry of a call: the stream fields of code_bits (byte count, data bits, checksum bits, cursor: each the high half of its word), the 32-byte bit
buffer at 0x8012E618, the word at 0x80116FE4 that points at the 32-byte symbol table, the table itself (a permutation, and a few tables with
repeats), and the output address. Data and checksum widths are chosen so that the stream ends on every phase of the 5-bit grouping (the odd tail
of 1..4 bits, an exact multiple), with a checksum width of 0, 1 and wider than the data. Entry only: the reference records the result.
"""
import random

BITS = 0x801170E8
BUF = 0x8012E618
CHARS = 0x80116FE4
TABLE = 0x80250000
OUT = 0x80251000


def seeds(D):
    rnd = random.Random(0xDC3F8)
    out = []
    widths = [(0, 0), (1, 0), (5, 0), (4, 1), (9, 5), (14, 14), (86, 14), (86, 3), (100, 14), (120, 8), (200, 32), (224, 32), (250, 6), (31, 1), (60, 12),
              (7, 3), (2, 2), (16, 7), (33, 5), (64, 0), (13, 13), (3, 20), (0, 9)]
    for data_bits, check_bits in widths:
        for variant in range(10):
            total = data_bits + check_bits
            bytecount = (total + 7) >> 3
            w = {BITS: bytecount << 16, BITS + 4: data_bits << 16, BITS + 8: check_bits << 16, BITS + 12: rnd.randrange(0, 40) << 16, CHARS: TABLE}
            data = [rnd.randrange(256) for _ in range(32)]
            if variant == 0:
                data = [0] * 32
            elif variant == 1:
                data = [255] * 32
            elif variant == 2:
                data = [0xAA] * 32
            for k in range(8):
                w[BUF + 4 * k] = (data[4 * k] << 24) | (data[4 * k + 1] << 16) | (data[4 * k + 2] << 8) | data[4 * k + 3]
            table = list(range(32))
            if variant >= 3:
                rnd.shuffle(table)
            if variant == 9:
                table = [rnd.randrange(256) for _ in range(32)]
            for k in range(8):
                w[TABLE + 4 * k] = (table[4 * k] << 24) | (table[4 * k + 1] << 16) | (table[4 * k + 2] << 8) | table[4 * k + 3]
            for k in range(0, 24):
                w[OUT + 4 * k] = 0x41424344 if variant % 2 else 0
            out.append({'args': [OUT], 'words': w, 'kids': []})
    return out
