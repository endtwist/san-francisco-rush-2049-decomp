"""Seeds for controller_missing_ticker (0x800FBC30): all 269 calls of the 22 sessions find every pad connected and take the early return, so the
message branch (the sprintf / strcat / text calls, the two y positions, the skipped draw, the wrap at the left edge) has no recording. Entry only
(seed_cases.py, run with r2_b4_seed.py): the pads, game mode, player count, game state, scroll position, the language table words and the declared
callee log; the reference records the result. The two buffers are frame slots of the original (number at +0, line at +8 of the 264-byte frame), so
their addresses in the log are stack addresses."""
import r2_b4_lib as L

TEMPLATE = {'addr': 0x800FBC30, 'sym': b'controller_missing_ticker', 'ret': 'v'}
SPRINTF, STRCAT, RECV, SEND = 0x80004990, 0x800A4770, 0x80007270, 0x800075E0
FONT_SET, COLOR_SET, DRAW, WIDTH = 0x800B4200, 0x800B74A0, 0x800B71D4, 0x800B3FA4
GAME_MODE, NUM_HUMANS, PADS, SCROLL, FIRST_MISSING, GSTATE = 0x8014A110, 0x8014A108, 0x80156CF0, 0x801146F8, 0x801613B0, 0x801174B4
LANG_STRS, LANG_DATA = 0x8017A4E4, 0x8019D500
LOCK = 0x801461D0
ENTRY_OFFS = (496, 500, 504, 508, 512)


def string_addr(k):
    return LANG_DATA + 0x200 + 0x20 * k


def one(D, mode, humans, connected, gstate, x, width):
    fp = L.fp_of(264)
    n = 1 if mode == 2 else humans
    words = {GAME_MODE: mode, NUM_HUMANS: (humans & 0xFFFF) << 16, SCROLL: x & 0xFFFFFFFF, GSTATE: gstate, LANG_STRS: LANG_DATA}
    for i in range(4):
        words[PADS + 16 * i] = (connected[i] & 0xFF) << 24
    for k, off in enumerate(ENTRY_OFFS):
        words[LANG_DATA + off] = string_addr(k)
    first = n
    for i in range(n):
        if connected[i] == 0:
            first = i
            break
    kids = []
    if first < n:
        number, line = fp, fp + 8
        sx = ((x & 0xFFFF) ^ 0x8000) - 0x8000        # the draw takes the halfword
        kids = [D.kid(SPRINTF, [number, 0x80120308, first + 1], 0),
                D.kid(SPRINTF, [line, 0x8012030C, string_addr(0), number, string_addr(1), number, string_addr(2), n, string_addr(3)], 0),
                D.kid(STRCAT, [line, string_addr(4)], 0),
                D.kid(RECV, [LOCK, 0, 1], 0),
                D.kid(FONT_SET, [11], 0),
                D.kid(SEND, [LOCK, 0, 0], 0),
                D.kid(COLOR_SET, [22], 0)]
        if not (gstate & 1) and not (gstate & 2):
            y = 8 if (gstate & 0x40000000) or (gstate & 4) or (gstate & 8) else 205
            kids.append(D.kid(DRAW, [sx, y, line], 0))
        kids.append(D.kid(WIDTH, [line, 0xFFFFFFFF], width))
    return {'args': [], 'words': words, 'kids': kids}


def seeds(D):
    L.use_sp(0x800FBC30)
    out = []
    conn = ([1, 1, 1, 1], [0, 1, 1, 1], [1, 0, 1, 1], [1, 1, 0, 1], [1, 1, 1, 0], [0, 0, 0, 0], [1, 1, 1, 255])
    # which pad is missing, how many humans, the game mode (2 looks at one pad only)
    for mode in (0, 2, 1):
        for humans in (1, 2, 4):
            for c in conn:
                out.append(one(D, mode, humans, c, 0, 100, 40))
    # draw position and skipped draw by game state
    for gs in (0, 1, 2, 3, 4, 8, 12, 0x40000000, 0x40000001, 0x40000002, 0x80, 0x40000004, 0x100):
        out.append(one(D, 0, 2, [1, 0, 1, 1], gs, 50, 30))
    # scroll: the wrap when x - 1 < -width, at the boundary and one either side, and the park at 320
    for x in (320, 100, 1, 0, -1, -50, -200, 5, 319):
        for w in ((1 - x) - 1, 1 - x, -x, 1000, 0, 10):
            if w >= 0:
                out.append(one(D, 0, 1, [0, 1, 1, 1], 0, x, w))
    return out
