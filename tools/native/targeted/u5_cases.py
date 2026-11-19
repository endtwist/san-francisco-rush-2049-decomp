#!/usr/bin/env python3
"""tools/native/targeted/u5_cases.py SEED_DIR [FUNCTION ...] -- seeds of lane r1-U5-pointers-audio-core (see synth.py for the method).

Writes SEED_DIR/s/<ROM ADDR>.dcc for the functions below (all of them when none is named). Each generator builds memory images from the
layout of the structure the code reads (written here from the code, not taken from any recording) and picks arguments on both sides
of every comparison the function makes.
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402
import synth as S  # noqa: E402

GEN = {}


def gen(name, addr):
    def deco(f):
        GEN[name] = (addr, f)
        return f
    return deco


MAGIC = 0xFEDCBA98
LOCK_QUEUE = 0x80152770


# ---- the game heap: Heap header (36 bytes) + 32-byte Block headers (game/memory/heap_*.c)
def heap_image(m, h, blocks, tbl=None, tbl2=None, max_handles=16):
    """blocks: [(payload size, used, tag, owner)]; returns the block header addresses.
    tbl = (count, slots address): the heap's own first handle table; tbl2 = (table address, count, slots address): a second one"""
    first = (h + 67) & ~31
    addrs = []
    a = first
    for size, used, tag, owner in blocks:
        addrs.append(a)
        a += 32 + size
    end = a
    m.u32(h + 0, MAGIC)
    m.u32(h + 4, 0)
    m.u32(h + 8, first)
    m.u32(h + 12, addrs[-1])
    m.u32(h + 16, end)
    m.u16(h + 20, max_handles)
    m.u32(h + 24, tbl[0] if tbl else 0)
    m.u32(h + 28, tbl[1] if tbl else 0)
    m.u32(h + 32, tbl2[0] if tbl2 else 0)
    for i, (size, used, tag, owner) in enumerate(blocks):
        b = addrs[i]
        m.u32(b + 0, MAGIC)
        m.u32(b + 4, addrs[i + 1] if i + 1 < len(addrs) else 0)
        m.u32(b + 8, addrs[i - 1] if i else 0)
        m.u32(b + 12, size)
        m.u32(b + 16, owner)
        m.u8(b + 20, used)
        m.u8(b + 21, tag)
        m.u8(b + 22, 0)
    if tbl2:
        m.u32(tbl2[0] + 0, tbl2[1])
        m.u32(tbl2[0] + 4, tbl2[2])
        m.u32(tbl2[0] + 8, 0)
    return addrs, end


@gen('heap_block_find', 0x80095EF4)
def g_heap_block_find():
    out = []
    for variant in range(4):
        m = S.Mem()
        h = 0x80300000
        slots, slots2, t2 = 0x80310000, 0x80310100, 0x80310200
        sizes = [(96, 1, 0, 0), (64, 1, 1, 0), (160, 0, 0, 0), (96, 1, 2, 0), (32, 1, 1, 0), (800, 0, 0, 0)]
        blocks, end = heap_image(m, h, sizes, tbl=(8, slots), tbl2=(t2, 4, slots2) if variant & 1 else None)
        for i in range(8):
            m.u32(slots + 4 * i, blocks[i % len(blocks)] + 32 + (4 * i if variant & 2 else 0))
        for i in range(4):
            m.u32(slots2 + 4 * i, blocks[(i + 3) % len(blocks)] + 32)
        # an address in a payload, a block header address (the boundary), one below the first block, one past the end
        for b in range(len(blocks)):
            for tag in (sizes[b][2], (sizes[b][2] + 1) & 3):
                out.append(S.seed(0x80095EF4, 'i', [h, blocks[b] + 32 + 4, tag], m))
            out.append(S.seed(0x80095EF4, 'i', [h, blocks[b], sizes[b][2]], m))
            out.append(S.seed(0x80095EF4, 'i', [h, blocks[b] + 31 + sizes[b][0] + 32 - 31, sizes[b][2]], m))
        out.append(S.seed(0x80095EF4, 'i', [h, blocks[0] - 1, 0], m))
        out.append(S.seed(0x80095EF4, 'i', [h, end, 0], m))
        # handle addresses: a slot of the first table, a slot of the second, the word after the last slot of a table
        for i in (0, 3, 7):
            out.append(S.seed(0x80095EF4, 'i', [h, slots + 4 * i, sizes[i % len(blocks)][2]], m))
        out.append(S.seed(0x80095EF4, 'i', [h, slots + 32, 0], m))
        out.append(S.seed(0x80095EF4, 'i', [h, slots - 4, 0], m))
        for i in (0, 2, 3):
            out.append(S.seed(0x80095EF4, 'i', [h, slots2 + 4 * i, sizes[(i + 3) % len(blocks)][2]], m))
        out.append(S.seed(0x80095EF4, 'i', [h, slots2 + 16, 0], m))
    return out


@gen('heap_alloc_at', 0x800A0FDC)
def g_heap_alloc_at():
    out = []
    h = 0x80300000
    for variant in range(6):
        m = S.Mem()
        # free blocks of different sizes between used ones; the lock calls and heap_find are the recorded callee calls
        sizes = [[(96, 1, 0, 0), (1024, 0, 0, 0), (64, 1, 0, 0), (96, 0, 0, 0), (256, 1, 0, 0), (2048, 0, 0, 0)],
                 [(2048, 0, 0, 0), (96, 1, 0, 0), (192, 0, 0, 0)],
                 [(96, 1, 0, 0), (320, 0, 0, 0), (96, 1, 0, 0), (96, 1, 0, 0)],
                 [(512, 0, 0, 0)],
                 [(96, 0, 0, 0), (96, 1, 0, 0), (1024, 0, 0, 0)],
                 [(96, 1, 0, 0), (96, 0, 0, 0), (96, 0, 0, 0), (4096, 0, 0, 0)]][variant]
        blocks, end = heap_image(m, h, sizes)
        kids = lambda addr: [D.kid(0x80007270, [LOCK_QUEUE, 0, 1], 0), D.kid(0x80095F8C, [addr], h), D.kid(0x800075E0, [LOCK_QUEUE, 0, 0], 0)]
        for bi, b in enumerate(blocks):
            payload = b + 32
            size = sizes[bi][0]
            # the payload start (nothing to carve in front), a carve of exactly 32..96 bytes in front (the gap joins the block
            # before it when under 64), and sizes around the 64-byte split limit
            for off in (0, 32, 64, 96, 128, 160, 32 * 5):
                if off + 32 > size:
                    continue
                addr = payload + off
                for want in (32, 64, 96, size - off - 32 if size - off - 32 > 0 else 32, size - off - 63, size - off - 64, size - off - 65):
                    if want <= 0 or off + want > size:
                        continue
                    out.append(S.seed(0x800A0FDC, 'i', [addr, want], m, kids(addr)))
    return out


@gen('heap_block_alloc', 0x80097384)
def g_heap_block_alloc():
    out = []
    h = 0x80300000
    for variant in range(5):
        m = S.Mem()
        sizes = [[(96, 1, 0, 0), (64, 0, 0, 0), (512, 0, 0, 0), (96, 1, 0, 0), (4096, 0, 0, 0)],
                 [(64, 0, 0, 0), (96, 1, 0, 0), (2048, 0, 0, 0)],
                 [(96, 1, 0, 0), (96, 1, 0, 0), (1024, 0, 0, 0)],
                 [(128, 0, 0, 0), (128, 0, 0, 0), (128, 0, 0, 0)],
                 [(8192, 0, 0, 0)]][variant]
        blocks, end = heap_image(m, h, sizes)
        free = [s for s in sizes if not s[1]]
        cand = {1, 31, 32, 33, 63, 64, 65, 95, 96, 97, 128, 160, 224, 480, 512, 513}
        for s in free:
            for d in (-97, -96, -65, -64, -63, -33, -32, -31, 0):
                cand.add(s[0] + d)
        for size in sorted(c for c in cand if 0 < c <= max(s[0] for s in free)):
            for owner, tag in ((0, 1), (0x80310040, 3), (0, 0)):
                out.append(S.seed(0x80097384, 'i', [h, size, owner, tag], m))
    return out


@gen('heap_init', 0x800E7B44)
def g_heap_init():
    out = []
    for h, end in ((0x80300000, 0x80340000), (0x80300020, 0x80300400), (0x80300044, 0x80301000), (0x80380000, 0x80380100), (0x80300000, 0x80300C00)):
        first = (h + 67) & ~31
        for count, a in ((16, 16), (1, 8), (64, 128), (0, 0), (3, 1), (200, 2), (33, 7)):
            if first + 32 + ((count * 4 + 31) & ~31) > end:
                continue
            m = S.Mem()
            m.u32(h + 16, end)
            slots = first + 32
            kids = [D.kid(0x80002790, [slots, 0, count * 4], slots)] if count > 0 else []
            out.append(S.seed(0x800E7B44, 'v', [h, count, a], m, kids))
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
