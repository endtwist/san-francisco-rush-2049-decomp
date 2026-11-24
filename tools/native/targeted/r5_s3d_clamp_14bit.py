"""Seeds for s3d_clamp_14bit (0x8001CCC0), which no recorded session calls: the argument over the 14-bit limit 16383: below, at, one over, powers of two, the u16 and u32 extremes (the parameter is a 32-bit value, the result a u16).
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x8001CCC0, 'sym': b'game/audio/musyx/s3d_clamp_14bit.c', 'ret': 'i', 'sp': 0x8081A000}

def seeds(D):
    vals = list(range(0, 8)) + list(range(16370, 16400)) + [1 << k for k in range(32)] + [(1 << k) - 1 for k in range(1, 33)] + [0x12345, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFE, 0xFFFFFFFF, 0x3FFF4000]
    return [{'args': [v]} for v in vals]
