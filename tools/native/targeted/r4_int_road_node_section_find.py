"""Seeds for road_node_section_find (0x800B9A0C), round 4 integration. No session calls it (the graph code uses its own file-local copy), and round 4 (U3) re-typed
the road table it reads (RoadBranch members in place of byte offsets), so the function runs on states stated here: the walk guard (a node of type 0, a neighbour of
type 0, a node already on the walk record), node -1 with the checkpoint nodes on both sides of the position, a node whose sections start at, before and after the
position (the greatest start not past it wins, a negative start is ignored), and the follow of the node's next link one level down, to a section and to the end of
the chain. Entry only (the road table at the base the table word names, the checkpoint count, nodes and starts, the walk record); the reference (the generated
port) records the result (seed_cases.py)."""
import itertools

TEMPLATE = {'addr': 0x800B9A0C, 'sym': b'road_node_section_find', 'ret': 'i', 'sp': 0x8081A000}
SP = 0x8081A000
TABLE = 0x801407FC          # road_graph.branches
BASE = 0x80354000           # the road table (16-byte records)
CP_COUNT = 0x80151CF0       # cp_hdr.count (s16, high half)
CP_NODE = 0x80151D16        # checkpoints[0].node (s16): + 0x50 per checkpoint
CP_START = 0x80151D20       # checkpoints[0].second_point (s16): + 0x50 per checkpoint
WALK = 0x80143A88           # arr_80143A88[24]
OUT = SP + 0x40


def seth(words, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[wa] = (words.get(wa, 0) & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)


def record(words, k, typ, nxt, nxt_pos, prv, prv_pos, num):
    a = BASE + 16 * k
    words[a] = (typ << 24) | ((nxt & 0xFF) << 16) | (nxt_pos & 0xFFFF)
    words[a + 4] = ((prv & 0xFF) << 24) | (prv_pos & 0xFFFF)
    words[a + 8] = num & 0xFFFF


def table(count, nodes=(), starts=()):
    w = {TABLE: BASE}
    seth(w, CP_COUNT, count)
    for i, n in enumerate(nodes):
        seth(w, CP_NODE + 0x50 * i, n)
    for i, s in enumerate(starts):
        seth(w, CP_START + 0x50 * i, s)
    return w


def seeds(D):
    out = []

    def one(node, pos, depth, w):
        out.append({'args': [node & 0xFFFFFFFF, pos & 0xFFFFFFFF, OUT, depth], 'words': w, 'kids': []})

    # node -1: the section whose start is the last one not past the position
    for count, nodes in ((1, (5,)), (3, (5, 40, 90)), (4, (0, 10, 10, 200)), (3, (5, 40, -1))):
        for pos in (-1, 0, 4, 5, 6, 39, 40, 41, 89, 90, 91, 500):
            for depth in (0, 3):
                one(-1, pos, depth, table(count, nodes))
    # a walk record that already holds the node: the guard returns 0
    for node in (-1, 2):
        for depth in (1, 2, 5):
            for hit in range(depth):
                w = table(2, (5, 40), (10, 30))
                record(w, 2, 1, 3, 20, 3, 25, 12)
                record(w, 3, 1, 2, 20, 2, 25, 12)
                w[WALK + 4 * hit] = node & 0xFFFFFFFF
                one(node, 15, depth, w)
    # the type guard: a typed node whose next or prev neighbour is of type 0
    for typ, ntyp, ptyp in itertools.product((0, 1, 2), (0, 1), (0, 1)):
        for nxt, prv in ((3, 4), (-1, 4), (3, -1), (-1, -1)):
            w = table(2, (5, 40), (10, 30))
            record(w, 2, typ, nxt, 20, prv, 25, 12)
            if nxt >= 0:
                record(w, nxt, ntyp, 2, 20, 2, 25, 12)
            if prv >= 0:
                record(w, prv, ptyp, 2, 20, 2, 25, 12)
            one(2, 15, 0, w)
    # sections of a node: the greatest start not past the position, negative starts ignored, no section follows the link
    for starts in ((10, 30), (30, 10), (-1, 30), (10, -5), (-1, -1), (50, 60), (30, 30)):
        for pos in (0, 9, 10, 11, 29, 30, 31, 59, 60, 61):
            w = table(2, (5, 40), starts)
            record(w, 2, 0, 3, 7, 3, 9, 12)
            record(w, 3, 0, -1, 0, -1, 0, 5)
            one(2, pos, 0, w)
    # the follow of the next link: a section at the next position, a longer chain, the end of the chain (node -1), a chain that returns to a node on the walk record
    for npos in (0, 10, 25, 30, 99):
        for depth in (0, 1, 2):
            w = table(2, (5, 40), (10, 30))
            record(w, 2, 0, 3, npos, -1, 0, 12)
            record(w, 3, 0, 4, npos, -1, 0, 12)
            record(w, 4, 0, -1, npos, -1, 0, 12)
            one(2, 5, depth, w)
            w = table(1, (5,), (-1,))
            record(w, 2, 0, 3, npos, -1, 0, 12)
            record(w, 3, 0, 2, 4, -1, 0, 12)
            one(2, 5, depth, w)
    # no checkpoint at all, and the largest count the table holds
    one(-1, 3, 0, table(0))
    one(2, 3, 0, dict(table(0), **{}))
    return out
