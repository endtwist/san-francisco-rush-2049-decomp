"""Seeds for pak_note_flush (0x800A1F18), the Controller Pak note write-back: the one recorded call returns at the first test (no dirty
run), so the write loop, the second run, the error paths of both modes, the status choice (rumble pak / enabled / retained flag) and the
retry are only reached here. Entry only; the reference records the result (seed_cases.py). pak_dirty_next, pak_dirty_mark and
pak_port_dirty_refresh (dc-inline) are run for real; the declared callee log holds the registry calls the function makes."""

H, N, S, IMG = 0x80300000, 0x80300040, 0x80300100, 0x80301000
PAKS, PFS_OFF = 0x80144030, 0x0C
CB_WORD, CB = 0x80144008, 0x800DE20C
SIQ, ERRPORT = 0x8011194C, 0x8011EAE8
Q, QBUF = 0x801497D0, 0x801527E4
FR = (0x8081A538 - 0x70) & ~7
WB, RW, ERRMAP, SEND, RECV, CREATE = 0x80007CA0, 0x8000AEC4, 0x800A1E94, 0x800075E0, 0x80007270, 0x80006A00
LEN = 0x400


def seeds(D):
    out = []

    def put(w, addr, v, n=1):
        """a big-endian value of n bytes at addr, merged into the word dict"""
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def case(port, fil, bitmap, mode, kids, rumble=0, enabled=1, ret9=0, siq=1, cb=CB, filebytes=None):
        w = {}
        put(w, H, N, 4)
        put(w, N + 0x10, port, 1)
        put(w, N + 0x11, fil, 1)
        put(w, N + 0x40, LEN, 4)
        put(w, N + 0x48, S, 4)
        put(w, S, IMG, 4)
        for i, b in enumerate(bitmap):
            put(w, IMG + LEN + i, b, 1)
        base = PAKS + port * 0x304
        put(w, base + 0x85 + fil * 0x28, 1, 1)
        put(w, base + 0x88 + fil * 0x28, len(bitmap) if filebytes is None else filebytes, 2)
        put(w, base + 6, rumble, 1)
        put(w, base + 1, enabled, 1)
        put(w, base + 9, ret9, 1)
        put(w, CB_WORD, cb, 4)
        put(w, SIQ, siq, 1)
        out.append({'args': [H, mode], 'words': w, 'kids': kids})
        return base

    def wb(a, n):
        return D.kid(WB, [a, n])

    def dn():
        return D.kid(0x800A1C6C, [H, FR + 0x58, FR + 0x54, FR + 0x5C])

    def dm(off, n):
        return D.kid(0x800A1DD4, [H, IMG + off, n, 0])

    def pr(port):
        return D.kid(0x800A1BB4, [port])

    def rw(port, fil, off, n, ret=0):
        return D.kid(RW, [PAKS + port * 0x304 + PFS_OFF, fil, 1, off, n, IMG + off], ret)

    def flow(port, fil, runs, mode, errs=(), rumble=0, enabled=1, ret9=0, siq=1, cb=CB, filebytes=None, bitmap=None):
        """kids of a write of `runs` [(off, len)]; errs: the error codes the first run's write fails with, in order (the last attempt
        that does not fail is the next entry of runs; with mode 0 each failure calls the error callback, retry = 1 except for the last
        failure when `errs` ends with 0-retry marker None)"""
        kids = [wb(IMG, LEN), dn()]
        if not runs:
            kids.append(pr(port))
        status0 = 7
        for ri, (off, n) in enumerate(runs):
            kids.append(wb(IMG + off, n))
            fails = list(errs) if ri == 0 else []
            for fi, fail in enumerate(fails):
                last = fi == len(fails) - 1
                kids.append(rw(port, fil, off, n, fail))
                kids.append(D.kid(ERRMAP, [fail], status0))
                if mode != 0:
                    break
                status = 3 if rumble else (3 if (enabled and not ret9) else (2 if not enabled else status0))
                kids.append(D.kid(SEND, [Q, 0, 0]))
                retry = 0 if last else 1
                kids.append(D.kid(cb, [port, status, 0, 0, FR + 0x63, FR + 0x62, 0], 0, [(FR + 0x60, retry)]))
                if not siq:
                    kids.append(D.kid(CREATE, [Q, QBUF, 1]))
                    kids.append(D.kid(SEND, [Q, 0, 0]))
                    siq = 1
                kids.append(D.kid(RECV, [Q, FR + 0x3C, 1]))
                if last:
                    kids.append(pr(port))
                    return kids
            if fails and mode != 0:
                return kids
            kids.append(rw(port, fil, off, n, 0))
            kids.append(dm(off, n))
            kids.append(dn())
        if runs:
            kids.append(pr(port))
        return kids

    def mk(port, fil, bitmap, mode, runs, **kw):
        errs = kw.pop('errs', ())
        base = case(port, fil, bitmap, mode, flow(port, fil, runs, mode, errs=errs, **{k: v for k, v in kw.items() if k in ('rumble', 'enabled', 'ret9', 'siq', 'cb', 'filebytes')}),
                    **{k: v for k, v in kw.items() if k in ('rumble', 'enabled', 'ret9', 'siq', 'cb', 'filebytes')})

    # no run
    mk(0, 0, [0, 0, 0, 0], 0, [])
    mk(2, 5, [0, 0], 1, [])
    # one run of three blocks, a run at the end of the bitmap byte, a full byte, a run that continues into the next byte
    mk(1, 3, [0x0E, 0, 0, 0], 0, [(0x20, 0x60)])
    last = (2 * 8 + 7) * 32
    mk(3, 15, [0, 0, 0x80, 0], 1, [(last, 0x20)])
    mk(0, 1, [0xFF, 0, 0, 0], 0, [(0, 0x100)])
    mk(0, 2, [0xC0, 0x03, 0, 0], 0, [(0xC0, 0x80)])
    # two runs
    mk(1, 0, [0x05, 0, 0, 0], 0, [(0, 0x20), (0x40, 0x20)])
    # bitmap length zero: no run is looked at
    mk(0, 0, [0x01, 0, 0, 0], 0, [], filebytes=0)
    # file entry not modified: returns 1 at once
    w = {}
    put(w, H, N, 4)
    put(w, N + 0x10, 2, 1)
    put(w, N + 0x11, 7, 1)
    out.append({'args': [H, 0], 'words': w, 'kids': []})
    out.append({'args': [0, 0], 'words': {}, 'kids': []})
    # write error, mode 1: the status is the mapped error and the result 0 at once
    mk(2, 4, [0x02, 0, 0, 0], 1, [(0x20, 0x20)], errs=[5])
    # write error, mode 0: status choice, unlock, callback, lock, retries
    for rumble, enabled, ret9 in ((1, 1, 0), (0, 1, 0), (0, 0, 0), (0, 1, 1), (0, 0, 1), (1, 0, 1)):
        for errs in ([5], [5, 6], [5, 6, 7]):
            mk(1, 2, [0x02, 0, 0, 0], 0, [(0x20, 0x20)], errs=errs, rumble=rumble, enabled=enabled, ret9=ret9)
    # siq_created clear: the callback's lock re-creates the queue
    for errs in ([9], [9, 9]):
        mk(0, 6, [0x02, 0, 0, 0], 0, [(0x20, 0x20)], errs=errs, rumble=1, siq=0)
    # a second run after a recovered first one
    mk(3, 9, [0x03, 0, 0, 0x01], 0, [(0, 0x40), (31 * 32, 0x20)], errs=[5, 5])
    return out
