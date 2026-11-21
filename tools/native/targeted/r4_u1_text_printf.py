"""Seeds for text_printf (0x800BE9E8): printf(x, y, fmt, ...) of the text renderer. The 22 sessions call it with one format ("%d/%d" of the lap
counter); the variants of a recorded call change the output of vsprintf, whose result the harness cannot know, so none survives --perturb. Each seed
states the entry (x, y, a format string in the image, up to five integer arguments or string addresses) and the callee log the original makes: the
vsprintf call (buffer, format, argument slots) with the bytes it writes (computed here from the format) and the text_draw call with the halfwords of
x and y. Entry only; the reference records the result (seed_cases.py)."""

SP = 2155980432
BUF = (SP - (0x100 + 8 * 21)) & ~7
VA = BUF + 0x104
VSPRINTF, TEXT_DRAW = 0x80002CD0, 0x800B71D4
FMT_AT = 0x80120F00         # format strings, 0x40 bytes apart
STR_AT = 0x80120F80         # the strings a "%s" names


def put_bytes(words, addr, data):
    for i, b in enumerate(data + b'\0'):
        a = addr + i
        wa = a & ~3
        sh = 24 - 8 * (a & 3)
        words[wa] = (words.get(wa, 0) & ~(0xFF << sh)) | (b << sh)


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def seeds(D):
    out = []

    def one(x, y, fmt, vals, strs=()):
        """vals: the integer arguments in order; a string argument is the index into strs (its address is passed)"""
        words = {}
        put_bytes(words, FMT_AT, fmt.encode())
        args = []
        shown = []
        for v in vals:
            if isinstance(v, str):
                k = len(shown)
                at = STR_AT + 0x20 * k
                put_bytes(words, at, v.encode())
                args.append(at)
                shown.append(v)
            else:
                args.append(v & 0xFFFFFFFF)
                shown.append(v)
        text = (fmt % tuple(shown)).encode() if '%' in fmt else fmt.encode()
        chg = {}
        put_bytes(chg, BUF, text)
        kids = [D.kid(VSPRINTF, [BUF, FMT_AT, VA], len(text), sorted(chg.items())),
                D.kid(TEXT_DRAW, [s16(x) & 0xFFFFFFFF, s16(y) & 0xFFFFFFFF, BUF])]
        out.append({'args': [x & 0xFFFFFFFF, y & 0xFFFFFFFF, FMT_AT] + args, 'words': words, 'kids': kids})

    one(280, 34, '%d/%d', [1, 3])
    one(281, 35, '%d/%d', [0, 0])
    one(-5, 7, '%d/%d', [-5, 12])
    one(0x12345, 0x7FFF8, '%d/%d', [100, 2])
    one(10, 20, 'LAP %d', [7])
    one(10, 20, 'LAP', [])
    one(1, 2, '%s', ['AB'])
    one(1, 2, '%s:%d', ['TIME', 99])
    one(1, 2, '%d%%', [50])
    one(160, 120, '%3d|%-3d|%03d', [5, 6, 7])
    one(160, 120, '%*d', [4, 9])
    one(3, 4, '%d %d %d %d %d', [1, 2, 3, 4, 5])
    one(3, 4, '%s %s', ['x', 'yz'])
    one(0xFFFF8000, 0x8000, '%x', [0xBEEF])
    return out
