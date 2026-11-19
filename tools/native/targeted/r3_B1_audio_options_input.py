"""Seeds for audio_options_input (0x800D7634): the recorded calls press no button, so every button branch (confirm, the sound start on row 2, the
row moves with their wraps, the volume, song and music mode changes with theirs), the screen build when the open byte is 0, the controller flag of
the title modes and both exits are never reached by the sessions. Entry only (made up from the C, no ROM data); the callee log is what the
function is expected to call, in order, worked out by `log()` below from the words it reads; the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn audio_options_input \
        --spec tools/native/targeted/r3_B1_audio_options_input.py

The layout: the flags 0x801174B4, the player index 0x8015698C and the pad words 0x80156998 (per player) / 0x8015694C (any_edge), the screen
state 0x8011062C (open, high byte) / 0x80110638 (row) / 0x8011063C (leave) / 0x80110640 (song) / 0x80110644 / 0x8011064C (controller flag),
the options word 0x80146114 (music volume, sound volume, song, music mode: one byte each), the abort byte 0x80157244, the pad records
0x80156CF0 (16 bytes, the first byte `connected`), the volume amounts 0x801241D4 .. 0x801241E4.
"""
import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2u6_cases as C          # noqa: E402
import r2u6_sound_cases as S    # noqa: E402

TEMPLATE = {'addr': 0x800D7634, 'sym': b'audio_options_input', 'ret': 'v'}
FLAGS, IDX, PADS, ANYEDGE = 0x801174B4, 0x8015698C, 0x80156998, 0x8015694C
OPEN, ROW, LEAVE, SONG, CUR, CTRL = 0x8011062C, 0x80110638, 0x8011063C, 0x80110640, 0x80110644, 0x8011064C
OPTS, ABORT, PADREC = 0x80146114, 0x80157244, 0x80156CF0
AMT = {'play': 0x801241D4, 'ud': 0x801241D8, 'sfx': 0x801241DC, 'mus': 0x801241E0, 'song': 0x801241E4}
AMTVAL = {'play': 1.5, 'ud': 0.25, 'sfx': 3.0, 'mus': 0.0, 'song': 7.5}
LOCK, QUEUE = 0x80142728, 0x801427A8
RECV, SEND, ALLOC = 0x80007270, 0x800075E0, 0x80091B00
POOL = 0x80142DD8
SETUP, PLAY, UPDOWN, LEFTRIGHT, FADE, ANIM = 0x800D71D0, 0x800B5FC4, 0x800B5F4C, 0x800B5F88, 0x800D6E00, 0x800D6914
TITLEBOX, EXIT, PAUSE, VOLQ, SYNC, MUSIC = 0x800D67C0, 0x800D6698, 0x800B4FB0, 0x800C9210, 0x800C9194, 0x800D6160
DEBUG_MASK, TITLE_MASK = 0x7C03FFFE, 0x7C0000


def s8(v):
    v &= 0xFF
    return v - 256 if v & 0x80 else v


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def build(D, gflags, idx, padv, anyedge, open_, row, leave, song, cur, ctrl, music, sfx, osong, mode, abort, connected, slot):
    w = {FLAGS: gflags, IDX: idx, ANYEDGE: anyedge, OPEN: (open_ & 0xFF) << 24, ROW: row & 0xFFFFFFFF, LEAVE: leave, SONG: song & 0xFFFFFFFF,
         CUR: cur, CTRL: (ctrl & 0xFF) << 24, OPTS: ((music & 0xFF) << 24) | ((sfx & 0xFF) << 16) | ((osong & 0xFF) << 8) | (mode & 0xFF),
         ABORT: (abort & 0xFF) << 24}
    for k in range(4):
        w[PADS + 4 * k] = padv if k == idx else (padv ^ 0x5555)
        w[PADREC + 16 * k] = (connected & 0xFF) << 24 if k == idx else 0x01000000
    for k, a in AMT.items():
        w[a] = C.fb(AMTVAL[k])
    pad = (anyedge if gflags & DEBUG_MASK else padv) & 0xFFFFFFFF
    kids = []
    st = {'row': row, 'leave': leave, 'song': song, 'music': s8(music), 'sfx': s8(sfx), 'mode': s8(mode), 'ctrl': s8(ctrl)}
    slotaddr = POOL + 24 * slot

    def post():
        kids.extend([D.kid(RECV, [LOCK, 0, 1], 0), D.kid(ALLOC, [], slotaddr, [(slotaddr, 0xFFFF0001)]), D.kid(SEND, [LOCK, 0, 0], 0),
                     D.kid(SEND, [QUEUE, slotaddr, 0], 0)])

    def volq(blend_src, amt, first, second):
        kids.append(S.volq_kid(D, f32(f32(blend_src) / f32(10.0)), AMTVAL[amt], first, second))

    def start_song():
        sg = st['song'] - (1 << 32) if st['song'] & 0x80000000 else st['song']
        if sg < 12:
            kids.append(D.kid(SYNC, [sg, 1], 0))
        elif sg == 12:
            kids.append(D.kid(SYNC, [6, 1], 0) if gflags & DEBUG_MASK else D.kid(MUSIC, [0], 0))

    if open_ & 0xFF == 0:
        kids.append(D.kid(SETUP, [], 0))
    if pad & 5:
        kids.append(D.kid(PLAY, [pad], 0))
        st['leave'] = 2
    elif pad & 2:
        if st['row'] == 2:
            post()
            volq(st['music'], 'play', 1, 0)
            start_song()
    elif pad & 3072:
        step = -1 if pad & 1024 else 1
        kids.append(D.kid(UPDOWN, [pad], 0))
        r = st['row'] + step
        st['row'] = r
        if r >= 4:
            st['row'] = r = 0
        elif r < 0:
            st['row'] = r = 3
        if r in (1, 2):
            volq(st['music'], 'ud', 1, 0)
            start_song()
    elif pad & 12288:
        step = -1 if pad & 4096 else 1
        kids.append(D.kid(LEFTRIGHT, [pad], 0))
        if st['row'] == 0:
            st['sfx'] = s8(st['sfx'] + step)
            if st['sfx'] >= 11:
                st['sfx'] = 0
            elif st['sfx'] < 0:
                st['sfx'] = 10
            volq(st['sfx'], 'sfx', 0, 1)
        elif st['row'] == 1:
            st['music'] = s8(st['music'] + step)
            if st['music'] >= 11:
                st['music'] = 0
            elif st['music'] < 0:
                st['music'] = 10
            volq(st['music'], 'mus', 1, 0)
        elif st['row'] == 2:
            post()
            sg = st['song'] - (1 << 32) if st['song'] & 0x80000000 else st['song']
            sg += step
            if sg >= 14:
                sg = 0
            elif sg < 0:
                sg = 13
            st['song'] = sg & 0xFFFFFFFF
            volq(st['music'], 'song', 1, 0)
            start_song()
        elif st['row'] == 3:
            st['mode'] = 1 if st['mode'] == 0 else 0
            kids.append(D.kid(FADE, [st['mode']], 0))
    kids.append(D.kid(ANIM, [], 0))
    if gflags & TITLE_MASK:
        now = 1 if (connected & 0xFF) == 0 else 0
        if now != st['ctrl']:
            kids.append(D.kid(TITLEBOX, [], 0))
    if s8(abort) != 0:
        kids.append(D.kid(EXIT, [], 0))
        if not gflags & DEBUG_MASK:
            kids.append(D.kid(PAUSE, [1], 0))
    elif st['leave'] != 0:
        kids.append(D.kid(EXIT, [], 0))
        if not gflags & DEBUG_MASK:
            kids.append(D.kid(PAUSE, [1], 0))
    return {'args': [], 'words': w, 'kids': kids}


def seeds(D):
    rnd = random.Random(2049)
    out = []
    pads = [0, 1, 4, 5, 2, 3, 6, 0x400, 0x800, 0xC00, 0x1000, 0x2000, 0x3000, 0x400 | 2, 0x1000 | 0x800, 0x2000 | 0x400, 0x4000, 0x8000, 0x10000,
            0x2000 | 1, 0x1000 | 4, 0x2 | 0x1000]
    flagsets = [0, 1, 2, 0x10000, TITLE_MASK, DEBUG_MASK, 0x400000, 0x4, 0x80000000, 0x40000, 0x7C0000 | 8]
    songs = [0, 5, 11, 12, 13, 0xFFFFFFFF, 14, 6]
    vols = [0, 1, 5, 9, 10, 11, 0xFF, 0x80, 0xFE]
    n = 0
    for padv in pads:
        for row in (0, 1, 2, 3, 4, -1, 0xFFFFFFFF & 7):
            for gflags in flagsets:
                for rep in range(2):
                    out.append(build(D, gflags, rnd.randrange(4), padv, padv if rep else rnd.choice(pads), rnd.choice((0, 1, 1, 1)), row,
                                     rnd.choice((0, 0, 1, 2)), rnd.choice(songs), rnd.choice(songs), rnd.choice((0, 1, 2)), rnd.choice(vols),
                                     rnd.choice(vols), rnd.randrange(14), rnd.choice((0, 1, 1, 0xFF)), rnd.choice((0, 0, 0, 1, 0xFF)),
                                     rnd.choice((0, 1, 2)), rnd.randrange(5)))
                    n += 1
    # the wraps: row move at both ends, volumes at both ends, song at both ends, music mode both ways
    for gflags in (0, DEBUG_MASK):
        for padv, row, key in ((0x400, 0, 'row'), (0x800, 3, 'row'), (0x400, 1, 'row'), (0x800, 1, 'row'), (0x400, 2, 'row'), (0x800, 2, 'row')):
            for song in (0, 11, 12, 13):
                out.append(build(D, gflags, 1, padv, padv, 1, row, 0, song, song, 0, 7, 7, 3, 0, 0, 1, 0))
        for padv in (0x1000, 0x2000):
            for sfx in (0, 9, 10, 11, 0xFF):
                out.append(build(D, gflags, 0, padv, padv, 1, 0, 0, 3, 3, 0, 7, sfx, 3, 0, 0, 1, 1))
            for music in (0, 9, 10, 11, 0xFF):
                out.append(build(D, gflags, 0, padv, padv, 1, 1, 0, 3, 3, 0, music, 7, 3, 0, 0, 1, 1))
            for song in (0, 1, 12, 13, 11):
                out.append(build(D, gflags, 0, padv, padv, 1, 2, 0, song, song, 0, 7, 7, 3, 0, 0, 1, 2))
            for mode in (0, 1):
                out.append(build(D, gflags, 0, padv, padv, 1, 3, 0, 3, 3, 0, 7, 7, 3, mode, 0, 1, 2))
    return out
