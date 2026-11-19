"""Seeds for the small units of round 2 task U6 that no recorded session calls (entry only: arguments, the words the call reads, the
callee log; the reference records the result: seed_cases.py, one `--entry` per function; a wrapper module sets TEMPLATE).

Sound command units: a command slot is a 24-byte block of arr_80142DD8; snd_cmd_alloc is a callee (address returned, words it changed).
"""
import struct

SND_LOCK = 0x80142728
SND_QUEUE = 0x801427A8
RECV = 0x80007270
SEND = 0x800075E0
ALLOC = 0x80091B00
POOL = 0x80142DD8
STACK = 0x8081A000


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def sound_kids(slot):
    """osRecvMesg(lock), snd_cmd_alloc() = slot (the slot is marked busy, id -1), osSendMesg(lock), osSendMesg(queue, slot)"""
    return [D_kid(RECV, [SND_LOCK, 0, 1], 0), D_kid(ALLOC, [], slot, [(slot, 0xFFFF0100)]),
            D_kid(SEND, [SND_LOCK, 0, 0], 0), D_kid(SEND, [SND_QUEUE, slot, 0], 0)]


D_kid = None


def _bind(D):
    global D_kid
    D_kid = D.kid


def volume_queue(D):
    _bind(D)
    out = []
    for k, (blend, amount, first, second) in enumerate((
            (-1.0, -2.0, 1, 0), (-0.0, 0.0, 0, 1), (0.25, 3.0, 1, 0), (1.0, 1.0, 0, 1), (1.5, 3.0, 1, 0), (0.999, -0.001, 255, 256),
            (0.5, 12.5, -1, 200), (2.0, 0.0, 0, 0), (-0.25, 7.0, 3, 5), (1.0, -1.0, 127, 128), (0.5, -0.0, 1, 0), (-0.0, 4.0, 0, 1))):
        slot = POOL + 24 * (k % 5)
        out.append({'args': [('f', fb(blend)), ('f', fb(amount)), first, second],
                    'words': {slot: 0xFFFF0100, slot + 4: 0x11111111 * (k & 7), slot + 8: 0x22222222, slot + 12: 0x33445566},
                    'kids': sound_kids(slot)})
    return out


def sync_register(D):
    _bind(D)
    out = []
    for k, (arg0, arg1) in enumerate(((0, 1), (5, 1), (-1, 0), (12, 255), (7, 256), (3, -1), (100, 127), (0x12345678, 2))):
        slot = POOL + 24 * (k % 4)
        out.append({'args': [arg0, arg1],
                    'words': {slot: 0xFFFF0100, slot + 4: 0x55555555, slot + 8: 0x00ABCDEF, slot + 12: 0x77777777},
                    'kids': sound_kids(slot)})
    return out
