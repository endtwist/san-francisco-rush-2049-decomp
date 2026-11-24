"""Seeds for res_ensure_active (0x800C9334): no session calls it. The resource slot table (64 slots of 20 bytes at 0x80156D38; +5 sub type, +6 type byte,
+12 data word) is searched by res_slot_find (0x80097694, run for real by both builds: the index of the first slot with a data word and a type byte equal to the id, the
sub type ignored (-1)). The seeds are the cases where a slot holds the id, so nothing is requested: the match at slot 0, 1, 5, 63, a match behind a
slot that has the id but no data word (skipped), the same id in several slots (the first with data answers), ids 0, 1, 38, 183 and 255, slots with
another sub type, and slots that hold other ids. The not-found path calls bsp_resource_request (0x80097798) and res_slot_activate (0x8009638C): the
request loads the resource from the cartridge into a heap block (the resources folder in the native build, the ROM in the original; a seed cannot declare
that effect without ROM data and the native callee would stop the harness), so no seed takes it. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800C9334, 'sym': b'res_ensure_active', 'ret': 'v', 'sp': 0x8081A000}
SLOTS, STRIDE = 0x80156D38, 20
FIND = 0x80097694


def slot_words(i, typ, sub, data, other=0):
    b = SLOTS + STRIDE * i
    return {b + 4: (other << 24) | ((sub & 0xFF) << 16) | ((typ & 0xFF) << 8), b + 8: 0x400 + i, b + 12: data & 0xFFFFFFFF}


def seed(D, ident, slots, found):
    """slots: {index: (type, sub, data)}; found: the index the first search answers"""
    w = {}
    for i, (t, s, d) in slots.items():
        w.update(slot_words(i, t, s, d))
    # res_slot_find runs for real in both builds (dc-direct in dc_headers.tsv): its reads of the slot table are what the case records
    return {'args': [ident], 'words': w, 'kids': []}


def seeds(D):
    out = []
    data = 0x80400000
    for ident in (0, 1, 38, 77, 183, 255):
        for k in (0, 1, 5, 17, 63):
            slots = {k: (ident, 0, data + 0x100 * k)}
            out.append(seed(D, ident, slots, k))
            slots = {k: (ident, 3, data), (k + 7) % 64: (ident ^ 1, 0, data + 0x40)}
            out.append(seed(D, ident, slots, k))
    # a slot with the id but no data word is skipped: the next one answers
    for ident in (2, 200):
        out.append(seed(D, ident, {3: (ident, 0, 0), 9: (ident, 0, data)}, 9))
        out.append(seed(D, ident, {0: (ident, 0, 0), 1: (ident, 1, 0), 63: (ident, -1, data)}, 63))
        # the same id in several slots: the first with data answers
        out.append(seed(D, ident, {4: (ident, 0, data), 5: (ident, 0, data + 0x10), 6: (ident, 2, data + 0x20)}, 4))
        out.append(seed(D, ident, {10: (ident ^ 4, 0, data), 11: (ident, 0, data + 0x10), 12: (ident, 0, data + 0x20)}, 11))
        # other slots hold other ids
        out.append(seed(D, ident, {i: ((ident + 1 + i) & 0xFF, i & 3, data + 0x20 * i) for i in range(0, 20)} | {40: (ident, 0, data)}, 40))
    # junk in the bytes around the type byte (+4 mode, +7) and in the other words
    out.append(seed(D, 9, {2: (9, 0x7F, data)} | {s: (9 + s, 0, data) for s in (0, 1)}, 2))
    return out
