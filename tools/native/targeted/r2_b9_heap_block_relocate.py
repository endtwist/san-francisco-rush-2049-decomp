"""Seeds for heap_block_relocate (0x800CB9D0), which no session calls: small heaps built from words (header at 0x80300000, blocks of 32-byte
headers {magic, next, prev, size, owner, used/tag/lock}), covering the move into a free block with a split, with no split (the
remainder under 64, exactly the size), the free block directly in front of the block (adjacent, with and without a block behind it),
the block itself first in the chain (nothing moves), a locked / tagged block, and a block with a handle slot (the slot is a word
of the resource slot table, which the model maps). Entry only; the reference records the result (seed_cases.py); the callee log of
a seed is declared by the same walk the function makes and checked against what the reference calls."""
TEMPLATE = {'addr': 0x800CB9D0, 'sym': b'heap_block_relocate', 'ret': 'v', 'sp': 0x8081A000}
FIND, BLOCK_FIND, MEMMOVE, FREE, RECV, SEND = 0x80095F8C, 0x80095EF4, 0x800A47C0, 0x80095FD8, 0x80007270, 0x800075E0
H = 0x80300000
FIRST = 0x80300060
LOCK = 0x80152770
SLOT = 0x80156D44          # arr_80156D38[0].p0C, a model word the move writes
LIST = 0x801527C8          # the heap list head heap_find walks (a list of this one heap: the reference runs heap_find and heap_block_find for real)


def layout(blocks):
    """blocks: list of dicts {size, used, tag, lock, owner}; returns the header addresses and the words of the image"""
    addrs, a = [], FIRST
    for b in blocks:
        addrs.append(a)
        a += 32 + b['size']
    end = a
    w = {H + 0: 0xFEDCBA98, H + 4: 0, H + 8: addrs[0], H + 12: addrs[-1], H + 16: end, H + 20: 8 << 16,
         H + 24: 0, H + 28: 0, H + 32: 0, LIST: H}
    for i, (b, at) in enumerate(zip(blocks, addrs)):
        w[at + 0] = 0xFEDCBA98
        w[at + 4] = addrs[i + 1] if i + 1 < len(blocks) else 0
        w[at + 8] = addrs[i - 1] if i > 0 else 0
        w[at + 12] = b['size']
        w[at + 16] = b.get('owner', 0)
        w[at + 20] = ((b['used'] & 0xFF) << 24) | ((b.get('tag', 0) & 0xFF) << 16) | ((b.get('lock', 0) & 0xFF) << 8)
    return addrs, w


def seed(D, blocks, old_i):
    addrs, w = layout(blocks)
    old = addrs[old_i]
    kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(FIND, [old + 32], H), D.kid(BLOCK_FIND, [H, old + 32, 0], old)]
    # the walk of the function, to declare its calls
    target, adjacent = None, False
    for i, b in enumerate(blocks):
        if i == old_i:
            break
        if not b['used']:
            if b['size'] >= blocks[old_i]['size']:
                target = i
                break
            if i + 1 == old_i:
                target, adjacent = i, True
                break
    if target is not None:
        t = addrs[target]
        size = blocks[old_i]['size']
        kids.append(D.kid(MEMMOVE, [t + 32, old + 32, size], t + 32))
        if adjacent or blocks[target]['size'] - size >= 64:
            n = t + size + 32
            freed = (n + 32) if adjacent else (old + 32)
        else:
            freed = old + 32
        kids.append(D.kid(FREE, [freed, 0]))
    kids.append(D.kid(SEND, [LOCK, 0, 0], 0))
    return {'args': [old + 32], 'words': w, 'kids': kids}


def blk(size, used=0, tag=0, lock=0, owner=0):
    return {'size': size, 'used': used, 'tag': tag, 'lock': lock, 'owner': owner}


def seeds(D):
    """every moved block has tag 0: the function frees the old block with heap_free(old, 0), whose heap_block_find skips a block of another tag and
    returns NULL (a tagged block faults in the reference at the null block's fields), so a tagged block is outside the function's domain"""
    out = []
    # move into a big free block at the front: split (0x200 - 0x40 >= 64), the block has a handle slot, tag and lock count
    out.append(seed(D, [blk(0x200), blk(0x40, 1, 0, 5, SLOT), blk(0x80, 1)], 1))
    # same, the block is the last one (the free block's remainder takes over the chain)
    out.append(seed(D, [blk(0x200), blk(0x40, 1, 0, 0, SLOT)], 1))
    # a free block of exactly the size, and one 0x20 larger (remainder under 64): no split
    out.append(seed(D, [blk(0x40), blk(0x40, 1, 0, 2, SLOT), blk(0x20, 1)], 1))
    out.append(seed(D, [blk(0x60), blk(0x40, 1, 0, 1, SLOT), blk(0x20, 1)], 1))
    out.append(seed(D, [blk(0x80), blk(0x40, 1, 0, 0, SLOT)], 1))      # a remainder of exactly 64: split (block sizes are multiples of 32, as the allocator makes them)
    # a used block in front, then the free one
    out.append(seed(D, [blk(0x20, 1), blk(0x100), blk(0x40, 1, 0, 1, SLOT), blk(0x20)], 2))
    # a too small free block directly in front of the block (adjacent), the block last / not last
    out.append(seed(D, [blk(0x20, 1), blk(0x20), blk(0x100, 1, 0, 0, SLOT)], 2))
    out.append(seed(D, [blk(0x20, 1), blk(0x20), blk(0x100, 1, 0, 4, SLOT), blk(0x40, 1)], 2))
    out.append(seed(D, [blk(0x20), blk(0x80, 1, 0, 0, SLOT), blk(0x40)], 1))
    # a too small free block that is not directly in front: nothing fits, the walk reaches the block
    out.append(seed(D, [blk(0x20), blk(0x20, 1), blk(0x80, 1, 0, 0, SLOT)], 2))
    # the block is the first of the chain, or only used blocks in front: nothing moves
    out.append(seed(D, [blk(0x80, 1, 0, 0, SLOT), blk(0x100)], 0))
    out.append(seed(D, [blk(0x20, 1), blk(0x80, 1, 0, 0, SLOT)], 1))
    return out
