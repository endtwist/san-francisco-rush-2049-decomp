"""Seeds for tex_dl_scroll (0x800BD104): every G_SETTILESIZE (0xF2) command up to the G_ENDDL (0xDF) of a texture display list gets x and y
(12-bit fields of the first word) and right and bottom (second word) unless the argument is negative; a later tile smaller than the first
has x or y halved until it fits. The sessions never pass 0 for x or y (the tests are `x >= 0`, `y >= 0`) and never meet a later tile whose
size equals the first (`size < width`). The seeds use x and y in -1, 0, 1, 37, right and bottom in -1, 0, 5, and lists of one to three
0xF2 commands whose sizes are equal to, one below, one above and far below the first. Entry only; the reference records the result
(seed_cases.py)."""
TEMPLATE = {'addr': 0x800BD104, 'sym': b'', 'ret': 'v'}
LIST = 0x8028F470


def seeds(D):
    out = []
    first = (0x0A5, 0x03C)                       # the first tile's x and y size fields (sizes are the fields + 4)
    seconds = [(0x0A5, 0x03C), (0x0A4, 0x03B), (0x0A6, 0x03D), (0x052, 0x01E), (0x000, 0x000), (0x0A5, 0x03B), (0x0A4, 0x03C)]
    for x in (-1, 0, 1, 37):
        for y in (-1, 0, 1, 37):
            for right, bottom in ((-1, -1), (0, 5), (5, 0), (3, 3)):
                for s in seconds:
                    for third in (None, s):
                        cmds = [(0xE7000000, 0), (0xF2000000 | 0x00123456 & 0xF000F0, (first[0] << 12) | first[1]),
                                (0xF2000000, (s[0] << 12) | s[1])]
                        if third:
                            cmds.append((0xF2000000, (third[0] // 2 << 12) | third[1] // 2))
                        cmds.append((0xDF000000, 0))
                        words = {}
                        for k, (w0, w1) in enumerate(cmds):
                            words[LIST + 8 * k] = w0
                            words[LIST + 8 * k + 4] = w1
                        out.append({'args': [LIST, x, y, right, bottom], 'words': words, 'kids': []})
    return out
