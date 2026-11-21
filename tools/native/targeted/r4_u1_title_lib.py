"""Shared by r4_u1_video_options_title_box_set.py, r4_u1_options_title_box_place.py and r4_u1_audio_options_title_box_set.py: the three functions are the
same layout code on three different boxes (font 13 under the text lock, the title text measured, the box moved or created). The 22 sessions do not call any of
them. A seed states the entry (the flag byte, the box handle, the player word, the language table pointer) and the callee log the original makes; the reference
records the result (seed_cases.py)."""

SP = 2155980432
LOCK = 0x801461D0
RECV, SEND, FONT, SPRINTF, WIDTH, LINE, MOVE, CREATE = 0x80007270, 0x800075E0, 0x800B4200, 0x800B4360, 0x800B3FA4, 0x800B3F50, 0x800B39BC, 0x800B3B4C
PLAYER_WORD = 0x8015698C
LANG_PTR = 0x8017A4E4
LANG = 0x8019D504               # the strs table (lang_data + 4)
STR_A = 0x8019E000              # the strings the entries name (inside lang_data)
STR_B = 0x8019E100


def div2(v):
    """C division by 2 of a 32-bit signed value"""
    v = v - (1 << 32) if v & 0x80000000 else v
    return int(v / 2) if abs(v) < (1 << 52) else v // 2


def setb(words, addr, v):
    wa = addr & ~3
    sh = 24 - 8 * (addr & 3)
    words[wa] = (words.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)


def make(D, flag_addr, handle_addr, fmt, off_fmt_arg, off_plain, frame, buf_off, cx, ret_signed, tail_lines, create_const, widths, handles, flags, players):
    """cx: 0x98 (the box is centred on 0x98 - half) or 152; tail_lines: how the second line height is used (the same here: a call to text_line_height)"""
    out = []
    buf = ((SP - frame) & ~7) + buf_off
    for flag in flags:
        for handle in handles:
            for w in widths:
                for pl in players:
                    words = {LANG_PTR: LANG, PLAYER_WORD: pl & 0xFFFFFFFF, handle_addr: handle}
                    setb(words, flag_addr, flag)
                    words[LANG + off_fmt_arg] = STR_A
                    words[LANG + off_plain] = STR_B
                    half = div2(w)
                    line = 12 + (w & 7)
                    kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(FONT, [13], 0), D.kid(SEND, [LOCK, 0, 0], 0)]
                    if flag:
                        kids.append(D.kid(SPRINTF, [buf, fmt, (pl + 1) & 0xFFFFFFFF, STR_A], 0))
                        kids.append(D.kid(WIDTH, [buf, 0xFFFFFFFF], w))
                    else:
                        kids.append(D.kid(WIDTH, [STR_B, 0xFFFFFFFF], w))
                    kids.append(D.kid(LINE, [], line))
                    if handle:
                        kids.append(D.kid(MOVE, [handle, cx - half, 6, half + cx + 16, line + 14 if cx == 152 else line + 0xE]))
                    else:
                        kids.append(D.kid(CREATE, [cx - half, 6, half + cx + 16, line + (14 if cx == 152 else 0xE), 0xB0, 0, 0, 0], 0x1234 + w))
                    out.append({'args': [], 'words': words, 'kids': kids})
    return out
