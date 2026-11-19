"""Seeds for input_init (0x800E7038), which no session calls (it runs before them): the first call (init_done clear: every player's
flags set to 1) and a later one, the mutex made / not made (the Y range of pad 0 is written only then, the queue is created), the
suppress counter, the last-input reset, held buttons with the auto-repeat timestamps on both sides of the repeat time, disabled
pads (not ORed into the ANY words), stick bytes at the extremes and a zero calibration byte left alone. Entry only; the reference
records the result (seed_cases.py); the callee log is declared (the queue calls of input_init, then the lock calls of its
controller_poll) and checked against what the reference calls."""
TEMPLATE = {'addr': 0x800E7038, 'sym': b'input_init', 'ret': 'v', 'sp': 0x8081A000}
CREATE, SEND, RECV = 0x80006A00, 0x800075E0, 0x80007270
Q = 0x801497A8
INIT_DONE, BITPAT, LAST_INPUT, RESET_LAST, SUPPRESS, MUTEX = 0x80111954, 0x80111950, 0x80111958, 0x8011195C, 0x80111960, 0x80111968
TICK, REPEAT_SEC, TICKS_PER_SEC = 0x8002EB64, 0x80123F94, 0x8002AFB4
STICKB, CALIB, ENABLE, DPAD, PREV, LATCH, TS = 0x80149B50, 0x80149AF8, 0x80149B64, 0x80149B74, 0x80149B30, 0x80149B10, 0x80149B90
F_02, F_60 = 0x3E4CCCCD, 0x42700000


def b4(*bytes_):
    v = 0
    for b in bytes_:
        v = (v << 8) | (b & 0xFF)
    return v


def seed(D, init_done=0, mutex=0, suppress=0, reset_last=0, tick=1000, last=5, sticks=((0, 0),) * 4, enable=(1, 1, 1, 1),
         dpad=(0, 0, 0, 0), prev=(0, 0, 0, 0), latch=(0, 0, 0, 0), ts=None, calib=((0, 0),) * 4, bitpat=1):
    w = {INIT_DONE: init_done << 24, BITPAT: bitpat << 24, LAST_INPUT: last, RESET_LAST: reset_last << 24, SUPPRESS: suppress << 24,
         MUTEX: mutex << 24, TICK: tick, REPEAT_SEC: F_02, TICKS_PER_SEC: F_60,
         STICKB: b4(*[v for p in sticks[:2] for v in p]), STICKB + 4: b4(*[v for p in sticks[2:] for v in p]),
         CALIB: b4(*[v for p in calib[:2] for v in p]), CALIB + 4: b4(*[v for p in calib[2:] for v in p]),
         ENABLE: b4(*enable), DPAD: b4(*dpad)}
    for i in range(4):
        w[PREV + 4 * i] = prev[i]
        w[LATCH + 4 * i] = latch[i]
    for (pad, bit), v in (ts or {}).items():
        w[TS + 128 * pad + 4 * bit] = v
    kids = []
    if mutex == 0:
        kids += [D.kid(CREATE, [Q, 0x80152730, 1]), D.kid(SEND, [Q, 0, 0], 0)]
    kids += [D.kid(RECV, [Q, 0, 1], 0), D.kid(SEND, [Q, 0, 0], 0)]
    return {'args': [], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    # the first call: flags set, ranges set, mutex made, a pad held with a button in the first poll
    out.append(seed(D, prev=(0x30, 0, 0x8000, 0), sticks=((60, -20), (127, -127), (0, 0), (10, 5))))
    out.append(seed(D, init_done=0, mutex=1, enable=(0, 0, 0, 0), dpad=(1, 1, 1, 1), prev=(0x10, 0x20, 0x40, 0x80),
                    calib=((50, 0), (60, 61), (0, 70), (127, 127)), sticks=((100, -100), (-128, 127), (3, -3), (0, 0))))
    # later calls: nothing re-set, enabled pads ORed into the ANY words, repeat timestamps on both sides of 0.2 s * 60 = 12 ticks
    out.append(seed(D, init_done=1, mutex=1, enable=(1, 0, 1, 0), prev=(0x6, 0x6, 0x6, 0x6), latch=(0x2, 0x4, 0x8, 0x10),
                    ts={(0, 1): 995, (0, 2): 988, (0, 3): 0, (1, 1): 999, (2, 2): 987, (2, 1): 988}, tick=1000))
    out.append(seed(D, init_done=1, mutex=0, enable=(1, 1, 1, 1), prev=(0xFFFFFFFE, 0, 0x80000000, 0x1),
                    ts={(0, 31): 100, (0, 30): 0, (2, 31): 5}, tick=1000))
    out.append(seed(D, init_done=1, mutex=1, suppress=3, prev=(1, 2, 3, 4), latch=(5, 6, 7, 8), enable=(1, 1, 1, 1)))
    out.append(seed(D, init_done=0, mutex=1, suppress=1, prev=(1, 2, 3, 4)))
    out.append(seed(D, init_done=1, mutex=1, reset_last=1, tick=777, last=3, prev=(0, 0, 0, 0)))
    out.append(seed(D, init_done=1, mutex=1, reset_last=0, tick=778, last=3, prev=(0, 0, 4, 0), enable=(0, 0, 1, 0)))
    out.append(seed(D, init_done=1, mutex=0, calib=((20, 20), (0, 0), (0, 0), (0, 0)), sticks=((10, -10), (0, 0), (0, 0), (0, 0))))
    # a tick counter that has wrapped below a stamp (the unsigned difference)
    out.append(seed(D, init_done=1, mutex=1, prev=(0x6, 0, 0, 0), ts={(0, 1): 0xFFFFFFF0}, tick=4))
    out.append(seed(D, init_done=1, mutex=1, prev=(0x6, 0, 0, 0), ts={(0, 1): 1000, (0, 2): 989}, tick=1000))
    out.append(seed(D, init_done=1, mutex=1, prev=(0x6, 0, 0, 0), ts={(0, 1): 988, (0, 2): 989}, tick=1000))
    return out
