"""Seeds of round 2 batch B7 for the HUD blit callbacks: hud_crossbones_anim (0x80105DA8), hud_elapsed_bg_anim (0x801073D8),
hud_laptime_box_anim (0x80108154), hud_laptime_popup_anim (0x801084D4), hud_odometer_anim (0x80106D94).

The 22 sessions never show the crossbones (elimination off), draw an odometer digit from a non-zero distance past a carry, run the lap
box or popup with a fading timer or play with units in kilometres; the seeds state the entries that reach those branches: the player
count, the state flags, the timers and distances, the finished flags and the hide byte the blit starts with. Entry only: the reference
records exit words and return values; the declared callee log (the registry calls the function makes, with their arguments and the
widths the font calls answer) is checked by the harness (seed_cases.py). Stack addresses in a callee argument are any stack address.
"""
import struct

BLITS = 0x80146210
UPDATE = 0x80094EC8
RECV = 0x80007270
SEND = 0x800075E0
FONT_SET = 0x800B4200
CHAR_WIDTH = 0x800BDDFC
SPACING_SET = 0x800B41C0
LINE_HEIGHT = 0x800B3F50
DEPTH_SET = 0x800B65B4
COLOR_SET = 0x800B74A0
TEXT_DRAW = 0x800B71D4
FADE_SET = 0x800ED66C
QUEUE = 0x801461D0
STACK = 0x8081A010
KIND_F = 102

NPLAYERS = 0x80151AD0       # s16, high half
GSTATE = 0x801174B4
CLOCK_ON = 0x8015723C       # s8, high byte
ELIM = 0x80142760           # s8, high byte
CARS_SLOT = 0x8014AA14      # + 2056 * i, the s16 slot in the low half
LOCKED = 0x80152904         # + 952 * car, the byte place_locked_EF is the low byte
ODO = 0x80152920            # + 952 * car, f32
TIMER = 0x80142740          # + 4 * i, f32
SPLIT = 0x80142770          # + 4 * i, f32
TICK_DT = 0x8002EB94        # f32
WALK_DISABLE = 0x801170FC
GAME_MODE = 0x8014A110
METRIC = 0x80146110         # options.metric: byte 1 of the word
ODO_ON = 0x8015F734         # s8, high byte
ALPHA_WORD = 0x80116184     # unk_80116187: the low byte
CROSS_POS = 0x801160C8
LAP_POS = 0x80115EA8
ODO_POS = 0x80115AE8
ELAPSED_POS = 0x80115C88


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def blit_words(blit, hide, anim_id, width=24, anim_func=0):
    return {blit + 0x14: (width << 16) | 20, blit + 0x18: (hide & 0xFF) << 8, blit + 0x28: anim_func, blit + 0x2C: anim_id}


def anchor_words(base, idx, x, y):
    return {base + idx * 8: x & 0xFFFFFFFF, base + idx * 8 + 4: y & 0xFFFFFFFF}


def upd(D, blit):
    return D.kid(UPDATE, [blit])


def font_kids(D, n, w56, old, w58):
    return [D.kid(RECV, [QUEUE, 0, 1]), D.kid(FONT_SET, [1 if n == 1 else 2]), D.kid(SEND, [QUEUE, 0, 0]),
            D.kid(CHAR_WIDTH, [56], w56), D.kid(SPACING_SET, [0], old), D.kid(CHAR_WIDTH, [58], w58), D.kid(SPACING_SET, [old & 0xFF if old >= 0 else old])]


def crossbones(D):
    out = []
    blit = BLITS + 64 * 5
    for elim in (0, 1):
        for n in (1, 2, 3, 4):
            for player in (0, 1, 2, 3):
                for locked in (0, 1):
                    for hide0 in (0, 1):
                        slot = (player + 1) % 4
                        words = {NPLAYERS: n << 16, ELIM: elim << 24, CARS_SLOT + 2056 * player: slot, LOCKED + 952 * slot: locked,
                                 LOCKED + 952 * player: 1 - locked}
                        words.update(blit_words(blit, hide0, player, 30 + player))
                        for i in range(16):
                            words.update(anchor_words(CROSS_POS, i, 100 + i, 50 + 3 * i))
                        hidden = elim == 0 or player >= n or locked == 1
                        kids = []
                        if hidden:
                            if hide0 != 1:
                                kids.append(upd(D, blit))
                        else:
                            kids.append(upd(D, blit))
                        out.append({'args': [blit], 'words': words, 'kids': kids})
    return out


def elapsed(D):
    out = []
    blit = BLITS + 64 * 7
    for mode in (0, 1, 2, 3):
        for n in (1, 2, 3, 4):
            for gs in (0, 8, 0x400000, 0x400008):
                for clock in (0, 1):
                    for hide0 in (0, 1):
                        words = {NPLAYERS: n << 16, GSTATE: gs, CLOCK_ON: clock << 24, ALPHA_WORD: 0x6B}
                        words.update(blit_words(blit, hide0, mode))
                        for i in range(4):
                            words.update(anchor_words(ELAPSED_POS, i, 200 + 10 * i, 20 + i))
                        kids = []
                        d1 = int((mode == 1 and n >= 2) or (mode == 2 and n < 2))
                        hide = hide0
                        if d1 != hide:
                            kids.append(upd(D, blit))
                            hide = d1
                        if hide:
                            out.append({'args': [blit], 'words': words, 'kids': kids})
                            continue
                        d2 = int((gs & 8) != 0 or (gs & 0x400000) == 0 or clock == 0)
                        if d2 != hide:
                            kids.append(upd(D, blit))
                            hide = d2
                        if hide:
                            out.append({'args': [blit], 'words': words, 'kids': kids})
                            continue
                        kids += font_kids(D, n, 9, 2, 11)
                        kids.append(upd(D, blit))
                        out.append({'args': [blit], 'words': words, 'kids': kids})
    return out


TIMERS = (0x00000000, 0x00800000, 0x00FFFFFF, 0x01000000, 0x3F000000, 0x3F800000, 0x40000000, 0x40400000, 0x40A00000, 0xBF800000)


def laptime_box(D):
    out = []
    blit = BLITS + 64 * 9
    for player in (0, 1, 3, 4):
        for n in (1, 2, 4):
            for gs in (0, 8):
                for clock in (0, 1):
                    for tbits in TIMERS:
                        for locked in (0, 1):
                            for hide0 in (0, 1):
                                words = {NPLAYERS: n << 16, GSTATE: gs, CLOCK_ON: clock << 24, TIMER + 4 * player: tbits,
                                         LOCKED + 952 * player: locked}
                                words.update(blit_words(blit, hide0, player, 40))
                                for i in range(16):
                                    words.update(anchor_words(LAP_POS, i, 160 + i, 220 + 2 * i))
                                kids = []
                                if player >= n:
                                    if hide0 != 1:
                                        kids.append(upd(D, blit))
                                    out.append({'args': [blit], 'words': words, 'kids': kids})
                                    continue
                                hide = int(gs & 8 != 0 or clock == 0 or (tbits >> 24) == 0 or locked == 1)
                                if hide != hide0:
                                    kids.append(upd(D, blit))
                                if not hide:
                                    kids += font_kids(D, n, 9, 2, 11)
                                    kids.append(D.kid(LINE_HEIGHT, [], 14))
                                    kids.append(upd(D, blit))
                                out.append({'args': [blit], 'words': words, 'kids': kids})
    return out


def fkid(D, addr, fbits):
    k = D.kid(addr, [])
    k['args'] = [(KIND_F, fbits)]
    return k


def popup(D):
    out = []
    blit = BLITS + 64 * 11
    times = (0.0, 12.345, 61.5, 599.999, 1234.5, -5.0)
    for n in (1, 2, 3):
        for gs, clock in ((0, 1), (8, 1), (0, 0)):
            for walk in (0, 1):
                for variant in range(6):
                    tmr = [(0.0, 1.0, 2.5, 7.0), (1.0, 0.0, 3.0, 0.5), (4.0, 2.9999, -1.0, 3.0), (2.0, 2.0, 2.0, 2.0),
                           (0.001, 5.0, 0.0, 9.0), (3.0, 3.5, 1.25, 0.75)][variant]
                    lock = [(0, 0, 0, 0), (0, 1, 0, 0), (1, 0, 0, 1), (0, 0, 1, 0), (0, 0, 0, 0), (1, 1, 1, 1)][variant]
                    dt = [0.016, 0.5, 0.0, 1.0, 0.016, 0.25][variant]
                    split = [times[(variant + i) % 6] for i in range(4)]
                    w1raw, old, w2raw = [(9, 2, 11), (0x109, -1, 0x10B), (7, 5, 8), (12, 0, 12), (9, 2, 11), (6, 3, 13)][variant]
                    words = {NPLAYERS: n << 16, GSTATE: gs, CLOCK_ON: clock << 24, WALK_DISABLE: walk, TICK_DT: bits(dt)}
                    for i in range(4):
                        words[TIMER + 4 * i] = bits(tmr[i])
                        words[SPLIT + 4 * i] = bits(split[i])
                        words[LOCKED + 952 * i] = lock[i]
                    for i in range(16):
                        words.update(anchor_words(LAP_POS, i, 150 + 7 * i, 200 + 5 * i))
                    kids = []
                    if (gs & 8) or clock == 0:
                        out.append({'args': [blit], 'words': words, 'kids': kids})
                        continue
                    kids.append(fkid(D, DEPTH_SET, bits(0.0)))
                    kids += [D.kid(RECV, [QUEUE, 0, 1]), D.kid(FONT_SET, [1 if n == 1 else 2]), D.kid(SEND, [QUEUE, 0, 0]),
                             D.kid(CHAR_WIDTH, [56], w1raw), D.kid(SPACING_SET, [0], old & 0xFFFFFFFF), D.kid(CHAR_WIDTH, [58], w2raw)]
                    oldb = old & 0xFF
                    oldb = oldb - 256 if oldb > 127 else oldb
                    kids.append(D.kid(SPACING_SET, [oldb & 0xFFFFFFFF]))
                    w1 = (w1raw & 0xFF) + 1
                    w2 = (w2raw & 0xFF) + 1
                    for i in range(n):
                        t = tmr[i]
                        if not walk:
                            t = f32(t - dt)
                        if t <= 0.0 or lock[i] == 1:
                            continue
                        ms = int(f32(split[i] * 1000.0))
                        ms = max(ms, 0)
                        digs = [ms // 600000 + 48, (ms // 60000) % 10 + 48, 58, (ms // 10000) % 6 + 48, (ms // 1000) % 10 + 48, 46,
                                (ms // 100) % 10 + 48, (ms // 10) % 10 + 48, ms % 10 + 48]
                        if t < 3.0:
                            kids.append(fkid(D, FADE_SET, bits(float(int(f32(f32(t * 255.0) / 3.0))))))
                        y = 200 + 5 * ((n - 1) * 4 + i)
                        px = 150 + 7 * ((n - 1) * 4 + i) - (6 * w1 + 2 * w2) // 2
                        for j in range(9):
                            if digs[j] != 58 and digs[j] != 46:
                                kids.append(D.kid(COLOR_SET, [0]))
                                kids.append(D.kid(TEXT_DRAW, [px & 0xFFFF if px >= 0 else (px & 0xFFFF) | 0xFFFF0000, y, STACK + 12]))
                            kids.append(D.kid(COLOR_SET, [22]))
                            kids.append(D.kid(TEXT_DRAW, [px & 0xFFFF if px >= 0 else (px & 0xFFFF) | 0xFFFF0000, y, STACK + 12]))
                            px += (w1 + w2) // 2 if j in (1, 2, 4, 5) else w1
                        kids.append(fkid(D, FADE_SET, bits(-1.0)))
                    kids.append(fkid(D, DEPTH_SET, bits(-1.0)))
                    out.append({'args': [blit], 'words': words, 'kids': kids})
    return out


DISTS = (0.0, 100.0, 5016.0, 5280.0, 52500.0, 527736.0, 1583736.0, 5279999.0, 12345678.0, 3.0e9)


def odometer(D):
    out = []
    blit = BLITS + 64 * 13
    for slot in (0, 1, 2):
        for digit in (0, 1, 2, 3, 4):
            for n in (1, 3):
                for mode in (0, 5):
                    for on in (0, 1):
                        for metric in (0, 1):
                            for locked in (0, 1):
                                for hide0 in (0, 1):
                                    for di, dist in enumerate(DISTS):
                                        plain = on == 1 and locked == 0 and hide0 == 0 and mode == 0
                                        if not (plain or (di == 2 and digit in (0, 3))):
                                            continue
                                        car = (slot + 1) % 3
                                        words = {NPLAYERS: n << 16, GAME_MODE: mode, METRIC: metric << 16, ODO_ON: on << 24,
                                                 CARS_SLOT + 2056 * slot: car, LOCKED + 952 * car: locked, ODO + 952 * slot: bits(dist)}
                                        words.update(blit_words(blit, hide0, (slot << 4) | digit, 24))
                                        for i in range(16):
                                            words.update(anchor_words(ODO_POS, i, 300 + 6 * i, 100 + 4 * i))
                                        kids = []
                                        if not (slot < n) or mode == 5:
                                            if hide0 != 1:
                                                kids.append(upd(D, blit))
                                        else:
                                            hide = int(on == 0 or locked == 1)
                                            if hide != hide0:
                                                kids.append(upd(D, blit))
                                            if not hide:
                                                kids.append(upd(D, blit))
                                        out.append({'args': [blit], 'words': words, 'kids': kids})
    return out
