"""Seeds for hud_player_name_anim (0x80106B3C): the width limit by player count (3 or more: 160, 2: 240, else 320) taken at lim + 7, lim + 8 and
lim + 9 (the second font above lim + 8), and the per-player loop with the game-state bit, walk_disable and the pak flag of the player's port.
Entry only; the reference records the result (seed_cases.py); the declared callee log is checked. The words are the ones the function reads
(blit hide byte, game state, player count, players[i].car whose second byte is the port, the pak table, the anchor table, the colour table,
the language string table inside lang_data)."""
BLIT = 0x80146210 + 64 * 3
LOCK = 0x801461D0
NPLAYERS = 0x80151AD0          # s16 (high half of the word)
GSTATE = 0x801174B4
WALK = 0x801170FC
STRS = 0x8017A4E4              # lang_text.strs (a pointer into lang_data)
TAB = 0x8019D600
NAME = 0x8019DA00
ANCHOR = 0x80115F88            # hud_name_pos: x, y words per flat entry n * 4 + i
COLOURS = 0x801146AC
PLAYERS = 0x8014A118
PAKS = 0x80144030              # PakState, stride 0x304; rumble_pak is the byte at +6
RECV, SEND, FONT, WIDTH, COLOR, DRAW, UPDATE = 0x80007270, 0x800075E0, 0x800B4200, 0x800B3FA4, 0x800B74A0, 0x800B71D4, 0x80094EC8


def seeds(D):
    out = []

    def one(n, w, gstate, walk, ports, paks_flag):
        words = {BLIT + 0x18: 0, GSTATE: gstate, NPLAYERS: n << 16, WALK: walk, STRS: TAB, TAB + 0x388: NAME, 0x80118E20: 0, 0x80118E24: 3}
        for i in range(4):
            words[PLAYERS + 76 * i] = ports[i] << 16
            words[ANCHOR + (n * 4 + i) * 8] = 20 + 10 * i + n
            words[ANCHOR + (n * 4 + i) * 8 + 4] = 30 + 7 * i + n
            words[COLOURS + 4 * i] = 3 + i
        for p in range(4):
            words[PAKS + 0x304 * p + 4] = paks_flag[p] << 8
        lim = 160 if n >= 3 else 240 if n >= 2 else 320
        kids = [D.kid(UPDATE, [BLIT])] if gstate & 0x400000 else []     # (s32)h differs from the hide byte 0: the byte is written (as 0) and UpdateBlit called
        kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [0xB]), D.kid(SEND, [LOCK, 0, 0]), D.kid(WIDTH, [NAME, 0xFFFFFFFF], w)]
        if lim + 8 < w:
            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [0xC]), D.kid(SEND, [LOCK, 0, 0])]
        if (gstate & 0x200000) and walk == 0:
            for i in range(n):
                if paks_flag[ports[i]] == 0:
                    kids += [D.kid(COLOR, [3 + i]), D.kid(DRAW, [20 + 10 * i + n, 30 + 7 * i + n, NAME])]
        out.append({'args': [BLIT], 'words': words, 'kids': kids})

    for n in (1, 2, 3, 4):
        lim = 160 if n >= 3 else 240 if n >= 2 else 320
        for w in (lim + 7, lim + 8, lim + 9, 5):
            one(n, w, 0, 0, (0, 1, 2, 3), (0, 0, 0, 0))
    for n in (1, 2, 3, 4):
        one(n, 50, 0x200000, 0, (0, 1, 2, 3), (0, 0, 0, 0))
        one(n, 50, 0x200000, 0, (0, 1, 2, 3), (1, 0, 1, 0))
        one(n, 50, 0x200000, 0, (3, 2, 1, 0), (0, 1, 0, 1))
        one(n, 50, 0x200000, 1, (0, 1, 2, 3), (0, 0, 0, 0))
        one(n, 50, 0x600000, 0, (0, 1, 2, 3), (0, 0, 0, 0))
    return out
