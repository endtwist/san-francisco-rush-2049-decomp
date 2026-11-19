"""Seeds for stats_totals_accumulate (0x800F769C): the argument is an object whose first word is its model, the model's word +44 the holder, the
holder's first word the statistics record; the record's five tables (offsets 140, 1292, 1548, 1644, 1668) are merged into the global totals
(0x80150F88, 0x80151410, 0x80151578, 0x801515F8, 0x80151618). The sessions call it three times with mostly empty tables, so the sums of the
count words, the maxima (record larger, smaller, equal), the smallest non-zero minimum and the missing holder / statistics record were never
told apart. Every word of both sets is a small float pattern (finite, so the float members and the u16 / u32 counts add the same way
on both sides): the record scaled above, below or equal to the totals, zero in one of them, and a pattern whose u16 halves wrap.
Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800F769C, 'sym': b'', 'ret': 'v'}

OBJ, MODEL, HOLDER, REC = 0x80300000, 0x80300100, 0x80300200, 0x80300400
REC_BASES = (REC + 140, REC + 1292, REC + 1548, REC + 1644, REC + 1668)
GLOBAL_BASES = (0x80150F88, 0x80151410, 0x80151578, 0x801515F8, 0x80151618)
SIZES = (1152, 256, 96, 24, 112)


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def table_words(bases, fn):
    w = {}
    for base, size in zip(bases, SIZES):
        for k in range(size // 4):
            w[base + 4 * k] = fn(base, k) & 0xFFFFFFFF
    return w


def seeds(D):
    out = []
    chain = {OBJ: MODEL, MODEL + 44: HOLDER, HOLDER: REC}
    scales = [(1.0, 1.0), (4.0, 1.0), (1.0, 4.0), (0.0, 1.0), (1.0, 0.0), (2.0, 2.0)]
    for rs, gs in scales:
        w = dict(chain)
        w.update(table_words(REC_BASES, lambda b, k, rs=rs: fb(rs * (1.0 + (k % 7) * 0.5)) if rs else 0))
        w.update(table_words(GLOBAL_BASES, lambda b, k, gs=gs: fb(gs * (1.0 + (k % 5) * 0.5)) if gs else 0))
        out.append({'args': [OBJ], 'words': w, 'kids': []})
    # mixed order: the record is above the totals on the even words and below on the odd ones
    w = dict(chain)
    w.update(table_words(REC_BASES, lambda b, k: fb(8.0 if k % 2 == 0 else 1.0)))
    w.update(table_words(GLOBAL_BASES, lambda b, k: fb(4.0)))
    out.append({'args': [OBJ], 'words': w, 'kids': []})
    # the minimum of the d table (first word of its row): smaller than, larger than, zero in either
    for rmin, gmin in ((2.0, 3.0), (3.0, 2.0), (0.0, 3.0), (2.0, 0.0), (0.0, 0.0), (2.0, 2.0), (-1.0, 3.0)):
        w = dict(chain)
        w.update(table_words(REC_BASES, lambda b, k: fb(1.0)))
        w.update(table_words(GLOBAL_BASES, lambda b, k: fb(1.0)))
        w[REC_BASES[3]] = fb(rmin)
        w[GLOBAL_BASES[3]] = fb(gmin)
        out.append({'args': [OBJ], 'words': w, 'kids': []})
    # u16 halves that wrap (0x3F80 pattern + 0xC000 style): large counts in both
    w = dict(chain)
    w.update(table_words(REC_BASES, lambda b, k: 0x3FFF4000 if k % 3 else 0x7F000001))
    w.update(table_words(GLOBAL_BASES, lambda b, k: 0x3FFF4001 if k % 3 else 0x7E000002))
    out.append({'args': [OBJ], 'words': w, 'kids': []})
    # a model without a holder (the function returns; a holder without a record is outside the domain: the original read low memory)
    out.append({'args': [OBJ], 'words': {OBJ: MODEL, MODEL + 44: 0}, 'kids': []})
    return out
