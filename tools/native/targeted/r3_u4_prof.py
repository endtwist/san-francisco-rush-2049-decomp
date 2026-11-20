"""Shared scene of the round 3 U4 seeds for the profile_* functions of game/save: a profile handle (ProfileRef -> slot -> note handle + data link ->
data block = the note image), the Controller Pak note record behind the note handle (what pak_note_mark_dirty reads) and a data block filled with a
pattern, so that every checksum sees varied bytes. The seeds state only the entry; the reference port records the result (seed_cases.py)."""
H, OBJ, RES, BLK = 0x80300000, 0x80300100, 0x80300300, 0x80302000
NOTE_SLOT, IMG = 0x80300200, 0x80302000      # the data block is the note image (BLK == IMG)
POOL_H, POOL_N = 0x80144C60, 0x80144DC0
LEN = 0x810
CHK, MARK, DMARK = 0x800B466C, 0x800A2504, 0x800A1DD4
FIRST = 0x38


def put(w, addr, v, n=1):
    for i in range(n):
        a = addr + i
        b = (v >> (8 * (n - 1 - i))) & 0xFF
        wa = a & ~3
        sh = 24 - 8 * (a & 3)
        w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)


def scene(salt=0, k=3, port=1, fil=2, mode=0):
    """-> (words, note_handle_address); the block bytes +0x38 .. +0x810 hold a salted pattern, the mode byte (+71) is `mode`"""
    w = {}
    nh = POOL_H + 4 * k
    n = POOL_N + 0x4C * k
    put(w, H, OBJ, 4)
    put(w, OBJ + 8, nh, 4)
    put(w, OBJ + 44, RES, 4)
    put(w, nh, n, 4)
    put(w, n + 0x10, port, 1)
    put(w, n + 0x11, fil, 1)
    put(w, n + 0x40, LEN, 4)
    put(w, n + 0x48, NOTE_SLOT, 4)
    put(w, NOTE_SLOT, IMG, 4)
    put(w, RES, BLK, 4)
    for i in range(FIRST, LEN):
        put(w, BLK + i, (i * 7 + salt * 13 + (i >> 3) * 3) & 0xFF, 1)
    put(w, BLK + 71, mode, 1)
    return w, nh


def marks(D, nh, off, cnt):
    """the callee call of one pak_note_mark_dirty(note, BLK + off, cnt) (a registry call of the native code; the reference's own nested call is not part of the log)"""
    return [D.kid(MARK, [nh, BLK + off, cnt])]


def chk(D, off, cnt):
    """the callee call of pak_block_checksum(BLK + off, cnt) (the reference's port calls it through the registry)"""
    return [D.kid(CHK, [BLK + off, cnt])]
