"""Seeds for syminit (0x800D11BC): in the 22 sessions initialize leaves the engine angular velocity at 0, so the rpm (the halfword at +0x7D0, the angular velocity
times two constants) is only ever 0. The seeds give the callee log the function declares (initialize with the angular velocity it leaves in the car at +0x408,
road, positions) over a spread of angular velocities and the two rodata constants at 0x8012416C and 0x80124170; the reference records the result.
Entry only: the car, the constants and the log."""
import struct

TEMPLATE = {'addr': 0x800D11BC, 'sym': b'syminit', 'ret': 'v'}
CARS = 0x8014A250
STRIDE = 0x808
INITIALIZE, ROAD, POSITIONS = 0x800D1004, 0x800CF06C, 0x800D0424
K1, K2 = 0x8012416C, 0x80124170


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    for slot in (0, 3, 5):
        car = CARS + slot * STRIDE
        for omega in (0.0, 1.0, -1.0, 100.0, -50.0, 12345.0, 1.0e9, 0.001):
            for k1, k2 in ((3.0, 0.5), (0.25, 8.0), (1.0, 1.0)):
                words = {K1: fb(k1), K2: fb(k2), car + 0x7D0: 0x12340000, car + 0x730: 0x05000000}
                kids = [D.kid(INITIALIZE, [car], 0, [(car + 0x408, fb(omega))]),
                        D.kid(ROAD, [car], 0, []),
                        D.kid(POSITIONS, [car], 0, [])]
                out.append({'args': [car], 'words': words, 'kids': kids})
    return out
