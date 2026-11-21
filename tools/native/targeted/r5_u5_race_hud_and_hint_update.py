"""Seeds for race_hud_and_hint_update (0x800F0100): the sessions run the start-up path once per race and never turn the hint box on (debug_flags bit 3 and the word
0x80138660 clear). The entry is the HUD blit word (zero: start-up), the game state (bit 3 and bit 25 variants), the expansion pak byte, the track, the player count, the game
mode, the hint switch word, the race timer, the next-hint time, the hint period, the random seed, the hint index, the 13 x 11 hint line pointers (a null ends a hint) and the
menu-asset title table, and the answers of the callees (NewMultiBlit, text_width, viGetTimeToDeadline). The calls are NewMultiBlit, the overlay function 0x803925D0, viScheduleTick,
viGetTimeToDeadline, the text lock, text_font_set, text_width, ui_boxes_release_all and ui_box_create (the declared log); a small model of the function in Python computes
it (floats with single-precision rounding). Entry only; the reference records the result (seed_cases.py)."""
import random
import struct

RECV, SEND, FONT, WIDTH = 0x80007270, 0x800075E0, 0x800B4200, 0x800B3FA4
MBLIT, OVL, VISCHED, VIDEAD, RELEASE, BOXCREATE = 0x800B37E8, 0x803925D0, 0x800014F0, 0x80001578, 0x800B45BC, 0x800B3B4C
LOCK = 0x801461D0
TAB, HTAB, STAB = 0x8019D600, 0x8019E000, 0x8019E100
HDR, STRINGS = 0x8017A4EC, 0x8017A4F0
BLIT_MAIN, GSTATE, TIMER, NEXT, PER, SEED, HINT, SWITCH = 0x80154198, 0x801174B4, 0x8002EB90, 0x80154644, 0x8015462C, 0x8011735C, 0x80154394, 0x80138660
LINES = 0x80114A0C
TEMPLATE = {'addr': 0x800F0100, 'sym': b'game/physics/race_hud_and_hint_update.c', 'ret': 'v', 'sp': 0x8081A538}


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def fromb(b):
    return struct.unpack('>f', struct.pack('>I', b))[0]


def seth(w, addr, v):
    a = addr & ~3
    sh = 16 - 8 * (addr & 2)
    w[a] = (w.get(a, 0) & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


def setb(w, addr, v):
    a = addr & ~3
    sh = 24 - 8 * (addr & 3)
    w[a] = (w.get(a, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def lock(D, font):
    return [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [font], 5), D.kid(SEND, [LOCK, 0, 0])]


def s32(v):
    return ((v + 0x80000000) & 0xFFFFFFFF) - 0x80000000


def seeds(D):
    out = []
    r = random.Random(0x4D50)
    for n in range(420):
        w = {}
        init = r.random() < 0.55
        w[BLIT_MAIN] = 0 if init else 0x1234
        gs = r.choice([0, 8, 0x2000000, 0x2000008, 8, 0x800, 0x2000800, 0xC])
        w[GSTATE] = gs
        flag = r.choice([0, 1, 0x80])
        setb(w, 0x80156994, flag)
        track = r.choice([0, 3, 5, 6, 7])
        setb(w, 0x8014978C, track)
        nplay = r.choice([1, 2, 3, 4])
        seth(w, 0x80151AD0, nplay)
        mode = r.choice([0, 2, 4, 6, 6, 1])
        w[0x8014A110] = mode
        sw = r.choice([0, 1, 1, 7])
        w[SWITCH] = sw
        timer = f32(r.choice([0.0, 3.5, 100.25, 1234.5]))
        w[TIMER] = bits(timer)
        hint = r.randrange(12)
        w[HINT] = hint
        nxt = f32(timer + r.choice([-5.0, 0.0, 2.0]))
        w[NEXT] = bits(nxt)
        per = f32(r.choice([2.0, 7.5, 0.5]))
        w[PER] = bits(per)
        seed = r.getrandbits(32)
        w[SEED] = seed
        seth(w, HTAB, 4)
        w[HDR] = HTAB
        w[STRINGS] = STAB
        for k in range(13):
            w[STAB + 16 + k * 4] = 0x8019DC00 + 0x20 * k
        kids = []
        mb = lambda cue, k: D.kid(MBLIT, [0, 0, cue, k], 0x40 + len(kids))
        if init:
            if (gs << 6) & 0x80000000 or gs & 8:
                kids.append(mb(0x80115A44, 1))
            else:
                if flag != 0 or track >= 6:
                    if nplay == 2:
                        kids.append(mb(0x801159FC, 1))
                    elif nplay == 3:
                        kids.append(mb(0x80115A20, 1))
                if mode == 6 or mode == 4:
                    kids.append(D.kid(OVL, [0]))
                else:
                    kids.append(mb(0x80114C58, 0x59))
                kids.append(mb(0x801158DC, 8))
        run = True
        if not (gs & 8):
            run = False
        elif sw == 0:
            run = False
        if run:
            hint_now = hint
            if init:
                hint_now = -1
                kids.append(D.kid(VISCHED, [('f', bits(90.0))]))
                tt = f32(r.choice([13.0, 26.0, 65.0]))
                k = D.kid(VIDEAD, [])
                k['ret'] = (0, 0, bits(tt), 0)
                kids.append(k)
                per = f32(tt / 13.0)
                nxt = timer
            if not (nxt <= timer):
                run = False
        if run:
            lcg = (seed * 0x41C64E6D + 0x3039) & 0xFFFFFFFF
            hint_now += 1
            rr = f32(float((s32(lcg) >> 16) & 0x7FFF))
            q = f32(f32(rr * 4.0) / 32768.0)
            corner = int(q)
            kids += lock(D, 11)
            # the hint tables: hint_now selects the title and the lines (the entry words for the table of this hint)
            title = 0x8019DC00 + 0x20 * hint_now
            wt = r.randint(8, 200)
            kids.append(D.kid(WIDTH, [title, -1], wt))
            wmax = wt
            cnt = r.choice([0, 1, 3, 7, 10])
            lines = [0x8019DD00 + 0x40 * hint_now + 4 * k for k in range(cnt)]
            for k in range(11):
                w[LINES + hint_now * 44 + 4 * k] = lines[k] if k < cnt else 0
            for k in range(cnt):
                wl = r.randint(8, 200)
                kids.append(D.kid(WIDTH, [lines[k], -1], wl))
                if wmax < wl:
                    kids.append(D.kid(WIDTH, [lines[k], -1], wl))
                    wmax = wl
            if corner == 0:
                x, y = 0x14, 0x14
            elif corner == 1:
                x, y = 0x118 - wmax, 0x14
            elif corner == 2:
                x, y = 0x14, 0x91 - cnt * 10
            else:
                x, y = 0x118 - wmax, 0x91 - cnt * 10
            kids.append(D.kid(RELEASE, [0]))
            kids.append(D.kid(BOXCREATE, [x, y, x + wmax + 0x14, cnt * 10 + y + 0x20, 0xC0, 0, 0, 0], 3))
            # the title table entry for this hint (header halfword 0 = 4: strings[4 + hint])
            w[STAB + 16 + hint_now * 4] = title
        out.append({'args': [], 'words': w, 'kids': kids})
    return out
