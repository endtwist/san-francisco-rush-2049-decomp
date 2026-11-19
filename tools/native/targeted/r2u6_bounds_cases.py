"""Seeds for track_bounds_compute (0x800B9740): the eligibility of a vertex taken at its boundaries (the index equal to the primary count
map_net; the first and the one-past-last vertex of a descriptor range; a range of kind 2), vertices that grow along the array so every
boundary moves a bound. Entry only; the reference records the result (seed_cases.py).

The vertex array sits at 0x80310002 (halfword aligned like a recorded one), 6 bytes per vertex; the descriptors at 0x80300000 (16 bytes: kind +0,
count +10, points +12 = the address of the first vertex of the range); map_net is the high half of 0x801407F0, the vertex count the high half of
0x801527A4, the descriptor count the high byte of 0x801407F8 (road_graph) with its table pointer at 0x801407FC, the vertex pointer at 0x801409E8."""
V = 0x80310002
ROAD = 0x80300000
VCOUNT = 0x801527A4
MAP_NET = 0x801407F0
BRANCHES = 0x801407FC
BCOUNT = 0x801407F8
VPTR = 0x801409E8


def put16(words, addr, val):
    a = addr & ~3
    sh = 16 if (addr & 2) == 0 else 0
    cur = words.get(a, 0)
    words[a] = (cur & ~(0xFFFF << sh)) | ((val & 0xFFFF) << sh)


def seeds(D):
    out = []
    for n in (0, 1, 6):
        for map_net in (0, 2, 3, 6, 7):
            for ranges in ([], [(1, 2, 2)], [(2, 2, 2)], [(1, 4, 2), (2, 0, 1)], [(2, 1, 1), (1, 5, 1)], [(1, 0, 6)]):
                w = {VCOUNT: n << 16, MAP_NET: map_net << 16, VPTR: V, BCOUNT: len(ranges) << 24, BRANCHES: ROAD}
                for k in range(6):
                    put16(w, V + 6 * k, 10 * k + 1)             # x grows
                    put16(w, V + 6 * k + 2, 100 - 10 * k)       # y shrinks
                    put16(w, V + 6 * k + 4, (7 * k * k) % 23 - 11)
                for j, (kind, first, count) in enumerate(ranges):
                    b = ROAD + 16 * j
                    w[b] = kind << 24
                    w[b + 8] = count
                    w[b + 12] = V + 6 * first
                out.append({'args': [], 'words': w, 'kids': []})
    return out
