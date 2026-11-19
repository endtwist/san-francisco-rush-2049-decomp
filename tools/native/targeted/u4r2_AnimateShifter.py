"""Seeds for AnimateShifter (0x800EF288): one to four players with the shifter on or off, automatic transmission (skip), a locked place (skip) and the gear letters
R (-1), N (0) and a digit. The recorded cases of the sessions are all idle (no player is drawn). Entry only; the reference records the result (seed_cases.py); the
declared callee log is checked. Words: player count, hud shifter flag, cars[i] (autotrans +0xA, gear +0x730, slot +0x7C6), game_car[slot].place_locked +0xEF, the
anchor table, the language string table inside lang_data."""
import struct

LOCK = 0x801461D0
NPLAYERS = 0x80151AD0          # s16 (high half of the word)
SHIFTER_ON = 0x80161394        # s8 (high byte of the word)
CARS = 0x8014A250              # stride 0x808
GAME_CAR = 0x80152818          # stride 952
ANCHOR = 0x80115BC8            # hud_shifter_pos: x word, y halfword at +6; entry n * 4 + i, 8 bytes
STRS = 0x8017A4E4
TAB = 0x8019D600
NAME = 0x8019DA00
STACK = 0x8081A688
DEPTH, RECV, SEND, FONT, WIDTH, COLOR, DRAW = 0x800B65B4, 0x80007270, 0x800075E0, 0x800B4200, 0x800B3FA4, 0x800B74A0, 0x800B71D4
KIND_F = 102


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    out = []

    def sg(x):
        return x & 0xFFFFFFFF

    def one(n, on, cfg):
        """cfg[i] = (autotrans, locked, gear); the car's slot is i"""
        words = {NPLAYERS: n << 16, SHIFTER_ON: on << 24, STRS: TAB, TAB + 0x330: NAME}
        for i in range(4):
            at, locked, gear = cfg[i]
            c = CARS + 0x808 * i
            words[c + 8] = at << 8
            words[c + 0x730] = (gear & 0xFF) << 24
            words[c + 0x7C4] = i
            words[GAME_CAR + 952 * i + 0xEC] = locked
            e = ANCHOR + (n * 4 + i) * 8
            words[e] = 100 + 30 * i + n
            words[e + 4] = 40 + 5 * i + n
        d0 = D.kid(DEPTH, [])
        d0['args'] = [(KIND_F, fbits(0.0))]
        d1 = D.kid(DEPTH, [])
        d1['args'] = [(KIND_F, fbits(-1.0))]
        kids = [d0, D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [0xA if n == 1 else 0xB if n == 2 else 0xC]), D.kid(SEND, [LOCK, 0, 0])]
        w = 33
        for i in range(n):
            at, locked, gear = cfg[i]
            if not on or at != 0 or locked == 1:
                continue
            x = 100 + 30 * i + n - 4
            y = 40 + 5 * i + n
            x2 = 100 + 30 * i + n + 4
            ch = ord('R') if gear == -1 else ord('N') if gear == 0 else gear + 0x30
            kids += [D.kid(COLOR, [0]), D.kid(WIDTH, [NAME, 0xFFFFFFFF], w), D.kid(DRAW, [sg((x + 1 - w) & 0xFFFF), sg(y + 1), NAME]),
                     D.kid(COLOR, [1]), D.kid(WIDTH, [NAME, 0xFFFFFFFF], w), D.kid(DRAW, [sg((x - w) & 0xFFFF), sg(y), NAME]),
                     D.kid(COLOR, [0]), D.kid(DRAW, [x2 + 1, y + 1, STACK]), D.kid(COLOR, [14]), D.kid(DRAW, [x2, y, STACK])]
        kids.append(d1)
        out.append({'args': [0], 'words': words, 'kids': kids})

    plain = [(0, 0, 3)] * 4
    for n in (1, 2, 3, 4):
        one(n, 0, plain)
        one(n, 1, plain)
        one(n, 1, [(0, 0, -1), (0, 0, 0), (0, 0, 5), (0, 0, 1)])
        one(n, 1, [(1, 0, 3), (0, 0, 3), (1, 0, 3), (0, 0, 2)])
        one(n, 1, [(0, 1, 3), (0, 0, 3), (0, 1, 3), (0, 0, -1)])
        one(n, 1, [(0, 0, 0), (1, 1, 3), (0, 0, 4), (1, 0, 3)])
    return out
