"""Seeds for road_graph_nearest (0x800B9B64), round 5 U10. No session calls it. Arguments skip, at_start, out_node, pos, out_idx (the two outputs and the position, three s16, are
words of a mapped block: a word of the caller's frame is not compared by the harness). It searches the main point list (map_net points at route_pts, 6 bytes each) and then the
point list of every road descriptor (branch_count of them) except `skip` for the point nearest to pos, starting from the best distance in unk_80123DF8; a descriptor j below skip
is also left out when (at_start) its next link is skip at position 0, or (not at_start) its prev link is skip at the last point of skip. Entry only: skip below 0, inside the table
and above it; at_start 0, 1 and 2; the leave-out rule met exactly, off by one in the link, in the position, in the point count; the best point in the main list, in the first, a
middle and the last descriptor, two points at the same distance (the first wins), the starting best distance too small for any point (the outputs keep their entry word, out_node
is -1), no descriptors, no main points, descriptors without points, positions at the s16 limits. The reference records the result (seed_cases.py)."""
import random
import r5_u10_lib as L

TEMPLATE = {'addr': 0x800B9B64, 'sym': b'road_graph_nearest', 'ret': 'v', 'sp': 0x8081A000}
OUT_NODE = L.OUTS
OUT_IDX = L.OUTS + 4
POS = L.OUTS + 0x20
STRIDE = 0x1000


def s16(rng, lim):
    return rng.randrange(-lim, lim + 1)


def scenario(rng, nb, nmain, skip, at_start, lim, tie=False, best=None, links=True):
    w = {L.ROAD_TABLE: L.BASE, L.ROUTE_PTS: L.ROUTE_LIST, L.OUTS + 8: 0x11111111}
    L.put8(w, L.ROAD_COUNT, nb)
    L.put16(w, L.MAP_NET, nmain)
    w[L.NEAREST_BEST] = L.bits(best if best is not None else 1.0e12)
    w[OUT_NODE] = 0x5A5A5A5A
    w[OUT_IDX] = 0xA5A5A5A5
    px, py, pz = s16(rng, lim), s16(rng, lim), s16(rng, lim)
    L.point(w, POS, px, py, pz)
    pts = []
    for i in range(nmain):
        p = (s16(rng, lim), s16(rng, lim), s16(rng, lim))
        pts.append(p)
        L.point(w, L.ROUTE_LIST + 6 * i, *p)
    counts = []
    for j in range(nb):
        n = rng.choice((0, 1, 2, 3, 5, 8))
        counts.append(n)
        nxt = rng.choice((-1, skip, skip, rng.randrange(0, 8))) if links else -1
        prv = rng.choice((-1, skip, skip, rng.randrange(0, 8))) if links else -1
        if skip >= nb:                          # a link to a descriptor past the table is outside the domain
            nxt = -1 if nxt == skip else nxt
            prv = -1 if prv == skip else prv
        L.descriptor(w, j, 1, nxt, rng.choice((0, 0, 1, 7)), prv, rng.randrange(0, 9), 0, n, L.PTS + STRIDE * j)
        for i in range(n):
            L.point(w, L.PTS + STRIDE * j + 6 * i, s16(rng, lim), s16(rng, lim), s16(rng, lim))
    if tie and nb:
        j = rng.randrange(nb)
        if counts[j]:
            # one point of descriptor j at the position, a second point of the same descriptor / the main list at the same distance
            L.point(w, L.PTS + STRIDE * j, px, py, pz)
            if nmain:
                L.point(w, L.ROUTE_LIST + 6 * rng.randrange(nmain), px, py, pz)
    return w, counts


def seeds(D):
    out = []
    rng = random.Random(0x80B9B64)

    def one(skip, at_start, w):
        out.append({'args': [skip & 0xFFFFFFFF, at_start, OUT_NODE, POS, OUT_IDX], 'words': w, 'kids': []})

    # random worlds over skip, at_start and the positions (two scales: coarse ties, wide s16 range)
    for nb in (0, 1, 2, 3, 4, 6):
        for skip in range(-1, nb + 2):
            for at_start in (0, 1, 2):
                for nmain in (0, 1, 4):
                    for lim in (3, 400, 32767):
                        w, _ = scenario(rng, nb, nmain, skip, at_start, lim)
                        one(skip, at_start, w)
    # the leave-out rule at its boundaries: descriptor 0 below skip = 2 has its next (at_start) / prev (not at_start) link to skip
    for at_start in (0, 1):
        for dnext, dnpos, dprev, dppos in ((2, 0, 2, 4), (2, 1, 2, 3), (2, 0, 2, 5), (1, 0, 1, 4), (3, 0, 3, 2), (2, 0, 2, 0), (-1, 0, -1, 4)):
            for skip_points in (5, 4):
                for near in ('first', 'other'):
                    w, _ = scenario(rng, 4, 2, 2, at_start, 300, links=False)
                    L.descriptor(w, 0, 1, dnext, dnpos, dprev, dppos, 0, 3, L.PTS)
                    L.descriptor(w, 2, 1, -1, 0, -1, 0, 0, skip_points, L.PTS + 2 * STRIDE)
                    px, py, pz = 100, -100, 50
                    L.point(w, POS, px, py, pz)
                    L.point(w, L.PTS + (0 if near == 'first' else 6), px + 1, py, pz)      # nearest of all, in descriptor 0
                    L.point(w, L.PTS + 2 * STRIDE, 150, -100, 50)                               # descriptor 2 (skip)
                    one(2, at_start, w)
    # ties: the first of two equal distances wins (main list before descriptors, lower index before higher)
    for _ in range(60):
        nb = rng.randrange(1, 5)
        skip = rng.randrange(-1, nb)
        w, _ = scenario(rng, nb, rng.randrange(0, 4), skip, rng.randrange(2), 5, tie=True)
        one(skip, rng.randrange(2), w)
    # no point beats the starting best distance (nothing found), and a starting best equal to a point's distance
    for best in (0.0, 1.0, -1.0, 5.0, 25.0, 1.0e12):
        for _ in range(6):
            nb = rng.randrange(0, 4)
            skip = rng.randrange(-1, nb + 1)
            w, _ = scenario(rng, nb, rng.randrange(0, 4), skip, rng.randrange(2), 3, best=best)
            one(skip, rng.randrange(2), w)
    # the largest main list and a long descriptor
    w, _ = scenario(rng, 2, 816, 1, 1, 1000)
    one(1, 1, w)
    w, _ = scenario(rng, 2, 816, -1, 0, 1000)
    L.descriptor(w, 0, 1, -1, 0, -1, 0, 0, 600, L.PTS)
    for i in range(600):
        L.point(w, L.PTS + 6 * i, s16(rng, 1000), s16(rng, 1000), s16(rng, 1000))
    one(-1, 0, w)
    return L.thin(out, 380)
