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


# ---- heap_compact (game/memory/heap_compact.c): random heaps, the callee calls predicted by running the algorithm on a model of the block chain.
# The callee heap_free is given a minimal effect (the block's used / tag / lock bytes cleared: no merge, no poison fill), so the
# synthetic cases do not depend on the freed-payload poison bytes that no member of the model covers.
import u5_cases as U5  # noqa: E402

LOCK_QUEUE = 0x80152770
MAGIC = 0xFEDCBA98


def compact_calls(blocks, first):
    """blocks: {header address: dict(size, used, tag, lock, owner, next, prev)}; returns the heap_free / memmove calls in order"""
    calls = []

    def free(b):
        calls.append(('free', b + 32))
        blocks[b].update(used=0, tag=0, lock=0)
    b = first
    while b:
        k = blocks[b]
        if k['used'] and not k['lock'] and k['owner'] == 0 and not k['tag']:
            free(b)
            b = first
        b = blocks[b]['next']
    b = first
    last = [a for a in blocks if blocks[a]['next'] == 0][0]
    while b:
        k = blocks[b]
        after = k['next']
        if k['used'] and k['owner'] != 0 and not k['lock']:
            cur = first
            adjacent = 0
            nxt = 0
            while cur:
                if cur == b:
                    cur = 0
                    break
                c = blocks[cur]
                if c['used']:
                    nxt = c['next']
                else:
                    if c['size'] >= k['size']:
                        break
                    nxt = c['next']
                    if b == nxt:
                        adjacent = 1
                        break
                cur = nxt
            if cur:
                c = blocks[cur]
                c['owner'] = k['owner']
                c['used'] = 1
                c['tag'] = k['tag']
                c['lock'] = k['lock']
                size = k['size']
                k['owner'] = 0
                calls.append(('move', cur + 32, b + 32, k['size']))
                if adjacent or c['size'] - size >= 64:
                    t = cur + size + 32
                    tn = after if adjacent else c['next']
                    blocks[t] = dict(size=c['size'] - (0 if adjacent else size + 32), used=adjacent, tag=0, lock=0, owner=0, next=tn, prev=cur)
                    if tn:
                        blocks[tn]['prev'] = t
                    c['next'] = t
                    c['size'] = size
                    if adjacent:
                        b = t
                        k = blocks[b]
                free(b)
        b = after
    return calls


@gen('heap_compact', 0x800A51E0)
def g_heap_compact():
    r = random.Random(0x800A51E0)
    out = []
    h = 0x80300000
    slot0 = SCRATCH + 0x400
    for k in range(120):
        m = S.Mem()
        n = r.choice([2, 3, 4, 5, 6, 7])
        spec = []
        for i in range(n):
            used = r.choice([0, 1, 1])
            owner = slot0 + 4 * i if used and r.random() < 0.7 else 0
            spec.append((r.choice([32, 64, 96, 128, 192, 256, 320]), used, r.choice([0, 0, 1, 2]), owner))
        addrs, end = U5.heap_image(m, h, spec)
        blocks = {}
        for i, a in enumerate(addrs):
            lock = 1 if (spec[i][1] and r.random() < 0.15) else 0
            m.u8(a + 22, lock)
            blocks[a] = dict(size=spec[i][0], used=spec[i][1], tag=spec[i][2], lock=lock, owner=spec[i][3],
                             next=addrs[i + 1] if i + 1 < n else 0, prev=addrs[i - 1] if i else 0)
        for i in range(n):
            if spec[i][3]:
                m.u32(spec[i][3], addrs[i] + 32)
        calls = compact_calls(blocks, addrs[0])
        kids = [D.kid(0x80007270, [LOCK_QUEUE, 0, 1], 0)]
        for c in calls:
            if c[0] == 'free':
                kids.append(D.kid(0x80095FD8, [c[1], 0], 0, [(c[1] - 12, 0)]))
            else:
                kids.append(D.kid(0x800A47C0, [c[1], c[2], c[3]], c[1]))
        kids.append(D.kid(0x800075E0, [LOCK_QUEUE, 0, 0], 0))
        out.append(S.seed(0x800A51E0, 'v', [h], m, kids))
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
