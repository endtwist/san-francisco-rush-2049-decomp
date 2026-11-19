#!/usr/bin/env python3
"""tools/native/targeted/u3_cases.py CASES_DIR -- targeted cases of the U3-handports callees that no session calls.

  car_orientation_renormalize (0x800CF290)  the three rows of the car's orientation matrix, each scaled by the callee's inverse length
                                            (0x8008B424, answered with a chosen value) times 1.00025: ordinary rows, the unit row, a
                                            zero row (inverse length infinite), a negative row, in car slots 0 and 3

Reads one recording of another function from CASES_DIR/*/<addr>.dcc for the record header (stack pointer, symbol) and writes
CASES_DIR/targeted/<addr>.dcc. The exit words are computed here in float32 from the rule above;
`diffcheck --cases CASES_DIR --tree REFTREE FUNCTION` without --state runs them against the unconverted port, which has to pass
every one before the native code is checked or mutated against them.
"""
import glob
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402

CARS = 0x14A250          # physical base of cars[], stride 0x808
CARSTRIDE = 0x808
MAT = 0x2EC              # the 3x3 orientation matrix: rows at +0x2EC, +0x2F8, +0x304


def f32(x):
    """x rounded to float32 (a product of two float32 values is exact in a double, so one rounding is the float32 product)"""
    return struct.unpack('<f', struct.pack('<f', x))[0]


K_RENORM = struct.unpack('<f', struct.pack('<I', 0x3F800831))[0]


def f32bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def header(cases, addr):
    for f in sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % addr))):
        r = D.read(f)
        if r:
            return r[0]
    sys.exit('u3_cases: no recording of 0x%08X under %s' % (addr, cases))


def renormalize(h, out):
    rows = [
        (3, [(1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)], [1.0, 1.0, 1.0]),
        (0, [(0.6, 0.8, 0.0), (-0.8, 0.6, 0.0), (0.0, 0.0, 1.0)], [1.0, 1.0, 1.0]),
        (0, [(0.5, -0.25, 0.75), (1.5, 2.5, -3.5), (-0.125, 0.0625, 9.0)], [0.5, 0.25, 2.0]),
        (3, [(2.0, 4.0, 8.0), (0.0, 0.0, 0.0), (-1.0, -2.0, -4.0)], [0.125, 2.0 ** 100, 3.0]),
        (3, [(0.3, 0.5, 0.7), (0.11, 0.13, 0.17), (0.19, 0.23, 0.29)], [1.25, 1.75, 2.25]),
    ]
    seq = 1
    for slot, m, inv in rows:
        base = CARS + slot * CARSTRIDE + MAT
        words = {0x124118 + 4 * i: (0x3F800831, 0x3F800831) for i in range(3)}   # the rodata constants the port reads
        calls = []
        for r in range(3):
            k = f32(f32(inv[r]) * K_RENORM)
            for c in range(3):
                a = base + 12 * r + 4 * c
                x = f32(m[r][c])
                y = f32(x * k)
                words[a] = (f32bits(x), f32bits(y))
            kid = D.kid(0x8008B424, [0x80000000 | (base + 12 * r)], 0)
            kid['ret'] = (0, 0, f32bits(inv[r]), 0)
            calls.append(kid)
        out.append(D.case(h, [0x80000000 | (CARS + slot * CARSTRIDE)], words, calls, seq))
        seq += 1


def main():
    cases = sys.argv[1]
    h = header(cases, 0x800E31D4)
    out = []
    # the header's origin string is the file that registers the recorded port: physai_adapters.c, as for 0x800E31D4
    renormalize(dict(h, addr=0x800CF290), out)
    d = os.path.join(cases, 'targeted')
    os.makedirs(d, exist_ok=True)
    D.write(os.path.join(d, '800CF290.dcc'), out)
    print('wrote %d cases of 0x800CF290 in %s' % (len(out), d))


if __name__ == '__main__':
    main()
