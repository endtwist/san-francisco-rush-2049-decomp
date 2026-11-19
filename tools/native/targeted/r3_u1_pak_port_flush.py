"""Seeds for pak_port_flush (0x800A21A4): the loop over a port's note list. The port inactive (result cleared, 1 returned), an empty list, a
list of notes of which some have no image, some an unmodified file entry, a failing flush that stops the loop (mode 1: the write
returns an error), the lock queue present and absent, and each of the four ports. The inline callee pak_note_flush makes registry calls
of its own (the image write-back, the dirty-run search, the port flag refresh), which belong to this function's log after its kid.
Entry only; the reference records the result (seed_cases.py)."""

PAKS = 0x80144030
LISTS = 0x80144D60
SIQ = 0x8011194C
Q, QBUF = 0x801497D0, 0x801527E4
SP = 0x8081A538
FR = (SP - 8) & ~7
FF = (SP - 0x70) & ~7
CREATE, SEND, RECV, WB, RW, ERRMAP = 0x80006A00, 0x800075E0, 0x80007270, 0x80007CA0, 0x8000AEC4, 0x800A1E94
LEN = 0x400
NB, HB, SB, IB = 0x80144DC0, 0x80144C60, 0x80300900, 0x80301000      # the note and handle pools of the model (pak_notes, pak_note_handles)


def seeds(D):
    out = []

    def put(w, addr, v, n=1):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(port, mode, notes, active=1, siq=1, result0=0x55, fail_first=False):
        """notes: list of (file, has_image, file_on, bitmap_bytes_len, bitmap)"""
        w = {}
        base = PAKS + port * 0x304
        put(w, SIQ, siq, 1)
        put(w, base + 8, result0, 1)
        put(w, base + 0xB, active, 1)
        put(w, base + 7, 1, 1)
        n = len(notes)
        put(w, LISTS + port * 16 + 8, HB if n else 0, 4)
        kids = []
        if active:
            if not siq:
                kids += [D.kid(CREATE, [Q, QBUF, 1]), D.kid(SEND, [Q, 0, 0])]
            kids.append(D.kid(RECV, [Q, FR, 1]))
        stopped = False
        for i, (fil, img, fon, bml, bm) in enumerate(notes):
            note, hnd, slot, image = NB + i * 0x4C, HB + i * 4, SB + i * 4, IB + i * 0x800
            put(w, hnd, note, 4)
            put(w, note, HB + (i + 1) * 4 if i + 1 < n else 0, 4)
            put(w, note + 0x10, port, 1)
            put(w, note + 0x11, fil, 1)
            put(w, note + 0x40, LEN, 4)
            if img:
                put(w, note + 0x48, slot, 4)
                put(w, slot, image, 4)
            put(w, base + 0x85 + fil * 0x28, fon, 1)
            put(w, base + 0x88 + fil * 0x28, bml, 2)
            for j, b in enumerate(bm):
                put(w, image + LEN + j, b, 1)
            if not active or stopped:
                continue
            if img and fon:
                ok = not (bml and any(bm))      # a note with a dirty run fails: the flush call returns 0 and stops the loop
                kids.append(D.kid(0x800A1F18, [hnd, mode], 1 if ok else 0))
                if not ok:
                    stopped = True
        if active:
            kids.append(D.kid(SEND, [Q, 0, 0]))
        out.append({'args': [port, mode], 'words': w, 'kids': kids})

    one(0, 0, [], active=0)
    one(3, 1, [(2, 1, 1, 0, [])], active=0, result0=0x7F)
    one(1, 0, [])
    one(2, 1, [], siq=0)
    one(0, 0, [(0, 1, 1, 0, [])])
    one(1, 0, [(0, 1, 1, 0, []), (3, 1, 1, 0, []), (5, 1, 1, 0, [])])
    one(2, 0, [(0, 0, 1, 0, []), (1, 1, 0, 0, []), (2, 1, 1, 0, [])], siq=0)
    one(3, 1, [(15, 1, 1, 0, [])])
    one(0, 0, [(4, 1, 0, 0, []), (6, 0, 0, 0, [])])
    # a failing flush (the callee returns 0) stops the loop
    one(1, 1, [(0, 1, 1, 4, [0x01, 0, 0, 0]), (3, 1, 1, 0, [])])
    one(2, 1, [(1, 0, 1, 0, []), (2, 1, 1, 4, [0x80, 0, 0, 0]), (3, 1, 1, 0, [])])
    return out
