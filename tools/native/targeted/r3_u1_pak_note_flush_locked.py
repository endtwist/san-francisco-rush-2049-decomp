"""Seeds for pak_note_flush_locked (0x800A2378): the lock around pak_note_flush on each of the four ports, with the lock queue present and
absent, mode 0 and 1, a result byte left over from before, and a modified file entry whose note has no dirty run (the inline callee
pak_note_flush is a registry call here: its return value is the seed's). Entry
only; the reference records the result (seed_cases.py)."""

H, N, S, IMG = 0x80300000, 0x80300040, 0x80300100, 0x80301000
PAKS = 0x80144030
SIQ = 0x8011194C
Q, QBUF = 0x801497D0, 0x801527E4
FR = (0x8081A538 - 0x58) & ~7
FF = (0x8081A538 - 0x70) & ~7
CREATE, SEND, RECV, WB = 0x80006A00, 0x800075E0, 0x80007270, 0x80007CA0
LEN = 0x400


def seeds(D):
    out = []

    def put(w, addr, v, n=1):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(port, fil, mode, siq, modified, busy0=0, result0=0, ret=1):
        w = {}
        put(w, H, N, 4)
        put(w, N + 0x10, port, 1)
        put(w, N + 0x11, fil, 1)
        put(w, N + 0x40, LEN, 4)
        put(w, N + 0x48, S, 4)
        put(w, S, IMG, 4)
        base = PAKS + port * 0x304
        put(w, SIQ, siq, 1)
        put(w, base + 7, busy0, 1)
        put(w, base + 8, result0, 1)
        put(w, base + 0x85 + fil * 0x28, 1 if modified else 0, 1)
        put(w, base + 0x88 + fil * 0x28, 4, 2)
        kids = []
        if not siq:
            kids += [D.kid(CREATE, [Q, QBUF, 1]), D.kid(SEND, [Q, 0, 0])]
        kids.append(D.kid(RECV, [Q, FR + 0x4C, 1]))
        kids.append(D.kid(0x800A1F18, [H, mode], ret))
        kids.append(D.kid(SEND, [Q, 0, 0]))
        out.append({'args': [H, mode], 'words': w, 'kids': kids})

    for port in range(4):
        for siq in (1, 0):
            for modified in (False, True):
                one(port, (port * 5) % 16, port & 1, siq, modified, busy0=port & 1, result0=0x7F - port, ret=1 - (port & 1))
    one(2, 15, 0, 1, False, busy0=1, result0=0x80)
    one(1, 4, 1, 1, True, ret=0x1FF)      # a result wider than a byte: the low byte is kept
    return out
