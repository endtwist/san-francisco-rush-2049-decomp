"""Seeds for road_node_walk_check (0x800B98D8), round 5 U10. No session calls it. Arguments node and depth; it reads the descriptor of `node` (type +0, next +1, prev +4;
16 bytes each at the table road_graph.branches names) and the descriptors of its two neighbours, writes arr_80143A88[depth] = node and scans arr_80143A88[0..depth-1] for
the node. Entry only: a negative node (no descriptor read), nodes of type 0 and of types 1 and 2, the next and the prev neighbour each absent (-1) or of type 0 / 1 (in
every combination), the node already at each place of the walk record below depth, at depth itself and above it (not scanned), depths 0 to 23 (the whole record) with the node
at the first, last and middle place, and records full of other values. The reference records the result (seed_cases.py)."""
import itertools
import random
import r5_u10_lib as L

TEMPLATE = {'addr': 0x800B98D8, 'sym': b'road_node_walk_check', 'ret': 'i', 'sp': 0x8081A000}


def seeds(D):
    out = []
    rng = random.Random(0xA11CE)

    def one(node, depth, w):
        out.append({'args': [node & 0xFFFFFFFF, depth], 'words': w, 'kids': []})

    def fresh():
        w = {L.ROAD_TABLE: L.BASE}
        for i in range(24):
            w[L.WALK + 4 * i] = rng.getrandbits(32) | 0x100          # never a node index
        return w

    # a negative node: the descriptors are not read; the walk record may hold it
    for node in (-1, -2, -128, -0x80000000):
        for depth in (0, 1, 5, 23):
            for hit in (None, 0, depth - 1):
                w = fresh()
                if hit is not None and hit >= 0:
                    w[L.WALK + 4 * hit] = node & 0xFFFFFFFF
                one(node, depth, w)
    # type and neighbour guard: node 2 with next 3 and prev 4; types of each
    for typ, ntyp, ptyp in itertools.product((0, 1, 2, 255), (0, 1, 7), (0, 1, 9)):
        for nxt, prv in ((3, 4), (-1, 4), (3, -1), (-1, -1), (2, 4), (3, 2), (127, -128)):
            w = fresh()
            L.descriptor(w, 2, typ, nxt, 20, prv, 25, 0, 12)
            if 0 <= nxt < 256 and nxt != 2:
                L.descriptor(w, nxt, ntyp, 2, 20, 2, 25, 0, 12)
            if 0 <= prv < 256 and prv != 2 and prv != nxt:
                L.descriptor(w, prv, ptyp, 2, 20, 2, 25, 0, 12)
            for depth in (0, 3):
                one(2, depth, dict(w))
    # the walk record: the node at each place below depth (found), at depth and above (not scanned)
    for node in (0, 2, 255):
        for depth in (0, 1, 2, 7, 12, 22, 23):
            for hit in range(24):
                w = fresh()
                L.descriptor(w, node, 1, -1, 0, -1, 0, 0, 5)
                w[L.WALK + 4 * hit] = node
                one(node, depth, w)
    # a walk record holding the node twice, and a record of the node's neighbours
    for depth in (4, 23):
        w = fresh()
        L.descriptor(w, 9, 1, 10, 0, 11, 0, 0, 5)
        L.descriptor(w, 10, 1, 9, 0, 9, 0, 0, 5)
        L.descriptor(w, 11, 1, 9, 0, 9, 0, 0, 5)
        w[L.WALK + 0] = 10
        w[L.WALK + 4] = 11
        w[L.WALK + 8] = 9
        w[L.WALK + 12] = 9
        one(9, depth, w)
    # random nodes over the table, random records
    for _ in range(300):
        w = fresh()
        node = rng.randrange(0, 256) if rng.random() < 0.9 else -rng.randrange(1, 100)
        depth = rng.randrange(0, 24)
        for j in set([node % 256, rng.randrange(128), rng.randrange(128)]):
            L.descriptor(w, j, rng.choice((0, 1, 1, 2)), rng.randrange(-1, 128), 0, rng.randrange(-1, 128), 0, 0, 3)
        for j in range(128):
            if rng.random() < 0.3:
                L.descriptor(w, j, rng.choice((0, 1)), rng.randrange(-1, 128), 0, rng.randrange(-1, 128), 0, 0, 3)
        if depth and rng.random() < 0.5:
            w[L.WALK + 4 * rng.randrange(depth)] = node & 0xFFFFFFFF
        one(node, depth, w)
    return L.thin(out, 380)
