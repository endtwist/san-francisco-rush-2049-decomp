"""Seeds for video_options_names_layout (0x800B8650): the session calls it once (slots 0, 1 and 3 active). These seeds activate every combination of the four slots
(and a flag value other than 1), give the text-width callee every ordering against the running maxima (the second measurement of a string happens only when it is
wider than the maximum so far) and the line height both signs. Entry only (the slot flags, the two header indexes, the string tables); the callee log is
what the original makes. The reference records the result (seed_cases.py)."""
SP = 2155980408
BUF = (SP - 0x38) & ~7
LOCK = 0x801461D0
RECV, SEND, FONT, SPRINTF, WIDTH, LINE = 0x80007270, 0x800075E0, 0x800B4200, 0x800B4360, 0x800B3FA4, 0x800B3F50
HDR_PTR, STRINGS_PTR = 0x8017A4EC, 0x8017A4F0
HDR, STRINGS = 0x8019D8BC, 0x8019D934
FLAGS = 0x8011AD40
H_NAME, H_LABEL = 3, 9                      # header +0x52, +0x54 (string table indexes)
FIXED_A, FIXED_B = 0x80122684, 0x80122688   # the two ROM labels of the other slots
NAME = [0x8019E000 + 0x40 * i for i in range(4)]
E0, E1 = 0x8019E200, 0x8019E240


def seth(words, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def seeds(D):
    out = []

    def one(flags, ws, line):
        words = {HDR_PTR: HDR, STRINGS_PTR: STRINGS}
        words[FLAGS] = flags[0] << 24 | flags[1] << 16 | flags[2] << 8 | flags[3]
        seth(words, HDR + 0x52, H_NAME)
        seth(words, HDR + 0x54, H_LABEL)
        for i in range(4):
            words[STRINGS + 4 * (H_NAME + i)] = NAME[i]
        words[STRINGS + 4 * H_LABEL] = E0
        words[STRINGS + 4 * (H_LABEL + 1)] = E1
        feed = list(ws)

        def width(addr):
            v = feed.pop(0) if feed else 0
            kids.append(D.kid(WIDTH, [addr, 0xFFFFFFFF], v))
            return v & 0xFFFFFFFF

        kids = [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [11]), D.kid(SEND, [LOCK, 0, 0])]
        n = wname = wlabel = 0
        for i in range(4):
            if flags[i] != 1:
                continue
            n += 1
            v = width(NAME[i])
            if wname < v:
                wname = width(NAME[i])
            if i == 2:
                kids.append(D.kid(SPRINTF, [BUF, 0x8012267C, E0, E1], 0))
                v = width(BUF)
                if wlabel < v:
                    wlabel = width(BUF)
            else:
                v = width(FIXED_A)
                if wlabel < v:
                    wlabel = width(FIXED_B)
        kids.append(D.kid(LINE, [], line))
        out.append({'args': [], 'words': words, 'kids': kids})

    patterns = [[5, 9, 3, 7, 2, 8, 6, 4, 1, 0, 3, 3], [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12], [9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0, 0], [4] * 12, [0] * 12, [0x7FFF, 1, 0x7FFFFFFF, 2, 5, 5, 5, 5, 6, 6, 6, 6]]
    k = 0
    for m in range(16):
        flags = [(m >> j) & 1 for j in range(4)]
        one(flags, patterns[k % len(patterns)], 12 + (k & 3))
        k += 1
    one([2, 1, 1, 1], patterns[0], 14)
    one([1, 3, 1, 0], patterns[1], 0x10000 + 13)        # the line height is a halfword: 0x1000D -> 13
    one([1, 1, 1, 1], patterns[2], 0xFFF4)              # a negative halfword
    one([1, 1, 1, 1], patterns[5], 0x8000)
    return out
