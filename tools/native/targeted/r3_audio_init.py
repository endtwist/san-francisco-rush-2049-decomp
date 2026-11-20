"""Seeds for audio_init (0x800A5D34): no session calls it directly (the game boots it once through the boot path the sessions do not record). The seeds
state the mode argument (a2 < 1 and a2 >= 1: the flags 0x80000 / 0x10000 and the byte at 0x80151960), the voice arguments, the initialised byte of the
audio state (first call: the queue, the two threads, the three audio resources; already initialised: silence, wait for idle with one and two polls, four
group pops, quit, snd_reinit), a first call during which the initialised byte becomes set (the callee race_load_slots_reset declares that change: the
shut-down branch after the start-up one), the three resource slots the requests return (the data words stored at 0x80152464, 0x801526D8, 0x80152690) and
the sample group rows of the song table. Entry only; the reference records the result (seed_cases.py)."""
import dcc_lib as D

TEMPLATE = {'addr': 0x800A5D34, 'sym': b'audio_init', 'ret': 'v', 'sp': 0x8081A000}
AUDIO = 0x8011EAA4
SLOTS = 0x80156D38
SONGS = 0x8011F070
QUEUE, DMA_T, AUD_T = 0x80152750, 0x80035260, 0x800350B0


def seeds(_):
    out = []

    def one(a0, a1, a2, initialized, slots=(10, 11, 12), polls=1, set_during_start=False, pattern=0):
        words = {AUDIO: (initialized & 0xFF) << 24}
        for k, s in enumerate(slots):
            words[SLOTS + 20 * s + 12] = 0x80300000 + 0x1000 * k + pattern
        for r in range(12, 16):
            words[SONGS + 4 * r] = (0x7000 + r + pattern) & 0xFFFF
        for a, v in ((0x80152464, 0x11110000 + pattern), (0x80152690, 0x22220000), (0x801526D8, 0x33330000)):
            words[a] = v
        kids = []
        if not initialized:
            kids += [D.kid(0x80006A00, [QUEUE, QUEUE + 0x1C, 1]),
                     D.kid(0x80006F30, [DMA_T, 3, 0x8008AC74, 0, 0x80033EA0, 10]),
                     D.kid(0x80007080, [DMA_T]),
                     D.kid(0x80006F30, [AUD_T, 9, 0x8008AA40, 0, 0x8002F660, 9]),
                     D.kid(0x80007080, [AUD_T]),
                     D.kid(0x800A5BB8, [], 0, [(AUDIO, 0x01000000)] if set_during_start else [])]
            for k in range(3):
                kids += [D.kid(0x80097798, [6 + k, 0, 0, 0, 0], slots[k]), D.kid(0x8009638C, [slots[k]]), D.kid(0x80096288, [slots[k], 0, 0])]
            kids.append(D.kid(0x80020598, [0x8011EAAC]))
        shut = initialized or set_during_start
        flags = 0x80000 if a2 < 1 else 0x10000
        if shut:
            kids += [D.kid(0x80020274, [])]
            for i in range(polls):
                kids.append(D.kid(0x800202C4, [], 1 if i == polls - 1 else 0))
            kids += [D.kid(0x800154A4, []) for _ in range(4)]
            kids += [D.kid(0x800109C0, []), D.kid(0x800108E0, [0x5622, a0 & 0xFF, a2 & 0xFF, a1 & 0xFF, 0, flags])]
        else:
            kids.append(D.kid(0x80010840, [0x5622, a0 & 0xFF, a2 & 0xFF, a1 & 0xFF, 0, flags]))
        groups, records, resources = words[0x80152464], words[0x80152690], words[0x801526D8]
        if not initialized:        # the start-up branch stores the data words of the three resource slots
            groups, resources, records = (words[SLOTS + 20 * slots[k] + 12] for k in range(3))
        for r in range(12, 16):
            kids.append(D.kid(0x8001536C, [groups, (0x7000 + r + pattern) & 0xFFFF, 0x39B40 if not initialized else 0, records, resources]))
        kids += [D.kid(0x8002043C, [0x7F, 0, 0xFF]), D.kid(0x80020494, [0x7F, 0, 1, 1]), D.kid(0x800A4CB8, [a1])]
        return {'args': [a0, a1, a2], 'words': words, 'kids': kids}

    for a2 in (-1, 0, 1, 2):
        out.append(one(8, 8, a2, 0))
        out.append(one(12, 20, a2, 0, set_during_start=True, polls=2, pattern=5))
        out.append(one(16, 24, a2, 1, polls=1))
        out.append(one(5, 3, a2, 1, polls=3, pattern=9))
    out.append(one(0xFFFFFF21, 0x1FF, 0, 1))
    return out
