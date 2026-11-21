"""Seeds for race_prepare_step (0x800FB2C8): the sessions reach the countdown branch of races and the first call of a few game modes only. A model of the original's control
flow turns a scenario (arguments, latch, game state flags, the HUD flag, game mode, player / car / slot tables, track slot, fog rows) into the entry words and the callee log:
the clearing call (arg1), the restart branch (humans and drones, order tables), the first call with and without the HUD, the venue load that is not ready, the countdown with
the fog of every view, the car resets by slot kind, the battle mode (6) and stunt mode (4) clears. Entry only; the reference (the unconverted port) records the result
(seed_cases.py); a scenario whose log differs from the reference's run is dropped."""
import os
import random
import struct

TEMPLATE = {'addr': 0x800FB2C8, 'sym': b'game/render/race_prepare_step.c', 'ret': 'i', 'sp': 0x8081A000}
LATCH = 0x801146F4
GFLAGS = 0x801174B4
NOHUD = 0x80114650
MODE = 0x8014A110
NHUM = 0x8014A108
NCARS = 0x80152744
TRACK = 0x8014978C
UNLOCK = 0x801427A0
PLAYERS = 0x8014A118
CARS = 0x8014A250
SLOTS = 0x80153E88
AICOUNT = 0x8015274C
RRCOUNT = 0x80152768
LAPS = 0x80152734
CHEAT = 0x801164AA
ARRF = 0x801202F8
SCALE_A = 0x801247F0
SCALE_B = 0x801247F4
TABIDX = 0x801543C8
FOG = 0x80114658
NPLAYERS = 0x80151AD0
VIEWS = 0x80150B94
SNDMSG = 0x80142DD8
RESTART = 0x02000000


def covered(typename):
    """the byte offsets of an N64 record that a member of the native struct holds (tools/native/native_layout.tsv): the memset of the ROM clears bytes the model has no member for,
    which a native state cannot show, so the seeds put their non-zero entry words on members only"""
    here = os.path.dirname(os.path.abspath(__file__))
    cov = set()
    for l in open(os.path.join(here, '..', 'native_layout.tsv')):
        f = l.rstrip('\n').split('\t')
        if len(f) > 9 and f[0] == 'member' and f[1] == typename:
            off, width, count = int(f[3], 16), int(f[5]), int(f[6])
            es = int(f[7]) if f[7] else width
            for k in range(count):
                cov.update(range(off + es * k, off + es * k + width))
    return cov


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    SCORE_COV = covered('StuntScore')
    TRICK_COV = covered('StuntTrick')
    out = []
    rnd = random.Random(1120426)

    def build(sc):
        b = {}

        def setb(a, v):
            b[a] = v & 0xFF

        def seth(a, v):
            setb(a, v >> 8)
            setb(a + 1, v)

        def setw(a, v):
            for k in range(4):
                setb(a + k, v >> (24 - 8 * k))
        g = sc['g']
        nh = sc['nh']
        nc = sc['nc']
        mode = sc['mode']
        setb(LATCH, sc['latch'])
        setw(GFLAGS, g)
        setb(NOHUD, sc['nohud'])
        setw(MODE, mode)
        seth(NHUM, nh)
        setb(NCARS, nc)
        setb(TRACK, sc['track'])
        setb(UNLOCK, sc['unlock'])
        seth(AICOUNT, sc['ai'])
        setw(RRCOUNT, sc['rr'])
        seth(LAPS, sc['laps'])
        seth(CHEAT, sc['cheat'])
        seth(NPLAYERS, sc['np'])
        setb(TABIDX, sc['tabidx'])
        setw(SCALE_A, fb(sc['sa']))
        setw(SCALE_B, fb(sc['sb']))
        for i in range(224):
            setw(ARRF + 4 * i, fb(1.0 + 0.25 * i))
        for r in range(19):
            for c in range(3):
                setb(FOG + 3 * r + c, sc['fog'][r][c])
        for i in range(4):
            setb(PLAYERS + 76 * i, sc['pslot'][i])
            seth(PLAYERS + 76 * i + 0x40, 3 + i)
        for i in range(6):
            seth(CARS + 0x808 * i + 0x7C6, sc['cslot'][i])
            setb(CARS + 0x808 * i + 8, sc['ctype'][i])
            setb(CARS + 0x808 * i + 0x7CC, 5)
        for s in range(14):
            setb(SLOTS + 8 * s + 7, sc['kind'][s])
        # state the clears have to reach: battle score grid, team kills, the stunt records and tricks, the pad repeat byte, the zeroed byte run
        for a in range(0x80149428, 0x80149438, 4):
            setw(a, 0x01010101)
        setw(0x8015256C, 0x05050505)
        for r in range(4):
            for o in sorted(SCORE_COV):
                setb(0x80152038 + 120 * r + o, 0x0A + (o & 7))
            for o in sorted(TRICK_COV):
                setb(0x801569B8 + 124 * r + o, 0x07 if o % 4 == 3 else 0)
        setw(0x80143A10, 0xFFFFFFFF)
        for a in range(0x801439F8, 0x801439FE):
            setb(a, 9)
        setw(0x8016139C, fb(3.5))
        setw(0x80152738, 77)
        w = {0x8011ED04: 0}
        for a, v in b.items():
            wa = a & ~3
            w[wa] = w.get(wa, 0) | (v << (24 - 8 * (a & 3)))
        kids = []
        sound_n = [0]

        def k(addr, args=(), ret=0):
            kids.append(D.kid(addr, list(args), ret))

        def msg(code):
            k(0x80007270, [0x80142728, 0, 1])
            sound_n[0] += 1
            k(0x80091B00, [], SNDMSG + 24 * sound_n[0])
            k(0x800075E0, [0x80142728, 0, 0])
            k(0x800075E0, [0x801427A8, SNDMSG + 24 * sound_n[0], 0])
        ret = 1
        if sc['arg1']:
            return {'args': [sc['arg0'], sc['arg1']], 'words': w, 'kids': kids}
        if sc['latch'] == 0:
            k(0x800C9BE0)
            k(0x800FB234, [0 if g & 8 else int((g & RESTART) == 0)])
            if g & RESTART:
                i = 0
                for i in range(nh):
                    slot = sc['pslot'][i]
                    k(0x800B200C, [slot, sc['ctype'][slot], 1])
                for i in range(max(nh, 0), nc):
                    k(0x800B200C, [i, sc['ctype'][i], 1])
                k(0x800FAF6C)
                k(0x800FAEE4)
                for i in range(nc):
                    k(0x800E543C, [0, sc['cslot'][i]])
                k(0x800F0100)
                return {'args': [sc['arg0'], 0], 'words': w, 'kids': kids}
            if not g & 8:
                msg(1)
            if sc['nohud']:
                k(0x800A5A40)
                k(0x800A5488)
            elif not g & 8:
                k(0x800A5BB8)
            k(0x800EC914)
            k(0x800F6AB8)
            k(0x800F7EB0)
        un = sc['unlock'] - 256 if sc['unlock'] > 127 else sc['unlock']
        if un < 0x13:
            un = sc['track'] - 256 if sc['track'] > 127 else sc['track']
        np_ = sc['np']
        if not g & 8:
            k(0x800A5A40)
            np_ = 1 if mode == 2 else nh
            k(0x800A6BE4, [np_])
        track = sc['track'] - 256 if sc['track'] > 127 else sc['track']
        if sc['nohud']:
            k(0x800BB9B0, [track, 0, 1], 1)
        else:
            k(0x800BB9B0, [track, 1, 0], sc['venue'])
            if sc['venue'] == 0:
                return {'args': [sc['arg0'], 0], 'words': w, 'kids': kids}
        k(0x800BDAA8)
        for i in range(np_):
            r, gg, bb = sc['fog'][un]
            k(0x800A7480, [1000, 999, r, gg, bb, 0xFF, i])
            k(0x800AB18C, [i, VIEWS + 0x98 * i])
        if not g & 8:
            msg(7)
        k(0x800EC2F8)
        k(0x800FAEE4)
        for i in range(nc):
            s = sc['cslot'][i]
            if sc['kind'][s] in (0, 6):
                k(0x800E543C, [0, s])
        k(0x800B1B48)
        k(0x800FADE0)
        if sc['arg0']:
            k(0x800F0100)
        for i in range(nh):
            if mode == 6:
                k(0x8038CA24, [i])
        if not g & 8:
            k(0x800B6138)
        k(0x800D6530)
        if mode == 6:
            k(0x803908D0)
        return {'args': [sc['arg0'], 0], 'words': w, 'kids': kids}

    def scenario(**kw):
        sc = {'arg0': 0, 'arg1': 0, 'latch': 0, 'g': 0, 'nohud': 0, 'mode': 0, 'nh': 1, 'nc': 4, 'track': 3, 'unlock': 3, 'ai': 0, 'rr': 0, 'laps': 3, 'cheat': 1,
              'np': 1, 'tabidx': 5, 'sa': 1.5, 'sb': 0.75, 'venue': 1}
        sc['fog'] = [[rnd.randint(1, 255) for _ in range(3)] for _ in range(19)]
        sc['pslot'] = rnd.sample(range(6), 4)
        sc['cslot'] = rnd.sample(range(6), 6)
        sc['ctype'] = [rnd.randint(0, 20) for _ in range(6)]
        sc['kind'] = [rnd.choice([0, 1, 5, 6, 7, 9]) for _ in range(14)]
        sc.update(kw)
        return sc

    def add(sc):
        sd = build(sc)
        if sd is not None:
            out.append(sd)
    flags = [0, 8, RESTART, RESTART | 8, 1 << 22, 8 | (1 << 21)]
    for n in range(520):
        sc = scenario(arg0=rnd.choice([0, 1, 2]), arg1=rnd.choice([0, 0, 0, 0, 1, 5]), latch=rnd.choice([0, 0, 1]), g=rnd.choice(flags), nohud=rnd.choice([0, 1]),
                      mode=rnd.choice([0, 1, 2, 3, 4, 5, 6, 7]), nh=rnd.randint(0, 4), nc=rnd.randint(0, 6), track=rnd.choice([0, 1, 5, 17, 18, 19, 40, 255]),
                      unlock=rnd.choice([0, 3, 17, 18, 19, 20, 127, 128, 255]), ai=rnd.randint(0, 2), rr=rnd.choice([0, 0x00020001, 0x00030000, 0x00000005]),
                      laps=rnd.choice([0, 1, 3, 200, -1 & 0xFFFF]), cheat=rnd.choice([0, 1, 2, 0x180, -1 & 0xFFFF]), np=rnd.randint(0, 4),
                      tabidx=rnd.choice([0, 1, 5, 100, 127]), sa=rnd.choice([0.5, 1.5, 2.0]), sb=rnd.choice([0.25, 0.75, 4.0]), venue=rnd.choice([0, 1, 1, 1, 7]))
        # the model's native domain: the unlock row, the car records, the human slots stay inside their tables
        un = sc['unlock'] - 256 if sc['unlock'] > 127 else sc['unlock']
        tr = sc['track'] - 256 if sc['track'] > 127 else sc['track']
        row = tr if un < 0x13 else un
        if not 0 <= row < 19 or sc['nh'] + sc['nc'] > 99:
            continue
        add(sc)
    return out
