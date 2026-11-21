"""Seeds for GetHighScoreName (0x800F207C): the sessions call it only with nothing pressed (no cell move, no entry). The entry is the player (0 .. 3), the controller words
of its record (repeat bits 0x400 / 0x800 / 0x1000 / 0x2000 and none, edge bits 1 / 2 / 4 and none), the grid cell (-3 .. -1 and 0 .. 53), the cursor (0 .. 12), the name bytes of
the four entries (spaces among them), the byte before the first entry, the results rows (the places the player won) and the deadline answer of viDeadlinePassed. The calls
are the up / down and left / right sounds, the select sound, viDeadlinePassed (only where the original makes it: the second term of the two `||` conditions), FilterBadChars
and name_table_find_or_add: a small model of the function in Python computes the declared log. Entry only; the reference records the result (seed_cases.py)."""
import random

UPDOWN, LEFTRIGHT, PLAY, VIDL = 0x800B5F4C, 0x800B5F88, 0x800B5FC4, 0x800015BC
FILTER, NTFA = 0x800F084C, 0x800F1D04
NAMES, CELLS, CURSORS, PLAYERS, CHARSET = 0x80143A50, 0x80144010, 0x80144C40, 0x8014A118, 0x80121178
LETTERS = b"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:<>!@$^*(){}-_=|'\0"
TEMPLATE = {'addr': 0x800F207C, 'sym': b'game/frontend/GetHighScoreName.c', 'ret': 'v', 'sp': 0x8081A538}


def setb(w, addr, v):
    a = addr & ~3
    sh = 24 - 8 * (addr & 3)
    w[a] = (w.get(a, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def seth(w, addr, v):
    a = addr & ~3
    sh = 16 - 8 * (addr & 2)
    w[a] = (w.get(a, 0) & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


def crem(a, b):
    r = abs(a) % abs(b)
    return r if a >= 0 else -r


def s16(v):
    return ((v + 0x8000) & 0xFFFF) - 0x8000


def seeds(D):
    out = []
    r = random.Random(0x4852)
    for _ in range(420):
        p = r.randrange(4)
        w = {}
        rep = r.choice([0, 0x400, 0x800, 0x1000, 0x2000, 0x400, 0x800, 0x1000, 0x2000, 0x1400, 0x3C00])
        edge = r.choice([0, 0, 1, 2, 3, 4, 5, 6, 7, 8])
        cell = r.choice([-3, -2, -1] + list(range(54)))
        cursor = r.choice([0, 1, 2, 5, 11, 12, 3, 7])
        names = [[r.choice([65 + k, 32, 48 + k, 66]) for k in range(12)] + [0x4E] for _ in range(4)]    # the last byte is never a space
        before = 0x4D            # the byte before the first entry (not a space: the trailing-space loop stops there)
        d1, d2 = r.choice([0, 1]), r.choice([0, 1])
        port = r.choice([0, 1, 2, 3])
        group = r.randrange(12)
        a = PLAYERS + p * 76
        w[a + 0xC] = rep
        w[a + 4] = edge
        setb(w, a + 1, port)
        for q in range(4):
            seth(w, CELLS + 2 * q, (cell if q == p else r.randrange(54)))
            seth(w, CURSORS + 2 * q, cursor if q == p else r.randrange(13))
            for k in range(13):
                setb(w, NAMES + q * 13 + k, names[q][k])
        setb(w, NAMES - 1, before)
        # the name before the cursor: make the byte before position 0 harmless (not a space) and keep the last byte of the previous entry likewise
        for q in range(1, 4):
            setb(w, NAMES + q * 13 - 1, names[q - 1][12])
        w[0x80117420] = CHARSET
        for k in range(0, 56, 4):
            w[CHARSET + k] = int.from_bytes(LETTERS[k:k + 4].ljust(4, b'\0'), 'big')
        seth(w, 0x80142528, group)
        for row in range(3):
            for place in range(5):
                setb(w, 0x80151AC0 + row * 5 + place, r.choice([p, p, (p + 1) % 4, -1]))
        kids = []
        # the model
        name = list(names[p])
        if rep & 1024:
            kids.append(D.kid(UPDOWN, [rep]))
            cell = 52 if cell == -1 else 49 if cell == -2 else 46 if cell == -3 else -3 if cell < 3 else -2 if cell < 6 else -1 if cell < 9 else cell - 9
        elif rep & 2048:
            kids.append(D.kid(UPDOWN, [rep]))
            cell = 7 if cell == -1 else 4 if cell == -2 else 1 if cell == -3 else cell + 9 if cell < 45 else -3 if cell < 48 else -2 if cell < 51 else -1
        elif rep & 4096:
            kids.append(D.kid(LEFTRIGHT, [rep]))
            cell = -2 if cell == -1 else -3 if cell == -2 else -1 if cell == -3 else cell + 8 if crem(cell, 9) == 0 else cell - 1
        elif rep & 8192:
            kids.append(D.kid(LEFTRIGHT, [rep]))
            cell = -3 if cell == -1 else -1 if cell == -2 else -2 if cell == -3 else cell - 8 if crem(cell, 9) == 8 else cell + 1
        go = (edge & 3) != 0
        if not go:
            kids.append(D.kid(VIDL, [], d1))
            go = d1 != 0
        if go:
            kids.append(D.kid(PLAY, [edge]))
            end = (edge & 1) != 0
            if not end:
                kids.append(D.kid(VIDL, [], d2))
                end = d2 != 0
            if end:
                cell = -1
            if cell == -2:
                if cursor > 0:
                    cursor -= 1
                    name[cursor] = 0
            elif cell == -1:
                def nb(i):
                    return before if (i == -1 and p == 0) else (names[p - 1][12] if i == -1 else name[i])
                while nb(cursor - 1) == 32:
                    cursor -= 1
                    name[cursor] = 0
                base = NAMES + p * 13
                kids.append(D.kid(FILTER, [base], 0))
                kids.append(D.kid(NTFA, [base], r.randrange(21)))
            elif cursor < 12 and (cell != -3 or cursor > 0):
                pass
        elif edge & 4:
            kids.append(D.kid(PLAY, [edge]))
        out.append({'args': [p], 'words': w, 'kids': kids})
    return out
