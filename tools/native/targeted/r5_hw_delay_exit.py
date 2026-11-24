"""Seeds for hw_delay_exit (0x800110C4), which no recorded session calls: the function runs hw_delay_release (a `dc-direct` callee: with no delay loop (hw.delay_loop, the word at 0x800382E8, 0) it does nothing; a
loop would make it wait for the RSP task and free the loop block) and frees the delay buffer block when hw.delay_buffer (0x800382F0) is not 0, through the free hook (hw.free_fn, 0x8003801C, holding the ROM
address of heap_free_locked_tail, 0x8010FCC0: a `dc-direct` callee; both sides run it, under the heap lock whose receive and send are the registry calls of the declared log).
The seeds: no buffer (nothing is freed), and a buffer that is a block of a small heap (header at 0x80300000, 32-byte block headers, the layout of r5_heap_block_resize.py) in every neighbourhood: the first, a middle
and the last block, with used and free blocks beside it (a freed block merges with a free block before, after, both or neither), with block sizes that are and are not multiples of 0x20.
A non-zero delay loop is not seeded. Entry only; the reference records the result (seed_cases.py)."""
import r5_heap_block_resize as H

TEMPLATE = {'addr': 0x800110C4, 'sym': b'game/audio/musyx/hw_delay_exit.c', 'ret': 'v', 'sp': 0x8081A000}
DELAY_LOOP, DELAY_BUFFER, FREE_FN = 0x800382E8, 0x800382F0, 0x8003801C
TAIL = 0x8010FCC0
RECV, SEND, LOCK = H.RECV, H.SEND, H.LOCK


def seeds(D):
    u, f = 1, 0
    out = []
    # no buffer: nothing is freed
    for loop in (0, 0):
        out.append({'args': [], 'words': {DELAY_LOOP: loop, DELAY_BUFFER: 0, FREE_FN: TAIL}})
    layouts = [
        ([H.blk(0x40, u)], 0),
        ([H.blk(0x40, u), H.blk(0x40, u)], 0),
        ([H.blk(0x40, u), H.blk(0x40, u)], 1),
        ([H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, u)], 1),
        ([H.blk(0x40, f), H.blk(0x40, u), H.blk(0x40, u)], 1),
        ([H.blk(0x40, u), H.blk(0x40, u), H.blk(0x40, f)], 1),
        ([H.blk(0x40, f), H.blk(0x40, u), H.blk(0x40, f), H.blk(0x20, u)], 1),
        ([H.blk(0x20, u), H.blk(0x40, f), H.blk(0x28, u), H.blk(0x40, f), H.blk(0x20, u)], 2),
        ([H.blk(0x28, u), H.blk(0x48, u), H.blk(0x68, u)], 1),
        ([H.blk(0x80, u), H.blk(0x20, f)], 0),
        ([H.blk(0x20, f), H.blk(0x20, u)], 1),
    ]
    for blocks, i in layouts:
        addrs, w = H.layout(H.H1, blocks)
        w[H.LIST] = H.H1
        w[FREE_FN] = TAIL
        w[DELAY_LOOP] = 0
        w[DELAY_BUFFER] = addrs[i] + 32
        kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(SEND, [LOCK, 0, 0], 0)]
        out.append({'args': [], 'words': w, 'kids': kids})
    return out
