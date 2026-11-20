"""Seeds for event_free (0x80098874): the four recorded calls all take the same path (the entry is not in the active list). An event node is
released: its handle word (+8) is masked with the word at 0x80146104; when its active byte (+13) is set it is first removed from the active
list (list_remove on the header 0x80149860); it is then inserted into the free list (list_insert_before on 0x80149808, before the list's head
word at 0x80149810) and its busy byte (+12) is set. The seeds vary the handle bits, the mask, the active and busy bytes (also the neighbouring
bytes +14 and +15), the free list's head (empty and not) and the node (two places). Entry only; the reference records the result."""
TEMPLATE = {'addr': 0x80098874, 'sym': b'event_free', 'ret': 'v'}

MASK = 0x80146104
FREE_HEAD = 0x80149810
REMOVE, INSERT = 0x8009211C, 0x80091FBC
ACTIVE_LIST, FREE_LIST = 0x80149860, 0x80149808


def seeds(D):
    out = []
    for node in (0x80300000, 0x80345680):
        for handle in (0x00000003, 0x12340007, 0xFFFFFFFF, 0x00010000, 0x8000000F):
            for mask in (0x0000000F, 0x0000FFFF, 0x00000000, 0xFFFFFFFF):
                for busy, active, f14, f15 in ((0, 0, 0, 0), (0, 1, 0, 0), (1, 0, 0, 0), (1, 1, 1, 0x55), (0, 0xFF, 0, 1), (0x7F, 0, 0x80, 0xAA)):
                    for head in (0, 0x80300400):
                        w = {node + 8: handle, node + 12: (busy << 24) | (active << 16) | (f14 << 8) | f15, MASK: mask, FREE_HEAD: head}
                        kids = []
                        if active:
                            kids.append(D.kid(REMOVE, [ACTIVE_LIST, node], 0))
                        kids.append(D.kid(INSERT, [FREE_LIST, node, head], 0))
                        out.append({'args': [node], 'words': w, 'kids': kids})
    return out
