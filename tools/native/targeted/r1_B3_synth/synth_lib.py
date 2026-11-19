#!/usr/bin/env python3
# synth.py: hand-made base cases (DCC1 records) for B3 functions that no session calls. Words are physical addresses with
# their entry and exit values; the exit values follow the reference port (checked by running the reference tree through the
# identity harness). Perturbation then varies them with the reference as the oracle.
import struct, random, os, sys

OUT = os.environ.get('SYNTH_OUT', 'cases/synth')   # the directory of the .dcc files (a case directory of tools/native/dc.py: <cases>/<session>/<ADDR>.dcc)
os.makedirs(OUT, exist_ok=True)
rnd = random.Random(2049)
SP = 0x80825AE8


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def f2u(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def u2f(u):
    return struct.unpack('<f', struct.pack('<I', u))[0]


def ph(a):
    return a & 0x1FFFFFFF


class Rec:
    def __init__(self, addr, args, retk, ret, words, kids=()):
        self.addr, self.args, self.retk, self.ret, self.words, self.kids = addr, args, retk, ret, words, list(kids)

    def pack(self, seq):
        b = b'DCC1' + struct.pack('<4I', self.addr, seq, SP, len(self.args))
        b += struct.pack('<2I', ord(self.retk) | (ord('g') << 8), 0)
        for a in self.args:
            b += struct.pack('<IQ', ord('i'), a & 0xFFFFFFFF)
        b += struct.pack('<3IQ', self.ret & 0xFFFFFFFF, 0, 0, 0)
        ws = self.words
        b += struct.pack('<I', len(ws))
        for a, e, x in ws:
            b += struct.pack('<3I', a, e & 0xFFFFFFFF, x & 0xFFFFFFFF)
        b += struct.pack('<I', len(self.kids))
        for k in self.kids:
            kaddr, kargs, kret = k[0], k[1], k[2]
            kchg = k[3] if len(k) > 3 else []
            b += struct.pack('<2I', kaddr, len(kargs))
            for a in kargs:
                b += struct.pack('<IQ', ord('i'), a & 0xFFFFFFFF)
            b += struct.pack('<3IQ', kret & 0xFFFFFFFF, 0, 0, 0)
            b += struct.pack('<I', len(kchg))
            for ca, cv in kchg:
                b += struct.pack('<2I', ca, cv & 0xFFFFFFFF)
            b += struct.pack('<I', 0)
        return b


def write(addr, recs):
    with open(os.path.join(OUT, '%08X.dcc' % addr), 'wb') as f:
        for i, r in enumerate(recs):
            f.write(r.pack(i))


VOICES = 0x8004BEB8
VOICE = 416

