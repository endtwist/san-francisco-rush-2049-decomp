"""Seeds for record_set_flag_8000 (0x8008C874), which no recorded session calls: OR 0x8000 into the halfword at +2 of a record. Flag
halfwords with none, some and all bits set (the sign bit already set, the bits next to it), records at the start and the end of the
ring the battle overlay uses and in the caller's frame. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x8008C874, 'sym': b'', 'ret': 'v'}

REC = 0x8012E7CC            # models[3]: a mapped word, so the exit value is compared (a seed at an address no member covers cannot show a write)
REC_STACK = 0x8081A000 + 0x80


def seeds(D):
    out = []
    for flags in (0x0000, 0x0001, 0x7FFF, 0x8000, 0x8001, 0xFFFF, 0x4000):
        for first in (0, 0xFFFF, 0x1234):
            out.append({'args': [REC], 'words': {REC: (first << 16) | flags}, 'kids': []})
    out.append({'args': [REC + 2], 'words': {REC: 0x00010002}, 'kids': []})                # a record not word aligned: flags at the odd halfword
    out.append({'args': [REC_STACK], 'words': {REC_STACK: 0xABCD0123}, 'kids': []})
    return out
