"""Seeds for audio_options_setup (0x800D71D0): the one recorded call has no debug flag set (the two-element blit branch); the full screen branch
(debug_flags & 0x7C03FFFE), the scene node creation for records without a node, the halves of the node words of records 8, 9 and 11, and the
selected-row sound start are never reached by the sessions. Entry only (made up from the C, no ROM data); the callee log is what the function
is expected to call, in order; the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn audio_options_setup \
        --spec tools/native/targeted/r3_B1_audio_options_setup.py

The layout: twelve 64-byte records from 0x801102B4 (+0 the index of the resource name, +4 the scene node word, +12 a 3x3 matrix), the name table
0x80110290, the selected row 0x80110638, the options bytes 0x80146114 (music volume) / 0x80146116 (song), the language byte 0x80140BDC.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2u6_cases as C          # noqa: E402
import r2u6_sound_cases as S    # noqa: E402

TEMPLATE = {'addr': 0x800D71D0, 'sym': b'audio_options_setup', 'ret': 'v'}
MASK = 0x7C03FFFE
FLAGS = 0x801174B4
ROWS = 0x801102B4
NAMES = 0x80110290
KEEP = 0x80110660
SELECTED = 0x80110638
OPTIONS = 0x80146114
LANG = 0x80140BDC
FLOATS = {0x801241C0: 0.5, 0x801241C4: 12.0, 0x801241C8: -3.0, 0x801241CC: 5.5, 0x801241D0: 2.25}
IDENT = 0x8011418C
LOCK, QUEUE = 0x80142728, 0x801427A8
RECV, SEND, ALLOC = 0x80007270, 0x800075E0, 0x80091B00
LAYOUT, QUADS, MEMCPY = 0x800D6E7C, 0x800B8374, 0x80007C68
FIND_NAME, NODE_CREATE, TEX_SET, FIND_TEX = 0x80092E2C, 0x8008E26C, 0x8008D870, 0x800B24EC
TILT, SCALE, RESET_ALL, MULTIBLIT, INPUT_CLEAR = 0x800B5898, 0x8008B32C, 0x800B82C8, 0x800B37E8, 0x800B6138
SYNC, MUSIC = 0x800C9194, 0x800D6160
OUT = 0x80819FE8                  # the frame slot of the unconverted port (24-byte frame, offset 0)
POOL = 0x80142DD8
MAT_ADDR = lambda k: ROWS + 64 * k + 12


def s32(v):
    return v & 0xFFFFFFFF


def build(D, gflags, created, lang, idx, ids, other, sel, song, vol, msg_slot):
    """created: bitmask of the records whose node word is -1; other[k]: the node word of a record that has one"""
    w = {FLAGS: gflags, KEEP: 0x0000FF40, SELECTED: sel, LANG: lang << 24, OPTIONS: ((vol & 0xFF) << 24) | (3 << 16) | ((song & 0xFF) << 8)}
    for a, f in FLOATS.items():
        w[a] = C.fb(f)
    langm1 = s32(((lang - 1) & 0xFF) if (lang - 1) & 0x80 == 0 else (lang - 1) | ~0xFF)
    nodes = {}
    for k in range(12):
        w[ROWS + 64 * k] = idx[k]
        w[ROWS + 64 * k + 4] = 0xFFFFFFFF if created >> k & 1 else other[k]
        w[NAMES + 4 * idx[k]] = 0x80123000 + 16 * idx[k]
        nodes[k] = w[ROWS + 64 * k + 4]
    kids = [D.kid(LAYOUT, [], 0)]
    if gflags & MASK:
        kids.append(D.kid(QUADS, [0], 0))
        for k in range(12):
            if created >> k & 1:
                flags = 270336 if idx[k] in (0, 1, 2) else 0
                kids.append(D.kid(MEMCPY, [MAT_ADDR(k), IDENT, 36], MAT_ADDR(k)))
                kids.append(D.kid(FIND_NAME, [0x80123000 + 16 * idx[k], 0, langm1, 1], 0x80124000 + k))
                kids.append(D.kid(NODE_CREATE, [0x80124000 + k, MAT_ADDR(k), 0xFFFFFFFF, flags], ids[k]))
                nodes[k] = ids[k]

        def half(k):
            lo = nodes[k] & 0xFFFF
            return s32(lo - 0x10000 if lo & 0x8000 else lo)

        ang = C.fb(FLOATS[0x801241C0])
        kids.append(D.kid(FIND_TEX, [0x8011F6F0, OUT, 0, langm1, 1], 0x80125000))
        kids.append(D.kid(TEX_SET, [half(8), 0x80125000, 0xFFFFFFFF], 0))
        kids.append(D.kid(FIND_TEX, [0x8011F6F8, OUT, 0, langm1, 1], 0x80125008))
        kids.append(D.kid(TEX_SET, [half(9), 0x80125008, 0xFFFFFFFF], 0))
        kids.append(D.kid(MEMCPY, [MAT_ADDR(9), IDENT, 36], MAT_ADDR(9)))
        kids.append(S.fkid(D, TILT, [('f', ang), MAT_ADDR(9)]))
        kids.append(S.fkid(D, SCALE, [MAT_ADDR(9), MAT_ADDR(9), ('f', C.fb(0.5))]))
        kids.append(D.kid(MEMCPY, [MAT_ADDR(10), IDENT, 36], MAT_ADDR(10)))
        kids.append(S.fkid(D, TILT, [('f', ang), MAT_ADDR(10)]))
        kids.append(D.kid(FIND_TEX, [0x8011F6FC, OUT, 0, langm1, 1], 0x80125010))
        kids.append(D.kid(TEX_SET, [half(11), 0x80125010, 0xFFFFFFFF], 0))
        kids.append(D.kid(MEMCPY, [MAT_ADDR(11), IDENT, 36], MAT_ADDR(11)))
        kids.append(S.fkid(D, TILT, [('f', ang), MAT_ADDR(11)]))
        kids.append(D.kid(RESET_ALL, [], 0))
        kids.append(D.kid(MULTIBLIT, [0, 0, 0x801105C0, 1], 0x42))
    else:
        kids.append(D.kid(MULTIBLIT, [0, 0, 0x801105E4, 2], 0x43))
    kids.append(D.kid(INPUT_CLEAR, [], 0))
    if sel in (1, 2):
        slot = POOL + 24 * msg_slot
        w[slot] = 0x00000000
        sg = song - 256 if song >= 128 else song
        vs = vol - 256 if vol >= 128 else vol
        kids.append(D.kid(RECV, [LOCK, 0, 1], 0))
        kids.append(D.kid(ALLOC, [], slot, [(slot, 0xFFFF0001)]))
        kids.append(D.kid(SEND, [LOCK, 0, 0], 0))
        kids.append(D.kid(SEND, [QUEUE, slot, 0], 0))
        kids.append(S.volq_kid(D, struct.unpack('<f', struct.pack('<f', struct.unpack('<f', struct.pack('<f', float(vs)))[0] / 10.0))[0],
                               FLOATS[0x801241D0], 1, 0))
        if sg < 12:
            kids.append(D.kid(SYNC, [sg, 1], 0))
        elif sg == 12:
            kids.append(D.kid(SYNC, [6, 1], 0) if gflags & MASK else D.kid(MUSIC, [0], 0))
    return {'args': [], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    ids_a = [5 + 37 * k for k in range(12)]
    ids_b = [0, 599, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
    idx_a = [k % 9 for k in range(12)]
    idx_b = [(k + 1) % 9 for k in range(12)]
    other_a = [0x10 + k for k in range(12)]
    other_b = [0x0000FFFF, 0xFFFF0000, 0x00010000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFE, 0x0000FFFF, 0xFFFF0000, 0xFFFE0000, 0x0000FFFE, 0xFFFFFFF0, 0x0001FFFF]
    patterns = [0xFFF, 0x000, 0x555, 0xAAA, 0xF00, 0x0F0, 0x00F, 0x100, 0x200, 0x400, 0x800, 0xE00, 0x7FF, 0xFFE, 0x001, 0x080, 0x040]
    n = 0
    for pat in patterns:
        for lang in (0, 2):
            for sel in (0, 1, 2, 3):
                for variant in (0, 1):
                    ids = ids_b if variant else ids_a
                    idx = idx_b if variant else idx_a
                    other = other_b if variant else other_a
                    song = (0, 5, 11, 12, 13, 0xFF)[(n + variant) % 6]
                    vol = (0, 5, 10, 0xFD)[n % 4]
                    for gflags in (MASK, 2, 0x10000):
                        out.append(build(D, gflags, pat, lang, idx, ids, other, sel, song, vol, n % 5))
                    n += 1
    # no debug flag: the two-element blit, with every song value
    for sel in (0, 1, 2, 3):
        for song in (0, 11, 12, 13, 0xFF, 0x80):
            for gflags in (0, 1, 0x80000000, 0xFFFFFFFF, 0x7C03FFFF & ~MASK):
                out.append(build(D, gflags, 0, 1, idx_a, ids_a, other_a, sel, song, 7, 2))
    return out
