"""Seeds for car_trail_slot_init (0x800B0A88), which no session calls. Entry only (made up from the C, no ROM data); the reference records the result
(seed_cases.py) and the declared callee log is checked."""
import struct

TEMPLATE = {'addr': 0x800B0A88, 'sym': b'car_trail_slot_init', 'ret': 'v'}
RECV, SEND = 0x80007270, 0x800075E0
LOCK = 0x80152770
STACK = 0x80819FF0


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]
CREATE, POSE, HIDE, FLAG_CLEAR = 0x800AF5E0, 0x8008D6FC, 0x8008AE8C, 0x80092484
GAME_MODE = 0x8014A110
CARS = 0x8014A250            # 2056 bytes per car: car type byte +8, s7CA halfword +1994
HEIGHTS = 0x8011B4B8         # 12 bytes per car type
PARAM_IDX = 0x80111299       # bytes: slot * 13 + type
TEXFRAMES = 0x801427C0       # u16 per entry
PARTS = 0x80139320           # 64 bytes per car: the first scene node id
HANDLE = 0x1F0


def seeds(D):
    out = []
    for mode in (0, 1, 2, 6):
        for s7ca in (0, 5):
            for slot in (0, 1, 3):
                for idx in (0, 1):
                    for typ in (0, 2, 12):
                        car = CARS + 2056 * slot
                        w = {GAME_MODE: mode,
                             (car + 1992): (0x1111 << 16) | s7ca,       # s7CA is the low half of the word at +1992
                             car + 8: typ << 24,
                             HEIGHTS + 12 * typ + 4: fbits(0.5 + typ),
                             PARAM_IDX + (slot * 13 + typ) - ((PARAM_IDX + (slot * 13 + typ)) & 3): 0x02020202,
                             PARTS + 64 * slot: 0x00000077 + slot}
                        w[TEXFRAMES + 2 * (2 * 4 + idx + 224) - (2 * (2 * 4 + idx + 224) & 2)] = 0x12345678
                        kids = []
                        if mode not in (2, 6) and s7ca == 0:
                            kids = [D.kid(CREATE, [0x1234 if idx == 0 else 0x5678, 15, 0x77 + slot, 0, slot, 0xFFFFFFFF, 1], HANDLE),
                                    D.kid(POSE, [HANDLE, STACK, 0]),
                                    D.kid(HIDE, [HANDLE, 1, 15]),
                                    D.kid(FLAG_CLEAR, [slot, idx])]
                        out.append({'args': [slot, idx], 'words': w, 'kids': kids})
    return out
