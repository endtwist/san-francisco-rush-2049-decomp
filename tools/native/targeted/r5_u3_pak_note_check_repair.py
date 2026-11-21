"""Seeds for pak_note_check_repair (0x800C7818), round 5 U3-pak-save: no session calls it from a state the sessions reach with a bad block (the hand port is
only called by profile_load and pak_ghost_entry_add and the sessions' notes are intact). A pseudo-random note image (2064 bytes) whose stored checksums are
computed with the game's checksum, then spoiled block by block: the version byte, the header, the 21 general options, the control config, each of the four mode
groups, entries of each of the six record tables and of the 13 car records, with and without repair. Entry only: the callee log (pak_note_delete,
pak_note_mark_dirty, profile_option_set, profile_controls_default, memset, memcpy, profile_car_parts_default_set; the checksum is a direct call) is what the
original calls in each state, modelled here by control flow; the reference records the result (seed_cases.py)."""
import random

TEMPLATE = {'addr': 0x800C7818, 'sym': b'pak_note_check_repair', 'retk': 0x6869}
H0, R0 = 0x8013C128, 0x8013E5D8
NOTES_H = 0x80144C60
DATA_H, BLK = 0x80300800, 0x80301000
OPTS, TRACK = 0x80146108, 0x8014978C
DELETE, MARK, OPT_SET, CTRL_DEF, MEMSET, MEMCPY, CARS_DEF = 0x800A2680, 0x800A2504, 0x800B4818, 0x800C77C4, 0x80002790, 0x80007C68, 0x800C760C
M = 0xFFFFFFFF
TABLES = [(0x8C, 0x60, 0x240), (0x50C, 0x40, 0x100), (0x60C, 0xC, 0x60), (0x66C, 0x18, 0x18), (0x684, 0x1C, 0x70), (0x6F4, 0x4C, 0x4C)]
GROUPS = [(0x48, 0x10, 0x14, 0), (0x5C, 0xC, 0x10, 6), (0x6C, 0x10, 0x14, 0xE), (0x80, 8, 0xC, 0x12)]


def checksum(bs):
    r = 0
    for v in bs:
        op = v & 7
        if op == 0:
            r = (r - v) & M
        elif op == 1:
            r |= v
        elif op == 2:
            r &= v
        elif op == 3:
            r ^= v
        elif op == 4:
            r = (r * v) & M
        elif op == 5:
            r //= v
        else:
            r = (r + v) & M
    return r


def seeds(D):
    out = []
    rnd = random.Random(7818)

    def put(w, addr, v, n=4):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(idx=0, repair=0, version=0x10, bad=(), seed=0):
        """bad: names of the spoiled parts: 'head' 'opts' 'ctrl' 'g0'..'g3' 't0'..'t5' (the first entry; 't0x' every entry) 'c0'..'c12'"""
        r = random.Random(seed * 131 + idx)
        b = bytearray(r.randrange(256) for _ in range(2064))
        b[12] = version

        def fix(off, n, at=None):
            s = checksum(b[off:off + n])
            b[(at if at is not None else off - 4):(at if at is not None else off - 4) + 4] = s.to_bytes(4, 'big')

        fix(4, 0x18, 0)
        fix(0x20, 0x15, 0x1C)
        fix(0x3C, 0xB, 0x38)
        for goff, n, _, _ in GROUPS:
            fix(goff + 4, n, goff)
        for toff, stride, lim in TABLES:
            for i in range(0, lim, stride):
                fix(toff + i + 4, stride - 4, toff + i)
        for i in range(13):
            fix(0x740 + 16 * i + 4, 0xC, 0x740 + 16 * i)

        def spoil(at):
            b[at] ^= 0x5A

        for name in bad:
            if name == 'head':
                spoil(0)
            elif name == 'opts':
                spoil(0x1C)
            elif name == 'ctrl':
                spoil(0x38)
            elif name[0] == 'g':
                spoil(GROUPS[int(name[1])][0])
            elif name[0] == 't':
                t = int(name[1])
                toff, stride, lim = TABLES[t]
                for i in range(0, lim, stride) if name.endswith('x') else (0,):
                    spoil(toff + i)
            elif name[0] == 'c':
                spoil(0x740 + 16 * int(name[1:]))
        w = {}
        h, rr, nh = H0 + 4 * idx, R0 + 0x30 * idx, NOTES_H + 4 * (idx % 60)
        put(w, h, rr)
        put(w, rr + 8, nh)
        put(w, rr + 0x2C, DATA_H)
        put(w, DATA_H, BLK)
        for i in range(0, 2064, 4):
            put(w, BLK + i, int.from_bytes(b[i:i + 4], 'big'))
        optv = [r.randrange(256) for _ in range(41)]
        for i, v in enumerate(optv):
            put(w, OPTS + i, v, 1)
        put(w, TRACK, 3, 1)
        for i in range(11):
            put(w, rr + 0x21 + i, r.randrange(256), 1)
        # the callee log of the original
        kids = []

        def sgn(v):
            return v - 256 if v & 128 else v

        def mark(addr, n):
            kids.append(D.kid(MARK, [nh, addr, n]))

        res = 0
        if b[12] != 0x10:
            if repair:
                kids.append(D.kid(DELETE, [nh]))
                return {'args': [h, repair], 'words': w, 'kids': kids}
            res = 1
        if checksum(b[4:0x1C]) != int.from_bytes(b[0:4], 'big'):
            res = 1
            if repair:
                mark(BLK, 4)
        if checksum(b[0x20:0x35]) != int.from_bytes(b[0x1C:0x20], 'big'):
            res = 1
            if repair:
                for i in range(0x15):
                    kids.append(D.kid(OPT_SET, [h, i, sgn(optv[i]) & M]))
        if checksum(b[0x3C:0x47]) != int.from_bytes(b[0x38:0x3C], 'big'):
            res = 1
            if repair:
                kids.append(D.kid(CTRL_DEF, [rr + 0x21]))
                kids.append(D.kid(MEMCPY, [BLK + 0x3C, rr + 0x21, 0xB], BLK + 0x3C))
                mark(BLK + 0x38, 0xF)
        for goff, n, total, trk in GROUPS:
            if checksum(b[goff + 4:goff + 4 + n]) != int.from_bytes(b[goff:goff + 4], 'big'):
                res = 1
                if repair:
                    for i in range(0x15, 0x29):
                        kids.append(D.kid(OPT_SET, [h, i, sgn(optv[i]) & M]))
                    kids.append(D.kid(MEMSET, [BLK + goff, 0, total], BLK + goff))
                    mark(BLK + goff, total)
        for toff, stride, lim in TABLES:
            for i in range(0, lim, stride):
                e = toff + i
                if checksum(b[e + 4:e + stride]) != int.from_bytes(b[e:e + 4], 'big'):
                    res = 1
                    if repair:
                        kids.append(D.kid(MEMSET, [BLK + e, 0, stride], BLK + e))
                        mark(BLK + e, stride)
        for i in range(13):
            e = 0x740 + 16 * i
            if checksum(b[e + 4:e + 16]) != int.from_bytes(b[e:e + 4], 'big'):
                res = 1
                if repair:
                    kids.append(D.kid(CARS_DEF, [h, i]))
                    mark(BLK + e, 0x10)
        return {'args': [h, repair], 'words': w, 'kids': kids}

    names = ['head', 'opts', 'ctrl', 'g0', 'g1', 'g2', 'g3'] + ['t%d' % i for i in range(6)] + ['t%dx' % i for i in range(6)] + ['c0', 'c5', 'c12']
    out.append(one(0, 0))
    out.append(one(1, 1))
    for repair in (0, 1):
        out.append(one(2, repair, version=0x11))
        out.append(one(3, repair, version=0x00, bad=('head', 'opts')))
        for n, name in enumerate(names):
            out.append(one((n * 3 + 4) % 64, repair, bad=(name,), seed=n))
        out.append(one(63, repair, bad=tuple(names)))
        out.append(one(31, repair, bad=('head', 'ctrl', 'g1', 't3x', 'c12')))
        out.append(one(17, repair, bad=('opts', 'g3', 't0', 't5', 'c0')))
    return out
