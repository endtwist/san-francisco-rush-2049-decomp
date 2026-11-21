"""Seeds for pak_block_verify (0x800C7110): no session calls it. The handle is a slot of the pak entry pool (round 5), its entry holds the note handle (+4) and the
ghost block handle (+0x28). Every combination of byte +4 (0x11 or not), the first checksum (equal to the word at
+0 or not), `both` (0 or 1) and the second checksum (equal to the word at +0x44 or not), `del` (0 or 1) and a note node (the note's word +4: present or
zero). pak_block_checksum is a registry call of the original: the declared log gives its result, equal to the stored word or different; pak_note_delete
(0x800A2680) is the call of a failure with `del` set. Entry only; the reference records the result (seed_cases.py)."""

TEMPLATE = {'addr': 0x800C7110, 'sym': b'game/save/pak_block_verify.c', 'ret': 'i', 'sp': 0x8081A538}
CHK, DELETE = 0x800B466C, 0x800A2680
ENTRY_SLOTS, ENTRIES = 0x8013F1F8, 0x8013F390     # the handle is a slot of the pak entry pool (round 5: it was taken for a note handle)
SLOT, BLK, NODE = 0x80300200, 0x80302000, 0x80144C70


def seeds(D):
    out = []
    k = 5
    nh = ENTRY_SLOTS + 4 * k
    n = ENTRIES + 44 * k
    for byte4 in (0x11, 0x12):
        for sum1 in (0, 1):
            for both in (0, 1):
                for sum2 in (0, 1):
                    for dele in (0, 1):
                        for node in (0, 1):
                            w = {nh: n, n + 4: NODE if node else 0, n + 0x28: SLOT, SLOT: BLK, BLK: 0x13572468, BLK + 4: byte4 << 24,
                                 BLK + 0x3C: 0x20, BLK + 0x44: 0x2468ACE0}
                            kids = []
                            ret = 1                      # the result of the original's flow, from its own description
                            bad = 0
                            done = False
                            if byte4 != 0x11:
                                bad = 1
                                if dele:
                                    if node:
                                        kids.append(D.kid(DELETE, [NODE]))
                                    done = True
                            if not done:
                                kids.append(D.kid(CHK, [BLK + 4, 0x40], 0x13572468 if sum1 == 0 else 0x13572469))
                                if sum1:
                                    bad = 1
                                    if dele:
                                        if node:
                                            kids.append(D.kid(DELETE, [NODE]))
                                        done = True
                            if not done and both:
                                kids.append(D.kid(CHK, [BLK + 0x58, 0x20], 0x2468ACE0 if sum2 == 0 else 0x2468ACE1))
                                if sum2 and dele:
                                    if node:
                                        kids.append(D.kid(DELETE, [NODE]))
                            out.append({'args': [nh, dele, both], 'words': w, 'kids': kids})
    return out
