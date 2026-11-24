"""Seeds for hw_voices_free (0x8001144C), which no recorded session calls: the function frees four heap blocks, whose payload addresses the hardware layer holds in the words hw.sfd_buffer0 (0x800382D8),
hw.sfd_buffer1 (0x800382DC), the voice heap block word (0x80038298; the native code keeps it in its own global hw_voice_heap_block, which `dc-pre` sets to 0x80300080, the payload of block 0 in every seed) and hw.work_buffer (0x800382E4), in that order, through the free hook (the word hw.free_fn at 0x8003801C, which holds the ROM address
of heap_free_locked_tail, 0x8010FCC0: a `dc-direct` callee, its own diffcheck; both sides run it, under the heap lock whose receive and send are the registry calls of the declared log).
The seeds build a heap (header at 0x80300000, 32-byte block headers, the layout of r5_heap_block_resize.py) whose blocks include the four, in every order and neighbourhood that merges a freed block with
a free block before, after, both, or neither (the freed blocks next to each other in the order they are freed and in reverse, with used and free blocks between, the first and the last block of the heap).
Entry only; the reference records the result (seed_cases.py)."""
import r5_heap_block_resize as H

TEMPLATE = {'addr': 0x8001144C, 'sym': b'game/audio/musyx/hw_voices_free.c', 'ret': 'v', 'sp': 0x8081A000}
SFD0, SFD1, WORK, FREE_FN = 0x800382D8, 0x800382DC, 0x800382E4, 0x8003801C
VOICE_BLOCK = 0x80038298
TAIL = 0x8010FCC0
RECV, SEND, LOCK = H.RECV, H.SEND, H.LOCK


def build(D, blocks, which):
    """blocks: the heap's blocks; which: the block index each of the four fields names (sfd0, sfd1, voice, work)"""
    addrs, w = H.layout(H.H1, blocks)
    w[H.LIST] = H.H1
    fields = (SFD0, SFD1, VOICE_BLOCK, WORK)
    for f, bi in zip(fields, which):
        w[f] = addrs[bi] + 32
    w[FREE_FN] = TAIL
    assert addrs[which[2]] + 32 == 0x80300080          # the voice block: block 0, the payload address dc-pre gives the native-only global hw_voice_heap_block
    kids = []
    for _ in range(4):
        kids += [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(SEND, [LOCK, 0, 0], 0)]
    return {'args': [], 'words': w, 'kids': kids}


def seeds(D):
    u, f = 1, 0
    layouts = [
        # four used blocks side by side, freed in address order
        ([H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, u)], (1, 2, 0, 3)),
        ([H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, u)], (3, 2, 0, 1)),
        ([H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, u)], (1, 3, 0, 2)),
        # separated by used blocks
        ([H.blk(0x40, u), H.blk(0x20, u), H.blk(0x40, u), H.blk(0x20, u), H.blk(0x40, u), H.blk(0x20, u), H.blk(0x40, u)], (2, 4, 0, 6)),
        ([H.blk(0x40, u), H.blk(0x20, u), H.blk(0x40, u), H.blk(0x20, u), H.blk(0x40, u), H.blk(0x20, u), H.blk(0x40, u)], (6, 4, 0, 2)),
        # free neighbours: before (block 0 is the voice block, so the free block comes second), after, between
        ([H.blk(0x40, u), H.blk(0x60, f), H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, u), H.blk(0x60, f)], (2, 3, 0, 4)),
        ([H.blk(0x40, u), H.blk(0x60, f), H.blk(0x40, u), H.blk(0x40, f), H.blk(0x40, u), H.blk(0x40, f), H.blk(0x40, u)], (2, 4, 0, 6)),
        ([H.blk(0x40, u), H.blk(0x60, f), H.blk(0x40, u), H.blk(0x40, f), H.blk(0x40, u), H.blk(0x40, f), H.blk(0x40, u)], (6, 4, 0, 2)),
        ([H.blk(0x40, u), H.blk(0x40, f), H.blk(0x40, u), H.blk(0x20, f), H.blk(0x40, u), H.blk(0x40, u), H.blk(0x20, u)], (2, 4, 0, 5)),
        # the first and the last block of the heap
        ([H.blk(0x40, u), H.blk(0x40, u), H.blk(0x20, u), H.blk(0x40, u)], (3, 1, 0, 2)),
        ([H.blk(0x80, u), H.blk(0x20, u), H.blk(0x20, u), H.blk(0x20, u), H.blk(0x80, f)], (1, 2, 0, 3)),
        # sizes that are not multiples of 0x20
        ([H.blk(0x28, u), H.blk(0x48, u), H.blk(0x68, u), H.blk(0x88, u)], (1, 2, 0, 3)),
    ]
    return [build(D, bl, wh) for bl, wh in layouts]
