"""Seeds for pak_error_box (0x800DE20C), the modal Controller Pak message box: the 22 sessions do not call it. Zero to four players (the fog
save and restore loops), every mode that skips the pak scan (10 to 13) and some that do not, the thread id 7 (the frame is submitted and the
inputs polled) and others, one to four passes of the wait loop (the done byte is set by the last prompt_box_update), negative and positive
fog halfwords and byte values saved per player. Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800DE20C, 'sym': b'game/frontend/pak_error_box.c', 'ret': 'v', 'sp': 0x8081A538}
SP = 0x8081A538
FP = (SP - 0x98) & ~7
NPLAYERS = 0x80151AD0
NEWBLIT, OPEN, FOGGET, FOGSET, GETID, SUBMIT, SCAN, UPDATE, REMOVE = 0x800B37E8, 0x800DDFAC, 0x800A7428, 0x800A7480, 0x8000BE50, 0x800C9AE0, 0x800C813C, 0x800DD4AC, 0x800B358C
BLIT_ID = 0x44


def seeds(D):
    out = []

    def one(nplayers, mode, tids, fogs=None, args=(0x80300000, 0xDEAD0002, 0xDEAD0003, 0x11, 0x22, 0x33), blit=BLIT_ID):
        """tids: the thread id each pass of the wait loop sees (its length is the number of passes); fogs: per player
        (s16 a, s16 b, u8 c, u8 d, u8 e, u8 f) the view_fog_get result"""
        box, a2, a3, a4, a5, a6 = args
        w = {NPLAYERS & ~3: (nplayers & 0xFFFF) << 16 if (NPLAYERS & 2) == 0 else nplayers & 0xFFFF}
        w[FP + 0x94] = 0x11223344
        fogs = fogs or [((-5 - p) if p % 2 else 300 + p, 40 - p, 10 + p, 20 + p, 250 - p, 7 + 3 * p) for p in range(nplayers)]
        kids = [D.kid(NEWBLIT, [0, 0, 0x80116DBC, 1], blit), D.kid(OPEN, [box, mode, 10, 10, 300, 180])]
        words = {}

        def setb(addr, v):
            wa = addr & ~3
            sh = 24 - 8 * (addr & 3)
            words[wa] = (words.get(wa, 0) & ~(0xFF << sh)) | ((v & 0xFF) << sh)

        def seth(addr, v):
            wa = addr & ~3
            sh = 16 - 16 * ((addr >> 1) & 1)
            words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)

        for p in range(nplayers):
            a, b, c, d, e, f = fogs[p]
            seth(FP + 0x88 + 2 * p, a)
            seth(FP + 0x80 + 2 * p, b)
            setb(FP + 0x7C + p, c)
            setb(FP + 0x78 + p, d)
            setb(FP + 0x74 + p, e)
            setb(FP + 0x70 + p, f)
            chg = [(k, v) for k, v in words.items()]
            kids.append(D.kid(FOGGET, [FP + 0x88 + 2 * p, FP + 0x80 + 2 * p, FP + 0x7C + p, FP + 0x78 + p, FP + 0x74 + p, FP + 0x70 + p, p], 0, chg))
            kids.append(D.kid(FOGSET, [1000, 999, 0, 0, 0, 255, p]))
        for k, tid in enumerate(tids):
            kids.append(D.kid(GETID, [0], tid))
            if tid == 7:
                kids.append(D.kid(SUBMIT, []))
            if mode not in (10, 11, 12, 13):
                kids.append(D.kid(SCAN, [0, 0]))
            last = k == len(tids) - 1
            kids.append(D.kid(UPDATE, [box, a4, a5, FP + 0x97, a6], 0, [(FP + 0x94, 0x11223301)] if last else []))
        kids.append(D.kid(REMOVE, [blit]))
        for p in range(nplayers):
            a, b, c, d, e, f = fogs[p]
            kids.append(D.kid(FOGSET, [a & 0xFFFFFFFF, b & 0xFFFFFFFF, c, d, e, f, p]))
        out.append({'args': [box, mode, a2, a3, a4, a5, a6], 'words': w, 'kids': kids})

    one(0, 0, [7])
    one(1, 5, [7])
    one(2, 10, [7, 3])
    one(4, 13, [3, 7, 7])
    one(3, 11, [0, 0, 0, 7])
    one(2, 12, [1])
    one(1, 9, [7, 7, 0])
    one(4, 0, [7, 5])
    one(4, 14, [2])
    one(1, 3, [7], fogs=[(-1, -32768, 255, 0, 128, 1)])
    one(2, 7, [7, 0], fogs=[(32767, 0, 0, 0, 0, 0), (-32768, -1, 255, 255, 255, 255)], blit=0x80200000)
    one(0, 11, [4, 4])
    return out
