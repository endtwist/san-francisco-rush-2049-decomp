"""Seeds for profile_load_or_init (0x800CD058): no session calls it. Entry only (made up from the C, no ROM data); the reference records the result
(seed_cases.py) and the declared callee log is checked.

Load branch (note handle at object +8 nonzero): profile data already attached (profile_load returns 1 at once); no data after pak_note_load (0);
check pass 0 nonzero with pass 1 zero (0); pass 0 zero; both passes nonzero, with the profile name equal and not equal to the cheat string
(strcmp 0 / nonzero / negative). On a 1 the note is released with pak_note_delete. Note handles of the first, a middle and the last pool slot.
Init branch (no note handle): the 44-byte and 2064-byte clears, the default control config and its copy, the 13 cars x 12 part defaults (byte
tables with negative values, two float tables), the 21 option defaults, 19 tracks x 20 options (the track index word stepped through and restored),
the 7 modes of car and view; several default values (negative and above 255 among them), several saved track indexes.
The memset / memcpy effects in the log are computed on a word model of the entry words."""
import struct

TEMPLATE = {'addr': 0x800CD058, 'sym': b'game/save/profile_load_or_init.c', 'ret': 'v', 'sp': 0x8081A538}
H, OBJ, RES, BLK = 0x80300000, 0x80300100, 0x80300300, 0x80302000
POOL_H, POOL_N = 0x80144C60, 0x80144DC0
MEMSET, MEMCPY, STRCMP = 0x80002790, 0x80007C68, 0x8008AD04
NLOAD, REPAIR, CTRLSET, NDELETE = 0x800A2990, 0x800C7818, 0x800CCE5C, 0x800A2680
CTRLDEF, OPTDEF, OPTSET, PARTSET, CARSET, VIEWSET = 0x800C77C4, 0x800CCB40, 0x800B4818, 0x800C7578, 0x800CCA04, 0x800CC8C8
TRACK_INDEX = 0x8014978C
CHECKSUM = 0x800B466C


def checksum(bs):
    r = 0
    for v in bs:
        k = v & 7
        if k == 0:
            r = (r - v) & 0xFFFFFFFF
        elif k == 1:
            r |= v
        elif k == 2:
            r &= v
        elif k == 3:
            r ^= v
        elif k == 4:
            r = (r * v) & 0xFFFFFFFF
        elif k == 5:
            r //= v
        else:
            r = (r + v) & 0xFFFFFFFF
    return r
BYTE_TABLES = [0x8011103C, 0x80111080, 0x8011119C, 0x80111230, 0x8011128C, 0x80111604, 0x80111648, 0x8011168C, 0x8011157C, 0x801115C0]
F_TABLES = [0x801112DC, 0x801113E0]
CHEAT_STR = 0x801211CC
LEN = 0x810


class Mem:
    def __init__(self):
        self.w = {}

    def get8(self, a):
        return (self.w.get(a & ~3, 0) >> (24 - 8 * (a & 3))) & 0xFF

    def put8(self, a, v):
        wa = a & ~3
        sh = 24 - 8 * (a & 3)
        self.w[wa] = (self.w.get(wa, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)

    def put32(self, a, v):
        self.w[a] = v & 0xFFFFFFFF

    def fill(self, a, n, v):
        for i in range(n):
            self.put8(a + i, v)

    def words(self, a, n):
        return [(x, self.w.get(x, 0)) for x in sorted({(a + i) & ~3 for i in range(n)})]


def seeds(D):
    out = []

    def base(m, note_nh, loaded, name_eq):
        m.put32(H, OBJ)
        m.put32(OBJ + 8, note_nh)
        m.put32(OBJ + 44, RES if loaded else 0)
        m.put32(RES, BLK)
        for i, b in enumerate(b'CHEATER\0' if name_eq else b'NOCHEAT\0'):
            m.put8(OBJ + 20 + i, b)
        for i in range(0, LEN, 4):
            m.w[BLK + i] = 0x01020304 + i

    def load_case(k, loaded, data, rep0, rep1, cmp_ret):
        m = Mem()
        nh = POOL_H + 4 * k
        n = POOL_N + 0x4C * k
        base(m, nh, loaded, cmp_ret == 0)
        m.put32(nh, n)
        m.put32(n + 0x10, k & 3)
        m.put32(n + 0x40, LEN + 4 * k)
        m.put32(n + 0x48, data)
        kids = []
        ok = 1
        if not loaded:
            kids.append(D.kid(NLOAD, [nh, 0, LEN + 4 * k]))
            if data == 0:
                ok = 0
            else:
                kids.append(D.kid(REPAIR, [H, 0], rep0))
                if rep0:
                    kids.append(D.kid(REPAIR, [H, 1], rep1))
                if rep0 and not rep1:
                    ok = 0
                else:
                    kids.append(D.kid(CTRLSET, [H, OBJ + 33]))
                    kids.append(D.kid(STRCMP, [OBJ + 20, CHEAT_STR], cmp_ret))
        if ok:
            kids.append(D.kid(NDELETE, [nh]))
        out.append({'args': [H], 'words': dict(m.w), 'kids': kids})

    for k in (0, 5, 63):
        load_case(k, True, RES, 0, 0, 1)
        load_case(k, False, 0, 0, 0, 1)
        load_case(k, False, RES, 1, 0, 1)
        load_case(k, False, RES, 0, 0, 1)
        load_case(k, False, RES, 0, 1, 0)
        load_case(k, False, RES, 1, 1, 0)
        load_case(k, False, RES, 1, 7, 5)
        load_case(k, False, RES, 0, 0, 0xFFFFFFFE)
    load_case(2, False, RES, 256, 0, 1)

    def init_case(salt, saved_track, defaults):
        m = Mem()
        base(m, 0, True, False)
        vals = {}
        for t, tb in enumerate(BYTE_TABLES):
            for c in range(13):
                v = (c * 37 + t * 11 + salt * 53 + 5) & 0xFF
                if salt == 2:
                    v = (v & 0x7F) | 0x80 if (c + t) % 2 else v & 0x7F
                m.put8(tb + c, v)
                vals[(t, c)] = v - 256 if v >= 128 else v
        fvals = {}
        for t, tb in enumerate(F_TABLES):
            for c in range(13):
                f = 0.5 + ((c * 7 + t * 3 + salt * 5) % 11) * 0.1
                m.put32(tb + 4 * c, struct.unpack('>I', struct.pack('>f', f))[0])
                fvals[(t, c)] = f
        m.put8(TRACK_INDEX, saved_track)
        kids = []

        # rom_memset(slot, 0, 44)
        m.fill(OBJ, 44, 0)
        kids.append(D.kid(MEMSET, [OBJ, 0, 44], OBJ, m.words(OBJ, 44)))
        # rom_memset(data, 0, 2064)
        m.fill(BLK, 2064, 0)
        kids.append(D.kid(MEMSET, [BLK, 0, 2064], BLK, m.words(BLK, 2064)))
        m.put8(BLK + 12, 16)
        # profile_controls_default(data + 60): 11 bytes
        for i in range(11):
            m.put8(BLK + 60 + i, 0x21 + 7 * i + salt)
        kids.append(D.kid(CTRLDEF, [BLK + 60], 0, m.words(BLK + 60, 11)))
        m.put8(BLK + 70, 1)
        # pak_block_checksum(data + 60, 11): the native code calls it directly (dc-inline), the original through the registry
        kids.append(D.kid(CHECKSUM, [BLK + 60, 11], checksum([m.get8(BLK + 60 + i) for i in range(11)])))
        m.put32(BLK + 56, kids[-1]['ret'][0])
        for i in range(11):
            m.put8(OBJ + 33 + i, m.get8(BLK + 60 + i))
        kids.append(D.kid(MEMCPY, [OBJ + 33, BLK + 60, 11], OBJ + 33, m.words(OBJ + 33, 11)))
        for car in range(13):
            for field in range(12):
                if field < 10:
                    v = vals[(field, car)]
                else:
                    f32 = struct.unpack('f', struct.pack('f', fvals[(field - 10, car)]))[0]
                    p = struct.unpack('f', struct.pack('f', f32 * 100.0))[0]
                    v = int(struct.unpack('f', struct.pack('f', p - 75.0))[0])
                kids.append(D.kid(PARTSET, [H, car, field, v & 0xFFFFFFFF]))
        for i in range(21):
            r = defaults(i)
            kids.append(D.kid(OPTDEF, [i], r))
            kids.append(D.kid(OPTSET, [H, i, r & 0x7F | -(r & 0x80)]))
        for t in range(19):
            for i in range(21, 41):
                r = defaults(i + t)
                kids.append(D.kid(OPTDEF, [i], r))
                kids.append(D.kid(OPTSET, [H, i, r & 0x7F | -(r & 0x80)]))
        for mode in range(7):
            kids.append(D.kid(CARSET, [H, 2]))
            kids.append(D.kid(VIEWSET, [H, 2]))
        out.append({'args': [H], 'words': dict(m.w), 'kids': kids})

    init_case(0, 0, lambda i: i + 1)
    init_case(1, 7, lambda i: (i * 13) - 40)
    init_case(2, 18, lambda i: 0x1F0 + i)
    init_case(0, 0xFF, lambda i: -(i % 5))
    return out
