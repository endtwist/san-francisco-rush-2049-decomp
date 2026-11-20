"""Seeds for RaceStateMachine_Update (0x800DB81C): the sessions reach states 0 and 1 only through a few paths. A model of the original's control flow turns a scenario
(state, menu row, pad edge words, controller records, race clock, state flags, latches, the level object list) into the entry words and the callee log: every state, every
menu row, the up / down / select / back presses, the exits through the teardown and through the control byte, the controller latch and the abort request. Entry only; the
reference (the unconverted port) records the result (seed_cases.py); a scenario whose log differs from the reference's run is dropped."""
import random
import struct

TEMPLATE = {'addr': 0x800DB81C, 'sym': b'game/race/RaceStateMachine_Update.c', 'ret': 'v', 'sp': 0x8081A000}
GSTATE = 0x801170FC
PLAYERS = 0x8014A118
PADS = 0x80156CF0
NPL = 0x80151AD0
SEL = 0x8015698C
MENUROW = 0x80149D98
LATCH = 0x80117350
FLIP = 0x80117354
CLOCK = 0x801543CC
GFLAGS = 0x801174B4
ABORT = 0x80157244
HUD = 0x80114650
CTRLBYTE = 0x80142699
POOLHEAD = 0x80143FD8
SNDMSG = 0x80142DD8


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    rnd = random.Random(1120)

    def build(state, row, edges, conn, npl, sel, clock, gflags, latch, flip, abort, hud, objs, vol=0.25):
        w = {0x8011ED04: 0}
        b = {}

        def setb(a, v):
            b[a] = v & 0xFF

        def setw(a, v):
            for k in range(4):
                setb(a + k, v >> (24 - 8 * k))
        setw(GSTATE, state)
        setw(MENUROW, row)
        for i in range(4):
            setw(PLAYERS + 76 * i + 4, edges[i])
            setb(PADS + 16 * i, conn[i])
        setw(NPL & ~3, (npl << 16) if not (NPL & 2) else npl)
        setw(SEL, sel)
        setw(CLOCK, fb(clock))
        setw(GFLAGS, gflags)
        setb(LATCH, latch)
        setb(FLIP, flip)
        setb(ABORT, abort)
        setb(HUD, hud)
        setw(0x801242A8, fb(vol))
        # level objects: the active list (pool head +0x10 = 0x80143FD8): chain of records of the pool at 0x8014D280 (112 bytes)
        recs = [0x8014D280 + 112 * k for k in range(len(objs))]
        setw(POOLHEAD, recs[0] if recs else 0)
        for k, r in enumerate(recs):
            setw(r, recs[k + 1] if k + 1 < len(recs) else 0)
        for a, v in b.items():
            wa = a & ~3
            w[wa] = w.get(wa, 0) | (v << (24 - 8 * (a & 3)))
        kids = []
        st = state
        sound_n = [0]

        def k(addr, args=(), ret=0, chg=()):
            kids.append(D.kid(addr, list(args), ret, chg))

        def msg(code):
            k(0x80007270, [0x80142728, 0, 1])
            sound_n[0] += 1
            k(0x80091B00, [], SNDMSG + 24 * sound_n[0])
            k(0x800075E0, [0x80142728, 0, 0])
            k(0x800075E0, [0x801427A8, SNDMSG + 24 * sound_n[0], 0])

        def panel(m):
            k(0x800B4FB0, [m])

        def call0(a):
            k(a)

        def reset_seq():
            panel(0); call0(0x800013DC); msg(7)

        def flags():
            return edges[sel] if 0 <= sel < 4 else None
        if sel not in range(4):
            return None
        exit_kind = 0
        if st != 0:
            k(0x800C813C, [0, 0])
        if st == 0:
            if npl <= 0:
                return {'args': [], 'words': w, 'kids': kids}
            i = 0
            while i < npl:
                hit = (edges[i] & 1) != 0
                if not hit:
                    hit = conn[i] == 0
                if hit:
                    break
                i += 1
            if i >= npl:
                return {'args': [], 'words': w, 'kids': kids}
            panel(1); call0(0x800013C0); msg(7)
            kids.append({'addr': 0x800C9210, 'args': [(102, fb(0.0)), (102, fb(vol)), (105, 1), (105, 0)], 'ret': (0, 0, 0, 0), 'chg': [], 'in': []})
            call0(0x800D5374); call0(0x800D5798)
            k(0x800C84C0, [0xFFFFFFFF, 1]); k(0x800B55FC, [1]); k(0x80092360, [0x2E, 0, 1, 0])
            # the model of the selected player: the original latches pads[i] (npl > sel) -- sel is rewritten by the function
            sel = i
        elif st == 1:
            f = flags()
            start = False
            if f & 2:
                k(0x80092360, [0x25, 0, 1, 0])
                if row == 0:
                    start = True
                elif row == 1: panel(5)
                elif row == 2:
                    if not 0 <= sel < 4: return None
                    panel(4)
                elif row == 3: panel(2)
                elif row == 4: panel(3)
                elif row == 5: panel(6)
                elif row == 6:
                    if clock < 15.0: hud = 1; exit_kind = 1
                    else: panel(7)
                elif row == 7:
                    if clock < 15.0:
                        hud = 0
                        exit_kind = 2 if (gflags << 9) & 0x80000000 else 1
                    else: panel(8)
            elif f & 0x400:
                k(0x800B5F4C, [f])
            elif f & 0x800:
                k(0x800B5F4C, [f])
            elif f & 5:
                k(0x800B5FC4, [f]); start = True
            if start:
                panel(0); call0(0x800013DC); call0(0x800D6530); msg(9); k(0x800D6160, [1])
                if not (gflags << 10) & 0x80000000: k(0x800D6160, [0])
                call0(0x800D60AC); k(0x800C84C0, [0xFFFFFFFF, 0])
                return {'args': [], 'words': w, 'kids': kids}
        elif st == 2: call0(0x800D7634)
        elif st == 3: call0(0x800B8C14)
        elif st == 4: call0(0x800D91A0)
        elif st == 5: call0(0x800DB1E0)
        elif st == 6:
            f = flags()
            if f & 7:
                k(0x800B5FC4, [f]); panel(1)
        elif st in (7, 8):
            f = flags()
            fl = flip
            if f & 0x3000:
                fl = 0 if flip else 1
                k(0x800B5F88, [f])
            if f & 2:
                if fl != 0:
                    if ((gflags << 9) & 0x80000000) and st == 8: exit_kind = 2
                    else: hud = 1 if st == 7 else 0; exit_kind = 1
                else: panel(1)
            elif f & 5:
                k(0x800B5FC4, [f]); panel(1)
        if exit_kind == 2:
            reset_seq()
        elif exit_kind == 1:
            reset_seq(); call0(0x800D5A04)
        if st != 0:
            pad_connected = conn[sel]
            latch_now = latch
            if st == 0: return None
            if (1 if pad_connected == 0 else 0) != latch_now:
                if st not in (5, 4, 2, 3):
                    call0(0x800B438C)
        if abort != 0:
            reset_seq(); call0(0x800D5A04)
        return {'args': [], 'words': w, 'kids': kids}

    def add(sd):
        if sd is not None:
            out.append(sd)
    for n in range(900):
        state = rnd.choice([0, 1, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9])
        row = rnd.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 0xFFFFFFFF])
        flagpool = [0, 2, 0x400, 0x800, 1, 4, 5, 0x1000, 0x2000, 0x3002, 0x3000, 0x3001, 7, 0x402, 0x4]
        edges = [rnd.choice(flagpool) for _ in range(4)]
        conn = [rnd.choice([0, 1]) for _ in range(4)]
        npl = rnd.choice([0, 1, 2, 3, 4])
        sel = rnd.choice([0, 1, 2, 3])
        clock = rnd.choice([0.0, 14.5, 15.0, 15.5, 100.0])
        gflags = rnd.choice([0, 1 << 21, 1 << 22, (1 << 21) | (1 << 22), 0x8])
        add(build(state, row & 0xFFFFFFFF if row != 0xFFFFFFFF else 0xFFFFFFFF, edges, conn, npl, sel, clock, gflags, rnd.choice([0, 1]), rnd.choice([0, 1]), rnd.choice([0, 0, 0, 1, 5]), rnd.choice([0, 1]), [0] * rnd.choice([0, 1, 3])))
    return out
