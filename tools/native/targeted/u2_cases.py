#!/usr/bin/env python3
"""tools/native/targeted/u2_cases.py SEED_DIR [FUNCTION ...] -- seeds of round 2 lane U2-types-model (see synth.py for the method).

Writes SEED_DIR/s/<ROM ADDR>.dcc for the functions below (all of them when none is named). Each generator builds the memory image from the layout
the code reads (written here from the code, not taken from any recording) and picks arguments on both sides of every comparison.
Scratch memory is the byte run `lang_data` (0x8019D500, 12,896 bytes of the model), which the state module maps byte for byte.
"""
import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402
import synth as S  # noqa: E402

GEN = {}
SCRATCH = 0x8019D600
KIND_F = ord('f')


def gen(name, addr):
    def deco(f):
        GEN[name] = (addr, f)
        return f
    return deco


def fbits(v):
    return struct.unpack('>I', struct.pack('>f', v))[0]


def fseed(addr, kind, args, mem, kids=()):
    """a seed whose arguments may be floats: (value, 'f') entries"""
    s = S.seed(addr, kind, [0] * len(args), mem, kids)
    s['args'] = [(KIND_F, struct.unpack('<I', struct.pack('<f', a[0]))[0]) if isinstance(a, tuple) else (D.KIND_I, a & 0xFFFFFFFF) for a in args]
    return s


def rf(r):
    return r.choice([0.0, 1.0, -1.0, 0.5, 3.0, -7.25, 1e-3, 1e3, r.uniform(-100, 100), r.uniform(-1, 1), r.uniform(-1e6, 1e6)])


@gen('guLookAtF', 0x80008EB0)
def g_gulookatf():
    r = random.Random(0x80008EB0)
    out = []
    for k in range(80):
        m = S.Mem()
        mf = SCRATCH
        for i in range(16):
            m.f32(mf + 4 * i, rf(r))
        ident = [(mf + 4 * (4 * i + j), fbits(1.0 if i == j else 0.0)) for i in range(4) for j in range(4)]
        vals = [rf(r) for _ in range(9)]
        if k % 10 == 0:
            vals[3:6] = vals[0:3]                # eye == at: a zero look vector
        if k % 10 == 1:
            vals[6:9] = [0.0, 0.0, 0.0]          # zero up vector
        if k % 10 == 2:
            vals[6:9] = [vals[3] - vals[0], vals[4] - vals[1], vals[5] - vals[2]]   # up parallel to the look direction
        args = [mf] + [(v,) for v in vals]
        out.append(fseed(0x80008EB0, 'v', args, m, [D.kid(0x80009394, [mf], 0, ident)]))
    return out


@gen('menu_input_sound_play_two_way', 0x800FEC60)
def g_menu_sound():
    out = []
    for v in (0, 1, 2, 3, -1, -2, 0x7FFFFFFF, 0x80000000, 255, 256):
        m = S.Mem()
        out.append(S.seed(0x800FEC60, 'v', [v], m, [D.kid(0x80092360, [46 if v & 1 else 38, 0, 1, 0], 0)]))
    return out


@gen('res_chunks_rebase', 0x80096BBC)
def g_res_chunks_rebase():
    r = random.Random(0x80096BBC)
    out = []
    for k in range(60):
        m = S.Mem()
        table, hdr, ents = SCRATCH, SCRATCH + 0x100, SCRATCH + 0x140
        count = r.choice([0, 1, 2, 3, 5, 8, -1])
        delta = r.choice([0, 0x40, 0x1000, 0x7FFF0000 & ~3, 0xFFFFFF00])
        old = (hdr - delta) & 0xFFFFFFFF
        for o in (0, 4, 8):
            m.u32(table + o, r.getrandbits(32))
        m.u32(hdr, r.choice([ents - delta, ents, ents - delta + 4]) & 0xFFFFFFFF)
        m.u32(hdr + 4, count)
        for i in range(8):
            for o in (0, 4, 8):
                m.u32(ents + 12 * i + o, r.getrandbits(32))
        # arg0 = 0 (nothing happens), otherwise the table; arg1 + arg2 = the header address
        t = 0 if k % 12 == 0 else table
        out.append(S.seed(0x80096BBC, 'v', [t, old, delta], m))
    return out


def main():
    outdir = sys.argv[1]
    want = sys.argv[2:] or sorted(GEN)
    by_addr = {}
    for n in want:
        addr, f = GEN[n]
        by_addr[addr] = f()
        print('%-28s 0x%08X %d seeds' % (n, addr, len(by_addr[addr])))
    S.write_seeds(outdir, by_addr)


if __name__ == '__main__':
    main()
