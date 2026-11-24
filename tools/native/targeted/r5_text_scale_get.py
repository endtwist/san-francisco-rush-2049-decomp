"""Seeds for text_scale_get (0x800BEA30), which no recorded session calls: the function returns the float at 0x8017A630 (text_pulse): values from 0 and 1 to negative, large, tiny, infinite and NaN bit patterns.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800BEA30, 'sym': b'game/frontend/text_scale_get.c', 'ret': 'f', 'sp': 0x8081A000}

PULSE = 0x8017A630


def seeds(D):
    bits = [0, 0x3F800000, 0xBF800000, 0x3F000000, 0x40490FDB, 0x7F7FFFFF, 0x00000001, 0x007FFFFF, 0x80000000, 0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00000, 0x3DCCCCCD, 0x42C80000, 0x12345678, 0xFFFFFFFF]
    return [{'args': [], 'words': {PULSE: b, PULSE - 4: 0xA5A5A5A5, PULSE + 4: 0x5A5A5A5A}} for b in bits]
