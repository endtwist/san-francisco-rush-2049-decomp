"""Seeds for pak_note_delete (0x800A2680), the Controller Pak note delete: no session calls it. The lock queue created on first use or
present, a delete that succeeds at once (completion callback present or absent, image present or absent, each of the four ports, a first
and a last file entry), a delete that fails and is retried by the error callback (one to three failures), a failure whose callback does
not ask for a retry, and a failure after which the node has left the port's list. Entry only; the reference records the result
(seed_cases.py)."""

TEMPLATE = {'addr': 0x800A2680, 'sym': b'game/save/pak_note_delete.c', 'ret': 'v', 'sp': 0x8081A538}
PAKS = 0x80144030
LISTS = 0x80144D60
FREE = 0x801460E0
CB_WORD, CB = 0x80144008, 0x800DE20C
SIQ = 0x8011194C
Q, QBUF = 0x801497D0, 0x801527E4
SP = 0x8081A538
FR = (SP - 16) & ~7
CREATE, SEND, RECV = 0x80006A00, 0x800075E0, 0x80007270
DELF, FREEB, ERRMAP, HFREE, LREM, LINS = 0x8000A700, 0x8000B240, 0x800A1E94, 0x80095FD8, 0x8009211C, 0x80091FBC
IMGLOCK = 0x80152770
NB, HB, SB, IB = 0x80144DC0, 0x80144C60, 0x80300900, 0x80301000
DONE = 0x80094C28


def seeds(D):
    out = []

    def put(w, addr, v, n=1):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(port, fil, fails=(), retry_last=0, done=DONE, image=True, siq=1, in_list=True, pos=0, company=0x4E52, game=0x4E525545, free_head=0):
        """fails: the error codes of the failed attempts, in order; retry_last: the retry byte of the callback after the last failure
        (the earlier ones ask for a retry); in_list: the node is on the port's list after a failed attempt; pos: the node's index in
        the list (notes before it)"""
        w = {}
        base = PAKS + port * 0x304
        ent = base + 140 + fil * 40
        put(w, SIQ, siq, 1)
        put(w, CB_WORD, CB, 4)
        hnd = HB + pos * 4
        note = NB + pos * 0x4C
        n = pos + 2
        # not on the list: the head is another one-note list
        put(w, LISTS + port * 16 + 8, HB if in_list else HB + 60 * 4, 4)
        if not in_list:
            put(w, HB + 60 * 4, NB + 60 * 0x4C, 4)
            put(w, NB + 60 * 0x4C, 0, 4)
        for i in range(n):
            put(w, HB + i * 4, NB + i * 0x4C, 4)
            put(w, NB + i * 0x4C, HB + (i + 1) * 4 if i + 1 < n else 0, 4)
        put(w, note + 0x10, port, 1)
        put(w, note + 0x11, fil, 1)
        put(w, note + 8, done, 4)
        slot = SB
        if image:
            put(w, note + 0x48, slot, 4)
            put(w, slot, IB, 4)
        put(w, ent + 0, 0x1234, 4)
        put(w, ent + 4, game, 4)
        put(w, ent + 8, company, 2)
        put(w, FREE + 8, free_head, 4)
        kids = []
        if not siq:
            kids += [D.kid(CREATE, [Q, QBUF, 1]), D.kid(SEND, [Q, 0, 0])]
        kids.append(D.kid(RECV, [Q, FR, 1]))
        stop = False
        for i, code in enumerate(fails):
            last = i == len(fails) - 1
            kids.append(D.kid(DELF, [base + 12, company, game, ent + 14, ent + 10], code))
            kids.append(D.kid(ERRMAP, [code], 7))
            kids.append(D.kid(SEND, [Q, 0, 0]))
            retry = retry_last if last else 1
            kids.append(D.kid(CB, [port, 7, 0, 0, FR + 8, FR + 12, 0x8008A6A4], 0, [(FR + 8, retry << 24)]))
            if not in_list:
                stop = True
                break
            kids.append(D.kid(RECV, [Q, FR + 4, 1]))
            if last and not retry_last:
                kids.append(D.kid(SEND, [Q, 0, 0]))
                stop = True
                break
        if not stop:
            kids.append(D.kid(DELF, [base + 12, company, game, ent + 14, ent + 10], 0))
            kids.append(D.kid(FREEB, [base + 12, base + 120], 0))
            if done:
                kids.append(D.kid(done, [hnd]))
            if image:
                kids += [D.kid(RECV, [IMGLOCK, 0, 1]), D.kid(HFREE, [slot, 0]), D.kid(SEND, [IMGLOCK, 0, 0])]
            kids.append(D.kid(LREM, [LISTS + port * 16, hnd]))
            kids.append(D.kid(LINS, [FREE, hnd, free_head]))
            kids.append(D.kid(SEND, [Q, 0, 0]))
        out.append({'args': [hnd], 'words': w, 'kids': kids})

    one(0, 0)
    one(1, 15, siq=0)
    one(2, 7, done=0)
    one(3, 3, image=False)
    one(0, 5, done=0, image=False, siq=0, pos=2, free_head=HB + 16)
    one(1, 1, pos=1, free_head=HB + 8)
    for fails in ([5], [5, 6], [5, 6, 7]):
        one(2, 4, fails=fails)
        one(3, 9, fails=fails, done=0, image=False, pos=1)
    one(1, 2, fails=[9], retry_last=0)
    one(0, 11, fails=[4, 4], retry_last=0, siq=0)
    one(2, 6, fails=[5], retry_last=1, in_list=False)
    one(3, 13, fails=[5, 5], in_list=False, pos=2)
    return out
