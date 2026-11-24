"""Seeds for path_dist_to_section (0x800D2A74), round 5 U10. No session calls it. Arguments mode, path, point, sec; it reads checkpoints[sec] and
checkpoints[loop_checkpoint] (node +0x22, first_point[path] +0x24, second_point[path] +0x2C, 0x50 bytes each, 10 of them), routes[path]'s point count, map_net and the road
descriptors (road_graph.branches). Entry only. Stated here, over the whole domain (sec and loop_checkpoint in 0..9, path 0..3 for mode 0 and 0..4 otherwise):
- mode 0: every relation of the section's first point to the point (point below, equal, above), the section before / at / after the loop checkpoint, the four paths,
  route counts and first points of both checkpoints;
- a negative path (the lap): the node below / equal / above the point, map_net, the section before / at / after the loop checkpoint;
- any other mode with a path of 0..4: the second point set and not below the point (equal, above), unset (negative) and below the point, with chains of one to five
  descriptors (prev, prev_pos, point count) that end at a path whose second point is not below the point it is asked about.
The reference records the result (seed_cases.py)."""
import random
import r5_u10_lib as L

TEMPLATE = {'addr': 0x800D2A74, 'sym': b'path_dist_to_section', 'ret': 'i', 'sp': 0x8081A000}


def base_words(rng, loop):
    w = {}
    L.put16(w, L.CP_HDR + 2, loop)
    for k in range(10):
        L.cp_node(w, k, rng.randrange(0, 3000))
        for p in range(4):
            L.cp_first(w, k, p, rng.randrange(0, 3000))
        for p in range(5):
            L.cp_second(w, k, p, rng.randrange(-5, 3000))
    for p in range(4):
        w[L.ROUTES + 8 * p] = (rng.randrange(0, 4000) << 16) | rng.getrandbits(16)
    L.put16(w, L.MAP_NET, rng.randrange(0, 4000))
    w[L.ROAD_TABLE] = L.BASE
    return w


def seeds(D):
    out = []
    rng = random.Random(0xD157)

    def one(args, w):
        out.append({'args': [a & 0xFFFFFFFF for a in args], 'words': w, 'kids': []})

    pairs = [(sec, loop) for loop in (0, 3, 9) for sec in {0, 2, 3, 4, 8, 9, max(loop - 1, 0), loop, min(loop + 1, 9)}]
    # mode 0
    for sec, loop in pairs:
        for path in range(4):
            for rel in (-1, 0, 1):
                for _ in range(2):
                    w = base_words(rng, loop)
                    fp = rng.randrange(1, 2500)
                    L.cp_first(w, sec, path, fp)
                    L.cp_first(w, loop, path, rng.randrange(0, 2500)) if loop != sec else None
                    point = fp + rel
                    one([0, path, point, sec], w)
        for point in (-3, 0, 2999):
            w = base_words(rng, loop)
            one([0, rng.randrange(4), point, sec], w)
    # a negative path: the lap
    for sec, loop in pairs:
        for path in (-1, -2, -77, -0x80000000):
            for rel in (-1, 0, 1):
                w = base_words(rng, loop)
                node = rng.randrange(1, 2500)
                L.cp_node(w, sec, node)
                if loop != sec:
                    L.cp_node(w, loop, rng.randrange(0, 2500))
                one([rng.choice((1, 2, -1)), path, node + rel, sec], w)
    # modes other than 0 with a path of 0..4: the second point, then the descriptor chain
    for sec, loop in pairs:
        for path in range(5):
            for rel in (0, 1, 50):                      # the second point equal to / above the point
                w = base_words(rng, loop)
                point = rng.randrange(0, 2500)
                L.cp_second(w, sec, path, point + rel)
                one([rng.choice((1, 2, 7, -1)), path, point, sec], w)
            for second in (-1, -300, 0x7FFF + 1):         # unset (negative halfword)
                chain(rng, one, sec, loop, path, second)
            for _ in range(8):
                chain(rng, one, sec, loop, path, None)
    return L.thin(out, 420)


def chain(rng, one, sec, loop, path, second):
    """a path whose second point is unset / below the point: the walk follows prev of the descriptors to a path whose second point is not below the point"""
    w = base_words(rng, loop)
    others = [p for p in range(5) if p != path]
    rng.shuffle(others)
    k = rng.randrange(1, 5)
    seq = [path] + others[:k]
    point = rng.randrange(1, 2500)
    pts = [point]
    for j in range(1, len(seq)):
        pts.append(rng.randrange(0, 3000))
    for j, p in enumerate(seq):
        last = j == len(seq) - 1
        if last:
            L.cp_second(w, sec, p, pts[j] + rng.choice((0, 0, 1, 40)))
        elif j == 0 and second is not None:
            L.cp_second(w, sec, p, second)
        else:
            L.cp_second(w, sec, p, rng.choice((-1, -2, pts[j] - 1, max(pts[j] - 1, 0) if pts[j] else -1, 0 if pts[j] else -1)))
            if rng.random() < 0.3 and pts[j] > 0:
                L.cp_second(w, sec, p, pts[j] - 1)
        if not last:
            L.descriptor(w, p, rng.randrange(0, 3), rng.randrange(-1, 5), rng.randrange(0, 50), seq[j + 1], pts[j + 1], rng.randrange(-1, 5),
                         rng.choice((0, 1, 7, 100, 1500, 65535)))
        else:
            L.descriptor(w, p, 1, -1, 0, -1, 0, 0, rng.randrange(0, 300))
    one([rng.choice((1, 2, 5, -3)), path, point, sec], w)
