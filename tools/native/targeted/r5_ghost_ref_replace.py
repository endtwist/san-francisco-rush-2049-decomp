"""Seeds for ghost_ref_replace (0x800949D4): the two ghost lists (heads 0x8012E6E0 and 0x80152028). Each list is walked two links at a time: a record
points (word +0) to an entry that holds the id (+8 in the first list, +4 in the second) and the link (+0) to the next record; here the records and entries
of the first list are objects from 0x80600000 on, those of the second list from 0x80610000 on, 16 bytes apart. Lists of 0 to 4 entries; the
id searched is the first, a middle, the last entry, absent, or present twice in one list or in both lists (only the first list's first match changes); the
new id equals the old one, is 0, negative or large; the id word of each record (which the walk must not read) holds the searched id. A null link
inside a list is a fault, so none is seeded. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800949D4, 'sym': b'ghost_ref_replace', 'ret': 'v', 'sp': 0x8081A000}
HEAD_A, HEAD_B = 0x8012E6E0, 0x80152028
BASE_A, BASE_B = 0x80600000, 0x80610000


def chain(ids, base, id_off, decoy):
    """records r_i and entries e_i alternate: head -> r0 -> e0 -> r1 -> e1 ... e_last -> 0. Returns (head word, words)"""
    w = {}
    if not ids:
        return 0, w
    for i, v in enumerate(ids):
        r, e = base + 32 * i, base + 32 * i + 16
        nxt = base + 32 * (i + 1) if i + 1 < len(ids) else 0
        w[r] = e
        w[r + id_off] = decoy & 0xFFFFFFFF
        w[e] = nxt
        w[e + id_off] = v & 0xFFFFFFFF
    return base, w


def seed(a_ids, b_ids, old, new):
    ha, wa = chain(a_ids, BASE_A, 8, old)
    hb, wb = chain(b_ids, BASE_B, 4, old)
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
