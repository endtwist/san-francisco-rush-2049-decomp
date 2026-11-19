"""Seeds for heap_system_init (0x800E7D0C): the recorded calls are all (50, 10) with 8 MB of RAM and a clear init-once byte. Here the
guard byte set (no lock creation), RAM sizes of 4 MB (end 0x80400000: no Expansion Pak byte), one word more, 8 MB, one byte less and
an end with the top bit already set, and handle counts of 0 (no slot array, no clear), 1, 16 and 65535 with other handle limits.
Entry only; the reference records the result (seed_cases.py); the callee log is declared (lock creation, the slot array clear) and
checked against what the reference calls."""
TEMPLATE = {'addr': 0x800E7D0C, 'sym': b'heap_system_init', 'ret': 'v', 'sp': 0x8083C2B0}
CREATE, SEND, MEMSET = 0x80006A00, 0x800075E0, 0x80002790
GUARD, MEMSIZE = 0x80116488, 0x80000318
HEADER = 0x8017A640                       # (0x8017A640 + 31) & ~31
FIRST = (HEADER + 67) & ~31
PAYLOAD = FIRST + 32


def seed(D, count, a, guard, memsize):
    kids = []
    if not guard:
        kids += [D.kid(CREATE, [0x80152770, 0x801527A0, 1], 0), D.kid(SEND, [0x80152770, 0, 0], 0)]
    if count > 0:
        kids.append(D.kid(MEMSET, [PAYLOAD, 0, count * 4], PAYLOAD))
    return {'args': [count, a], 'words': {GUARD: guard << 24, MEMSIZE: memsize}, 'kids': kids}


def seeds(D):
    out = []
    for count, a, guard, memsize in ((50, 10, 0, 0x800000), (50, 10, 1, 0x800000), (0, 5, 1, 0x400000), (1, 0, 0, 0x400000),
                                     (16, 3, 0, 0x400004), (65535, 65535, 1, 0x800000), (2, 7, 1, 0x7FFFFC), (8, 8, 0, 0x80800000),
                                     (0, 0, 0, 0x400000), (50, 10, 1, 0x400000)):
        out.append(seed(D, count, a, guard, memsize))
    return out
