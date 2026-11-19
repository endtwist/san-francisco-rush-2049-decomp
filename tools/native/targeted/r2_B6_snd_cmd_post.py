"""Seeds for snd_cmd_post_stop_all (0x800C878C) and snd_cmd_post_music_stop (0x800C87F4), which no recorded session calls: lock the command
queue, take a command block from the pool of 128 (snd_cmd_alloc), set its kind byte (+2), unlock and post it. The pool blocks at the start, middle
and end of the pool, with the kind/used bytes of the block clear and set. An empty pool (alloc returns 0) is left out: the original then stores a
byte at address 2, which the native model does not have. Entry only; the reference records the result (seed_cases.py). The same seeds serve both
functions (the TEMPLATE is the stop_all one; seed_cases.py takes the address of --fn)."""
TEMPLATE = {'addr': 0x800C878C, 'sym': b'', 'ret': 'v'}
TEMPLATE_MUSIC_STOP = {'addr': 0x800C87F4, 'sym': b'', 'ret': 'v'}

POOL = 0x80142DD8
LOCK = 0x80142728
CMDQ = 0x801427A8
RECV = 0x80007270
SEND = 0x800075E0
ALLOC = 0x80091B00


def seeds(D):
    out = []
    for k in (0, 1, 63, 126, 127):
        blk = POOL + 24 * k
        for word in (0x00000000, 0x12340001, 0xFFFF0701, 0x00005A00):
            kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(ALLOC, [], blk), D.kid(SEND, [LOCK, 0, 0], 0), D.kid(SEND, [CMDQ, blk, 0], 0)]
            out.append({'args': [], 'words': {blk: word}, 'kids': kids})
    return out
