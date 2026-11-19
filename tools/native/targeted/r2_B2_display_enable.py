"""Seeds for display_enable (0x800C8FA4), which no session calls. Entry only (made up from the C, no ROM data); the reference records the result
(seed_cases.py) and the declared callee log is checked."""
import struct

TEMPLATE = {'addr': 0x800C8FA4, 'sym': b'display_enable', 'ret': 'v'}
RECV, SEND = 0x80007270, 0x800075E0
LOCK = 0x80152770
STACK = 0x80819FF0


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]
HEAP_FREE, SYNC = 0x80095FD8, 0x800A133C
DISPLAY, FLAG_A, FLAG_B = 0x801174C0, 0x8011ED00, 0x8011ED04
OVERLAY = 0x8038A400


def seeds(D):
    out = []
    for on in (0, 1, 2, -1):
        for enabled in (0, 1):
            for a in (0, 1):
                for b in (0, 1):
                    w = {DISPLAY: enabled, FLAG_A: a << 24, FLAG_B: b << 24}
                    kids = []
                    if on and not enabled:
                        if b:
                            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(HEAP_FREE, [OVERLAY, 0]), D.kid(SEND, [LOCK, 0, 0])]
                        kids.append(D.kid(SYNC))
                    elif not on and enabled:
                        if a:
                            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(HEAP_FREE, [OVERLAY, 0]), D.kid(SEND, [LOCK, 0, 0])]
                    out.append({'args': [on], 'words': w, 'kids': kids})
    return out
