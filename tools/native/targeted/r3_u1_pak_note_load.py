"""Seeds for pak_note_load (0x800A2990), the Controller Pak note image read: no session calls it. An image already present (nothing
happens), the image allocated and read at once (the partial-read flag set and clear), a read error that deletes the note (status 9), read
errors that the error callback retries (one to three), an error without a retry after which the node is still on the port's list (the image
is freed) or has left it, the lock queue created on first use, and each port and file entry. Entry only; the reference records the result
(seed_cases.py)."""

TEMPLATE = {'addr': 0x800A2990, 'sym': b'game/save/pak_note_load.c', 'ret': 'v', 'sp': 0x8081A538}
PAKS = 0x80144030
LISTS = 0x80144D60
CB_WORD, CB = 0x80144008, 0x800DE20C
SIQ = 0x8011194C
Q, QBUF = 0x801497D0, 0x801527E4
SP = 0x8081A538
FR = (SP - 16) & ~7
CREATE, SEND, RECV = 0x80006A00, 0x800075E0, 0x80007270
RW, ERRMAP, HFREE, DELETE = 0x8000AEC4, 0x800A1E94, 0x80095FD8, 0x800A2680
HALLOC, MEMSET, INVAL = 0x800974EC, 0x80002790, 0x800084E0
IMGLOCK = 0x80152770
NB, HB, SB, IB = 0x80144DC0, 0x80144C60, 0x80300900, 0x80301000


def seeds(D):
    out = []

    def put(w, addr, v, n=1):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(port, fil, offset=0, size=0x810, length=0x810, bitmap=4, errs=(), retry_last=0, siq=1, in_list=True, pos=0, has_image=False, busy0=0):
        """errs: the error codes of the failed reads, in order (the read after them succeeds unless the last callback asks for no retry);
        retry_last: the retry byte after the last failure (the earlier ones ask for a retry); 9 as a code deletes the note."""
        w = {}
        base = PAKS + port * 0x304
        hnd = HB + pos * 4
        note = NB + pos * 0x4C
        n = pos + 2
        put(w, SIQ, siq, 1)
        put(w, CB_WORD, CB, 4)
        put(w, LISTS + port * 16 + 8, HB if in_list else HB + 60 * 4, 4)
        if not in_list:
            put(w, HB + 60 * 4, NB + 60 * 0x4C, 4)
            put(w, NB + 60 * 0x4C, 0, 4)
        for i in range(n):
            put(w, HB + i * 4, NB + i * 0x4C, 4)
            put(w, NB + i * 0x4C, HB + (i + 1) * 4 if i + 1 < n else 0, 4)
        put(w, note + 0x10, port, 1)
        put(w, note + 0x11, fil, 1)
        put(w, note + 0x40, length, 4)
        put(w, base + 0x86 + fil * 0x28, busy0, 1)
        put(w, base + 0x88 + fil * 0x28, bitmap, 2)
        kids = []
        if has_image:
            put(w, note + 0x48, SB + 0x40, 4)
            put(w, SB + 0x40, IB, 4)
            out.append({'args': [hnd, offset, size], 'words': w, 'kids': kids})
            return
        rounded = ((size + 31) >> 5) << 5
        kids.append(D.kid(HALLOC, [0, bitmap + length], SB, [(SB, IB)]))
        kids.append(D.kid(MEMSET, [IB + length, 0, bitmap]))
        kids.append(D.kid(INVAL, [IB, length]))
        if not siq:
            kids += [D.kid(CREATE, [Q, QBUF, 1]), D.kid(SEND, [Q, 0, 0])]
        kids.append(D.kid(RECV, [Q, FR, 1]))
        done = False
        for i, code in enumerate(errs):
            last = i == len(errs) - 1
            kids.append(D.kid(RW, [base + 12, fil, 0, offset, rounded, IB], code))
            if code == 9:
                kids.append(D.kid(ERRMAP, [code], 9))
                kids.append(D.kid(SEND, [Q, 0, 0]))
                kids.append(D.kid(DELETE, [hnd]))
                done = True
                break
            kids.append(D.kid(ERRMAP, [code], 7))
            kids.append(D.kid(SEND, [Q, 0, 0]))
            retry = retry_last if last else 1
            kids.append(D.kid(CB, [port, 7, 0, 0, FR + 8, FR + 12, 0x8008A6A4], 0, [(FR + 8, retry << 24)]))
            kids.append(D.kid(RECV, [Q, FR + 4, 1]))
            if last and not retry_last:
                if in_list:
                    kids += [D.kid(RECV, [IMGLOCK, 0, 1]), D.kid(HFREE, [SB, 0]), D.kid(SEND, [IMGLOCK, 0, 0])]
                kids.append(D.kid(SEND, [Q, 0, 0]))
                done = True
                break
        if not done:
            kids.append(D.kid(RW, [base + 12, fil, 0, offset, rounded, IB], 0))
            kids.append(D.kid(SEND, [Q, 0, 0]))
        out.append({'args': [hnd, offset, size], 'words': w, 'kids': kids})

    one(0, 0, has_image=True)
    one(1, 3, offset=0x20, size=0x400, length=0x810, has_image=True, pos=1)
    # read at once: whole image, a partial read, an offset, sizes that round up to 32, no bitmap bytes
    one(0, 0)
    one(1, 15, siq=0)
    one(2, 7, offset=0x100, size=0x400, bitmap=8, busy0=1)
    one(3, 2, size=0x801, length=0x810)
    one(0, 5, size=0x1F, length=0x20, bitmap=0, pos=2)
    one(2, 9, size=0x810, length=0x810, busy0=1, siq=0)
    # errors: deleted (status 9), retried, not retried (node on the list: image freed; off the list), first-use queue
    one(1, 4, errs=[9])
    one(3, 6, errs=[5, 9], pos=1)
    for errs in ([5], [5, 6], [5, 6, 7]):
        one(2, 4, errs=errs)
        one(0, 8, errs=errs, pos=1, offset=0x40, size=0x100)
    one(1, 2, errs=[5], retry_last=0)
    one(3, 1, errs=[4, 4], retry_last=0, siq=0, pos=2)
    one(2, 6, errs=[5], retry_last=0, in_list=False)
    one(0, 10, errs=[5, 5], retry_last=0, in_list=False, pos=1)
    return out
