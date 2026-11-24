"""Helpers of the round 5 U10 seed specs (track and render units): words of the image the way the track code reads them.

`words` of a seed maps an address to the u32 the game reads there (4-aligned); halfwords and bytes are merged in by put16 / put8.
"""
import struct

SP = 0x8081A000
CP0 = 0x80151CF4            # checkpoints[0]; 0x50 bytes each, 10 of them
CP_HDR = 0x80151CE8         # cp_hdr: unk_0 (s16), loop_checkpoint (s16), finish, arming, count
MAP_NET = 0x801407F0        # map_net: u16, the high half of the word
ROUTE_PTS = 0x801407F4      # route_pts: address word of the main point list (6-byte points)
ROAD_COUNT = 0x801407F8     # road_graph.branch_count: u8, the top byte of the word
ROAD_TABLE = 0x801407FC     # road_graph.branches: address word of the 16-byte descriptors
ROUTES = 0x8012E5E8         # routes[4]: 8 bytes each, the point count is the high half of the first word
WALK = 0x80143A88           # arr_80143A88[24]
BASE = 0x80354000           # the descriptors
PTS = 0x80360000            # point lists of the descriptors, 0x400 apart
ROUTE_LIST = 0x80380000     # the main point list
NEAREST_BEST = 0x80123DF8   # unk_80123DF8 (f32): the starting best distance
OUTS = 0x8011B5BC           # arr_8011B5BC[3180] (s32): a mapped block for outputs (the caller's frame words are not compared)


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def put8(w, addr, v):
    wa = addr & ~3
    sh = 24 - 8 * (addr & 3)
    w[wa] = (w.get(wa, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def put16(w, addr, v):
    wa = addr & ~3
    sh = 16 - 8 * (addr & 2)
    w[wa] = (w.get(wa, 0) & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


def put32(w, addr, v):
    w[addr] = v & 0xFFFFFFFF


def cp_node(w, k, v):
    put16(w, CP0 + 0x50 * k + 0x22, v)


def cp_first(w, k, p, v):
    put16(w, CP0 + 0x50 * k + 0x24 + 2 * p, v)


def cp_second(w, k, p, v):
    put16(w, CP0 + 0x50 * k + 0x2C + 2 * p, v)


def descriptor(w, j, typ, nxt, nxt_pos, prv, prv_pos, section, npts, points=0):
    a = BASE + 16 * j
    put8(w, a, typ)
    put8(w, a + 1, nxt)
    put16(w, a + 2, nxt_pos)
    put8(w, a + 4, prv)
    put16(w, a + 6, prv_pos)
    put8(w, a + 8, section)
    put16(w, a + 10, npts)
    w[a + 12] = points & 0xFFFFFFFF


def point(w, addr, x, y, z):
    put16(w, addr, x)
    put16(w, addr + 2, y)
    put16(w, addr + 4, z)


def thin(seeds, n, seed=1):
    """at most n of the seeds, an even random pick that keeps their order (the perturbation pass multiplies every seed by 24, so the enumerated
    boundaries of a spec are sampled rather than all carried)"""
    import random
    if len(seeds) <= n:
        return seeds
    keep = sorted(random.Random(seed).sample(range(len(seeds)), n))
    return [seeds[i] for i in keep]
