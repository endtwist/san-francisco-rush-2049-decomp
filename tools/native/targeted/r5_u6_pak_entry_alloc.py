"""Seeds for pak_entry_alloc (0x800C7200): the 64 pointer slots at 0x8013F1F8 (the entries are the 44-byte records from 0x8013F390). Every
first-free index 0 to 63 (the slots below it taken, the ones above it taken or free in several patterns), the pool full (the original
returns without a value: the last slot's address), only the last slot free, alternating and clustered free slots, slots taken by the entry
of their own index and by another index's entry. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800C7200, 'sym': b'pak_entry_alloc', 'ret': 'i', 'sp': 0x8081A000}
SLOTS, ENTRIES, ESIZE = 0x8013F1F8, 0x8013F390, 44


def seeds(_):
    out = []

    def seed(taken, own=True):
        w = {}
        for i in range(64):
            if i in taken:
                w[SLOTS + 4 * i] = ENTRIES + ESIZE * (i if own else (i + 7) % 64)
        return {'args': [], 'words': w}

    for first in range(64):
        out.append(seed(set(range(first))))                                   # slots below `first` taken, the rest free
    for first in (0, 1, 2, 31, 62, 63):
        out.append(seed(set(range(first)) | set(range(first + 2, 64, 2))))    # a free slot at `first`, every other one above it free
        out.append(seed(set(range(64)) - {first, (first + 5) % 64}))          # two free slots: the lower one is chosen
    out.append(seed(set(range(64))))                                          # full
    out.append(seed(set(range(64)), own=False))
    out.append(seed(set(range(0, 64, 2))))                                    # free: the odd slots
    out.append(seed(set(range(1, 64, 2))))                                    # free: the even slots
    out.append(seed(set(range(32, 64)) | set(range(0, 8))))
    out.append(seed(set(range(3, 64)), own=False))
    return out
