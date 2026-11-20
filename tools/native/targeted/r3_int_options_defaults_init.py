"""Seeds for options_defaults_init (0x800DE45C), which no recorded session calls (round 3 integration): the callee log is the one call of
controls_map_apply(1), 41 calls of option_default_get(i) (the option byte i, answered with a chosen value), the two master volume queue calls (the
sound volume and the music volume over ten, as float arguments) and the music fade post of the music mode. The seeds vary the 41 defaults: each
volume, the music mode, the language, the mirror mode on both sides of 0 and 2, the wrong-way and shifter flags, signed values and the extremes.
Entry only (nothing taken from the ROM); the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn options_defaults_init \
        --spec tools/native/targeted/r3_int_options_defaults_init.py
"""
import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2u6_sound_cases as S    # noqa: E402

TEMPLATE = {'addr': 0x800DE45C, 'sym': b'options_defaults_init', 'ret': 'v'}

MAP_APPLY, DEFAULT_GET, VOLQ, FADE = 0x800D7E88, 0x800CCB40, 0x800C9210, 0x800D6E00
F_SFX, F_MUSIC = 0x80124308, 0x8012430C


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def one(D, d, sfx_word, music_word):
    kids = [D.kid(MAP_APPLY, [1], 0)]
    for i in range(41):
        kids.append(D.kid(DEFAULT_GET, [i], d[i] & 0xFFFFFFFF))
    # (f32)volume / 10.0f, each in single precision
    kids.append(S.fkid(D, VOLQ, [('f', fb(f32(f32(d[13]) / f32(10.0)))), ('f', sfx_word), 0, 1]))
    kids.append(S.fkid(D, VOLQ, [('f', fb(f32(f32(d[12]) / f32(10.0)))), ('f', music_word), 1, 0]))
    kids.append(D.kid(FADE, [d[15] & 0xFFFFFFFF], 0))
    return {'args': [], 'words': {F_SFX: sfx_word, F_MUSIC: music_word}, 'kids': kids}


def s8(v):
    v &= 0xFF
    return v - 256 if v >= 128 else v


def seeds(D):
    r = random.Random(0x800DE45C)
    out = []
    base = [0] * 41
    out.append(one(D, base, fb(1.0), fb(1.0)))
    for k in range(120):
        d = [s8(r.choice((0, 1, 2, 3, 5, 9, 10, 127, -1, -128, r.getrandbits(8)))) for _ in range(41)]
        if k % 4 == 0:
            d[28] = (0, 1, 2, 3, -1, 127)[(k // 4) % 6]        # the mirror mode: > 0 and >= 2
        if k % 5 == 0:
            d[12], d[13] = (0, 10, 5, 100, -10)[(k // 5) % 5], (10, 0, 7, -3, 127)[(k // 5) % 5]
        if k % 3 == 0:
            d[15] = (0, 1, 2, 3)[(k // 3) % 4]
        out.append(one(D, d, fb(f32(r.choice((1.0, 0.5, 2.0, 100.0, 0.0, -1.0)))), fb(f32(r.choice((1.0, 0.25, 4.0, 10.0, 0.0))))))
    return out
