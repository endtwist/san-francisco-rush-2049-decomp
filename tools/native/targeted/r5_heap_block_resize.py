"""Seeds for heap_block_resize (0x800CBBD4), which no recorded session calls: small heaps built from words (header at 0x80300000 or 0x80310000, blocks of 32-byte
headers {magic, next, prev, size, owner, used/tag/lock}), a heap list of one or two heaps (the block is found in the first or in the last one), and for each of the
three branches of the function every boundary: the wanted size rounded up to 32 (0, 1, 31, 32, 33, 63, 64, 65, ...) against the block size; shrinking with no free
neighbour (next block used, or none: the tail of the heap moves) with a surplus of 0, 32, 64 and 96 bytes (block sizes are multiples of 32, as the game's allocator makes them; the wanted size is not); shrinking beside a free neighbour with a
surplus of 31, 32, 33 (the neighbour's header moves up, as the last block of the chain or not); growing into the free neighbour behind the block with the neighbour
used up whole (size - wanted + neighbour size under 32, and exactly 32) and split, the neighbour last or not; the block itself first, in the middle and last; the
address given as the payload address, as an address inside the block, and as the address of a handle slot of the resource slot table (followed to its payload).
The block is looked up with tag 0 (a block tagged 3 in front of it, whose range holds the address too, is skipped). Entry only; the reference records the result
(seed_cases.py); the heap and block lookups are inline in the function: the only calls are the heap lock's receive and send."""
TEMPLATE = {'addr': 0x800CBBD4, 'sym': b'heap_block_resize', 'ret': 'v', 'sp': 0x8081A000}
RECV, SEND = 0x80007270, 0x800075E0
LOCK = 0x80152770
LIST = 0x801527C8
H1, H2 = 0x80300000, 0x80310000
SLOTS = 0x80156D38


def layout(base, blocks, nxt=0):
    """a heap header at `base` with its blocks: returns the block header addresses and the words"""
    addrs, a = [], base + 0x60
    for b in blocks:
        addrs.append(a)
        a += 32 + b['size']
    w = {base + 0: 0xFEDCBA98, base + 4: nxt, base + 8: addrs[0], base + 12: addrs[-1], base + 16: a, base + 20: 8 << 16,
         base + 24: 0, base + 28: 0, base + 32: 0}
    for i, (b, at) in enumerate(zip(blocks, addrs)):
        w[at + 0] = 0xFEDCBA98
        w[at + 4] = addrs[i + 1] if i + 1 < len(blocks) else 0
        w[at + 8] = addrs[i - 1] if i > 0 else 0
        w[at + 12] = b['size']
        w[at + 16] = b.get('owner', 0)
        w[at + 20] = ((b['used'] & 0xFF) << 24) | ((b.get('tag', 0) & 0xFF) << 16) | ((b.get('lock', 0) & 0xFF) << 8)
    return addrs, w


def blk(size, used=0, tag=0, lock=0, owner=0):
    return {'size': size, 'used': used, 'tag': tag, 'lock': lock, 'owner': owner}


def seed(D, blocks, i, desired, how='payload', two=None):
    """resize block i of `blocks` (heap H1, or heap H2 when `two` is a list of blocks placed at H1 and the block list is H2's); None when the call leaves
    the function's domain: growing needs a free neighbour at least as large as the missing bytes (otherwise the block gets a negative size)"""
    rounded = (desired + 31) & ~31
    if rounded > blocks[i]['size']:
        if i + 1 >= len(blocks) or blocks[i + 1]['used'] or blocks[i]['size'] + blocks[i + 1]['size'] < rounded:
            return None
    if two is None:
        addrs, w = layout(H1, blocks)
        w[LIST] = H1
        heap_addrs = addrs
    else:
        a1, w1 = layout(H1, two, nxt=H2)
        addrs, w2 = layout(H2, blocks)
        w = dict(w1)
        w.update(w2)
        w[LIST] = H1
    b = addrs[i]
    if how == 'payload':
        address = b + 32
    elif how == 'inside':
        address = b + 32 + min(blocks[i]['size'] // 2, 40)
    elif how == 'header':
        address = b
    else:           # a handle slot (a word of the resource slot table) holding the payload address
        slot = SLOTS + 4
        w[slot] = b + 32
        w[H1 + 24 if two is None else H2 + 24] = 6                  # pool: count
        w[(H1 if two is None else H2) + 28] = SLOTS                 # pool: base
        address = slot
    kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(SEND, [LOCK, 0, 0], 0)]
    return {'args': [address, desired], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    def add(x):
        if x is not None:
            out.append(x)
    # shrinking, no free neighbour: next used (or none); surplus 0, 32, 63, 64, 65, 96; the block first / middle / last
    for size, desired in ((0x80, 0x80), (0x80, 0x60), (0x80, 0x5F), (0x80, 0x40), (0x80, 0x20), (0x80, 0x1), (0x80, 0x0), (0x80, 0x7F), (0x60, 0x20),
                          (0x60, 0x40), (0xA0, 0x60), (0x60, 0x21), (0x40, 0x0), (0x40, 0x1), (0x20, 0x0), (0x20, 0x20), (0x20, 0x1)):
        for layout_blocks, i in (([blk(size, 1)], 0),
                                 ([blk(size, 1), blk(0x40, 1)], 0),
                                 ([blk(0x30, 1), blk(size, 1), blk(0x40, 1)], 1),
                                 ([blk(0x30, 1), blk(0x40, 1), blk(size, 1)], 2)):
            add(seed(D, layout_blocks, i, desired))
    # shrinking beside a free neighbour: surplus 31, 32, 33, 64; the neighbour last or not
    for size, desired in ((0x80, 0x60), (0x80, 0x61), (0x80, 0x5F), (0x80, 0x40), (0x80, 0x20), (0x80, 0x0), (0x80, 0x80), (0x80, 0x7F), (0x60, 0x41), (0x60, 0x40), (0x60, 0x20), (0x60, 0x1)):
        for nsize in (0x20, 0x40, 0x100):
            for layout_blocks, i in (([blk(size, 1), blk(nsize)], 0),
                                     ([blk(size, 1), blk(nsize), blk(0x40, 1)], 0),
                                     ([blk(0x30, 1), blk(size, 1), blk(nsize), blk(0x20, 1)], 1)):
                add(seed(D, layout_blocks, i, desired))
    # growing into the free neighbour: absorbed whole (size - wanted + nsize < 32, == 32) or split; the neighbour last or not
    for size in (0x20, 0x40, 0x60):
        for desired in (0x40, 0x60, 0x80, 0xA0, 0xC0):
            if desired <= size:
                continue
            for nsize in (0x00, 0x20, 0x40, 0x60, 0x80, 0xE0, 0x100):
                for layout_blocks, i in (([blk(size, 1), blk(nsize)], 0),
                                         ([blk(size, 1), blk(nsize), blk(0x40, 1)], 0),
                                         ([blk(0x30, 1), blk(size, 1), blk(nsize), blk(0x20, 1)], 1),
                                         ([blk(size, 1, 0, 0, 0x80156D44), blk(nsize, 0)], 0)):
                    if size + nsize >= desired:        # a neighbour too small leaves a block of negative size: outside the function's domain
                        add(seed(D, layout_blocks, i, desired))
    # the absorb boundary: size - wanted + nsize = 0, 32 (split with an empty free block), 64
    for nsize in (0x00, 0x20, 0x40, 0x60):
        if 0x40 + nsize >= 0x60:
            add(seed(D, [blk(0x40, 1), blk(nsize)], 0, 0x60))
            add(seed(D, [blk(0x40, 1), blk(nsize), blk(0x20, 1)], 0, 0x60))
    # rounding of the wanted size: 0x41 .. 0x5F round up to 0x60, 0x60 stays, 0x61 goes to 0x80
    for desired in (0x41, 0x5F, 0x60, 0x61, 0x7F, 0x80, 0x81, 0x9F, 0xA0):
        add(seed(D, [blk(0x60, 1), blk(0x100), blk(0x20, 1)], 0, desired))
        add(seed(D, [blk(0x80, 1), blk(0x20, 1)], 0, desired))
        add(seed(D, [blk(0x80, 1), blk(0x100)], 0, desired))
    # how the address names the block
    for how in ('inside', 'header', 'slot'):
        for desired in (0x20, 0x60, 0xA0):
            add(seed(D, [blk(0x80, 1), blk(0x100)], 0, desired, how))
            add(seed(D, [blk(0x30, 1), blk(0x80, 1), blk(0x100), blk(0x20, 1)], 1, desired, how))
            add(seed(D, [blk(0x80, 1), blk(0x20, 1)], 0, desired, how))
    # a tagged block in front: its range does not hold the address and the tag differs; and a tagged block that does hold it is skipped (tag 3 != 0)
    for desired in (0x20, 0x60, 0xA0):
        add(seed(D, [blk(0x40, 1, 3), blk(0x80, 1), blk(0x100)], 1, desired))
        add(seed(D, [blk(0x80, 1, 0, 2, 0x80156D44), blk(0x100, 0, 5)], 0, desired))
    # two heaps: the block lives in the second one of the list, or in the first (the heap list is followed to its last match)
    for desired in (0x20, 0x60, 0xA0):
        for layout_blocks, i in (([blk(0x80, 1), blk(0x100)], 0), ([blk(0x80, 1), blk(0x20, 1)], 0), ([blk(0x30, 1), blk(0x80, 1), blk(0x100)], 1)):
            add(seed(D, layout_blocks, i, desired, two=[blk(0x40, 1), blk(0x40)]))
    return out
