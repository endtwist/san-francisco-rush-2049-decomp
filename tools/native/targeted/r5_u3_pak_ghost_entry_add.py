"""Seeds for pak_ghost_entry_add (0x800C7EC8), round 5 U3-pak-save: pak_note_scan calls it for a note with the ghost suffix, and no session scans a pak with such a
note, so every branch is a seed: the handle already in the list, a note with no image after the load, the check passing / repairing / failing, the
options import (not synced and an empty list; synced; a list that is not empty), and the sorted insertion into an empty list and before / after / between the
entries of a list of one to three. Entry only: the callee log (pak_note_load, pak_note_check_repair, memcpy, profile_option_get, lang_update, update_viewport, strcmp,
list_insert_before, records_merge_player, pak_note_image_release) is what the original calls in each state, modelled here by control flow; the reference records the
result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800C7EC8, 'sym': b'pak_ghost_entry_add', 'retk': 0x6869, 'sp': 0x8081A000}
HEAD, SYNCED = 0x8012E6E0, 0x80117428
HANDLES, NOTES = 0x80144C60, 0x80144DC0
REFS, SLOTS = 0x8013C128, 0x8013E5D8
BLK, DH = 0x80301000, 0x80300800
LOAD, CHECK, MEMCPY, OPTGET, LANG, VIEW, STRCMP, LINS, MERGE, REL = (0x800A2990, 0x800C7818, 0x80007C68, 0x800B4B94, 0x800A510C, 0x80001F2C, 0x8008AD04,
                                                                     0x80091FBC, 0x800C734C, 0x800C7308)


def seeds(D):
    out = []

    def put(w, addr, v, n=4):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(c=1, f=2, existing=(), listed=False, enabled=True, checks=(0,), synced=0, sort_at=None, zero_at=None, opt_vals=None, length=0x810, kslot=7):
        """existing: indices (0..15) of the ghost profiles already in the list; listed: the handle is one of them; checks: the results of pak_note_check_repair (pass 0, pass 1);
        sort_at: the position of the first entry that sorts above the new one (None: none)"""
        w = {}
        nh, nn = HANDLES + 4 * kslot, NOTES + 76 * kslot
        put(w, nh, nn)
        put(w, nn + 16, c, 1)
        put(w, nn + 17, f, 1)
        put(w, nn + 64, length)
        put(w, nn + 72, DH if enabled else 0)
        put(w, DH, BLK)
        put(w, SYNCED, synced, 1)
        index = 16 * c + f
        s_new, r_new = REFS + 4 * index, SLOTS + 0x30 * index
        nodes = []
        for j, x in enumerate(existing):
            sj, rj = REFS + 4 * x, SLOTS + 0x30 * x
            nodes.append((sj, rj))
        put(w, HEAD, nodes[0][0] if nodes else 0)
        for j, (sj, rj) in enumerate(nodes):
            put(w, sj, rj)
            put(w, rj, nodes[j + 1][0] if j + 1 < len(nodes) else 0)
            put(w, rj + 8, nh if (listed and j == len(nodes) - 1) else HANDLES + 4 * (j + 20))
            for i in range(13):
                put(w, rj + 20 + i, 0x41 + j + i, 1)
        for i in range(0, 0x810, 4):
            put(w, BLK + i, (i * 0x01010101 + 0x0A0B0C0D) & 0xFFFFFFFF)
        kids = []
        if listed and nodes:
            return {'args': [nh], 'words': w, 'kids': kids}
        kids.append(D.kid(LOAD, [nh, 0, length]))
        if not enabled:
            return {'args': [nh], 'words': w, 'kids': kids}
        checks = list(checks)
        v = checks[0]
        kids.append(D.kid(CHECK, [s_new, 0], v))
        if v != 0:
            v1 = checks[1] if len(checks) > 1 else 1
            kids.append(D.kid(CHECK, [s_new, 1], v1))
            if v1 == 0:
                return {'args': [nh], 'words': w, 'kids': kids}
        kids.append(D.kid(MEMCPY, [r_new + 0x14, BLK + 0xD, 0xD], r_new + 0x14))
        kids.append(D.kid(MEMCPY, [r_new + 0xC, BLK + 4, 8], r_new + 0xC))
        kids.append(D.kid(MEMCPY, [r_new + 0x21, BLK + 0x3C, 0xB], r_new + 0x21))
        if synced == 0 and not nodes:
            vals = opt_vals or [(3 * i + 1) & 0xFF for i in range(0x15)]
            for i in range(0x15):
                kids.append(D.kid(OPTGET, [s_new, i], vals[i]))
            kids.append(D.kid(OPTGET, [s_new, 0x10], vals[0x10]))
            kids.append(D.kid(LANG, []))
            kids.append(D.kid(VIEW, [vals[19] if vals[19] < 128 else vals[19] - 256 & 0xFFFFFFFF, vals[20] if vals[20] < 128 else vals[20] - 256 & 0xFFFFFFFF]))
        before = 0
        for j, (sj, rj) in enumerate(nodes):
            gt = 1 if sort_at == j else (0 if zero_at == j else -1)
            kids.append(D.kid(STRCMP, [rj + 0x14, r_new + 0x14], gt))
            if gt > 0:
                before = sj
                break
        kids.append(D.kid(LINS, [0x8012E6D8, s_new, before]))
        kids.append(D.kid(MERGE, [s_new]))
        kids.append(D.kid(REL, [s_new]))
        return {'args': [nh], 'words': w, 'kids': kids}

    out.append(one())
    out.append(one(existing=[0], listed=True))
    out.append(one(existing=[0, 1, 2], listed=True))
    out.append(one(existing=[0, 1, 2], listed=False, sort_at=1))
    out.append(one(enabled=False))
    out.append(one(checks=(1, 0)))
    out.append(one(checks=(1, 1)))
    out.append(one(checks=(0,), synced=1))
    out.append(one(c=0, f=0, checks=(1, 1), synced=1))
    out.append(one(c=3, f=15, synced=0))
    out.append(one(opt_vals=[(200 + i) & 0xFF for i in range(0x15)]))
    for sort_at in (None, 0, 1, 2):
        out.append(one(c=2, f=7, existing=[0, 1, 2], sort_at=sort_at, synced=0))
    out.append(one(c=2, f=7, existing=[4], sort_at=0, synced=1))
    out.append(one(c=2, f=7, existing=[4, 5], sort_at=None, synced=1, checks=(1, 1)))
    out.append(one(c=2, f=7, existing=[0, 1, 2], sort_at=2, zero_at=1, synced=1))     # an equal name does not stop the walk
    out.append(one(c=2, f=7, existing=[0, 1], sort_at=None, zero_at=0, synced=1))
    return out
