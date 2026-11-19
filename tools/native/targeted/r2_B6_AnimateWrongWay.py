"""Seeds for AnimateWrongWay (0x80108AB0): the warning is never drawn in the recorded calls (every recorded player is inside the angle range or has
less than two seconds on the clock), and the range ends, the state bit, the 2.0 s limit and the single-player font are never pinned at their boundary.
Entry only: 300 seeded random calls with one to four players, each player with an angle inside, on either end of or just outside the range, the state
bit 0x400000 set or clear, the car lock, the HUD switch, the mode (1 or 2), a start time giving a difference of exactly 2.0, one ulp either side, and
well on either side. The callee log is what the original calls in each case (the depth and fade bracket, the queue calls, the font, colour and two
text draws per warning). A variant whose reference calls differ is dropped by the harness. The reference records the result (seed_cases.py)."""
import random
import struct

TEMPLATE = {'addr': 0x80108AB0, 'sym': b'', 'ret': 'i'}

DEPTH = 0x800B65B4
FADE = 0x800ED66C
FONT = 0x800B4200
COLOR = 0x800B74A0
DRAW = 0x800B71D4
RECV = 0x80007270
SEND = 0x800075E0
LOCK = 0x801461D0
TIMER = 0x8002EB90
GSTATE = 0x801174B4
MODE = 0x8014A110
NPLAYERS = 0x80151AD0
RANGE = 0x801248C4
HUD = 0x80161394
CARS = 0x80152818
TIMES = 0x801543B8
FLAGS = 0x8013F2F8
FADE_SRC = 0x8017A630
ANCHOR = 0x80115F28
STRS = 0x8017A4E4
STRTAB = 0x80300000
TEXT = 0x80310000
QUEUE_MSG = 0x80302000


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def fl(b):
    return struct.unpack('>f', struct.pack('>I', b & 0xFFFFFFFF))[0]


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def seeds(D):
    def fk(addr, b):
        k = D.kid(addr, [b])
        k['args'] = [(102, b & 0xFFFFFFFF)]
        return k

    rng = random.Random(2049)
    out = []
    lo = 0xBFC90FDB
    hi = 0x3FC90FDB
    for _ in range(300):
        np = rng.choice((1, 2, 3, 4))
        mode = rng.choice((1, 2, 2, 0))
        gst = rng.choice((0x400000, 0x400000, 0, 0x7FBFFFFF, 0x80400000))
        hud_on = rng.choice((1, 1, 0))
        timer = 0x41200000
        fade_src = rng.choice((0x3F800000, 0x3F000000))
        w = {}
        w[TIMER & 0x1FFFFFFF] = timer
        w[GSTATE & 0x1FFFFFFF] = gst
        w[MODE & 0x1FFFFFFF] = mode
        w[NPLAYERS & 0x1FFFFFFF] = np << 16
        w[RANGE & 0x1FFFFFFF] = lo
        w[(RANGE + 4) & 0x1FFFFFFF] = hi
        w[(HUD + 0xC) & 0x1FFFFFFF] = hud_on << 24
        w[FADE_SRC & 0x1FFFFFFF] = fade_src
        w[STRS & 0x1FFFFFFF] = STRTAB
        w[(STRTAB + 0x68) & 0x1FFFFFFF] = TEXT
        w[0x80118E20 & 0x1FFFFFFF] = 0
        w[0x80118E24 & 0x1FFFFFFF] = 3
        w[(LOCK + 8) & 0x1FFFFFFF] = 1
        w[(LOCK + 0x10) & 0x1FFFFFFF] = 1
        w[(LOCK + 0x14) & 0x1FFFFFFF] = QUEUE_MSG
        for p in range(4):
            for s in range(4):
                a = ANCHOR + 32 * p + 8 * s
                w[a & 0x1FFFFFFF] = 100 * (p + 1) + 10 * s
                w[(a + 4) & 0x1FFFFFFF] = 200 * (p + 1) + 10 * s
        kids = [fk(DEPTH, bits(0.0))]
        quiet_all = mode == 5
        n = np
        for i in range(np):
            ang = rng.choice((0, lo, hi, lo + 1, lo - 1, hi + 1, hi - 1, bits(2.5), bits(-3.0), bits(0.0)))
            lock = rng.choice((0, 0, 1))
            ww = rng.choice((bits(8.0), bits(8.0) + 1, bits(8.0) - 1, bits(5.0), bits(9.5), bits(0.0)))
            flag = rng.choice((0, 1))
            car = CARS + 952 * i
            w[(car + 0x364) & 0x1FFFFFFF] = ang
            word = (car + 0xEC) & 0x1FFFFFFF
            w[word] = lock
            w[(TIMES + 4 * i) & 0x1FFFFFFF] = ww
            fa = (FLAGS + (i & ~3)) & 0x1FFFFFFF
            w[fa] = w.get(fa, 0) | (flag << (24 - 8 * (i & 3)))
            a = fl(ang)
            inside = fl(lo) <= a <= fl(hi)
            quiet = inside or ((gst << 9) & 0x80000000) == 0 or lock == 1 or hud_on == 0 or mode == 1
            if quiet:
                continue
            d = f32(f32(10.0) - fl(ww))
            if d < 2.0:
                continue
            x = 100 * (np) + 10 * i - 100 + 0  # row np - 1
            x = 100 * np + 10 * i
            y = 200 * np + 10 * i
            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [10 if n == 1 else 11]), D.kid(SEND, [LOCK, 0, 0]),
                     fk(FADE, bits(f32(fl(fade_src) * 255.0))), D.kid(COLOR, [0]),
                     D.kid(DRAW, [s16(x + 1), s16(y + 1), TEXT]), D.kid(COLOR, [14]), D.kid(DRAW, [s16(x), s16(y), TEXT])]
        kids.append(fk(FADE, bits(-1.0)))
        kids.append(fk(DEPTH, bits(-1.0)))
        out.append({'args': [0], 'words': w, 'kids': kids})
    return out
