"""Seeds for snd_cmd_post_music_stop (0x800C87F4), which no recorded session calls: the command pool of 128 blocks with the first free block at the start, middle and end of the pool (the blocks below it in use: snd_cmd_alloc, a `dc-direct` callee, takes the first free one and marks it used with id -1), the kind byte of that block clear or set; the sound lock (queue receive and send) and the command queue post (osSendMesg) are the registry calls of the declared log. A pool with no free block is not seeded (the original then writes at address 2).
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800C87F4, 'sym': b'game/objects/snd_cmd_post_music_stop.c', 'ret': 'v', 'sp': 0x8081A000}

POOL, LOCK, CMDQ = 0x80142DD8, 0x80142728, 0x801427A8
RECV, SEND, ALLOC = 0x80007270, 0x800075E0, 0x80091B00


def pool_words(first_free, rnd_seed):
    """snd_cmd_pool (128 slots of 24 bytes; id +0 (s16), kind +2, used +3): slots below `first_free` are in use, `first_free` is free, the others are in use or not"""
    w = {}
    for k in range(128):
        used = 1 if k < first_free else (0 if k == first_free else (1, 0, 0, 1)[(k + rnd_seed) % 4])
        w[POOL + 24 * k] = (0x1000 + k) << 16 | ((k * 7 + rnd_seed) & 0xFF) << 8 | used
    return w


def seeds(D):
    out = []
    for k in (0, 1, 2, 63, 100, 126, 127):
        for word in (0, 0x00ABCD00, 0xFFFFFF00, 0x0000FF00):
            w = pool_words(k, k + 1)
            blk = POOL + 24 * k
            w[blk] = (w[blk] & ~0xFF00) | (word & 0xFF00)
            kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(SEND, [LOCK, 0, 0], 0), D.kid(SEND, [CMDQ, blk, 0], 0)]
            out.append({'args': [], 'words': w, 'kids': kids})
    return out
