"""Seeds for deflate_mem (0x800AAE68): no session calls it. The whole one-shot compressor on the game's heap: the stream is a local of the original's
frame, the state and the four buffers are the five heap blocks it allocates (callee log: heap_alloc x5, then _tr_init and deflate_slow, which are
converted functions called directly, then the head clear with memset and, per block, the lock / heap_free / unlock of zcfree). Cases: input of text,
random bytes, a short period and zeros of 0 .. 5000 bytes; levels 1 .. 9; (windowBits, memLevel) = (10, 4), (9, 3), (11, 5), (12, 6), (13, 7), (8, 1);
the output buffer roomy, small (the stream ends early) and tiny; the static-table flag clear (the first call builds the tables) and set; the blocks
filled with old words (the head is cleared by the call, the window and prev are not) and the state record with old words.
Entry only; the reference records the result (seed_cases.py)."""
import os
import random
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'u5r3'))
import dfl
import dfl2

TEMPLATE = {'addr': 0x800AAE68, 'sym': b'game/inflate/deflate_mem.c', 'ret': 'i', 'sp': 0x8081A538}

ALLOC, MEMSET, RECV, SEND, HEAP_FREE = 0x80097470, 0x80002790, 0x80007270, 0x800075E0, 0x80095FD8
LOCK = 0x80152770
FLAG = 0x8011EA10
SDESC = 0x8011E9D4
CONFIG_AT = 0x8011E838
ROWS = {1: (4, 4, 8, 4), 2: (4, 5, 16, 8), 3: (4, 6, 32, 32), **dfl2.CONFIG}
BLK_S, BLK_WIN, BLK_PREV, BLK_HEAD, BLK_PEND, INB, OUTB = (0x80420000 + 0x10000 * i for i in range(7))


def seeds(D):
    out = []
    n = 0

    def one(mode, length, level, wbits, mem, avail_out, flag=0, old=True, state_old=True, extra=None):
        nonlocal n
        n += 1
        rng = random.Random(n)
        data = dfl2.input_data(rng, mode, length)
        wsize, hsize, lit = 1 << wbits, 1 << (mem + 7), 1 << (mem + 6)
        w = dfl.state(rng) if state_old else {}
        if not state_old:
            for a in range(dfl.S, dfl.S + 5800, 4):
                w[a] = 0
        # the block of the state sits at BLK_S for this seed
        base_shift = BLK_S - dfl.S
        if base_shift:
            w = {a + base_shift: v for a, v in w.items()}
        dfl.zlib_tables(w)
        dfl2.static_trees_full(w)
        for lvl, row in ROWS.items():
            for k, v in enumerate(row):
                dfl.put(w, CONFIG_AT + 8 * lvl + 2 * k, v, 2)
        for d, (tree, extra_bits, base, elems, mx) in enumerate(dfl2.ROWS):
            for i, v in enumerate((tree, extra_bits, base, elems, mx)):
                w[SDESC + 20 * d + 4 * i] = v
        w[FLAG] = flag
        if flag == 0:                      # tr_static_init rebuilds the tables over old words
            for a in range(dfl.LENCODE, dfl.LENCODE + 256, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for a in range(dfl.DISTCODE, dfl.DISTCODE + 512, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for a in range(dfl2.STATIC_LTREE, dfl2.STATIC_LTREE + 288 * 4, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
            for a in range(dfl2.STATIC_DTREE, dfl2.STATIC_DTREE + 30 * 4, 4):
                w[a] = rng.randint(0, 0xFFFFFFFF)
        for i, b in enumerate(data):
            dfl.put(w, INB + i, b, 1)
        for a in range(OUTB, OUTB + ((min(avail_out, 16384) + 3) & ~3), 4):
            w[a] = rng.randint(0, 0xFFFFFFFF) if old else 0
        head_old = {}
        for blk, nbytes in ((BLK_WIN, 2 * wsize), (BLK_PREV, 2 * wsize), (BLK_HEAD, 2 * hsize), (BLK_PEND, 4 * lit)):
            for a in range(blk, blk + nbytes, 4):
                v = rng.randint(0, 0xFFFFFFFF) if old else 0
                w[a] = v
                if blk == BLK_HEAD:
                    head_old[a] = v
        # the head clear: halfword hsize-1 is stored first, memset then clears the first hsize-1 halfwords
        last = BLK_HEAD + 2 * (hsize - 1)
        chg = []
        for a, v in head_old.items():
            pre = v & 0xFFFF0000 if (a & ~3) == (last & ~3) else v
            if pre:
                chg.append((a, 0))
        kids = [D.kid(ALLOC, [0, 5800], BLK_S), D.kid(ALLOC, [0, 2 * wsize], BLK_WIN), D.kid(ALLOC, [0, 2 * wsize], BLK_PREV),
                D.kid(ALLOC, [0, 2 * hsize], BLK_HEAD), D.kid(ALLOC, [0, 4 * lit], BLK_PEND),
                D.kid(MEMSET, [BLK_HEAD, 0, 2 * (hsize - 1)], BLK_HEAD, chg)]
        for blk in (BLK_PEND, BLK_HEAD, BLK_PREV, BLK_WIN, BLK_S):
            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(HEAP_FREE, [blk, 0]), D.kid(SEND, [LOCK, 0, 0])]
        out.append({'args': [INB, length, OUTB, avail_out, level, wbits, mem], 'words': w, 'kids': kids})

    for mode in ('text', 'random', 'periodic', 'zeros'):
        for length in (0, 1, 3, 40, 300, 1100, 2600, 5000):
            for level in (4, 6, 9):
                one(mode, length, level, 10, 4, 8192)
    for mode in ('text', 'random'):
        for level in (1, 2, 3, 5, 7, 8):
            one(mode, 700, level, 10, 4, 8192)
    for wbits, mem in ((9, 3), (11, 5), (12, 6), (13, 7), (8, 1), (10, 1), (10, 8), (15, 4)):
        for mode in ('text', 'random', 'periodic'):
            for length in (50, 1500, 4000):
                one(mode, length, 6, wbits, mem, 8192)
    for avail in (6, 40, 300, 1000):
        for mode in ('text', 'random'):
            one(mode, 2600, 6, 10, 4, avail)
    for flag in (1, 7):
        for mode in ('text', 'zeros'):
            one(mode, 1200, 6, 10, 4, 8192, flag=flag)
    for mode in ('text', 'random'):
        one(mode, 1500, 9, 10, 4, 8192, old=False, state_old=False)
        one(mode, 1500, 4, 10, 4, 8192, old=False, state_old=True)
    return out
