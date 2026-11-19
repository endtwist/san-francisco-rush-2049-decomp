"""Seeds for the callers of snd_master_volume_queue / sync_entry_register of round 2 task U6: speed_mode0_wrapper (0x800C92DC),
sfx_flag_set_effects_volume (0x800FB234), music_start_selected (0x800D6160). No session calls them. Entry only: the callee log is
what the function is expected to call (floats computed in single precision), the reference records the result (seed_cases.py)."""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2u6_cases as C  # noqa: E402

KIND_F = 102
VOLQ = 0x800C9210
SYNC = 0x800C9194
FLAG_WORD = 0x8010FFC0
OPT_WORD = 0x80146114           # music_volume (high byte), sfx_volume, song
AMOUNT = 0x801247EC
SEED_WORD = 0x8011735C
TRACK_WORD = 0x8014978C
TABLE = 0x8010FFD4
UNK_801241A8 = 0x801241A8


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def fkid(D, addr, args, ret=0):
    """a callee call whose arguments are ints or ('f', bits)"""
    k = D.kid(addr, [], ret)
    k['args'] = [((KIND_F, a[1]) if isinstance(a, tuple) else (D.KIND_I, a & 0xFFFFFFFF)) for a in args]
    return k


def volq_kid(D, blend, amount, first, second):
    return fkid(D, VOLQ, [('f', C.fb(blend)), ('f', C.fb(amount)), first, second])


def speed_wrapper(D):
    return [{'args': [('f', C.fb(b)), ('f', C.fb(a))], 'words': {}, 'kids': [volq_kid(D, b, a, 1, 0)]}
            for b, a in ((0.0, 3.0), (0.75, 0.5), (-1.0, -2.0), (1.5, 9.0), (0.1, 0.0))]


def sfx_flag(D):
    out = []
    for flag in (0, 1, -1, 2, 256):
        for sfx in (0, 3, 10, 7):
            amount = (2.5, 0.0, -1.0)[sfx % 3]
            blend = 0.0 if (flag & 0xFFFFFFFF) else f32(f32(sfx) / f32(10.0))
            out.append({'args': [flag], 'words': {FLAG_WORD: 0x7F000000, OPT_WORD: (5 << 24) | (sfx << 16) | (4 << 8), AMOUNT: C.fb(amount)},
                        'kids': [volq_kid(D, blend, amount, 0, 1)]})
    return out


def music_selected(D):
    out = []
    for level in (0, 1, 10, 6):
        for song in (12, 5, 0, 11, 13, -1):
            for mode in (0, 1):
                for track, entry in ((0, 3), (2, -1), (4, -1)):
                    seed0 = 12345 + 977 * (track + 1) + level
                    words = {OPT_WORD: ((level & 0xFF) << 24) | (4 << 16) | ((song & 0xFF) << 8), TRACK_WORD: track << 24,
                             TABLE + 4 * track: entry & 0xFFFFFFFF, SEED_WORD: seed0, UNK_801241A8: C.fb(2.5)}
                    kids = []
                    if level:
                        sel = entry
                        s = seed0
                        if sel == -1:
                            while True:
                                s = (s * 1103515245 + 12345) & 0xFFFFFFFF
                                hi = ((s if s < 2 ** 31 else s - 2 ** 32) >> 16) & 32767
                                sel = int(f32(f32(f32(hi) * f32(12.0)) / f32(32768.0)))
                                if sel != 5:
                                    break
                        amount = 1.0 if mode else 2.5
                        kids.append(volq_kid(D, f32(f32(level) / f32(10.0)), amount, 1, 0))
                        if song == 12:
                            kids.append(D.kid(SYNC, [sel, 1], 0))
                        elif song < 12:
                            kids.append(D.kid(SYNC, [song, 1], 0))
                    out.append({'args': [mode], 'words': words, 'kids': kids})
    return out
