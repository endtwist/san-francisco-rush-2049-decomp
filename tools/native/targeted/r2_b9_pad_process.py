"""Seeds for pad_process (0x800E7134): the boundaries the 22 sessions do not take: the stick beyond -56 / +57 (exactly -57, -56, 56, 57) with the
d-pad option on and off, the calibration range one below / equal to / one above the stick value (the range grows by 1 only while the stick
exceeds it, and not past 127), the reset bit 0x40000, disconnected pads, a pad whose buttons repeat the previous word (no new press) and
one with new presses. Entry only; the reference records the result (seed_cases.py); the callee log is the lock (osRecvMesg / osSendMesg of
the input mutex)."""
TEMPLATE = {'addr': 0x800E7134, 'sym': b'pad_process', 'ret': 'v', 'sp': 0x8081A000}
RECV, SEND = 0x80007270, 0x800075E0
Q = 0x801497A8
INIT_DONE = 0x80111954
PADS, STICKB, CALIB, DPAD, PREV, LATCH = 0x80156CF0, 0x80149B50, 0x80149AF8, 0x80149B74, 0x80149B30, 0x80149B10


def b4(*v):
    r = 0
    for x in v:
        r = (r << 8) | (x & 0xFF)
    return r


def seed(D, pads, dpad=(1, 1, 1, 1), calib=((70, 70),) * 4, prev=(0, 0, 0, 0), latch=(0, 0, 0, 0)):
    """pads: four (connected, buttons, sx, sy)"""
    w = {INIT_DONE: 1 << 24, DPAD: b4(*dpad), CALIB: b4(*[v for p in calib[:2] for v in p]), CALIB + 4: b4(*[v for p in calib[2:] for v in p])}
    for i, (con, btn, sx, sy) in enumerate(pads):
        base = PADS + 16 * i
        w[base] = con << 24
        w[base + 4] = btn & 0xFFFFFFFF
        w[base + 8] = b4(sx, sy, 0, 0)
        w[PREV + 4 * i] = prev[i]
        w[LATCH + 4 * i] = latch[i]
    return {'args': [], 'words': w, 'kids': [D.kid(RECV, [Q, 0, 1], 0), D.kid(SEND, [Q, 0, 0], 0)]}


def seeds(D):
    out = []
    for v in (-57, -56, 56, 57, 58, -58, 0, 127, -128):
        out.append(seed(D, [(1, 0, v, v), (1, 0, -v if v != -128 else 127, v), (1, 0, 0, v), (1, 0, v, 0)]))
        out.append(seed(D, [(1, 0, v, v)] * 4, dpad=(0, 0, 0, 0)))
    # calibration: range below, equal and above the stick value, at 126 / 127, with the stick on either side
    for rng, st in ((69, 70), (70, 70), (71, 70), (70, -70), (70, -71), (70, -69), (126, 127), (127, 127), (127, -128), (126, -127), (125, -127)):
        out.append(seed(D, [(1, 0, st, st)] * 4, calib=((rng, rng),) * 4))
        out.append(seed(D, [(1, 0, st, -st if st != -128 else 127)] * 4, calib=((rng, 127 - (rng - 70) if rng < 127 else 127),) * 4))
    # the reset bit, presses and held buttons, disconnected pads
    out.append(seed(D, [(1, 0x40000, 100, 100)] * 4, calib=((120, 121),) * 4))
    out.append(seed(D, [(1, 0x40001, 100, -100), (0, 0x40001, 100, 100), (1, 0x3, 0, 0), (1, 0xFFFFFFFF, 5, 5)],
                    prev=(0x1, 0x1, 0x2, 0x80000000), latch=(0x4, 0, 0xF0, 0x1)))
    out.append(seed(D, [(1, 0x6, 0, 0), (1, 0x6, 0, 0), (0, 0, 0, 0), (0, 0xFF, 9, 9)], prev=(0x6, 0x2, 0x6, 0xFF), latch=(1, 2, 3, 4)))
    return out
