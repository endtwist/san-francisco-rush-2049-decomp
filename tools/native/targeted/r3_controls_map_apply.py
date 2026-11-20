"""Seeds for controls_map_apply (0x800D7E88): the sessions' 3 distinct calls take one or two players, mode 0, and no changed flag. The seeds
state the number of players (1..4), the mode (0: each player's row at 0x8013C068 + 10 * selector, 1: the default row 0x8013C228), the selector of every
player (0..4 and 5, which never saves), the changed flag of the selector (set or clear), a player with and without a profile handle (the calls
profile_ctrl_config_set(handle, row) and profile_ctrl_config_set(slot of the selector, row)), the ten configuration bytes (distinct indexes into the
26-entry button table) and the button table words the bindings are read from. Entry only; the reference records the result (seed_cases.py)."""
import glob
import os
import dcc_lib as D

TEMPLATE = {'addr': 0x800D7E88, 'sym': b'controls_map_apply', 'ret': 'v', 'sp': 0x8081A000}
NUM = 0x8014A108
PLAYERS = 0x8014A118
FLAGS = 0x80139300
ROWS = 0x8013C068
DEFAULT_ROW = 0x8013C228
TABLE = 0x801118E4
SLOTS = 0x80146150
SET = 0x800CCE5C


def template():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '800D7E88.dcc'))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        for c in D.read(f):
            return c
    raise SystemExit('no recorded call of controls_map_apply')


def put_bytes(words, addr, data):
    for i, b in enumerate(data):
        a = (addr + i) & ~3
        sh = 24 - 8 * ((addr + i) & 3)
        words[a] = (words.get(a, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | (b << sh)


def seeds(_):
    t = template()
    base = {(w[0] | 0x80000000): w[1] for w in t['w']}
    out = []

    def one(n, mode, selectors, handles, flags, pattern):
        words = dict(base)
        words[NUM] = n << 16
        for k in range(26):
            words[TABLE + 4 * k] = 0x10000 * (k + 1) + 0x101 * pattern + k
        kids = []
        for sel in range(5):
            row = [((sel * 7 + i * 3 + pattern) % 26) for i in range(10)]
            put_bytes(words, ROWS + 10 * sel, row)
        put_bytes(words, DEFAULT_ROW, [((i * 5 + pattern + 3) % 26) for i in range(10)])
        for p in range(n):
            sel = selectors[p]
            rec = PLAYERS + 76 * p
            words[rec] = sel << 16
            handle = (0x80700000 + 0x40 * p) if handles[p] else 0
            words[rec + 72] = handle
            flag = flags[p]
            put_bytes(words, FLAGS + sel, [flag]) if sel < 8 else None
            if sel != 5 and flag:
                row_addr = DEFAULT_ROW if mode else ROWS + 10 * sel
                if handle:
                    kids.append(D.kid(SET, [handle, row_addr], 0))
                if not handle or mode:
                    kids.append(D.kid(SET, [SLOTS + 4 * sel, row_addr], 0))
        return {'args': [mode], 'words': words, 'kids': kids}

    for n in (1, 2, 3, 4):
        for mode in (0, 1):
            for pattern in (0, 9):
                out.append(one(n, mode, [0, 1, 2, 3][:n], [True] * n, [1] * n, pattern))
                out.append(one(n, mode, [3, 2, 1, 0][:n], [False] * n, [1] * n, pattern))
                out.append(one(n, mode, [2, 0, 3, 1][:n], [True, False, True, False][:n], [0, 1, 1, 0][:n], pattern))
    out.append(one(2, 1, [5, 1], [True, True], [1, 1], 4))        # selector 5 only with the default row (its own row 0x8013C09A is no member of the model)
    for mode in (0, 1):
        out.append(one(1, mode, [1], [False], [1], 4))
    out.append(one(0, 0, [], [], [], 0))
    return out
