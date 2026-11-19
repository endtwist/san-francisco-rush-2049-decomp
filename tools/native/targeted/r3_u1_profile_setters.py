"""Seeds for profile_track_set (0x800CDAE0): every selector (0 1 2 6 4 5 and the unhandled ones), a track equal to the stored one and a different
one, and a mode byte equal to or different from the selector (profile_mode_set, called directly: dc-inline, with pak_note_mark_dirty and
pak_dirty_mark). The reference runs the inline callees for real, so their registry calls are part of the declared log (the nested
pak_note_mark_dirty -> pak_dirty_mark call of the reference's port included). Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800CDAE0, 'sym': b'game/save/profile_track_set.c', 'ret': 'v', 'sp': 0x8081A538}
H, OBJ, RES, BLK = 0x80300000, 0x80300100, 0x80300300, 0x80302000
NOTE_SLOT, IMG = 0x80300200, 0x80302000      # the data block is the note image (BLK == IMG)
POOL_H, POOL_N = 0x80144C60, 0x80144DC0
LEN = 0x810
MARK, DMARK, MODESET = 0x800A2504, 0x800A1DD4, 0x800CDA90
GROUP = {0: (76, 72, 20), 1: (76, 72, 20), 2: (76, 72, 20), 6: (96, 92, 16), 4: (112, 108, 20), 5: (132, 128, 12)}


def seeds(D):
    out = []

    def put(w, addr, v, n=1):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(sel, value, stored, mode, k=3, port=1, fil=2):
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
        put(w, BLK + 71, mode, 1)
        for i in range(16):
            put(w, BLK + 76 + i, 3 + i, 1)
        for g in GROUP.values():
            put(w, BLK + g[0], stored, 1)
        kids = []
        if sel in GROUP:
            track, sumoff, cnt = GROUP[sel]
            if value != stored:
                kids += [D.kid(MARK, [nh, BLK + sumoff, cnt]), D.kid(DMARK, [nh, BLK + sumoff, cnt, 1])]
            kids.append(D.kid(MODESET, [H, sel]))
            if sel != mode:
                kids += [D.kid(MARK, [nh, BLK + 71, 1]), D.kid(DMARK, [nh, BLK + 71, 1, 1])]
        out.append({'args': [H, sel, value], 'words': w, 'kids': kids})

    for sel in (0, 1, 2, 6, 4, 5):
        one(sel, 9, 9, sel)            # nothing differs but the call to profile_mode_set; mode already equal
        one(sel, 9, 9, 7)              # mode differs
        one(sel, 10, 9, sel)           # track differs, mode equal
        one(sel, 0, 255, 3)            # both differ
    for sel in (3, 7, -1, 8, 100):
        one(sel, 5, 5, 0)
    one(0, 0, 0, 0, k=63, port=3, fil=15)
    one(6, 0xFF, 0x7F, 1, k=0, port=0, fil=0)
    return out
