"""Seeds for snd_listeners_init (0x800D6530): every recorded call has debug_flags bit 8 set (the function returns at once), so the loop over the
players, the game mode 2 test on the record's first byte and the master volume call are never reached by the sessions. Entry only (made up from
the C, no ROM data); the callee log is what the function is expected to call (snd_listener_add per player, then snd_master_volume_queue with
sfx / 10 and the float at 0x801241AC); the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn snd_listeners_init \
        --spec tools/native/targeted/r3_B1_snd_listeners_init.py
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2u6_cases as C          # noqa: E402
import r2u6_sound_cases as S    # noqa: E402

TEMPLATE = {'addr': 0x800D6530, 'sym': b'snd_listeners_init', 'ret': 'v'}
FLAGS = 0x801174B4
NUM_HUMANS = 0x8014A108         # s16 in the high half
GAME_MODE = 0x8014A110
PLAYERS = 0x8014A118            # 76 bytes a record, the first byte in the high byte of the first word
OPTIONS = 0x80146114            # music_volume (high byte), sfx_volume, song
AMOUNT = 0x801241AC
ADD = 0x800D63EC
VECS = [0x801141B0, 0x801141B0, 0x801141A4, 0x80114198]


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    for flags in (0, 0x10, 0x7C0000, 8, 0xFFFFFFF7, 0xFFFFFFFF):
        for n in (0, 1, 2, 3, 4):
            for mode in (0, 1, 2, 3):
                for pattern in range(1 << n):
                    for sfx in (0, 7, 10, 0x80, 0xFF):
                        if sfx not in (0, 7) and (pattern not in (0, (1 << n) - 1) or mode not in (0, 2)):
                            continue
                        w = {FLAGS: flags, NUM_HUMANS: (n << 16) & 0xFFFFFFFF, GAME_MODE: mode, OPTIONS: (4 << 24) | (sfx << 16) | (3 << 8)}
                        amount = (2.5, 0.0, -1.0, 4.0)[(n + mode) % 4]
                        w[AMOUNT] = C.fb(amount)
                        kids = []
                        if not flags & 8:
                            for i in range(n):
                                first = (pattern >> i) & 1
                                w[PLAYERS + 76 * i] = (0x40 * first) << 24 | 0x00010203
                                if mode != 2 or not first:
                                    kids.append(D.kid(ADD, VECS, (0x80217E00 + 60 * i) if i != 3 else 0xFFFFFFFF))
                            sfx_s = sfx - 256 if sfx >= 128 else sfx
                            kids.append(S.volq_kid(D, f32(f32(sfx_s) / f32(10.0)), amount, 0, 1))
                        out.append({'args': [], 'words': w, 'kids': kids})
    return out
