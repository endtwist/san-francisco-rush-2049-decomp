"""Seeds for profile_progress_erase (0x800CD544): no session calls it. profile_load failing (0), then loaded profiles: the six regions cleared
with memset and marked dirty (pak_note_mark_dirty with its callee pak_dirty_mark run for real by the reference, dc-inline), the note flush
failing (low byte 0, including a result whose bit 8 is set: the s8 cast) so that the image is released, and succeeding (low byte
nonzero, negative included) so that the owner records are removed and the port is flushed with mode 1; each of the four ports.
Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800CD544, 'sym': b'game/frontend/profile_progress_erase.c', 'ret': 'i', 'sp': 0x8081A538}
H, OBJ, RES, BLK = 0x80300000, 0x80300100, 0x80300300, 0x80302000
NOTE_SLOT, IMG = 0x80300200, 0x80302000      # the data block is the note image (BLK == IMG)
POOL_H, POOL_N = 0x80144C60, 0x80144DC0
LEN = 0x810
MEMSET, MARK, DMARK = 0x80002790, 0x800A2504, 0x800A1DD4
LOAD, FLUSHL, RELEASE, REMOVE, PORTFLUSH = 0x800CCEFC, 0x800A2378, 0x800C7308, 0x80094A54, 0x800A21A4
REGIONS = [(140, 1152), (1292, 256), (1548, 96), (1644, 24), (1668, 112), (1780, 76)]


def seeds(D):
    out = []

    def put(w, addr, v, n=1):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(load, flush, port=1, fil=2, k=3):
        w = {}
        nh = POOL_H + 4 * k
        put(w, H, OBJ, 4)
        put(w, OBJ + 8, nh, 4)
        put(w, OBJ + 44, RES, 4)
        put(w, nh, POOL_N + 0x4C * k, 4)
        n = POOL_N + 0x4C * k
        put(w, n + 0x10, port, 1)
        put(w, n + 0x11, fil, 1)
        put(w, n + 0x40, LEN, 4)
        put(w, n + 0x48, NOTE_SLOT, 4)
        put(w, NOTE_SLOT, IMG, 4)
        put(w, RES, BLK, 4)
        for off, ln in REGIONS:
            put(w, BLK + off, 0x11223344 + off, 4)
            put(w, BLK + off + ln - 4, 0x55667788, 4)
        kids = [D.kid(LOAD, [H], load)]
        if load:
            for off, ln in REGIONS:
                kids.append(D.kid(MEMSET, [BLK + off, 0, ln], BLK + off, [(BLK + off + 4 * j, 0) for j in range(ln // 4)]))
                kids.append(D.kid(MARK, [nh, BLK + off, ln]))
                kids.append(D.kid(DMARK, [nh, BLK + off, ln, 1]))
            kids.append(D.kid(FLUSHL, [nh, 0], flush))
            if (flush & 0xFF) == 0:
                kids.append(D.kid(RELEASE, [H]))
            else:
                kids += [D.kid(REMOVE, [H]), D.kid(PORTFLUSH, [port, 1], 1)]
        out.append({'args': [H], 'words': w, 'kids': kids})

    one(0, 0)
    one(1, 0)
    one(1, 0x100, port=2, fil=5, k=17)
    one(1, 1)
    one(1, 0xFF, port=3, fil=15, k=63)
    one(1, 0x7F, port=0, fil=0, k=0)
    one(1, 0x80, port=2, fil=7, k=30)
    return out
