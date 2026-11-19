"""Seeds for the track functions of round 2 task U6 that no recorded session calls: path_walk_next (0x800D2DCC), path_walk_prev
(0x800D2E94), path_pos_retreat (0x800D2CDC), road_box_scene_find (0x800AB53C). Entry only (arguments, the words the call reads, the
callee log of road_box_scene_find); the reference records the result (seed_cases.py, entries walk_next, walk_prev, retreat, box_find).

The road descriptors are laid out in the image the way a loaded road is: 16 bytes each at ROAD, type +0, next +1 / next_pos +2,
prev +4 / prev_pos +6, point count +10, and road_graph.branches (0x801407FC) holds ROAD. Chains that end, that loop, that reach a
descriptor of type 0 (the walk check refuses them), and calls that start in the middle of a walk (depth > 0) are all seeded."""
import struct

ROAD = 0x80300000
BRANCHES = 0x801407FC
STACK = 0x8081A000
OUT = 0x8010FFD4            # three words of arr_8010FFD4 (a mapped block: a caller frame word is not compared by the harness, so the outputs live here)
MAP_NET = 0x801407F0
CP_HDR = 0x80151CE8
CP_NODE_WORD = 0x80151CF4 + 0x20       # checkpoints[0]: halfword +0x22 (node) is the low half of this word
BOXES = 0x80149B80
BOX_BASE = 0x80310000
FIND_BY_NAME = 0x800A7C9C


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def road(branches):
    """branches: list of (type, next, next_pos, prev, prev_pos, npts) -> the image words"""
    w = {BRANCHES: ROAD}
    for i, (t, nx, npos, pv, ppos, npts) in enumerate(branches):
        b = ROAD + 16 * i
        w[b] = ((t & 0xFF) << 24) | ((nx & 0xFF) << 16) | (npos & 0xFFFF)
        w[b + 4] = ((pv & 0xFF) << 24) | (ppos & 0xFFFF)
        w[b + 8] = npts & 0xFFFF
    return w


CHAIN = [(1, 1, 10, -1, 0, 40), (1, 2, 20, 0, 5, 50), (1, 3, 30, 1, 7, 60), (1, -1, 44, 2, 9, 70)]
LOOP = [(1, 1, 10, 1, 3, 40), (1, 0, 20, 0, 4, 50)]
TYPED_END = [(1, 1, 10, -1, 0, 40), (0, 2, 20, 0, 5, 50), (1, -1, 5, 1, 7, 60)]       # the next node of 0 has type 0
FLAT = [(0, 1, 10, -1, 0, 40), (0, -1, 20, 0, 5, 50)]                                  # type 0: the neighbour test is skipped


def walk_next(D):
    out = []
    for br, node, pos, depth in ((CHAIN, 0, 5, 0), (CHAIN, 1, 17, 1), (CHAIN, 2, 3, 2), (CHAIN, -1, 99, 0), (CHAIN, -1, 7, 3),
                                 (LOOP, 0, 8, 0), (LOOP, 1, 8, 1), (TYPED_END, 0, 4, 0), (FLAT, 0, 6, 0), (CHAIN, 3, 11, 0),
                                 (FLAT, 1, 2, 5)):
        w = road(br)
        w[OUT] = 0x11111111
        w[OUT + 4] = 100 if depth else 0x22222222
        out.append({'args': [node, pos, OUT, OUT + 4, depth], 'words': w, 'kids': []})
    return out


def walk_prev(D):
    out = []
    for br, node, pos, stop, depth in ((CHAIN, 3, 5, 0, 0), (CHAIN, 3, 5, 1, 0), (CHAIN, 2, 9, 0, 1), (CHAIN, 0, 4, 0, 0),
                                       (CHAIN, -1, 12, 0, 0), (CHAIN, -1, 12, 1, 2), (LOOP, 0, 8, 0, 0), (LOOP, 1, 8, 1, 1),
                                       (TYPED_END, 2, 4, 0, 0), (FLAT, 1, 3, 1, 0), (FLAT, 1, 3, 0, 0), (CHAIN, 1, 50, 1, 0)):
        w = road(br)
        w[OUT] = 0x11111111
        w[OUT + 4] = 0x33333333
        w[OUT + 8] = 200 if depth else 0x22222222
        out.append({'args': [node, pos, OUT, OUT + 4, OUT + 8, stop, depth], 'words': w, 'kids': []})
    return out


def retreat(D):
    out = []
    for seg, dist, amount in ((-1, 500, 100), (-1, 500, 400), (-1, 100, 500), (-1, 200, 50), (-1, 300, 0), (-1, 299, 0), (-1, 5000, 4800),
                              (0, 50, 20), (0, 50, 50), (0, 10, 40), (1, 3, 100), (2, 100, 200), (3, 0, 0), (3, 7, 7), (3, 7, 8),
                              (-1, 300, 50), (-1, 301, 400), (-1, 300, 300), (0, 400, 150)):
        w = road(CHAIN)
        w[MAP_NET] = 1000 << 16
        w[CP_HDR] = 0x00000000                      # unk_0 = 0, loop_checkpoint = 0
        w[CP_NODE_WORD] = 300                       # checkpoints[0].node = 300
        w[OUT] = 0x11111111
        w[OUT + 4] = 0x22222222
        out.append({'args': [seg, dist, amount, OUT, OUT + 4], 'words': w, 'kids': []})
    return out


def box_find(D):
    """boxes at BOX_BASE, 104 bytes: origin +52, next index +68 (the high half of its word), minimum +80, maximum +92"""
    def boxes(spec):
        w = {BOXES: BOX_BASE}
        for i, (org, nxt, mn, mx) in enumerate(spec):
            b = BOX_BASE + 104 * i
            for k in range(3):
                w[b + 52 + 4 * k] = fbits(org[k])
                w[b + 80 + 4 * k] = fbits(mn[k])
                w[b + 92 + 4 * k] = fbits(mx[k])
            w[b + 68] = (nxt & 0xFFFF) << 16
        return w

    spec = [((10.0, 0.0, 10.0), 1, (-5.0, -5.0, -5.0), (5.0, 5.0, 5.0)),
            ((100.0, 0.0, 100.0), 2, (-5.0, -5.0, -5.0), (5.0, 5.0, 5.0)),
            ((0.0, 50.0, 0.0), -1, (-1.0, -1.0, -1.0), (1.0, 1.0, 1.0))]
    out = []
    P = STACK - 0x80
    for pos, hit in (((12.0, 0.0, 12.0), 0), ((104.0, 1.0, 98.0), 1), ((0.5, 50.5, 0.5), 2), ((50.0, 50.0, 50.0), None),
                     ((15.0, 0.0, 10.0), 0),       # x on the maximum
                     ((15.1, 0.0, 10.0), None),    # x just above it
                     ((5.0, 0.0, 10.0), 0),        # x on the minimum
                     ((12.0, 500.0, 12.0), 0),     # y far above the maximum: only the minimum is tested
                     ((12.0, -5.0, 12.0), 0),      # y on the minimum
                     ((12.0, -5.1, 12.0), None),   # y just below it
                     ((12.0, 0.0, 15.1), None),    # z just above the maximum
                     ((12.0, 0.0, 4.9), None)):    # z just below the minimum
        w = boxes(spec)
        for k in range(3):
            w[P + 4 * k] = fbits(pos[k])
        kids = [] if hit is None else [D.kid(FIND_BY_NAME, [BOX_BASE + 104 * hit], 40 + hit)]
        out.append({'args': [P], 'words': w, 'kids': kids})
    return out


# target_overlap_low (0x8010C588): the test of u6_car_overlap.py with the height window (-2, 4). The car is at (1.5, cy, -2.0), the point at
# (px + 1.5, 0.5, -2.0 + dz): dx = 4 + (px + 4), dz = -dz, dy = cy - 0.5; radius 0.5, so (radius + 3.5)^2 = 16 = dx^2 and the gap is exactly 0
# for px = -4. A car at the origin would make every `car - point` equal to `car + point` on one axis. The distance output is a word of a
# mapped block (a frame word is not compared).
DONE_A = 0x8014AA38
CAR_POS = 0x80152820
DIST = 0x8010FFD4


def overlap_low(D):
    def one(car_y, px, out, done=1, dz=0.0):
        words = {DONE_A: done << 8, CAR_POS: fbits(1.5), CAR_POS + 4: fbits(car_y + 0.5), CAR_POS + 8: fbits(-2.0), STACK + 0x10: 0,
                 STACK + 0x20: fbits(px + 1.5), STACK + 0x24: fbits(0.5), STACK + 0x28: fbits(-2.0 + dz), STACK + 0x40: fbits(0.5),
                 DIST: 0x12345678}
        return {'args': [STACK + 0x10, STACK + 0x20, STACK + 0x40, DIST if out else 0], 'words': words, 'kids': []}
    out = []
    for dy in (-2.0, -1.9921875, -2.0078125, 3.9921875, 4.0, 4.0078125, 0.0, 18.0):
        for px in (-4.0, -3.9921875, -4.0078125):
            out.append(one(dy, px, True))
    out.append(one(0.0, -4.0, False))
    out.append(one(0.0, -4.0, True, done=0))
    out.append(one(0.0, -4.0, True, dz=2.0))
    out.append(one(0.0, -4.0, True, dz=-1.0))
    return out
