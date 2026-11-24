"""Seeds for s3d_clamp_7bit (0x8001CC9C), which no recorded session calls: the argument over every u8 value around the limit 127 (0 .. 255, the boundaries 126 / 127 / 128 and the byte maximum).
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x8001CC9C, 'sym': b'game/audio/musyx/s3d_clamp_7bit.c', 'ret': 'i', 'sp': 0x8081A000}

def seeds(D):
    return [{'args': [v]} for v in list(range(0, 256))]
