"""Seeds for audio_options_draw (0x800FF298): the sessions call it only while the slide panel is up (audio_options.rows_built == 1: one call of audio_options_slide_draw).
The entry is rows_built (1 and others), the pad-config mode (bit 0x7C0000 of the game state and audio_options.controller_flag), the selected row, the song (0 .. 13), the
music mode, the two volumes, the pad number word 0x8015698C, the column of the values, the language tables inside lang_data (labels, the three single strings, the song
name table 0x80110030 of ROM data), and the answers of the text callees (text_width, text_line_height). The calls are the text lock, text_font_set, text_color_set,
text_sprintf / text_strcpy (their effect on the 52-byte value buffer of the frame is declared: the function upper-cases the bytes they leave), text_width, text_draw,
text_line_height, screen_fade_set and text_depth_set (the declared log); a small model of the function in Python computes it. Entry only; the reference records the result
(seed_cases.py)."""
import random

RECV, SEND, FONT, COLOR, DRAW = 0x80007270, 0x800075E0, 0x800B4200, 0x800B74A0, 0x800B71D4
WIDTH, LINEH, SPRINTF, STRCPY, DEPTH, FADE, SLIDE = 0x800B3FA4, 0x800B3F50, 0x800B4360, 0x800BE6A4, 0x800B65B4, 0x800ED66C, 0x800FEE04
LOCK = 0x801461D0
SP = 0x8081A538
TAB, HTAB, STAB = 0x8019D600, 0x8019E000, 0x8019E100
STRS, HDR, STRINGS = 0x8017A4E4, 0x8017A4EC, 0x8017A4F0
ROWS_BUILT, SELECTED, SONG, CTRLFLAG, VALUE_X = 0x801105B4, 0x80110638, 0x80110640, 0x8011064C, 0x8011065C
GSTATE, PADNO, SONGTAB = 0x801174B4, 0x8015698C, 0x80110030
TEMPLATE = {'addr': 0x800FF298, 'sym': b'game/frontend/audio_options_draw.c', 'ret': 'i', 'sp': SP}


def s16(v):
    return ((v + 0x8000) & 0xFFFF) - 0x8000


def seth(w, addr, v):
    a = addr & ~3
    sh = 16 - 8 * (addr & 2)
    w[a] = (w.get(a, 0) & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


def setb(w, addr, v):
    a = addr & ~3
    sh = 24 - 8 * (addr & 3)
    w[a] = (w.get(a, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def lock(D, font):
    return [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [font], 5), D.kid(SEND, [LOCK, 0, 0])]


def text_words(addr, text):
    """the words of the value buffer (a frame word range) after a callee left `text` and its terminator there"""
    data = text.encode() + b'\0'
    data += b'\0' * (-len(data) % 4)
    return [(addr + i, int.from_bytes(data[i:i + 4], 'big')) for i in range(0, len(data), 4)]


def seeds(D):
    out = []
    r = random.Random(0xA0D1)
    buf = ((SP - 0x120) & ~7) + 0xEC
    for n in range(330):
        w = {}
        built = 1 if n < 3 else r.choice([0, 0, 0, 2, 0])
        w[ROWS_BUILT] = built
        w[STRS] = TAB
        w[HDR] = HTAB
        w[STRINGS] = STAB
        for off, v in ((0x4E, 3), (0x20, 8), (0x50, 10)):
            seth(w, HTAB + off, v)
        labels = [0x8019DC00 + 0x20 * k for k in range(4)]
        for k in range(4):
            w[STAB + (3 + k) * 4] = labels[k]
        w[STAB + 8 * 4] = 0x8019DD00
        modes = [0x8019DE00 + 0x20 * k for k in range(6)]
        for k in range(6):
            w[STAB + (10 + k) * 4] = modes[k]
        w[TAB + 0x3A4] = 0x8019DF00
        w[TAB + 0xD0] = 0x8019DF20
        w[TAB + 0x88] = 0x8019DF40
        for k in range(14):
            w[SONGTAB + k * 4] = 0x8019E200 + 0x20 * k
        pad = r.choice([0, 1, 2, 3])
        w[PADNO] = pad
        gs = r.choice([0, 0x40000, 0x7C0000, 0x800000])
        w[GSTATE] = gs
        cflag = r.choice([0, 1, 1])
        setb(w, CTRLFLAG, cflag)
        sel = r.choice([0, 1, 2, 3, 3, 7])
        w[SELECTED] = sel
        song = r.choice(list(range(14)) + [12, 13, 5])
        w[SONG] = song
        sfx, mus, mm = r.choice([0, 5, 10, 127, 99, 3]), r.choice([0, 7, 10, 100, 55]), r.choice([0, 1, 2, 3, 4, 5])
        setb(w, 0x80146115, sfx)
        setb(w, 0x80146114, mus)
        setb(w, 0x80146117, mm)
        cx = r.choice([160, 150, 175, 0, 300, -4])
        w[VALUE_X] = cx & 0xFFFFFFFF
        blt = r.choice([0, 0x80123450])
        kids = []
        if built == 1:
            kids.append(D.kid(SLIDE, [blt]))
            out.append({'args': [blt], 'words': w, 'kids': kids})
            continue
        kids.append(D.kid(DEPTH, [('f', 0)]))
        kids += lock(D, 13)
        kids.append(D.kid(COLOR, [1]))
        if (gs & 0x7C0000) and cflag != 0:
            text = 'CONTROLLER %d NAME' % (pad + 1)
            kids.append(D.kid(SPRINTF, [buf, 0x8011F6C4, pad + 1, 0x8019DF00], 8, text_words(buf, text)))
            wd = r.randint(8, 200)
            kids.append(D.kid(WIDTH, [buf, -1], wd))
            kids.append(D.kid(DRAW, [s16(0xA0 - (wd >> 1)), 10, buf]))
        else:
            wd = r.randint(8, 200)
            kids.append(D.kid(WIDTH, [0x8019DF20, -1], wd))
            kids.append(D.kid(DRAW, [s16(0xA0 - (wd >> 1)), 10, 0x8019DF20]))
        h = r.choice([12, 17])
        kids.append(D.kid(LINEH, [], h))
        y = h * 2 + 10
        kids += lock(D, 10)
        for row in range(4):
            xv, xl = s16(cx + 5), s16(cx - 5)
            kids.append(D.kid(COLOR, [0x16 if row == sel else 1]))
            wd = r.randint(8, 200)
            kids.append(D.kid(WIDTH, [labels[row], -1], wd))
            yy = s16(y)
            kids.append(D.kid(DRAW, [s16((xl - wd) & 0xFFFFFFFF), yy, labels[row]]))
            if row == 0:
                text = '%d' % sfx
                kids.append(D.kid(SPRINTF, [buf, 0x8011F6D8, sfx], 2, text_words(buf, text)))
            elif row == 1:
                text = '%d' % mus
                kids.append(D.kid(SPRINTF, [buf, 0x8011F6DC, mus], 2, text_words(buf, text)))
            else:
                if row == 2:
                    src = 0x8019DF40 if song == 12 else 0x8019DD00 if song == 13 else 0x8019E200 + 0x20 * song
                else:
                    src = modes[mm]
                text = ''.join(r.choice('abcdefghijklmnopqrstuvwxyzABCXYZ 019-_:') for _ in range(r.choice([0, 3, 9, 20, 30])))
                kids.append(D.kid(STRCPY, [buf, src], buf, text_words(buf, text)))
            up = ''.join(chr(ord(c) ^ 0x20) if 'a' <= c <= 'z' else c for c in text)
            kids.append(D.kid(DRAW, [xv, yy, buf]))
            h = r.choice([12, 17])
            kids.append(D.kid(LINEH, [], h))
            y += h
        kids.append(D.kid(FADE, [('f', 0xBF800000)]))
        kids.append(D.kid(DEPTH, [('f', 0xBF800000)]))
        out.append({'args': [blt], 'words': w, 'kids': kids})
    return out
