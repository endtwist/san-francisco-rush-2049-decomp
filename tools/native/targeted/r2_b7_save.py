"""Seeds of round 2 batch B7 for functions no session of the 22 calls: pak_note_image_free (0x800A25C0), ghost_record_insert (0x800CB748),
code_string_decode (0x800DC248), frame_submit_and_poll_inputs (0x800C9AE0), profile_track_option_get (0x800B4B00).

Entry only: the reference (the unconverted port) records exit words, return values and calls; the declared callee logs are checked by the
harness (seed_cases.py). A callee's effect (kid chg) is declared only on words the model has members for: bytes of heap blocks the
callees write (poison fill, the ghost payload) are not state and are left out.
"""
import struct

RECV = 0x80007270
SEND = 0x800075E0
POISON = 0x80095EC0
HEAP_FREE = 0x80095FD8
MEMCPY = 0x80007C68
MEMMOVE = 0x800A47C0
HANDLE_ALLOC = 0x800974EC
STACK = 0x8081A010


def f32bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


class Mem:
    """a sparse memory of big-endian words for the seed generators"""

    def __init__(self):
        self.w = {}

    def put(self, a, v):
        self.w[a & ~3] = v & 0xFFFFFFFF

    def get(self, a):
        return self.w.get(a & ~3, 0)

    def byte(self, a):
        return (self.get(a) >> (24 - 8 * (a & 3))) & 0xFF

    def setbyte(self, a, b):
        sh = 24 - 8 * (a & 3)
        self.put(a, (self.get(a) & ~(0xFF << sh)) | ((b & 0xFF) << sh))

    def half(self, a, v):
        self.setbyte(a, v >> 8)
        self.setbyte(a + 1, v)

    def copy(self, dst, src, n):
        """memmove into a copy of the memory; returns the changed words {address: value}"""
        data = [self.byte(src + i) for i in range(n)]
        other = Mem()
        other.w = dict(self.w)
        for i, b in enumerate(data):
            other.setbyte(dst + i, b)
        return {a: v for a, v in other.w.items() if self.w.get(a) != v}


def kid(D, addr, args=(), ret=0, chg=None):
    return D.kid(addr, list(args), ret, sorted((chg or {}).items()))


# --------------------------------------------------------------------------------------------- pak_note_image_free
HEAPS = 0x801527C8
NOTES = 0x80144DC0
HANDLES = 0x80144C60
PAKS = 0x80144030
LOCK = 0x80152770


def image_free(D):
    out = []
    for variant in range(48):
        m = Mem()
        H = 0x80300000
        prev_free = variant & 1
        next_free = (variant >> 1) & 1
        owner = (variant >> 2) & 1
        tag_variant = (variant >> 3) & 1          # the first block has another tag: the search moves on
        via_handle = (variant >> 4) & 1
        two_heaps = (variant >> 5) & 1
        port, file = (0, 0), (1, 3)
        pidx, fidx = [(0, 0), (1, 3), (3, 15)][variant % 3]
        k = variant % 5
        note = NOTES + 76 * k
        hnd = HANDLES + 4 * k
        # the chain of blocks of one heap: B0 (previous), B1 (target), B2 (next), B3 (rest)
        base = H + 0x40
        sizes = [0x40, 0x60, 0x40, 0x80]
        blocks = []
        a = base
        for s in sizes:
            blocks.append(a)
            a += 32 + s
        end = a
        used = [0 if prev_free else 1, 1, 0 if next_free else 1, 1]
        tags = [0 if prev_free else 3, 0, 0 if next_free else 5, 2]
        if tag_variant:
            # an earlier used block of tag 0 whose payload does not hold the address: block_find must skip to the next
            tags[0] = 0
            used[0] = 1
            prev_free = 0
        slot = 0x80144C00 + 4 * (variant % 7)
        for i, b in enumerate(blocks):
            m.put(b, 0xFEDCBA98)
            m.put(b + 4, blocks[i + 1] if i + 1 < len(blocks) else 0)
            m.put(b + 8, blocks[i - 1] if i else 0)
            m.put(b + 12, sizes[i])
            m.put(b + 16, slot if (owner and i == 1) else 0)
            m.put(b + 20, (used[i] << 24) | (tags[i] << 16) | (0 << 8))
        payload = blocks[1] + 32
        m.put(H, 0x12345678)
        m.put(H + 4, 0)
        m.put(H + 8, blocks[0])
        m.put(H + 12, blocks[-1])
        m.put(H + 16, 0x80302000)
        m.put(H + 20, 4 << 16)
        slots = 0x80301000
        if via_handle:
            m.put(H + 24, 4)
            m.put(H + 28, slots)
            m.put(slots + 4, payload)
            data = slots + 4
        else:
            m.put(H + 24, 0)
            m.put(H + 28, 0)
            data = payload
        m.put(H + 32, 0)
        if two_heaps:
            H2 = 0x80380000
            m.put(H2, 0x12345678)
            m.put(H2 + 8, H2 + 0x40)
            m.put(H2 + 12, H2 + 0x40)
            m.put(H2 + 16, H2 + 0x200)
            m.put(H2 + 0x40, 0xFEDCBA98)
            m.put(H2 + 0x40 + 12, 0x100)
            m.put(H2 + 0x40 + 20, 1 << 24)
            m.put(H, 0x12345678)
            m.put(H + 4, H2)
            m.put(HEAPS, H)
        else:
            m.put(HEAPS, H)
        if owner:
            m.put(slot, payload)
        m.put(hnd, note)
        m.put(note + 16, (pidx << 24) | (fidx << 16))
        m.put(note + 72, data)
        busy = PAKS + 772 * pidx + 100 + 40 * fidx + 34
        m.setbyte(busy, 1)
        kids = [kid(D, RECV, [LOCK, 0, 1])]
        # the poison of the payload, then of the next header when it is free and absorbed, then of the block header when the previous one is free
        kids.append(kid(D, POISON, [payload, sizes[1]]))
        if next_free:
            kids.append(kid(D, POISON, [blocks[2], 32], 0, {blocks[2] + 4 * w: 0x7FFF0BAD for w in range(8)}))
        if prev_free:
            kids.append(kid(D, POISON, [blocks[1], 32], 0, {blocks[1] + 4 * w: 0x7FFF0BAD for w in range(8)}))
        kids.append(kid(D, SEND, [LOCK, 0, 0]))
        out.append({'args': [hnd], 'words': dict(m.w), 'kids': kids})
    # no image: nothing happens
    m = Mem()
    m.put(HANDLES, NOTES)
    m.put(NOTES + 72, 0)
    out.append({'args': [HANDLES], 'words': dict(m.w), 'kids': []})
    return out


# ------------------------------------------------------------------------------------------- ghost_record_insert
GHOST = 0x8012E6F8
ONE_ROW = 0x80156994
SLOTS = 0x8013FEC8             # unk_8013FECA is byte 2 of this word


def ghost_insert(D):
    out = []
    ENTRY = 0x80330000
    TBL = 0x80320000
    REC = 0x80321000
    HS = 0x80322000
    BLK = 0x80323000
    NEWH = 0x80328000
    NEWB = 0x80329000
    variant = 0
    for onerow in (0, 1):
        for (pl, mode) in ((0, 0), (2, 1), (5, 0)):
            for scores in range(10):
                for slots in (3,):
                    for rec0_null in (0, 1):
                        for nbytes in (0, 16):
                            variant += 1
                            m = Mem()
                            m.put(GHOST, TBL)
                            m.put(ONE_ROW, (0 if onerow == 0 else 1) << 24)
                            m.put(SLOTS, slots << 8)
                            row = 0 if onerow == 0 else ((6 if mode else 0) + pl) * 3
                            for r in range(40):
                                m.put(TBL + 4 * r, REC + 44 * r)
                            # the entry: header with player, mode, name, ident, score, bytes
                            sc = [5.0, 5.0, 4.0, 4.5, 6.0, 5.5, 3.0, 5.0, 7.0, 4.9][scores]
                            m.put(ENTRY + 4, (pl << 8) | mode)             # byte 6, 7 are the low half of the word at +4
                            for i in range(13):
                                m.setbyte(ENTRY + 22 + i, 0x41 + i)
                            for i in range(8):
                                m.setbyte(ENTRY + 40 + i, 0x61 + i)
                            m.put(ENTRY + 56, f32bits(sc))
                            m.put(ENTRY + 60, nbytes)
                            m.put(ENTRY + 76, 0x11111111)
                            m.put(ENTRY + 80, 0x22222222)
                            m.put(ENTRY + 84, 0x33333333)
                            # the records of the row: handles of earlier ghosts of the same player and mode with the scores of the variant
                            order = [(4.0, 5.0, 6.0), (6.0, 5.0, 4.0), (5.0, 5.0, 5.0), (3.0, 4.0, 8.0), (9.0, 9.5, 10.0), (4.0, 7.0, 3.0),
                                     (5.0, 6.0, 4.0), (5.5, 5.5, 5.5), (2.0, 2.0, 2.0), (6.0, 6.0, 6.0)][scores]
                            for s in range(3):
                                ri = row + s
                                rec = REC + 44 * ri
                                for w in range(11):
                                    m.put(rec + 4 * w, 0xA0000000 + 256 * ri + w)
                                null = rec0_null and s == 0
                                if s == 2 and scores == 5:
                                    null = 1
                                if null:
                                    m.put(rec + 40, 0)
                                else:
                                    m.put(rec + 40, HS + 4 * ri)
                                    m.put(HS + 4 * ri, BLK + 0x100 * ri)
                                    hb = BLK + 0x100 * ri
                                    m.put(hb + 4, (pl << 8) | mode)
                                    m.put(hb + 56, f32bits(order[s]))
                            init = dict(m.w)
                            # the scan of the original
                            idx = 0
                            while idx < slots:
                                recp = REC + 44 * (row + idx)
                                hw = m.get(recp + 40)
                                if hw != 0:
                                    hb = m.get(hw)
                                    if (struct.unpack('>b', bytes([m.byte(hb + 6)]))[0] == pl and m.byte(hb + 7) == mode
                                            and not (sc < struct.unpack('>f', struct.pack('>I', m.get(hb + 56)))[0])):
                                        break
                                idx += 1
                            i = idx - 1
                            kids = []
                            if i >= 0:
                                r0 = REC + 44 * row
                                h0 = m.get(r0 + 40)
                                if h0 != 0:
                                    kids += [kid(D, RECV, [0x80152770, 0, 1]), kid(D, HEAP_FREE, [h0, 0]), kid(D, SEND, [0x80152770, 0, 0])]
                                chg = {}
                                if i > 0:
                                    chg = m.copy(r0, r0 + 44, i * 44)
                                    kids.append(kid(D, MEMMOVE, [r0, r0 + 44, i * 44], r0, chg))
                                    for a, v in chg.items():
                                        m.put(a, v)
                                ri = REC + 44 * (row + i)
                                # name, ident
                                c1 = m.copy(ri + 10, ENTRY + 22, 13)
                                kids.append(kid(D, MEMCPY, [ri + 10, ENTRY + 22, 13], ri + 10, c1))
                                for a, v in c1.items():
                                    m.put(a, v)
                                c2 = m.copy(ri + 24, ENTRY + 40, 8)
                                kids.append(kid(D, MEMCPY, [ri + 24, ENTRY + 40, 8], ri + 24, c2))
                                for a, v in c2.items():
                                    m.put(a, v)
                                kids.append(kid(D, HANDLE_ALLOC, [0, nbytes + 88], NEWH, {NEWH: NEWB}))
                                m.put(NEWH, NEWB)
                                c3 = m.copy(NEWB, ENTRY, 88)
                                kids.append(kid(D, MEMCPY, [NEWB, ENTRY, 88], NEWB, c3))
                                kids.append(kid(D, MEMCPY, [NEWB + 88, ENTRY + 88, nbytes], NEWB + 88))
                            out.append({'args': [ENTRY, ENTRY + 88], 'words': init, 'kids': kids})
    return out


# ------------------------------------------------------------------------------------------- code_string_decode
BITS = 0x801170E8
TABLE = 0x80116FE8
BUF = 0x8012E618


def emulate_decode(table, byte_count, data_bits, check_bits, s):
    """the original's result for string s (a list of byte values) and the buffer afterwards"""
    buf = [0] * 32
    cursor = 0
    data_bits += check_bits

    def write(value, nbits):
        nonlocal cursor
        if data_bits < cursor + nbits:
            return 0
        for i in range(nbits):
            buf[cursor >> 3] |= ((value >> i) & 1) << (cursor & 7)
            cursor += 1
        return 1
    for c in s:
        v = table.get(c, 0)
        if v == 255:
            return 0
        if not write(v, 5):
            return 0
    data_bits -= check_bits
    # checksum
    total = 0
    if check_bits:
        for i in range(data_bits):
            bit = buf[i >> 3] & (1 << (i & 7))
            while bit >= (1 << (check_bits & 31)):
                bit >>= check_bits & 31
            total += bit
    total &= (1 << (check_bits & 31)) - 1
    got = 0
    pos = data_bits
    for i in range(check_bits):
        got |= ((buf[pos >> 3] >> (pos & 7)) & 1) << i
        pos += 1
    return 1 if total == got else 0


def code_decode(D):
    out = []
    STR = 0x80350000
    table = {c: (c - 65) % 32 for c in range(65, 97)}
    table[33] = 255
    table[48] = 255
    import itertools
    for byte_count, data_bits, check_bits in ((12, 60, 4), (12, 60, 3), (8, 40, 5), (32, 240, 8), (0, 0, 0), (4, 20, 2), (12, 50, 0), (10, 70, 6)):
        found = {0: None, 1: None}
        cands = []
        alphabet = [65, 66, 67, 70, 75, 82, 90, 91, 95]
        for L in range(0, 14):
            for _ in range(60):
                import random
                rnd = random.Random(byte_count * 1000 + data_bits * 10 + check_bits + L * 77 + _)
                s = [rnd.choice(alphabet) for _ in range(L)]
                cands.append(s)
        for s in cands:
            r = emulate_decode(table, byte_count, data_bits, check_bits, s)
            if found[r] is None or (r == 1 and len(s) > len(found[1])):
                found[r] = s
        strings = [s for s in found.values() if s is not None]
        strings.append([65, 66, 33, 67])             # an invalid character
        strings.append([65] * 14)                    # too long for the bits
        strings.append([])
        # a string whose total bits exactly fill data_bits + check_bits
        n = (data_bits + check_bits) // 5
        strings.append([66] * n)
        strings.append([66] * (n + 1))
        for s in strings:
            for cursor0 in (0, 7):
                words = {BITS: byte_count << 16, BITS + 4: data_bits << 16, BITS + 8: check_bits << 16, BITS + 0xC: cursor0 << 16,
                         BUF: 0xFFFFFFFF, BUF + 4: 0xA5A5A5A5, BUF + 8: 0x0F0F0F0F, BUF + 12: 0x01010101}
                for c, v in table.items():
                    a = TABLE + c
                    words[a & ~3] = words.get(a & ~3, 0) | (v << (24 - 8 * (a & 3)))
                # a character past the table
                words[TABLE + 196] = 0
                # the string
                for i, c in enumerate(s + [0]):
                    a = STR + i
                    words[a & ~3] = words.get(a & ~3, 0) | (c << (24 - 8 * (a & 3)))
                out.append({'args': [STR], 'words': words, 'kids': []})
    # byte_count 0..32 with other strings
    return out


# ------------------------------------------------------------------------ frame_submit_and_poll_inputs
def frame_submit(D):
    out = []
    for gfx in (0, 0x80124FE8, 0x80130000, 0x801497C8):
        for drain in (0, 1, 3):
            for first in (-1, 0):
                for flags in (0xAABBCCDD, 0, 0x00010000):
                    words = {0x801497C8: gfx, 0x80035470: flags}
                    kids = [kid(D, SEND, [0x8002ECF8, STACK, 1]),
                            kid(D, RECV, [0x8002ECC0, STACK + 32, 0], first & 0xFFFFFFFF),
                            kid(D, RECV, [0x8002ECC0, STACK + 32, 1], 0)]
                    for _ in range(drain):
                        kids.append(kid(D, RECV, [0x8002ECC0, STACK + 32, 0], 0))
                    kids.append(kid(D, RECV, [0x8002ECC0, STACK + 32, 0], 0xFFFFFFFF))
                    kids += [kid(D, 0x800013F4), kid(D, 0x800C997C), kid(D, 0x800C9528, [], 0)]
                    out.append({'args': [], 'words': words, 'kids': kids})
    return out


# ------------------------------------------------------------------------------ profile_track_option_get
def track_option(D):
    out = []
    OWNER = 0x80360000
    OBJ = 0x80360100
    RES = 0x80360200
    FLD = 0x80360300
    for selector in list(range(18, 34)) + [0, 255, 21 + 256, 26 + 512, 100]:
        for mode in (0, 3):
            for pattern in range(3):
                m = Mem()
                m.put(OWNER, OBJ)
                m.put(OBJ + 44, RES)
                m.put(RES, FLD)
                for i in range(160):
                    m.setbyte(FLD + i, [(i * 7 + 3) & 0xFF, (0x80 + i) & 0xFF, (i * 31) & 0xFF][pattern])
                out.append({'args': [OWNER, selector, mode], 'words': dict(m.w), 'kids': []})
    return out
