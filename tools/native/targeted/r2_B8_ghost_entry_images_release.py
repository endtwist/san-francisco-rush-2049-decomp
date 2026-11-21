"""Seeds for ghost_entry_images_release (0x800CBE8C), which no session calls. Entry only (seed_cases.py); the reference records the result.

h is a slot of the pak entry pool (round 5: the first versions took it for a note handle); its entry o holds the samples handle (+36), the ghost block handle (+40) and the note handle (+4); the previous note holds the image block of
its slot in +72 and the pak and file in +16 / +17 (the busy flag of the pak's file seat is cleared). The two blocks are freed with the function's own copy of heap_free on a small heap: the
default heap pointer (0x801527C8), the heap header, a handle table and five blocks, with free or used neighbours so that the merge with the next block, with the previous block and with both
are taken. The callee log is what the original makes: the lock around each free, heap_poison of the payload (the 0x7FFF0BAD fill is declared as the words it changes), of an absorbed next header and of a merged block header."""

A1 = 0x80124FE8          # first block header: inside dl_buffers, so every word of the heap has a member of the native model (the handle tables of the real
#                          heap are not mirrored); blocks are 0x120 apart (32-byte header, 0x100 payload); block 0 holds the handle table
HP = A1 + 0x1000         # heap header
SLOTS = A1 + 32          # handle table: slot k at SLOTS + 4 * k
MENU = A1 + 0x800        # the "image block" whose +76 word the function clears
HANDLES = 0x80144C60     # note handles: 4 bytes each
NOTES = 0x80144DC0       # notes: 76 bytes each
PAKS = 0x80144030
DEFAULT_HEAP = 0x801527C8
ENTRY_SLOTS, ENTRIES = 0x8013F1F8, 0x8013F390

TEMPLATE = {'addr': 0x800CBE8C, 'sym': b'ghost_entry_images_release', 'ret': 'v', 'sp': 0x8081A000}

RECV, SEND, POISON = 0x80007270, 0x800075E0, 0x80095EC0
LOCK = 0x80152770


def blk(i):
    return A1 + 0x120 * i


def seed(D, used, image_block, data_block, has_prev=True, image=True, data=True, port=1, file=2):
    """used: used flags of the six blocks (block 0 holds the handle table) 0..4; image_block / data_block: the blocks whose payloads the image handle and the note data name"""
    w = {}
    w[DEFAULT_HEAP] = HP
    w[HP + 4] = 0
    w[HP + 8] = blk(0)
    w[HP + 12] = blk(5)
    w[HP + 16] = blk(6)
    w[HP + 24] = 16
    w[HP + 28] = SLOTS
    w[HP + 32] = 0
    for i in range(6):
        b = blk(i)
        w[b + 4] = blk(i + 1) if i < 5 else 0
        w[b + 8] = blk(i - 1) if i > 0 else 0
        w[b + 12] = 0x100
        w[b + 16] = SLOTS + 4 * i
        w[SLOTS + 4 * i] = b + 32
        w[b + 20] = (used[i] & 0xFF) << 24 | 0 << 16 | 0 << 8       # used, tag 0, lock 0
    h, o = ENTRY_SLOTS, ENTRIES                      # round 5: h is a slot of the pak entry pool, o its entry (the record was taken for a note handle and a note)
    prev_h, s = HANDLES + 4, NOTES + 76
    w[h] = o
    w[prev_h] = s
    w[o + 4] = prev_h if has_prev else 0
    w[o + 36] = (SLOTS + 4 * image_block) if image else 0
    w[o + 40] = SLOTS + 4 * 8
    w[SLOTS + 4 * 8] = MENU
    w[MENU + 76] = 0x1234
    w[s + 72] = (blk(data_block) + 32) if data else 0
    w[s + 16] = port << 24 | file << 16
    seat = PAKS + 772 * port + 100 + 40 * file + 34
    w[seat & ~3] = 0x01010101
    kids = []
    ub = list(used)

    def poison(a, n):
        return D.kid(POISON, [a, n], 0, [((a + 4 * k) & 0x1FFFFFFF, 0x7FFF0BAD) for k in range(n // 4)])

    def free(i):
        k = [poison(blk(i) + 32, 0x100)]
        if i + 1 < 6 and not ub[i + 1]:
            k.append(poison(blk(i + 1), 32))
        if i > 0 and not ub[i - 1]:
            k.append(poison(blk(i), 32))
        return k
    if image:
        kids += [D.kid(RECV, [LOCK, 0, 1], 0)] + free(image_block) + [D.kid(SEND, [LOCK, 0, 0], 0)]
        ub[image_block] = 0
        if has_prev and data:
            kids += [D.kid(RECV, [LOCK, 0, 1], 0)] + free(data_block) + [D.kid(SEND, [LOCK, 0, 0], 0)]
    return {'args': [h], 'words': w, 'kids': kids}


def seeds(D):
    S = lambda *a, **k: seed(D, *a, **k)
    return [
        S([1, 1, 1, 1, 1, 1], 2, 4),                      # both blocks used, neighbours used
        S([1, 1, 1, 0, 1, 1], 2, 4),                      # the image block's next is free: absorbed
        S([1, 1, 0, 1, 1, 1], 3, 4),                      # the image block's previous is free: merged into it
        S([1, 1, 0, 1, 0, 1], 3, 5),                      # both neighbours free
        S([1, 1, 1, 1, 1, 0], 2, 5),                      # the data block's next is free
        S([1, 1, 1, 1, 1, 1], 2, 4, has_prev=False),      # no previous note: the data block stays
        S([1, 1, 1, 1, 1, 1], 2, 4, data=False),          # the previous note has no image block
        S([1, 1, 1, 1, 1, 1], 2, 4, image=False),         # no image: nothing happens
        S([1, 1, 1, 1, 1, 1], 1, 5, port=0, file=0),      # the blocks next to the table and at the end
        S([1, 1, 1, 1, 1, 1], 5, 1, port=3, file=15),
    ]
