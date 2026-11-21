"""Seeds for prompt_box_update (0x800DD4AC): no session calls it. The seeds state the entry of a call (the player, the three flag bytes of the caller's frame, the poll
callback address or none, the two prompt box slots of the player with every mode 0..16, the two pad words, the game state word, the retrace tick, the language tables the
strings come from) and the callee log the original makes for that entry: the poll callback and prompt_box_mode_clear (which clears the mode word of the slot it names), then
either the claim of a free slot (player_state_set / player_mode_set for the four players and process_inputs) or the lock / font / colour / sprintf / text_width / text_draw
prologue and the calls of the slot's mode. The log is written from the original's code (game/input/prompt_box_update.c of the merge base). Entry only: the reference
records the result (seed_cases.py)."""
import random
import dcc_lib as D

TEMPLATE = {'addr': 0x800DD4AC, 'sym': b'prompt_box_update', 'ret': 'v', 'sp': 0x8081A000}
BOXES = 0x80153FD8
EDGE = 0x8015694C
CUR = 0x80156944
GSTATE = 0x801174B4
TICK = 0x8002EB64
LANG = 0x8017A4E0
LANG_DATA = 0x8019D500
STRS = LANG_DATA                   # the table of strings: entries at the offsets the function reads
HEADER = LANG_DATA + 0x400         # the index table: halfwords at +48, +50, +52
TABLE = LANG_DATA + 0x800          # the string entries the indices name
FLAGS = 0x8081A300                 # the caller's three flag bytes (stack words)
POLL = 0x8039A24C
SP = 0x8081A000
FA = (SP - 1768) & ~7
LOCK = 0x801461D0

A_RECV, A_SEND, A_FONT, A_COLOR = 0x80007270, 0x800075E0, 0x800B4200, 0x800B74A0
A_SPRINTF, A_WIDTH, A_DRAW, A_WRAPPED = 0x80004990, 0x800B3FA4, 0x800B71D4, 0x800BE078
A_STRCPY, A_STRCAT = 0x800BE6A4, 0x800BE4F0
A_TEXTDRAW, A_TITLE, A_TWO, A_THREE = 0x800DD0C0, 0x800DC88C, 0x800DCDF4, 0x800DC99C
A_CLEAR, A_LEFTRIGHT, A_PLAY, A_UPDOWN, A_SND = 0x800DD45C, 0x800B5F88, 0x800B5FC4, 0x800B5F4C, 0x80092360
A_STATE, A_MODE, A_INPUTS = 0x800C9158, 0x800C84C0, 0x800C997C

STR_OFFS = [404, 408, 424, 428, 432, 436, 440, 444, 448, 452, 456, 460, 472, 476, 480, 484, 944]
CAT = {1: 0x80121070, 3: 0x80121074, 4: 0x80121078, 6: 0x8012107C, 9: 0x80121080, 15: 0x80121088}
FMT = 0x80121060


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s8(v):
    v &= 0xFF
    return v - 0x100 if v & 0x80 else v


def cdiv2(v):
    return -((-v) // 2) if v < 0 else v // 2


def u32(v):
    return v & 0xFFFFFFFF


def seeds(_):
    rnd = random.Random(2049 + 0x800DD4AC)
    out = []

    def one(player, slots, edge, cur, gstate, tick, poll, poll_ret, hdr, wid):
        """slots: two dicts (busy, enabled, unk_2, present, mode, arg[4], deadline, primary[4], secondary[4], noise)"""
        words = {}
        kids = []
        S = [dict(s) for s in slots]
        entries = {}
        for k, o in enumerate(STR_OFFS):
            entries[o] = 0x8019D800 + 0x40 * k + rnd.randrange(4) * 4
            words[STRS + o] = entries[o]
        words[LANG + 4] = STRS
        words[LANG + 12] = HEADER
        words[LANG + 16] = TABLE
        words[HEADER + 48] = (hdr[0] << 16) | hdr[1]
        words[HEADER + 52] = (hdr[2] << 16) | rnd.randrange(65536)
        tab = {}
        for i in range(0, 64):
            tab[i] = 0x8019E000 + 0x30 * i + rnd.randrange(8) * 4
            words[TABLE + 4 * i] = tab[i]

        def menu(idx, plus):
            i = hdr[(idx - 48) // 2] + plus
            return tab[i]

        base = BOXES + 88 * player
        for j in range(2):
            a = base + 44 * j
            s = S[j]
            words[a] = (s['busy'] << 24) | (s['enabled'] << 16) | (s['unk_2'] << 8) | rnd.randrange(256)
            words[a + 4] = s['primary']
            words[a + 8] = s['secondary']
            words[a + 12] = rnd.getrandbits(32)
            words[a + 16] = (s['present'] << 24) | rnd.getrandbits(24)
            words[a + 20] = u32(s['mode'])
            words[a + 24] = ((s['arg'][0] & 0xFFFF) << 16) | (s['arg'][1] & 0xFFFF)
            words[a + 28] = ((s['arg'][2] & 0xFFFF) << 16) | (s['arg'][3] & 0xFFFF)
            words[a + 32] = rnd.getrandbits(32)
            words[a + 36] = rnd.getrandbits(32)
            words[a + 40] = s['deadline']
        # the other players' slots hold other values (no write may reach them)
        for p in range(4):
            if p != player:
                for j in range(2):
                    a = BOXES + 88 * p + 44 * j
                    words[a + 20] = rnd.getrandbits(32)
                    words[a] = rnd.getrandbits(32)
        words[EDGE] = edge
        words[CUR] = cur
        words[GSTATE] = gstate
        words[TICK] = tick
        words[FLAGS] = rnd.getrandbits(32)
        words[FLAGS + 4] = rnd.getrandbits(32)
        fa, fb, fd = FLAGS + 0, FLAGS + 1, FLAGS + 2

        def K(addr, args=(), ret=0, chg=()):
            kids.append(D.kid(addr, list(args), ret, chg))

        def font():
            K(A_RECV, [LOCK, 0, 1])
            K(A_FONT, [11])
            K(A_SEND, [LOCK, 0, 0])

        def toggle(idx):
            s = S[idx]
            if s['edge'] & 3072:
                K(A_LEFTRIGHT, [s['edge']])
                s['enabled'] = 0 if s['enabled'] else 1
            if s['edge'] & 2:
                K(A_SND, [37, 0, 1, 0])
                s['busy'] = 1

        def mark_done(idx):
            s = S[idx]
            if s['edge'] & 7:
                K(A_PLAY, [s['edge']])
                s['busy'] = 1

        def compose(buf, first, joiner, second):
            K(A_STRCPY, [buf, first])
            K(A_STRCAT, [buf, joiner])
            K(A_STRCAT, [buf, second])

        if poll:
            K(POLL, [], poll_ret)
            if poll_ret:
                K(A_CLEAR, [player], 0, [(base + 44 + 20 if S[1]['mode'] else base + 20, 0)] if (S[1]['mode'] or S[0]['mode']) else [])
                if S[1]['mode']:
                    S[1]['mode'] = 0
                elif S[0]['mode']:
                    S[0]['mode'] = 0
        for s in S:
            s['edge'] = 0
        idx = 1
        claimed = False
        slot = None
        while True:
            s = S[idx]
            if s['mode'] != 0:
                slot = idx
                break
            if s['busy'] == 0:
                claimed = True
                slot = idx
                break
            idx -= 1
            if idx < 0:
                break
        args = [player, fa, fb, fd, POLL if poll else 0]
        if slot is None:
            return {'args': args, 'words': words, 'kids': kids}
        s = S[slot]
        if claimed:
            for i in range(4):
                K(A_STATE, [i, s8(s['primary'] >> (24 - 8 * i))])
                K(A_MODE, [i, s8(s['secondary'] >> (24 - 8 * i))])
            K(A_INPUTS)
            return {'args': args, 'words': words, 'kids': kids}
        s['edge'] = edge
        for _ in range(2):
            font()
            K(A_COLOR, [1])
        K(A_SPRINTF, [FA, FMT, player + 1], 3)
        K(A_WIDTH, [FA, 0xFFFFFFFF], wid)
        x = s16(cdiv2(s['arg'][2]) + s['arg'][0])
        K(A_DRAW, [u32(s16(u32(x) - (wid >> 1))), u32(s['arg'][1]), FA])
        mode = s['mode']
        a0, a1, a2, a3 = s['arg']
        if mode == 1:
            toggle(slot)
            font()
            K(A_COLOR, [1])
            compose(FA + 76, entries[404], CAT[1], entries[408])
            v1 = s16(a3 - 20)
            K(A_WRAPPED, [u32(s16(cdiv2(a2) + a0)), u32(s16(cdiv2(v1) + a1 + 20)), a2, v1, 0xFFFFFFFF, 0, FA + 76])
            font()
        elif mode == 2:
            if not (gstate & 2080636926):
                toggle(slot)
            else:
                mark_done(slot)
            K(A_TEXTDRAW, [player, slot])
        elif mode == 3:
            toggle(slot)
            compose(FA + 372, entries[428] if s['present'] == 0 else entries[424], CAT[3], entries[432])
            K(A_TWO, [s['enabled'], player, slot, FA + 372, menu(50, 0), entries[944]])
        elif mode == 4:
            mark_done(slot)
            compose(FA + 700, entries[436], CAT[4], entries[440])
            K(A_TITLE, [player, slot, FA + 700])
        elif mode == 15:
            mark_done(slot)
            compose(FA + 972, entries[444], CAT[15], entries[408])
            K(A_TITLE, [player, slot, FA + 972])
        elif mode in (5, 7):
            toggle(slot)
            K(A_TWO, [s['enabled'], player, slot, entries[444], menu(52, 1), entries[944]])
        elif mode == 8:
            toggle(slot)
            K(A_TWO, [s['enabled'], player, slot, entries[448], menu(48, 0), menu(48, 1)])
        elif mode == 6:
            toggle(slot)
            compose(FA + 1236, entries[452], CAT[6], entries[456])
            K(A_TITLE, [player, slot, FA + 1236])
        elif mode == 9:
            mark_done(slot)
            compose(FA + 1500, entries[460], CAT[9], entries[440])
            K(A_TITLE, [player, slot, FA + 1500])
        elif mode == 10:
            e = s['edge']
            if e & 2048:
                K(A_UPDOWN, [e])
                if s['enabled']:
                    s['enabled'] = 0
                    s['unk_2'] = 1
                elif s['unk_2']:
                    s['unk_2'] = 0
                else:
                    s['enabled'] = 1
            if e & 1024:
                K(A_UPDOWN, [e])
                if s['enabled']:
                    s['enabled'] = 0
                elif s['unk_2']:
                    s['unk_2'] = 0
                    s['enabled'] = 1
                else:
                    s['unk_2'] = 1
            if e & 2:
                K(A_SND, [37, 0, 1, 0])
                s['busy'] = 1
            K(A_THREE, [s['enabled'], player, slot, s['unk_2'], entries[472], entries[944], menu(52, 0), menu(52, 1)])
        elif mode in (11, 12, 13):
            if s['deadline'] < tick:
                s['busy'] = 1
            K(A_TITLE, [player, slot, entries[{11: 476, 12: 480, 13: 484}[mode]]])
        elif mode == 14:
            s['busy'] = 1
        if s['busy']:
            for i in range(4):
                K(A_STATE, [i, s8(s['primary'] >> (24 - 8 * i))])
                K(A_MODE, [i, s8(s['secondary'] >> (24 - 8 * i))])
            K(A_INPUTS)
        return {'args': args, 'words': words, 'kids': kids}

    def slot(mode, busy, rnd=rnd):
        return {'busy': busy, 'enabled': rnd.randrange(2), 'unk_2': rnd.randrange(2), 'present': rnd.randrange(2), 'mode': mode,
                'arg': [rnd.choice([0, 10, 33, 100, 320, -5, -64, 641, 0x7FFF, -0x8000, 7]) for _ in range(4)],
                'deadline': rnd.choice([0, 1, 99, 100, 101, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, rnd.getrandbits(32)]),
                'primary': rnd.getrandbits(32), 'secondary': rnd.getrandbits(32)}

    edges = [0, 1, 2, 3, 4, 7, 8, 1024, 2048, 3072, 1026, 2050, 3074, 0x400004, 0xFFFFFFFF, 0x80000000, 2048 | 1024 | 2, 0x1FFFFFFF]
    gstates = [0, 1, 2, 0x7C03FFFE, 0x7C03FFFF, 0x80000000, 0x00000001, 0x00040000, 0x7C000000, 0x00010000, 0xFFFFFFFF]
    modes = list(range(0, 17)) + [-1, 31, 0x10000]
    for player in (0, 1, 2, 3):
        for mode1 in modes:
            for mode0 in (0, 3, 10, 11, 16):
                if mode1 == 0 and mode0 not in (0, 3, 11):
                    continue
                for busy1 in (0, 1):
                    for busy0 in (0, 1):
                        if rnd.random() < 0.7:
                            continue
                        hdr = [rnd.randrange(1, 40) for _ in range(3)]
                        tick = rnd.choice([100, 0, 1, 99, 0x7FFFFFFF, 0x80000000, rnd.getrandbits(32)])
                        poll = rnd.random() < 0.3
                        out.append(one(player, [slot(mode0, busy0), slot(mode1, busy1)], rnd.choice(edges), rnd.getrandbits(32), rnd.choice(gstates), tick,
                                       poll, rnd.randrange(3), hdr, rnd.randrange(300)))
    # every mode with each slot as the one in use (the other slot idle or busy), the edge words that drive modes 1 to 10 and the tick on both sides of the deadline
    for player in (0, 1, 2, 3):
        for mode in range(1, 17):
            for which in (0, 1):
                for e in edges:
                    for g in (0, 0x7C03FFFE, 0x00000004):
                        sl = [slot(0, rnd.randrange(2)), slot(0, rnd.randrange(2))]
                        sl[which] = slot(mode, rnd.randrange(2))
                        if which == 0:
                            sl[1] = slot(0, 1)       # slot 1 in use but with no mode: the search goes on to slot 0
                        if rnd.random() < 0.6:
                            continue
                        dl = sl[which]['deadline']
                        tick = rnd.choice([dl, (dl + 1) & 0xFFFFFFFF, (dl - 1) & 0xFFFFFFFF, 100])
                        out.append(one(player, sl, e, rnd.getrandbits(32), g, tick, False, 0, [rnd.randrange(1, 40) for _ in range(3)], rnd.randrange(300)))
    return out
