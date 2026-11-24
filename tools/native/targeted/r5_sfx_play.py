"""Seeds for sfx_play (0x800B61A8), which no recorded session calls: the sfx_enable byte (the top byte of the word at 0x8010FFC0) at 0, 1, 0x80, 0xFF and with only
its lower bytes set, the sound id at -1 and at values inside the 228-entry looped-flag table of snd_play (0, 1, 2, 37, 100, 226, 227; an id of 228 or more is a fault by design: the table has 228 entries), the other three arguments over small, large and negative values.
The one call is snd_play (registry call, declared with the handle it returns: positive, zero, -1). Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800B61A8, 'sym': b'game/audio/sfx_play.c', 'ret': 'i', 'sp': 0x8081A000}

ENABLE = 0x8010FFC0
SND_PLAY = 0x80092360


def seeds(D):
    out = []
    n = 0
    for en in (0x00000000, 0x01000000, 0x80000000, 0xFF000000, 0x00FFFFFF, 0x00010000, 0x7F000000, 0x01FFFFFF):
        for sid in (-1, 0, 1, 2, 37, 100, 226, 227):
            for a1, a2, a3 in ((0, 0, 0), (1, 1, 1), (-1, 5, 255), (0x7FFFFFFF, -0x80000000, 128), (100, 0x10000, 7)):
                words = {ENABLE: en}
                kids = []
                if (en >> 24) != 0 and (sid & 0xFFFFFFFF) != 0xFFFFFFFF:
                    n += 1
                    kids.append(D.kid(SND_PLAY, [sid, a1, a2, a3], (0, 3, -1, 0x7FFFFFFF)[n % 4]))
                out.append({'args': [sid, a1, a2, a3], 'words': words, 'kids': kids})
    return out
