"""Seeds for ghost_entries_drop (0x80094C28), which no recorded session calls. The ghost list head word is 0x8012E6E0: a node (word -> its
object); the object's first word is the next node and its word +8 the id. The pending list head is 0x80152028 (id at +4 of the object).
num_humans is the s16 at 0x8014A108, the players are 76 bytes from 0x8014A118 (handle at +72). Id found at the first / second node of the
ghost list (players holding the node cleared, one or two humans), found only in the pending list (first / second node), found nowhere,
empty lists. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x80094C28, 'sym': b'', 'ret': 'v'}

GHOST_HEAD, PEND_HEAD, HUMANS, PLAYERS = 0x8012E6E0, 0x80152028, 0x8014A108, 0x8014A118
REMOVE_OWNER, LIST_REMOVE = 0x80094A54, 0x8009211C
A_LIST, B_LIST = 0x8012E6D8, 0x80152020


def node(n):
    return 0x80300000 + 0x40 * n


def obj(n):
    return 0x80300800 + 0x40 * n


def build(ids_a, ids_b, humans, held):
    """ghost list of nodes with the ids, pending list of nodes with the ids; held: handle words of the players"""
    w = {HUMANS: (humans & 0xFFFF) << 16}
    for i, h in enumerate(held):
        w[PLAYERS + 76 * i + 72] = h
    w[GHOST_HEAD] = node(0) if ids_a else 0
    for k, ident in enumerate(ids_a):
        w[node(k)] = obj(k)
        w[obj(k)] = node(k + 1) if k + 1 < len(ids_a) else 0
        w[obj(k) + 8] = ident
    w[PEND_HEAD] = node(20) if ids_b else 0
    for k, ident in enumerate(ids_b):
        w[node(20 + k)] = obj(20 + k)
        w[obj(20 + k)] = node(21 + k) if k + 1 < len(ids_b) else 0
        w[obj(20 + k) + 4] = ident
    return w


def seeds(D):
    out = []
    for ids_a, ids_b, ident in (([7, 9], [], 7), ([7, 9], [], 9), ([7, 9], [9], 9), ([7, 9], [3, 4], 4), ([7, 9], [3, 4], 3), ([7, 9], [3, 4], 5),
                                ([], [3, 4], 3), ([], [], 1), ([7], [], 7), ([7, 9, 11], [], 11), ([0], [], 0), ([], [0], 0)):
        for humans, held in ((1, [node(0)]), (2, [node(1), node(0)]), (2, [node(0), node(0)]), (4, [node(1), node(2), node(0), 0]), (0, [node(0)]), (2, [0, 0])):
            kids = []
            w = build(ids_a, ids_b, humans, held)
            hit = next((k for k, v in enumerate(ids_a) if v == ident), None)
            if hit is not None:
                kids += [D.kid(REMOVE_OWNER, [node(hit)]), D.kid(LIST_REMOVE, [A_LIST, node(hit)])]
            else:
                hitb = next((k for k, v in enumerate(ids_b) if v == ident), None)
                if hitb is not None:
                    kids.append(D.kid(LIST_REMOVE, [B_LIST, node(20 + hitb)]))
            out.append({'args': [ident], 'words': w, 'kids': kids})
    return out
