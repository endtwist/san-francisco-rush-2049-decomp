"""Seeds for time_to_digits (0x800D2128): format 99 (three digits, capped at 999) and format 102 (minutes, seconds, hundredths) at
their boundaries. The sessions only format race times (102); format 99 and the cap at 1000 are never reached. Entry only; the reference
records the result (seed_cases.py). Arguments: value (f32 bits), destination address, format."""
import struct

OUT = 0x801439D8        # time_digits[0] (TimeDigitRow, 8 bytes each)


def f(x):
    return ('f', struct.unpack('<I', struct.pack('<f', x))[0])


def seeds(D):
    out = []
    for fmt, vals in ((99, (0.0, -1.0, 7.0, 99.9, 100.0, 999.0, 999.9, 1000.0, 1000.5, 5000.0)),
                      (102, (0.0, -0.5, 59.99, 60.0, 61.5, 599.99, 600.0, 5999.99, 6000.0, 0.005, 0.995, 1.0))):
        for v in vals:
            out.append({'args': [f(v), OUT, fmt], 'words': {}, 'kids': []})
    out.append({'args': [f(12.5), OUT, 100], 'words': {}, 'kids': []})      # any other format: returns 0
    out.append({'args': [f(12.5), OUT, 0], 'words': {}, 'kids': []})
    return out
