"""tools/native/targeted/synth.py -- synthetic seed cases for functions the 22 sessions never call, or call on too few branches.

A seed is a call record written by hand: the function's address, its arguments, the words of the image it reads (entry values) and
the callee calls it will make. The seed's exit words are not known and not used: the REFERENCE (the unconverted port, a PP_CALLREC
build in identity mode) is run on variants of the seed by `diffcheck --perturb` (harness/dc_main.c perturb_main: one to three
changes of an argument or an entry word, the neighbourhood of every integer argument first), and the recorder inside it writes
each variant as a new, correct case. The native code is then checked against those cases like against recorded ones:

    1. python3 tools/native/targeted/u5_cases.py SEED_DIR            writes SEED_DIR/s/<ADDR>.dcc for every function it knows
    2. diffcheck --cases SEED_DIR --perturb K  FUNCTION  (reference tree)    writes SEED_DIR/perturbed/<ADDR>.dcc
    3. cat SEED_DIR/perturbed/<ADDR>.dcc >> CASES/perturbed/<ADDR>.dcc       (CASES: the recorded cases of the function, if any)

Nothing here is ROM-derived: the memory images are built from the structure layouts of the code under test.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402


def retk(kind):
    """the return-kind word of a record: origin 'g' (generated port) in the high byte, the kind letter ('i' 'v' 'f') below"""
    return (ord('g') << 8) | ord(kind)


class Mem:
    """a sparse image of big-endian words at N64 addresses; the typed setters write fields at byte offsets"""

    def __init__(self):
        self.w = {}

    def u32(self, addr, v):
        assert addr % 4 == 0, hex(addr)
        self.w[addr & 0x1FFFFFFF] = v & 0xFFFFFFFF

    def get32(self, addr):
        return self.w.get(addr & 0x1FFFFFFF, 0)

    def u16(self, addr, v):
        a = addr & ~3
        sh = 16 - 8 * (addr & 2)
        cur = self.get32(a)
        self.w[a & 0x1FFFFFFF] = (cur & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)

    def u8(self, addr, v):
        a = addr & ~3
        sh = 24 - 8 * (addr & 3)
        cur = self.get32(a)
        self.w[a & 0x1FFFFFFF] = (cur & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)

    def f32(self, addr, v):
        self.u32(addr, struct.unpack('>I', struct.pack('>f', v))[0])

    def bytes(self, addr, data):
        for i, b in enumerate(data):
            self.u8(addr + i, b)


def seed(addr, kind, args, mem, kids=(), seq=0, sp=0x80800000):
    """a call record of the function at ROM address `addr`; every word of `mem` is an entry word (exit = entry)"""
    return {'addr': addr, 'seq': seq, 'sp': sp, 'retk': retk(kind), 'sym': b'',
            'args': [(D.KIND_I, a & 0xFFFFFFFF) for a in args], 'ret': (0, 0, 0, 0),
            'w': [[a, v, v] for a, v in sorted(mem.w.items())], 'kids': list(kids)}


def write_seeds(outdir, by_addr):
    """by_addr: {rom address: [seed, ...]} -> outdir/s/<ADDR>.dcc"""
    d = os.path.join(outdir, 's')
    os.makedirs(d, exist_ok=True)
    for addr, seeds in by_addr.items():
        for i, s in enumerate(seeds):
            s['seq'] = i
        D.write(os.path.join(d, '%08X.dcc' % addr), seeds)
