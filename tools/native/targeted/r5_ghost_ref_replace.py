"""Seeds for ghost_ref_replace (0x800949D4): the two ghost lists (heads 0x8012E6E0 and 0x80152028). Each list is walked two links at a time: a node
points (word +0) to a record that holds the note (+8 in the first list, +4 in the second) and the link (+0) to the next node. The nodes and records are
those of the game's fixed pools the lists are made of: the profile list's ProfileRef nodes at ghost_profile_refs (0x8013C128, 4 bytes) with their
ProfileSlot records at ghost_profile_slots (0x8013E5D8, 48 bytes), the ghost list's PakEntrySlot nodes at pak_entry_slots (0x8013F1F8, 4 bytes) with
their PakEntry records at pak_entries (0x8013F390, 44 bytes). Lists of 0 to 4 entries; the note searched is the first, a middle, the last entry,
absent, or present twice in one list or in both lists (only the first list's first match changes); the new note equals the old one, is 0, negative or
large. A null link inside a list is a fault, so none is seeded. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800949D4, 'sym': b'ghost_ref_replace', 'ret': 'v', 'sp': 0x8081A000}
HEAD_A, HEAD_B = 0x8012E6E0, 0x80152028
NODES_A, RECS_A, REC_A = 0x8013C128, 0x8013E5D8, 48     # ghost_profile_refs / ghost_profile_slots
NODES_B, RECS_B, REC_B = 0x8013F1F8, 0x8013F390, 44     # pak_entry_slots / pak_entries


def chain(ids, nodes, recs, stride, id_off):
    """nodes n_i and records e_i alternate: head -> n0 -> e0 -> n1 -> e1 ... e_last -> 0. Returns (head word, words)"""
    w = {}
    if not ids:
        return 0, w
    for i, v in enumerate(ids):
        n, e = nodes + 4 * i, recs + stride * i
        w[n] = e
        w[e] = nodes + 4 * (i + 1) if i + 1 < len(ids) else 0
        w[e + id_off] = v & 0xFFFFFFFF
    return nodes, w


def seed(a_ids, b_ids, old, new):
    ha, wa = chain(a_ids, NODES_A, RECS_A, REC_A, 8)
    hb, wb = chain(b_ids, NODES_B, RECS_B, REC_B, 4)
    words = {HEAD_A: ha, HEAD_B: hb}
    words.update(wa)
    words.update(wb)
    return {'args': [old, new], 'words': words}


def seeds(_):
    out = []
    for na in range(0, 5):
        for nb in range(0, 5):
            A = [1000 + 11 * i for i in range(na)]
            B = [2000 + 13 * i for i in range(nb)]
            targets = [5, 7777]
            targets += [A[0], A[-1], A[na // 2]] if na else []
            targets += [B[0], B[-1], B[nb // 2]] if nb else []
            for t in targets:
                out.append(seed(A, B, t, 4660))
    # new id: the same, zero, negative, large, bit patterns
    for new in (1011, 0, -1, 0x7FFFFFFF, 0x80000000, 0x12345678):
        out.append(seed([1000, 1011, 1022], [2000, 2013], 1011, new))
        out.append(seed([1000, 1011, 1022], [2000, 2013], 2013, new))
    # the searched id twice in one list, in both lists
    out.append(seed([50, 60, 50], [70], 50, 9))
    out.append(seed([60, 50, 50], [70], 50, 9))
    out.append(seed([1], [50, 60, 50], 50, 9))
    out.append(seed([50, 60], [50, 60], 50, 9))
    out.append(seed([60, 70], [50, 50], 50, 9))
    out.append(seed([], [50], 50, 9))
    out.append(seed([50], [], 50, 9))
    # ids at the signed edges
    for t in (0, -1, 0x7FFFFFFF, -0x80000000):
        out.append(seed([t, 5], [6, t], t, 77))
        out.append(seed([5, 6], [3, t], t, 77))
    return out
