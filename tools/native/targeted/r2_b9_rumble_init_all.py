"""Seeds for rumble_init_all (0x800A13E8): the one recorded call has no Rumble Pak. Here ports with a pak (byte +6 of the 772-byte
record) in every combination of four, the motor stop command accepted (0) and refused, the lock queue created already or not
(siq_created), rumble enabled before, and the request / motor-on bytes (+125 / +124) set before. Entry only; the reference records the
result (seed_cases.py); the callee log is declared (lock, then osMotorInit and __osMotorAccess per pak port, unlock) and checked against
what the reference calls."""
TEMPLATE = {'addr': 0x800A13E8, 'sym': b'rumble_init_all', 'ret': 'v', 'sp': 0x8081A690}
CREATE, SEND, RECV, MOTOR_INIT, MOTOR_ACCESS = 0x80006A00, 0x800075E0, 0x80007270, 0x8000A194, 0x80009F20
Q, MSG = 0x801497D0, 0x8081A688
PAKS, STRIDE = 0x80144030, 772
ENABLED, SIQ = 0x8011EAE4, 0x8011194C


def seed(D, present, accept=(0, 0, 0, 0), siq=1, enabled=1, state=(0, 0, 0, 0)):
    w = {ENABLED: enabled << 24, SIQ: siq << 24}
    kids = []
    if not siq:
        kids += [D.kid(CREATE, [Q, 0x801527E4, 1]), D.kid(SEND, [Q, 0, 0], 0)]
    kids.append(D.kid(RECV, [Q, MSG, 1], 0))
    for i in range(4):
        base = PAKS + STRIDE * i
        w[base + 4] = (present[i] & 0xFF) << 8         # byte +6 (rumble_pak); the other bytes of the word stay 0
        w[base + 0x7C] = (state[i] & 0xFFFF) << 16 if state[i] > 255 else (state[i] & 0xFF) << 24 | (state[i] & 0xFF) << 16
        if present[i]:
            pfs = base + 12
            kids += [D.kid(MOTOR_INIT, [0x80035458, pfs, i], 0), D.kid(MOTOR_ACCESS, [pfs, 0], accept[i])]
    kids.append(D.kid(SEND, [Q, 0, 0], 0))
    return {'args': [], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    out.append(seed(D, (1, 1, 1, 1), state=(1, 1, 1, 1)))
    out.append(seed(D, (1, 0, 1, 0), accept=(0, 0, 5, 0), state=(1, 1, 1, 1)))
    out.append(seed(D, (0, 1, 0, 1), accept=(0, 3, 0, 0), state=(1, 0, 1, 0), enabled=0))
    out.append(seed(D, (0, 0, 0, 1), accept=(0, 0, 0, 0xFFFFFFFF), siq=0, state=(1, 1, 1, 1)))
    out.append(seed(D, (0, 0, 0, 0), siq=0))
    out.append(seed(D, (1, 1, 0, 0), accept=(1, 0, 0, 0), state=(0, 1, 0, 0)))
    out.append(seed(D, (1, 1, 1, 1), accept=(1, 1, 1, 1), state=(1, 1, 1, 1), siq=0))
    out.append(seed(D, (0, 0, 0, 0), enabled=0))
    return out
