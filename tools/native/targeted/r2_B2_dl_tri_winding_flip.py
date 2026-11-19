"""Seeds for dl_tri_winding_flip (0x8008AD6C), which no session calls. Entry only (made up from the C, no ROM data); the reference records the result
(seed_cases.py) and the declared callee log is checked."""
import struct

TEMPLATE = {'addr': 0x8008AD6C, 'sym': b'dl_tri_winding_flip', 'ret': 'i'}
RECV, SEND = 0x80007270, 0x800075E0
LOCK = 0x80152770
STACK = 0x80819FF0


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]
BUF = 0x801427C0     # inside the texframes table, which the model carries as u16 members


def seeds(D):
    out = []
    for op in (0, 1, 4, 5, 6, 7, 8, 0xDF):
        for pat in (0x01020304, 0xA1B2C3D4):
            for tail in (0x05060708, 0xE1F2A3B4):
                out.append({'args': [BUF], 'words': {BUF: (op << 24) | (pat & 0xFFFFFF), BUF + 4: tail}, 'kids': []})
    return out
