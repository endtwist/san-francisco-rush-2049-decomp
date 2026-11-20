"""Seeds for profile_ctrl_config_set (0x800CCE5C): no session calls it. A handle whose object has no data link (nothing happens), a
configuration equal to the stored one (memcmp 0), and different ones (memcmp nonzero: the config is copied to the object and the data,
the checksum word of the data is recomputed over the 11 bytes and 15 bytes from the checksum word are marked dirty in the note).
The memcpy calls are registry calls: their effect on the words is declared (chg) the way the callee leaves them. pak_block_checksum and
pak_note_mark_dirty (with its callee pak_dirty_mark) are native functions called directly (dc-inline): the reference runs them for real.
Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800CCE5C, 'sym': b'game/save/profile_ctrl_config_set.c', 'ret': 'v', 'sp': 0x8081A538}
H, OBJ, RES, BLK, CFG = 0x80300000, 0x80300100, 0x80300300, 0x80302000, 0x80300400
NOTE_SLOT, IMG = 0x80300200, 0x80302000      # the data block is the note image (BLK == IMG)
POOL_H, POOL_N = 0x80144C60, 0x80144DC0
MEMCMP, MEMCPY = 0x800A1910, 0x80007C68
LEN = 0x810


def seeds(D):
    out = []

    def put(w, addr, v, n=1):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(linked, same, cfg, old, port=1, fil=2, k=3, mode=2):
        w = {}
        put(w, H, OBJ, 4)
        put(w, OBJ + 8, POOL_H + 4 * k, 4)
        put(w, OBJ + 44, RES if linked else 0, 4)
        for i in range(11):
            put(w, OBJ + 33 + i, 0xA0 + i, 1)
        put(w, POOL_H + 4 * k, POOL_N + 0x4C * k, 4)
        n = POOL_N + 0x4C * k
        put(w, n + 0x10, port, 1)
        put(w, n + 0x11, fil, 1)
        put(w, n + 0x40, LEN, 4)
        put(w, n + 0x48, NOTE_SLOT, 4)
        put(w, NOTE_SLOT, IMG, 4)
        put(w, RES, BLK, 4)
        put(w, BLK + 71, mode, 1)
        for i in range(11):
            put(w, BLK + 60 + i, (cfg[i] if same else old[i]), 1)
            put(w, CFG + i, cfg[i], 1)
        kids = []
        if linked:
            if same:
                kids.append(D.kid(MEMCMP, [BLK + 60, CFG, 11], 0))
            else:
                after = dict(w)
                for i in range(11):
                    put(after, OBJ + 33 + i, cfg[i], 1)
                chg1 = [(a, after[a]) for a in sorted(after) if after[a] != w.get(a) and OBJ <= a < OBJ + 0x30]
                after2 = dict(after)
                for i in range(11):
                    put(after2, BLK + 60 + i, cfg[i], 1)
                chg2 = [(a, after2[a]) for a in sorted(after2) if after2[a] != after.get(a) and BLK <= a < BLK + 0x80]
                kids += [D.kid(MEMCMP, [BLK + 60, CFG, 11], 1 if cfg[0] > old[0] else 0xFFFFFFFF),
                         D.kid(MEMCPY, [OBJ + 33, CFG, 11], OBJ + 33, chg1),
                         D.kid(MEMCPY, [BLK + 60, CFG, 11], BLK + 60, chg2),
                         D.kid(0x800B466C, [BLK + 60, 11]),
                         D.kid(0x800A2504, [POOL_H + 4 * k, BLK + 56, 15]),
                         D.kid(0x800A1DD4, [POOL_H + 4 * k, BLK + 56, 15, 1])]      # the reference's pak_note_mark_dirty calls it through the registry
        out.append({'args': [H, CFG], 'words': w, 'kids': kids})

    cfg = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]
    old = [0x11] * 11
    one(False, False, cfg, old)
    one(True, True, cfg, old)
    one(True, False, cfg, old)
    one(True, False, [0x80, 0x7F, 0x55, 0xAA, 0x01, 0x00, 0xFF, 0x10, 0x20, 0x30, 0x40], [0x10] * 11, port=3, fil=15, k=0, mode=4)
    one(True, False, [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5], [0] * 10 + [4], port=0, fil=0, k=63, mode=0)
    one(True, False, [9] * 11, [200] * 11, port=2, fil=7, k=17, mode=6)
    return out
