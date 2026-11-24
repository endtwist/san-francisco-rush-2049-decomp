"""Seeds for sfx_flag_set_effects_volume (0x800FB234), which no recorded session calls: the flag argument (0, 1, 2, -1, 0x100, 0x80 .. s8 truncation of the stored byte) with the effects volume option (s8 at 0x80146115: 0 .. 10, negative, 0x7F) and the effects volume amount (float at 0x801247EC: 0, 1, 3.0, negative, large); the blend is 0.0 for a non-zero flag and the option / 10 otherwise. The queued sound command (snd_master_volume_queue and snd_cmd_alloc: `dc-direct`) is built in the first free block of the pool; the sound lock and the command queue post are the registry calls of the declared log.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800FB234, 'sym': b'game/boot/sfx_flag_set_effects_volume.c', 'ret': 'v', 'sp': 0x8081A000}

POOL, LOCK, CMDQ = 0x80142DD8, 0x80142728, 0x801427A8
RECV, SEND, ALLOC = 0x80007270, 0x800075E0, 0x80091B00


def pool_words(first_free, rnd_seed):
    """snd_cmd_pool (128 slots of 24 bytes; id +0 (s16), kind +2, used +3): slots below `first_free` are in use, `first_free` is free, the others are in use or not"""
    w = {}
    for k in range(128):
        used = 1 if k < first_free else (0 if k == first_free else (1, 0, 0, 1)[(k + rnd_seed) % 4])
        w[POOL + 24 * k] = (0x1000 + k) << 16 | ((k * 7 + rnd_seed) & 0xFF) << 8 | used
    return w

ENABLE, SFXVOL, AMOUNT = 0x8010FFC0, 0x80146115, 0x801247EC


def seeds(D):
    out = []
    n = 0
    for flag in (0, 1, 2, 0xFFFFFFFF, 0x100, 0x80, 0x7F, 0x80000000):
        for vol in (0, 1, 5, 9, 10, 11, 0x7F, 0x80, 0xFF):
            n += 1
            amount = (0, 0x3F800000, 0x40400000, 0xBF800000, 0x7F7FFFFF, 0x80000000)[n % 6]
            k = (0, 5, 64, 127)[n % 4]
            w = pool_words(k, n)
            L.put(w, SFXVOL, 1, vol)
            L.put(w, ENABLE, 1, (0, 1, 0x7F)[n % 3])
            w[AMOUNT] = amount
            blk = POOL + 24 * k
            kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(SEND, [LOCK, 0, 0], 0), D.kid(SEND, [CMDQ, blk, 0], 0)]
            out.append({'args': [flag], 'words': w, 'kids': kids})
    return out
