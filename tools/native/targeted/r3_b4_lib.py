"""Helpers of the round 3 batch B4 seed specs (tools/native/targeted/r3_b4_*.py): words as the game reads them (big-endian: the byte at the
lowest address is the top byte of the word), floats, halfwords and bytes written into a {word address: value} table. Entry only: the author
states what the call reads; the reference (the unconverted port, with its direct callees run for real) records the result (seed_cases.py)."""
import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def put8(w, addr, v):
    a = addr & ~3
    sh = 24 - 8 * (addr & 3)
    w[a] = (w.get(a, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def put16(w, addr, v):
    a = addr & ~3
    sh = 16 - 8 * (addr & 2)
    w[a] = (w.get(a, 0) & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


def putf(w, addr, x):
    w[addr] = fb(x)


def putfv(w, addr, xs):
    for i, x in enumerate(xs):
        w[addr + 4 * i] = fb(x)


IDENT = [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0]
TILT = [0.0, 1.0, 0.0, -1.0, 0.0, 0.0, 0.0, 0.0, 1.0]       # a quarter turn about z: a matrix that is not the identity
CAR0 = 0x80152818       # game_car[0], 952 bytes each
CARS0 = 0x8014A250      # cars[0], 2056 bytes each
VIEWS0 = 0x80150B70     # views[0], 152 bytes each


def car_record(w, p, pos, mat, uvs, vel=(0.0, 0.0, 0.0), va4=(0.0, 0.0, 0.0), node=-1, mode=0, slot=0, pl_car=0):
    """the words of game_car[p] that the camera functions read"""
    c = CAR0 + 952 * p
    putfv(w, c + 8, pos)
    putfv(w, c + 0x14, vel)
    putfv(w, c + 0x2C, mat)
    putfv(w, c + 0x50, uvs)
    putfv(w, c + 0xA4, va4)
    w[c + 0xF4] = node & 0xFFFFFFFF
    put8(w, c + 0x35B, pl_car)
    put8(w, c + 0x35C, slot)
    put8(w, c + 0x35D, mode)
    return c
