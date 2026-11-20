"""Seeds for options_screen_draw (0x8010AEAC), the draw callback of the options screen. The sessions only call it in list mode (it hands over to
options_hud_list_draw); every seed here is the other path: the title (the CONTROLLER n REMOVED text when a pad is missing during a race state, else string 50), the
scroll window (scroll, visible rows, the 14 row flags) and the value text each row picks from its option byte. Entry only (the language table pointers, the option
bytes, the row flags); the reference records the result (seed_cases.py)."""
import itertools

SP = 2155980432
FRAME = 128
BUF = (SP - FRAME) & ~7
LOCK = 0x801461D0
RECV, SEND, FONT, SPRINTF, WIDTH, LINE, DRAW = 0x80007270, 0x800075E0, 0x800B4200, 0x800B4360, 0x800B3FA4, 0x800B3F50, 0x800B71D4
DEPTH, COLOR, ROW, HUDLIST, FADE, SHADOW = 0x800B65B4, 0x800B74A0, 0x8010A7A4, 0x8010A8D0, 0x800ED66C, 0x800BEA3C
STRS_PTR, HDR_PTR, STRINGS_PTR = 0x8017A4E4, 0x8017A4EC, 0x8017A4F0
STRS, HDR, STRINGS = 0x8019D504, 0x8019D8BC, 0x8019D934
F0, FM1 = ('f', 0), ('f', 0xBF800000)
LABEL = {1: 13, 2: 15, 3: 16, 4: 17, 5: 18, 6: 19, 7: 20, 8: 21, 9: 22, 10: 23, 11: 24, 12: 26, 13: 14, 0: 25}
OPT = {1: 0xA, 2: 0, 3: 1, 4: 2, 5: 3, 6: 4, 7: 5, 8: 6, 9: 7, 10: 8, 11: 9, 12: 0x12, 13: 0xB}
STR_OFFSET = 4          # the table's string offset (header +32)
SHADOW_A, SHADOW_B = 0x801146BC, 0x801146C0


def setb(words, addr, v):
    wa = addr & ~3
    sh = 24 - 8 * (addr & 3)
    words[wa] = (words.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)


def seth(words, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def seeds(D):
    out = []

    def one(list_mode, gstate, removed, player, scroll, visible_rows, flags, optvals, lang, wtitle, lines, wbuf):
        words = {0x80116D0C: list_mode}
        if list_mode == 1:
            out.append({'args': [0x80123456], 'words': words, 'kids': [D.kid(HUDLIST, [])]})
            return
        words[0x801174B4] = gstate
        setb(words, 0x80116DA8, removed)
        words[0x8015698C] = player & 0xFFFFFFFF
        words[STRS_PTR], words[HDR_PTR], words[STRINGS_PTR] = STRS, HDR, STRINGS
        seth(words, HDR + 32, STR_OFFSET)
        for i in list(LABEL.values()) + [50, 233]:
            words[STRS + 4 * i] = 0x8019E000 + 0x20 * i
        for k in range(0, 8):
            words[STRINGS + 4 * (k + STR_OFFSET)] = 0x8019F000 + 0x10 * k
        seth(words, 0x80149DA2, scroll)
        seth(words, 0x80149B84, visible_rows)
        for i, f in enumerate(flags):
            words[0x80116D14 + 4 * i] = f
        for i, v in optvals.items():
            setb(words, 0x80146108 + OPT[i], v)
        seth(words, 0x8013FEC8, lang)
        for k in range(6):
            words[0x801164D0 + 4 * k] = 0x801A0000 + 0x10 * k
        kids = [D.kid(DEPTH, [F0]), D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [13]), D.kid(SEND, [LOCK, 0, 0]), D.kid(COLOR, [1])]
        if (gstate & 8126464) and removed:
            kids.append(D.kid(SPRINTF, [BUF, 0x80121018, (player + 1) & 0xFFFFFFFF, STRS and 0x8019E000 + 0x20 * 233]))
            kids.append(D.kid(WIDTH, [BUF, 0xFFFFFFFF], wtitle))
            kids.append(D.kid(DRAW, [s16(160 - (wtitle >> 1)) & 0xFFFFFFFF, 10, BUF]))
        else:
            label = 0x8019E000 + 0x20 * 50
            kids.append(D.kid(WIDTH, [label, 0xFFFFFFFF], wtitle))
            kids.append(D.kid(DRAW, [s16(160 - (wtitle >> 1)) & 0xFFFFFFFF, 10, label]))
        kids.append(D.kid(LINE, [], lines))
        y = lines * 2 + 10
        kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [11]), D.kid(SEND, [LOCK, 0, 0])]
        visible = 0
        for idx in range(14):
            if not flags[idx] or idx < scroll or visible >= visible_rows:
                continue
            if idx == 0:
                value = 0x801A0000 + 0x10 * lang
            else:
                v = optvals.get(idx, 0)
                v = v - 256 if v & 0x80 else v
                k = v + STR_OFFSET - STR_OFFSET
                value = 0x8019F000 + 0x10 * k if 0 <= k < 8 else 0       # the entries of the table are set for k = 0..7 only
            kids.append(D.kid(ROW, [idx, 160, y & 0xFFFFFFFF, 0x8019E000 + 0x20 * LABEL[idx], value]))
            kids.append(D.kid(LINE, [], lines))
            y += lines
            visible += 1
        kids += [D.kid(FADE, [FM1]), D.kid(SHADOW, [0, 0]), D.kid(DEPTH, [FM1])]
        out.append({'args': [0x80123456], 'words': words, 'kids': kids})

    full = [1] * 14
    alt = [i & 1 for i in range(14)]
    base_opts = {i: i & 1 for i in OPT}
    one(1, 0, 0, 0, 0, 14, full, base_opts, 0, 40, 12, 0)
    for gstate, removed in ((0, 0), (0x40000, 1), (0x7C0000, 1), (0x7C0000, 0), (0x800000, 1)):
        one(0, gstate, removed, 2, 0, 14, full, base_opts, 0, 41, 12, 30)
    one(0, 0, 0, 0, 0, 14, full, {i: 2 for i in OPT}, 5, 33, 9, 0)
    one(0, 0, 0, 0, 0, 14, alt, base_opts, 3, 50, 12, 0)
    one(0, 0, 0, 0, 0, 14, [0] * 14, base_opts, 1, 50, 12, 0)
    for scroll, vis in itertools.product((0, 1, 5, 13, 14), (0, 1, 3, 14, 20)):
        one(0, 0, 0, 0, scroll, vis, full, base_opts, 0, 20, 7, 0)
    one(0, 0, 0, 0, 2, 4, alt, {i: 0xFF for i in OPT}, 4, 7, 16, 0)
    one(0, 0x7C0000, 1, 0xFFFFFFFF, 0, 3, full, base_opts, 2, 0xFFFFFFFF, 3, 0)
    one(0, 0x7C0000, 1, 3, 0, 14, alt, base_opts, 0, 1, 0, 0)
    return out
