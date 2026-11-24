"""Seeds for audio_shutdown (0x800A4C54), which no recorded session calls: the song word at 0x80151A6C (music_80151A6C.current_song) over zero, small, negative and
large values, and the sndIsIdle poll answering 0 for 0 .. 5 calls before a non-zero answer (1, 2, -1, 0x80000000, 0x100). The calls are voices_shutdown, music_stop (song),
sndSilence and the sndIsIdle polls (registry calls: the declared log; pp_spin between two polls). Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800A4C54, 'sym': b'game/audio/audio_shutdown.c', 'ret': 'v', 'sp': 0x8081A000}

SONG = 0x80151A6C
VOICES_SHUTDOWN, MUSIC_STOP, SND_SILENCE, SND_IS_IDLE = 0x800A4B6C, 0x80096238, 0x80020274, 0x800202C4


def seeds(D):
    out = []
    for song in (0, 1, 2, 7, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x1234, 0x10000):
        for zeros in range(6):
            for last in (1, 2, 0xFFFFFFFF, 0x80000000, 0x100):
                if song not in (0, 1, 0x80000000) and zeros not in (0, 1, 3, 5):
                    continue
                kids = [D.kid(VOICES_SHUTDOWN), D.kid(MUSIC_STOP, [song]), D.kid(SND_SILENCE, [], 0)]
                kids += [D.kid(SND_IS_IDLE, [], 0) for _ in range(zeros)] + [D.kid(SND_IS_IDLE, [], last)]
                out.append({'args': [], 'words': {SONG: song}, 'kids': kids})
    return out
