"""seeds of pad_stick_scale (0x800C9590): range 1.0 (both callers, pad_process.c:92-93 and controller_poll.c:51-52), calib a positive
calibration value of pad_calib (the stick's full deflection), raw a stick reading (s8): inside the range, clamped high, clamped low, zero."""
import struct
TEMPLATE = {'addr': 0x800C9590, 'sym': b'game/input/pad_stick_scale.c', 'ret': 'f', 'sp': 0x8081A000}


def fb(x):
    return ('f', struct.unpack('<I', struct.pack('<f', x))[0])


def seeds(D):
    out = []
    for calib in (60.0, 72.0, 80.0, 127.0):
        for raw in (0, 1, -1, 30, -30, 59, 60, 61, -60, -61, 80, -80, 127, -128):
            out.append({'args': [fb(1.0), fb(calib), raw & 0xFFFFFFFF], 'words': {}, 'kids': []})
    return out
