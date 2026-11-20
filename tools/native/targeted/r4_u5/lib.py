"""Seed helpers of round 4, U5-pointers-render-physics-track.

`words` of a seed is physical-or-KSEG0 address -> the u32 the game reads at that (4-aligned) address. The records are placed in the heap
region (0x80460000 ...) the way earlier rounds' seeds do; their layouts are the N64 offsets of tools/native/heap_types.spec.
"""
import random
import struct

CAM_LIST = 0x8013C300      # 30 words: the scene cameras
CAM_COUNT = 0x8013F1DC     # camera_list.count
G_POLYS = 0x801497F8       # the polygon table address word (24-byte records, flags +2)
CARS = 0x8014A250          # the car records (2056 bytes each)
STACK = 0x8081A000         # template sp of the seeds


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def put(w, addr, v, width=4):
    """store a value of `width` bytes at addr in the word dict (big-endian as the game reads it)"""
    v &= (1 << (8 * width)) - 1
    for i in range(width):
        a = addr + i
        b = (v >> (8 * (width - 1 - i))) & 0xFF
        wa = a & ~3
        sh = 24 - 8 * (a & 3)
        cur = w.get(wa, 0)
        w[wa] = (cur & ~(0xFF << sh) & 0xFFFFFFFF) | (b << sh)


def putf(w, addr, x):
    put(w, addr, bits(x), 4)


def rnd_f(rng, lo=-5.0, hi=5.0):
    return struct.unpack('>f', struct.pack('>f', rng.uniform(lo, hi)))[0]


OBJ = 0x80460000       # animated objects (112 bytes each, 0x100 apart)
CTL = 0x80461000       # control records
SCN = 0x80462000       # scenes
KEYS = 0x80463000      # key arrays (68 bytes per key)


def camera(w, k, scene_id, idx=0, mode=0, f10=0.5, flags=0, count=3, rng=None):
    """camera k of the list: the object, its control record, its scene and the keys; returns the object address"""
    o, c, s, ks = OBJ + 0x100 * k, CTL + 0x100 * k, SCN + 0x100 * k, KEYS + 0x400 * k
    rng = rng or random.Random(k)
    put(w, CAM_LIST + 4 * k, o)
    put(w, o + 108, c)
    put(w, c + 0, s)
    put(w, c + 12, ((idx & 0xFFFF) << 16) | (mode & 0xFFFF))
    putf(w, c + 16, f10)
    put(w, s + 16, flags & 0xFFFFFFFF)
    put(w, s + 20, ((count & 0xFFFF) << 16) | (scene_id & 0xFFFF))
    put(w, s + 28, ks)
    for i in range(max(count, idx + 1)):
        for j in range(3):
            putf(w, ks + 68 * i + 12 + 4 * j, rnd_f(rng))
    return o
