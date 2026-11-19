"""Seeds for text_ellipsize_to_width (0x800BE7BC): the sessions only reach the early exit (the string fits). These take the cut: one-byte and two-byte (0xFF
prefixed) strings, the destination's first byte (read before the copy) 255 or not, the fit test at its boundary (maxWidth against the width, with the pixel margin
0, 1, 2), a string of fewer than two characters, and a cut that runs down to length 0. The callees' effects are stated as the real ones would be (text_strcpy
copies the source into the destination, text_char_count returns the stated count, the widths are stated numbers); nothing in a seed is an expectation:
the reference records the result and the declared callee log is checked (seed_cases.py). Both strings are in lang_data so that the cut shows in the exit words."""
DST = 0x8019E400
SRC = 0x8019E000
STACK = 0x8081A700
ELL = 0x80121DE8
GAP = 0x80149B70            # s8 (high byte of the word)
WIDTH, STRCPY, STRCAT, COUNT = 0x800B3FA4, 0x800BE6A4, 0x800BE4F0, 0x800BE744


def words_of(addr, data):
    base = addr & ~3
    buf = bytearray(b'\0' * (addr - base)) + bytearray(data)
    while len(buf) % 4:
        buf.append(0)
    return {base + i: int.from_bytes(buf[i:i + 4], 'big') for i in range(0, len(buf), 4)}


def seeds(D):
    out = []

    def one(src, dst_old, maxw, W, L, Wb, gap, step):
        words = {GAP: (gap & 0xFF) << 24}
        words.update(words_of(SRC, src + b'\0\0\0\0'))
        words.update(words_of(DST, dst_old + b'\0' * 4))
        kids = [D.kid(WIDTH, [SRC, 0xFFFFFFFF], W)]
        after = bytearray(dst_old + b'\0' * 64)
        after[:len(src) + 2] = src + b'\0\0'
        chg = [(a, v) for a, v in words_of(DST, bytes(after[:len(src) + 2])).items()]
        if maxw >= W:
            kids.append(D.kid(STRCPY, [DST, SRC], 0, chg))
            out.append({'args': [DST, SRC, maxw & 0xFFFF], 'words': words, 'kids': kids})
            return
        wide = dst_old[0] == 255
        kids += [D.kid(STRCPY, [DST, SRC], 0, chg), D.kid(COUNT, [DST], L)]
        if L >= 2:
            ln = L - 2
            if wide:
                kids.append(D.kid(STRCAT, [STACK, ELL]))
            else:
                kids += [D.kid(STRCPY, [STACK, ELL]), D.kid(STRCAT, [STACK, DST + ln])]
            kids.append(D.kid(WIDTH, [STACK, 0xFFFFFFFF], Wb))
            room = maxw - Wb
            width = W
            j = 0
            while room - gap < width:
                ln -= 1
                if ln == 0:
                    break
                width = max(W - step * (j + 1), 0)
                j += 1
                kids.append(D.kid(WIDTH, [DST, 0xFFFFFFFF], width))
            kids.append(D.kid(STRCAT, [DST, STACK]))
        out.append({'args': [DST, SRC, maxw & 0xFFFF], 'words': words, 'kids': kids})

    one1 = b'HELLO WORLD'
    wide_src = bytes([255]) + b''.join(b'\0' + bytes([c]) for c in b'HELLO WORLD')
    for src, L in ((one1, 11), (wide_src, 11)):
        for dst_old in (b'xyzxyzxyzxyzxyzxyz', bytes([255]) + b'\0a\0b\0c\0d\0e\0f\0g\0h\0i\0j\0k\0l\0m'):
            for maxw in (50, 80, 120):
                for W in (79, 80, 81, 130):
                    for gap in (0, 1, 2):
                        one(src, dst_old, maxw, W, L, 20, gap, 15)
    for L in (0, 1, 3, 4):
        one(one1, b'xyzxyz', 60, 90, L, 20, 0, 15)
    one(one1, b'xyzxyz', 30, 90, 3, 20, 0, 1)             # the cut runs down to length 0
    one(wide_src, bytes([255]) + b'\0a\0b\0c', 30, 90, 3, 20, 0, 1)
    return out
