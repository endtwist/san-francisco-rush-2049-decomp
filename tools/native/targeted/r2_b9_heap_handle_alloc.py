"""Seeds for heap_handle_alloc (0x800974EC): the recorded calls (16 of them) always find a free slot in the first table, so the scan bound
(`i < count`: a free slot in the last place of a table), the creation of the first slot array (no table yet), a full table (a second
table is made: 12-byte table block, slot array, zeroed) and a chain of tables (a second table with a free slot, a second full table
that gets a third) went unchecked. Small heaps built from words (header 0x80300000, 4 handles a table, blocks of 32-byte headers). Entry
only; the reference records the result (seed_cases.py); the callee log is declared (the slot array clears) and checked against what
the reference calls."""
TEMPLATE = {'addr': 0x800974EC, 'sym': b'heap_handle_alloc', 'ret': 'i', 'sp': 0x8081A000}
RECV, SEND, MEMSET = 0x80007270, 0x800075E0, 0x80002790
H = 0x80300000
FIRST = 0x80300060
LOCK = 0x80152770
MAXH = 4


def build(blocks, tbl):
    """blocks: [(size, used, tag, {payload_offset: word})]; tbl: (count, slots_addr, next_addr)"""
    addrs, a = [], FIRST
    for b in blocks:
        addrs.append(a)
        a += 32 + b[0]
    w = {H + 0: 0xFEDCBA98, H + 4: 0, H + 8: addrs[0], H + 12: addrs[-1], H + 16: a, H + 20: MAXH << 16,
         H + 24: tbl[0], H + 28: tbl[1], H + 32: tbl[2]}
    for i, (b, at) in enumerate(zip(blocks, addrs)):
        w[at] = 0xFEDCBA98
        w[at + 4] = addrs[i + 1] if i + 1 < len(blocks) else 0
        w[at + 8] = addrs[i - 1] if i else 0
        w[at + 12] = b[0]
        w[at + 16] = 0
        w[at + 20] = (b[1] << 24) | (b[2] << 16)
        for off, v in b[3].items():
            w[at + 32 + off] = v
    return addrs, w


def seed(D, blocks, tbl, size=0x40, memsets=()):
    addrs, w = build(blocks, tbl)
    kids = [D.kid(RECV, [LOCK, 0, 1], 0)]
    for m in memsets:
        kids.append(D.kid(MEMSET, [m(addrs), 0, MAXH * 4], m(addrs)))
    kids.append(D.kid(SEND, [LOCK, 0, 0], 0))
    return {'args': [H, size], 'words': w, 'kids': kids}


def slots(*v):
    return {4 * i: x for i, x in enumerate(v)}


def seeds(D):
    out = []
    big = (0x1000, 0, 0, {})
    # no table yet: the first slot array is made from the first free block and cleared
    out.append(seed(D, [big], (0, 0, 0), memsets=[lambda a: a[0] + 32]))
    # a table with a free slot in each place, the last one included, and with none free
    for s in ((0, 7, 7, 7), (7, 0, 7, 7), (7, 7, 0, 7), (7, 7, 7, 0)):
        blocks = [(0x20, 1, 1, slots(*s)), big]
        out.append(seed(D, blocks, (MAXH, FIRST + 32, 0)))
    out.append(seed(D, [(0x20, 1, 1, slots(7, 7, 7, 7)), big], (MAXH, FIRST + 32, 0),
                    memsets=[lambda a: a[1] + 96]))
    # the table count smaller than the handle limit: slots past the count are not looked at
    out.append(seed(D, [(0x20, 1, 1, slots(7, 7, 0, 0)), big], (2, FIRST + 32, 0), memsets=[lambda a: a[1] + 96]))
    # a second table (12-byte block {count, slots, next}) with a free slot in its last place / full / the first full, a third made
    t2 = lambda free: [(0x20, 1, 1, slots(7, 7, 7, 7)),
                       (0x20, 1, 1, {0: MAXH, 4: 0, 8: 0}),
                       (0x20, 1, 1, slots(*free)), big]

    def with_links(blocks, tbl2_slots_i):
        addrs, _ = build(blocks, (0, 0, 0))
        blocks[1][3][4] = addrs[tbl2_slots_i] + 32
        return addrs
    for free in ((7, 7, 7, 0), (0, 7, 7, 7), (7, 7, 7, 7)):
        blocks = t2(free)
        addrs = with_links(blocks, 2)
        memsets = [] if 0 in free else [lambda a: a[3] + 96]
        out.append(seed(D, blocks, (MAXH, FIRST + 32, addrs[1] + 32), memsets=memsets))
    # the free block that becomes the second table holds stale words (payload word 2 and the header word before the payload): the table's
    # next link is cleared, nothing else is touched
    stale = (0x1000, 0, 0, {8: 0xDEAD0001, -8: 0xBEEF0002, -4: 0xBEEF0003})
    out.append(seed(D, [(0x20, 1, 1, slots(7, 7, 7, 7)), stale], (MAXH, FIRST + 32, 0), memsets=[lambda a: a[1] + 96]))
    # a heap whose first free block is too small for the user block: the allocation moves to the next free block
    out.append(seed(D, [(0x20, 1, 1, slots(7, 0, 7, 7)), (0x20, 0, 0, {}), (0x1000, 0, 0, {})], (MAXH, FIRST + 32, 0), size=0x40))
    out.append(seed(D, [(0x20, 1, 1, slots(0, 7, 7, 7)), (0x80, 0, 0, {}), (0x1000, 0, 0, {})], (MAXH, FIRST + 32, 0), size=0x20))
    return out
