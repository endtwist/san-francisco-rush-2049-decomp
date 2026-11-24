"""Seeds for hwFrq2Pitch (0x80014D30), which no recorded session calls: the frequency argument (0, small, 22050, 32000, 44100, 48000, large and the u32 extremes) against the mixer rate (the word at 0x8004F800: 32000, 44100, 22050, 1, 3, 0, negative, large): the float quotient (rate * 4096) / mixer rate converted to u32.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80014D30, 'sym': b'game/audio/musyx/hwFrq2Pitch.c', 'ret': 'i', 'sp': 0x8081A000}

RATE = 0x8004F800


def seeds(D):
    out = []
    for mixer in (32000, 44100, 22050, 48000, 1, 3, 0, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 1000000):
        for r in (0, 1, 2, 22050, 32000, 44100, 48000, 65535, 65536, 0x7FFFFF, 0x1000000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 123456):
            out.append({'args': [r], 'words': {RATE: mixer}})
    return out
