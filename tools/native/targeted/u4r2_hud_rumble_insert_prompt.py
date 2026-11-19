"""Seeds for hud_rumble_insert_prompt (0x80106874): the width limit by player count (3 or more: 160, 2: 240, else 320) at lim + 7, lim + 8 and lim + 9 (the
second font above lim + 8), the per-player rule (game-state bit 0x200000, walk_disable, the pak flag of the player's port) with and without an existing box
(create, keep, release), and the blit end (game-state bit 0x400000: the anim word cleared, the hide byte set once). Entry only; the reference records the
result (seed_cases.py); the declared callee log is checked."""
BLIT = 0x80146210 + 64 * 2
LOCK = 0x801461D0
NPLAYERS = 0x80151AD0          # s16 (high half of the word)
GSTATE = 0x801174B4
WALK = 0x801170FC
STRS = 0x8017A4E4              # lang_text.strs (a pointer into lang_data)
TAB = 0x8019D600
MSG = 0x8019DA00
ANCHOR = 0x80115F88            # hud_name_pos: x, y words per flat entry n * 4 + i
PLAYERS = 0x8014A118
PAKS = 0x80144030              # PakState, stride 0x304; rumble_pak is the byte at +6
BOXES = 0x80154350
PAIRS = 0x80116198
RECV, SEND, FONT, WIDTH, LINE, CREATE, PAIR, RELEASE, UPDATE = (0x80007270, 0x800075E0, 0x800B4200, 0x800B3FA4, 0x800B3F50, 0x800B3B4C, 0x800DC794,
                                                                 0x800DC720, 0x80094EC8)
LINE_H = 12


def seeds(D):
    out = []

    def one(n, w, gstate, walk, ports, paks_flag, boxes, hide0=0):
        words = {BLIT + 0x18: hide0 << 8, GSTATE: gstate, NPLAYERS: n << 16, WALK: walk, STRS: TAB, TAB + 904: MSG}
        for i in range(4):
            words[PLAYERS + 76 * i] = ports[i] << 16
            words[ANCHOR + (n * 4 + i) * 8] = 60 + 40 * i + n
            words[ANCHOR + (n * 4 + i) * 8 + 4] = 70 + 20 * i + n
            words[BOXES + 4 * i] = boxes[i]
        for p in range(4):
            words[PAKS + 0x304 * p + 4] = paks_flag[p] << 8
        lim = 160 if n >= 3 else 240 if n >= 2 else 320
        kids = [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [11]), D.kid(SEND, [LOCK, 0, 0]), D.kid(WIDTH, [MSG, 0xFFFFFFFF], w)]
        if lim + 8 < w:
            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [12]), D.kid(SEND, [LOCK, 0, 0]), D.kid(WIDTH, [MSG, 0xFFFFFFFF], w)]
        kids.append(D.kid(LINE, [], LINE_H))
        for i in range(n):
            if (gstate & 0x200000) and walk == 0 and paks_flag[ports[i]] == 0:
                if boxes[i] == 0:
                    x, y = 60 + 40 * i + n, 70 + 20 * i + n
                    hw, hh = w // 2, LINE_H // 2
                    kids.append(D.kid(CREATE, [x - hw - 8, y - hh - 4, hw + x + 8, hh + y + 4, 255, 0, i, 1], 0x80116DE4 + 32 * i))
                    kids.append(D.kid(PAIR, [0x80116DE4 + 32 * i, PAIRS + 8 * i, PAIRS + 8 * i + 4]))
            elif boxes[i] != 0:
                kids.append(D.kid(RELEASE, [boxes[i]]))
        if gstate & 0x400000 and hide0 != 1:
            kids.append(D.kid(UPDATE, [BLIT]))
        out.append({'args': [BLIT], 'words': words, 'kids': kids})

    for n in (1, 2, 3, 4):
        lim = 160 if n >= 3 else 240 if n >= 2 else 320
        for w in (lim + 7, lim + 8, lim + 9, 5):
            one(n, w, 0, 0, (0, 1, 2, 3), (0, 0, 0, 0), (0, 0, 0, 0))
    for n in (1, 2, 3, 4):
        z = (0, 0, 0, 0)
        one(n, 50, 0x200000, 0, (0, 1, 2, 3), z, z)
        one(n, 50, 0x200000, 0, (0, 1, 2, 3), (1, 0, 1, 0), z)
        one(n, 50, 0x200000, 0, (3, 2, 1, 0), (0, 1, 0, 1), (0x80116E00, 0, 0x80116E40, 0))
        one(n, 50, 0x200000, 1, (0, 1, 2, 3), z, (0x80116E00, 0x80116E20, 0, 0))
        one(n, 50, 0x200000, 0, (0, 1, 2, 3), z, (0x80116E00, 0x80116E20, 0x80116E40, 0x80116E60))
        one(n, 50, 0, 0, (0, 1, 2, 3), z, (0x80116E00, 0, 0x80116E40, 0))
        one(n, 50, 0x600000, 0, (0, 1, 2, 3), z, z)
        one(n, 50, 0x400000, 0, (0, 1, 2, 3), z, z, 1)
    return out
