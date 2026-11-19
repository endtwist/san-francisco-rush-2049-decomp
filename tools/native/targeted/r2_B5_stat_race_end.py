"""Seeds for stat_race_end (0x800FE4AC), which no recorded session calls: free the heap block that car model slot `index` (the table
starting at index -3, 24 bytes per slot, the buffer pointer at +20) holds, under the lock queue 0x80152770, with the ROM's merge of free
neighbours. A small heap is built in the words of the call (heap header at 0x80680000, blocks from 0x80680040, a second heap at 0x806A0000):
the block freed with used neighbours, with a free next block, a free previous block, both free, as the last block of its heap, with an
owner handle slot, found through a handle table, in the second heap, and a slot index at both ends of the table. The callee log (lock,
the poison fills of the payload and of the absorbed headers, unlock) is stated per seed from the heap it builds; the reference records the
result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800FE4AC, 'sym': b'', 'ret': 'v'}

MAGIC = 0xFEDCBA98
HEAP_PTR = 0x801527C8
LOCK = 0x80152770
SLOTS = 0x8013FE98
H1 = 0x80680000
H2 = 0x806A0000
OWNER = SLOTS + 24 * 10 + 16        # a mapped halfword pair of car_model_slots[10]
TBL = SLOTS + 24 * 9 + 16           # a mapped word, used as a one-entry handle table


def heap_words(base, end, blocks, tbl_count=0, tbl_slots=0, nxt=0, nextheap=0):
    """blocks: [(size, used, tag, owner)] laid out from (base + 67) & ~31; returns (words, [header addresses])"""
    w = {}
    first = (base + 67) & ~31
    hdrs = []
    a = first
    for size, used, tag, owner in blocks:
        hdrs.append(a)
        a += 32 + size
    for i, (size, used, tag, owner) in enumerate(blocks):
        h = hdrs[i]
        w[h] = MAGIC
        w[h + 4] = hdrs[i + 1] if i + 1 < len(blocks) else 0
        w[h + 8] = hdrs[i - 1] if i else 0
        w[h + 12] = size
        w[h + 16] = owner
        w[h + 20] = ((used & 0xFF) << 24) | ((tag & 0xFF) << 16)
    w[base] = MAGIC
    w[base + 4] = nextheap
    w[base + 8] = hdrs[0]
    w[base + 12] = hdrs[-1]
    w[base + 16] = end
    w[base + 20] = 0
    w[base + 24] = tbl_count
    w[base + 28] = tbl_slots
    w[base + 32] = nxt
    return w, hdrs


def poison(D, addr, size):
    """heap_poison(addr, size): stated without the words it fills (0x7FFF0BAD over a freed payload or header): freed bytes are not state of the model"""
    return D.kid(0x80095EC0, [addr, size], 0)


def build(D, blocks, target, index=0, heap2=None, via_table=False, owner_slot=None):
    """a seed freeing block `target` of the first heap (or of heap2 = (blocks) when given and target is there)"""
    w, hdrs = heap_words(H1, H1 + 0x10000, blocks, tbl_count=4 if via_table else 0, tbl_slots=TBL if via_table else 0,
                         nextheap=H2 if heap2 else 0)
    if heap2:
        w2, hdrs2 = heap_words(H2, H2 + 0x10000, heap2)
        w.update(w2)
    w[HEAP_PTR] = H1
    # the heap whose block is freed is where the freed block's header is
    if heap2 is not None and target >= len(blocks):
        bl, hd, k = heap2, hdrs2, target - len(blocks)
    else:
        bl, hd, k = blocks, hdrs, target
    payload = hd[k] + 32
    if via_table:
        w[TBL] = payload
        slot_value = TBL
    else:
        slot_value = payload
    w[SLOTS + 24 * (index + 3) + 20] = slot_value
    size = bl[k][0]
    kids = [D.kid(0x80007270, [LOCK, 0, 1], 0), poison(D, payload, size)]
    nxt_free = k + 1 < len(bl) and not bl[k + 1][1]
    if nxt_free:
        kids.append(poison(D, hd[k + 1], 32))
    prev_free = k > 0 and not bl[k - 1][1]
    if prev_free:
        kids.append(poison(D, hd[k], 32))
    kids.append(D.kid(0x800075E0, [LOCK, 0, 0], 0))
    return {'args': [index], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    # (size, used, tag, owner): tag 0 marks the blocks that can be found; the others carry tag 1
    used = lambda s: (s, 1, 1, 0)
    mine = lambda s: (s, 1, 0, 0)
    free = lambda s: (s, 0, 0, 0)
    free_t = lambda s: (s, 0, 1, 0)
    layouts = [
        [used(0x100), mine(0x80), used(0x100)],                    # both neighbours used
        [used(0x100), mine(0x80), free_t(0x100)],                  # next free: absorbed
        [free_t(0x100), mine(0x80), used(0x100)],                  # previous free: merged into
        [free_t(0x40), mine(0x80), free_t(0x100), used(0x40)],     # both free
        [used(0x100), mine(0x80)],                                 # last block, previous used
        [free_t(0x60), mine(0x80)],                                # last block, previous free
        [mine(0x80), used(0x100)],                                 # first block
        [mine(0x80), free_t(0x20)],                                # first block, next free and last
        [used(0x20), mine(0x20), used(0x20), mine(0x40), free_t(0x20)],
    ]
    for bl in layouts:
        for k, b in enumerate(bl):
            if b[2] == 0 and b[1]:
                out.append(build(D, bl, k))
    # the other slot indexes: first (-3) and last (28) of the table, a middle one
    for idx in (-3, -1, 5, 28):
        out.append(build(D, layouts[1], 1, index=idx))
    # an owner handle slot: cleared to 0 when the block is freed
    bl = [used(0x100), (0x80, 1, 0, OWNER), free_t(0x100)]
    s = build(D, bl, 1)
    s['words'][OWNER] = 0x8068AAAA
    out.append(s)
    # found through a handle table (the slot word holds the payload address)
    out.append(build(D, layouts[2], 1, via_table=True))
    # in the second heap (a middle block, and the first block)
    out.append(build(D, layouts[0], 4, heap2=[used(0x40), mine(0x80), free_t(0x40)]))
    out.append(build(D, layouts[0], 3, heap2=[mine(0x40), used(0x40)]))
    return out
