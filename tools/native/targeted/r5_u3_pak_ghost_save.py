"""Seeds for pak_ghost_save (0x800CC040), round 5 U3-pak-save: only the ghost sessions would reach it and the 22 sessions never save a ghost to a pak, so every
branch is a seed: the discard (release and clear), no older ghost (empty list, other port, other name / identity / track / mode), an older ghost that
is replaced (its slot bound or not, the bind released or refused, with and without a note), the two extensions, a pak_note_open that fails, and the
sorted insertion before / after the existing entries. Entry only: the callee log (strcmp, ghost_slot_bind, ghost_record_insert, pak_note_delete, heap_block_size,
sprintf, pak_note_open, memcpy, the lock queue, heap_free, pak_note_mark_dirty, pak_note_flush_locked, pak_port_flush, pak_note_image_free, list_insert_before) is what the
original calls in each state, modelled here by control flow; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800CC040, 'sym': b'pak_ghost_save', 'retk': 0x6869, 'sp': 0x8081A000}
SP = 0x8081A000
FR = ((SP - 0xB8) & ~7) + 0x90
PROFILE, RSLOT, PNH, PNOTE = 0x80146150, 0x801391F8, 0x80144C60 + 4 * 50, 0x80144DC0 + 76 * 50
SLOTS, ENTRIES, HEAD, BINDS = 0x8013F1F8, 0x8013F390, 0x80152028, 0x80152698
NEW_SLOT_I = 40
NEWH, NEWNOTE, DH2, IMG = 0x80144C60 + 4 * 60, 0x80144DC0 + 76 * 60, 0x80300500, 0x80320000
STRCMP, BIND, RINS, DELETE, HBS, SPRINTF, OPEN, MEMCPY, RECV, FREE, SEND, DIRTY, FLUSH, PFLUSH, IMGFREE, LINS = (
    0x8008AD04, 0x800CBF2C, 0x800CB748, 0x800A2680, 0x8009731C, 0x80004990, 0x800A2D4C, 0x80007C68, 0x80007270, 0x80095FD8, 0x800075E0, 0x800A2504, 0x800A2378,
    0x800A21A4, 0x800A25C0, 0x80091FBC)
LOCK = 0x80152770


def fbits(f):
    return struct.unpack('>I', struct.pack('>f', f))[0]


def seeds(D):
    out = []

    def put(w, addr, v, n=4):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(port=1, discard=0, entries=(), mode=1, player=2, score=5.0, open_ok=True, size=0x2000, null_slot_bind=False):
        """entries: dicts {port, name, ident, track, mode, bound, bind_ret, note, score}"""
        w = {}
        put(w, PROFILE, RSLOT)
        put(w, RSLOT + 8, PNH)
        put(w, PNH, PNOTE)
        for i in range(14):
            put(w, PNOTE + 18 + i, 0x41 + i, 1)
        s_new, e_new = SLOTS + 4 * NEW_SLOT_I, ENTRIES + 44 * NEW_SLOT_I
        dh_new, hdr_new = 0x80300200, 0x80310000
        put(w, s_new, e_new)
        put(w, e_new + 40, dh_new)
        put(w, e_new + 32, fbits(score))
        put(w, dh_new, hdr_new)
        put(w, hdr_new + 6, player & 0xFF, 1)
        put(w, hdr_new + 7, mode, 1)
        for i in range(13):
            put(w, hdr_new + 22 + i, 0x61 + i, 1)
        put(w, hdr_new + 40, 0xAABB0001)
        put(w, hdr_new + 44, 0xCCDD0002)
        put(w, NEWH, NEWNOTE)
        put(w, NEWNOTE + 72, DH2)
        put(w, DH2, IMG)
        put(w, 0x80300300, 0)
        kids = []
        if discard:
            kids.append(D.kid(RINS, [hdr_new, hdr_new + 0x58]))
            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FREE, [dh_new, 0]), D.kid(SEND, [LOCK, 0, 0])]
            return {'args': [port, PROFILE, s_new, 1], 'words': w, 'kids': kids}
        put(w, HEAD, SLOTS if entries else 0)
        bind_i = 0
        matched = False
        for k, e in enumerate(entries):
            sl, en = SLOTS + 4 * k, ENTRIES + 44 * k
            nh, nn = 0x80144C60 + 4 * k, 0x80144DC0 + 76 * k
            dh, hdr = 0x80300300 + 0x10 * k, 0x80311000 + 0x100 * k
            put(w, sl, en)
            put(w, en, SLOTS + 4 * (k + 1) if k + 1 < len(entries) else 0)
            put(w, en + 4, nh if e.get('note', 1) else 0)
            put(w, nh, nn)
            put(w, nn + 16, e.get('port', port), 1)
            same_name = e.get('name', 1)
            for i in range(13):
                put(w, en + 10 + i, (0x61 + i) if same_name else (0x41 + i), 1)
            put(w, en + 24, 0xAABB0001 if e.get('ident', 1) else 0xAABB0009)
            put(w, en + 28, 0xCCDD0002)
            put(w, en + 8, player & 0xFF if e.get('track', 1) else (player + 1) & 0xFF, 1)
            put(w, en + 9, mode if e.get('mode', 1) else 1 - mode, 1)
            put(w, en + 32, fbits(e.get('score', 3.0)))
            put(w, en + 40, dh)
            put(w, dh, hdr)
            if e.get('bound') and bind_i < 4:
                put(w, BINDS + 4 * bind_i, sl)
                bind_i += 1
        # the callee log
        for k, e in enumerate(entries):
            sl = SLOTS + 4 * k
            if e.get('port', port) != port:
                continue
            same_name = e.get('name', 1)
            kids.append(D.kid(STRCMP, [ENTRIES + 44 * k + 10, hdr_new + 22], 0 if same_name else 1))
            if same_name and e.get('ident', 1) and e.get('track', 1) and e.get('mode', 1):
                ret = e.get('bind_ret', 1)
                kids.append(D.kid(BIND, [sl, 0, 0], ret))
                if ret:
                    hdr = 0x80311000 + 0x100 * k
                    kids.append(D.kid(RINS, [hdr, hdr + 0x58]))
                    if e.get('note', 1):
                        kids.append(D.kid(DELETE, [0x80144C60 + 4 * k]))
                matched = True
                break
        kids.append(D.kid(HBS, [dh_new], size))
        ext = 0x801211EC if mode != 0 else 0x801211F0
        kids.append(D.kid(SPRINTF, [FR, 0x801211E4, PNOTE + 18, (player + 1) & 0xFFFFFFFF, ext]))
        kids.append(D.kid(OPEN, [port, FR, 0x801211F4, size, 0x3544, 0x4E525545], NEWH if open_ok else 0))
        if not open_ok:
            return {'args': [port, PROFILE, s_new, 0], 'words': w, 'kids': kids}
        kids.append(D.kid(MEMCPY, [IMG, hdr_new, size], IMG))
        kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FREE, [dh_new, 0]), D.kid(SEND, [LOCK, 0, 0])]
        kids.append(D.kid(DIRTY, [NEWH, IMG, size]))
        kids.append(D.kid(FLUSH, [NEWH, 0]))
        kids.append(D.kid(PFLUSH, [port, 1]))
        kids.append(D.kid(IMGFREE, [NEWH]))
        before = 0
        for k, e in enumerate(entries):
            if score < e.get('score', 3.0):
                before = SLOTS + 4 * k
                break
        kids.append(D.kid(LINS, [0x80152020, s_new, before]))
        return {'args': [port, PROFILE, s_new, 0], 'words': w, 'kids': kids}

    out.append(one(discard=1))
    out.append(one(discard=1, port=3))
    out.append(one())
    out.append(one(mode=0, player=0))
    out.append(one(open_ok=False))
    out.append(one(entries=[{'port': 0}, {'port': 2}]))
    out.append(one(entries=[{'name': 0}, {'ident': 0}, {'track': 0}, {'mode': 0}]))
    for ret in (1, 0):
        for note in (1,):
            for bound in (0, 1):
                out.append(one(entries=[{'port': 3}, {'bind_ret': ret, 'note': note, 'bound': bound}, {}]))
    out.append(one(entries=[{'bind_ret': 1, 'bound': 1}], port=2, mode=0))
    out.append(one(entries=[{'name': 0, 'bound': 1}, {'bind_ret': 1, 'bound': 1, 'score': 9.0}], open_ok=False))
    for score in (1.0, 3.0, 4.0, 7.5):
        out.append(one(score=score, entries=[{'score': 2.0, 'port': 0}, {'score': 3.0, 'port': 0}, {'score': 6.0, 'port': 0}]))
    out.append(one(entries=[{'bind_ret': 1, 'bound': 1}], size=0x4000, score=1.5))
    return out
