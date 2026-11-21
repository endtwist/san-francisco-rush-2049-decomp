"""Seeds for audio_options_slide_draw (0x800FEE04), the race-settings summary panel. The sessions call it with one slide-in state; the branches that
depend on the angle of a row (hidden between two limits, faded between two others, the colour threshold), the song row (12, 13 and the table), the
upper-casing of the value text (a character range test: 0x60, 0x61, 0x7A, 0x7B) and both volume formats are only reached here. Entry only: the row angles, the
language table pointers, the option bytes; the callee log is what the original makes (the text callees write the value text into the frame buffer, whose bytes the
original upper-cases before it draws). The reference records the result (seed_cases.py)."""
import struct

SP = 2155980144
FP = (SP - 0xF0) & ~7
OUT = FP + 0xB8
BUF = FP + 0xBC
LOCK = 0x801461D0
RECV, SEND, FONT, SPRINTF, WIDTH, DRAW, STRCPY, POS = 0x80007270, 0x800075E0, 0x800B4200, 0x800B4360, 0x800B3FA4, 0x800B71D4, 0x800BE6A4, 0x800A6244
DEPTH, COLOR, FADE = 0x800B65B4, 0x800B74A0, 0x800ED66C
VIEW0 = 0x80150B70
ROW0 = 0x801102B4
TITLE_POS = 0x801105A4
STRS_PTR, HDR_PTR, STRINGS_PTR = 0x8017A4E4, 0x8017A4EC, 0x8017A4F0
STRS, HDR, STRINGS = 0x8019D504, 0x8019D8BC, 0x8019D934
SONG, SFX, MUSIC, MODE = 0x80110640, 0x80146115, 0x80146114, 0x80146117
ARR = 0x80110030                 # the song name table
F0, FM1, F128 = ('f', 0), ('f', 0xBF800000), ('f', 0x43000000)
# the limits and the threshold (ROM words, held by dc-const)
L28, L26, L24, L22, THR = 0x4032B8C2, 0x3EB2B8C2, 0x401C61AA, 0x3F32B8C2, 0x3FC90FDB
# the language tables of the seeds
H_LABEL, H_SONG13, H_MODE = 0, 8, 16          # header +0x4E, +0x20, +0x50
LABEL = [0x8019E000 + 0x40 * i for i in range(4)]
TITLE = 0x8019E100
SONG12 = 0x8019E140
SONG13 = 0x8019E300
MODE_STR = [0x8019E400 + 0x40 * m for m in range(4)]
SONG_STR = [0x8019E500 + 0x40 * m for m in range(12)]
TEXTS = ['a`zA{@[Zz09', 'zzzz{{{{````aaaa', 'MiXeD cAsE 123 abc', '']


def f(bits):
    return struct.unpack('>f', struct.pack('>I', bits))[0]


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s8w(v):
    v &= 0xFF
    return (v - 256 if v & 0x80 else v) & 0xFFFFFFFF


def setb(words, addr, v):
    wa = addr & ~3
    sh = 24 - 8 * (addr & 3)
    words[wa] = (words.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)


def seth(words, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)


def text_words(s):
    """the words a text callee leaves in the buffer for the string s: NUL terminated, the rest of the last word zero"""
    b = s.encode() + b'\0'
    b += b'\0' * ((-len(b)) % 4)
    return [struct.unpack('>I', b[i:i + 4])[0] for i in range(0, len(b), 4)]


_INS = []


def ins(D):
    """the words the draw of each value text reads (inject_in.py): the upper-cased text in the buffer"""
    seeds(D)
    return list(_INS)


def seeds(D):
    out = []
    del _INS[:]

    def one(angs, song, sfx, music, mode, texts, wtitle, xy):
        words = {STRS_PTR: STRS, HDR_PTR: HDR, STRINGS_PTR: STRINGS, SONG: song}
        for i, a in enumerate(angs):
            words[ROW0 + 0x40 * i + 8] = a
        words.update({0x80124828: L28, 0x8012482C: L26, 0x80124830: L24, 0x80124834: L22, 0x80124838: THR})
        setb(words, SFX, sfx)
        setb(words, MUSIC, music)
        setb(words, MODE, mode)
        seth(words, HDR + 0x4E, H_LABEL)
        seth(words, HDR + 0x20, H_SONG13)
        seth(words, HDR + 0x50, H_MODE)
        for i in range(4):
            words[STRINGS + 4 * (H_LABEL + i)] = LABEL[i]
        words[STRS + 0xD0] = TITLE
        words[STRS + 0x88] = SONG12
        words[STRINGS + 4 * H_SONG13] = SONG13
        for m in range(4):
            words[STRINGS + 4 * (H_MODE + m)] = MODE_STR[m]
        for m in range(12):
            words[ARR + 4 * m] = SONG_STR[m]
        kids = [D.kid(DEPTH, [F0]), D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [0xD]), D.kid(SEND, [LOCK, 0, 0]), D.kid(COLOR, [1])]
        x, y = xy[0]
        kids.append(D.kid(POS, [0, TITLE_POS, VIEW0, 0, OUT], 0, [(OUT, (x & 0xFFFF) << 16 | (y & 0xFFFF))]))
        kids.append(D.kid(WIDTH, [TITLE, 0xFFFFFFFF], wtitle))
        kids.append(D.kid(DRAW, [s16(x - (wtitle >> 1)) & 0xFFFFFFFF, s16(y) & 0xFFFFFFFF, TITLE]))
        kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [0xB]), D.kid(SEND, [LOCK, 0, 0])]
        frame = bytearray(52)            # the original's buffer: it keeps what earlier rows left in it
        seed_ins = {}
        for i in range(4):
            v = f(angs[i])
            if f(L22) < v < f(L24):
                continue
            kids.append(D.kid(FADE, [F128 if f(L26) < v < f(L28) else FM1]))
            kids.append(D.kid(COLOR, [1 if v < f(THR) else 0x16]))
            x, y = xy[1 + 2 * i]
            kids.append(D.kid(POS, [0, ROW0 + 0x40 * i + 0x30, VIEW0, 0, OUT], 0, [(OUT, (x & 0xFFFF) << 16 | (y & 0xFFFF))]))
            kids.append(D.kid(DRAW, [s16(x - 0x37) & 0xFFFFFFFF, s16(y) & 0xFFFFFFFF, LABEL[i]]))
            chg = [(BUF + 4 * j, w) for j, w in enumerate(text_words(texts[i]))]
            if i == 0:
                kids.append(D.kid(SPRINTF, [BUF, 0x8011F6E0, s8w(sfx)], 0, chg))
            elif i == 1:
                kids.append(D.kid(SPRINTF, [BUF, 0x8011F6E4, s8w(music)], 0, chg))
            elif i == 2:
                src = SONG12 if song == 12 else SONG13 if song == 13 else SONG_STR[song]
                kids.append(D.kid(STRCPY, [BUF, src], BUF, chg))
            else:
                kids.append(D.kid(STRCPY, [BUF, MODE_STR[mode]], BUF, chg))
            x2, y2 = xy[2 + 2 * i]
            kids.append(D.kid(POS, [0, ROW0 + 0x40 * (i + 4) + 0x30, VIEW0, 0, OUT], 0, [(OUT, (x2 & 0xFFFF) << 16 | (y2 & 0xFFFF))]))
            for j, w in enumerate(text_words(texts[i])):
                frame[4 * j:4 * j + 4] = struct.pack('>I', w)
            for j in range(len(frame)):          # the upper-casing of the original, in place up to the first NUL
                if frame[j] == 0:
                    break
                if 0x61 <= frame[j] < 0x7B:
                    frame[j] ^= 0x20
            nw = (frame.index(0) + 4) // 4
            ins = [(BUF + 4 * j, struct.unpack('>I', bytes(frame[4 * j:4 * j + 4]))[0]) for j in range(nw)]
            seed_ins[len(kids)] = ins
            kids.append(D.kid(DRAW, [s16(x2 - 0x23) & 0xFFFFFFFF, s16(y2) & 0xFFFFFFFF, BUF]))
        kids += [D.kid(FADE, [FM1]), D.kid(DEPTH, [FM1])]
        out.append({'args': [], 'words': words, 'kids': kids})
        _INS.append(seed_ins)

    pi = 0x40490FDB
    ang_sets = [[pi, 0, 0, 0], [0, 0, 0, 0], [L22, L24, L26, L28], [L28, L26, L22, L24], [THR, THR + 1, THR - 1, 0x3FC90FDA],
                [0x3F32B8C3, 0x401C61A9, 0x3EB2B8C3, 0x4032B8C1], [0x3F32B8C2, 0x401C61AA, 0x3EB2B8C2, 0x4032B8C2],
                [0x3F32B8C1, 0x401C61AB, 0x3EB2B8C1, 0x4032B8C3]]
    xy = [(160 + 7 * k, 50 + 11 * k) for k in range(9)]
    for n, angs in enumerate(ang_sets):
        one(angs, n, 5 + n, 7, n % 4, TEXTS, 30 + n, xy)
    one([0, 0, 0, 0], 12, -1, -128, 3, TEXTS, 31, [(-300, 20)] + [(0x7FFF, -5)] * 8)
    one([0, 0, 0, 0], 13, 127, 0, 0, TEXTS[::-1], 0xFFFFFFFF, xy)
    for song in (0, 11):
        one([0, 0, 0, 0], song, 0, 0, 1, TEXTS, 0, xy)
    return out
