#!/usr/bin/env python3
"""gen_cases_race.py — oracle_hand cases for the docs/066 race hand ports.
Writes game/race/test/cases_race_<target>.txt. Inputs are real emulator
RDRAM dumps (${DUMPS}) and arguments taken from the state itself (every road
node of every track's graph); designed perturbations are marked. The ROM and
the C run on the same state and must agree byte for byte + return value."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from rdram import load, u8, s8, u16, s16, u32, s32, f32

DUMPS = os.environ.get("DUMPS", os.path.join(HERE, "..", "..", "..", "dumps"))
OUT_A, OUT_B = 0x807F0000, 0x807F0004       # out pointers: free RDRAM (zero in every base)
ROAD = 0x801407F0

TRACKS = [                                  # one in-race dump per track graph
    "m64ctl/rdram_race.bin",                # Track 1 (651 points, 10 nodes)
    "m64-content/track2_race.bin",
    "m64-content/track3_race.bin",
    "race/attract_full_3700.bin",           # Track 4 (attract demo)
    "m64-content/track5_race.bin",
    "m64-content/track6_race.bin",
]


BRANCH_STATES = ["race/branch_state_b8.bin", "race/branch_state_b6.bin"]   # car 0 on a branch road (docs/066 sec. 5)


def p(a, s, v):
    return "%08X:%d:%0*X" % (a, s, 2 * s, v & ((1 << (8 * s)) - 1))


def line(t, dump, args, pokes=(), note=""):
    if t.startswith("branch_"):           # out pointers pre-poisoned: a missing store is visible
        pokes = [p(OUT_A, 4, 0x5A5A5A5A), p(OUT_B, 4, 0xA5A5A5A5)] + list(pokes)
    s = "%s ${DUMPS}/%s" % (t, dump)
    if pokes:
        s += " poke=" + ",".join(pokes)
    s += " args=" + ",".join("%X" % (a & 0xFFFFFFFF) for a in args)
    return s + (" # " + note if note else "")


def branch():
    rm, mp = [], []
    for dump in TRACKS:
        d = load(os.path.join(DUMPS, dump))
        nodes, n = u32(d, ROAD + 0xC), u8(d, ROAD + 8)
        for k in range(n):
            pts = u16(d, nodes + 16 * k + 0xA)
            for pos in sorted({0, pts // 2, max(pts - 1, 0)}):
                for st in (0, 1):
                    rm.append(line("branch_remap", dump, [k, pos, OUT_A, OUT_B, st], note="node %d/%d pos %d stop %d" % (k, n, pos, st)))
                    mp.append(line("branch_map", dump, [k, pos, OUT_A, OUT_B, st, 0], note="node %d pos %d stop %d" % (k, pos, st)))
        # designed: visited list already holds the node at slot j < depth
        # (graph loop guard; the ROM unrolls the scan by 4, so depth 1..9)
        for depth in range(1, 10):
            for j in sorted({0, depth - 1, depth // 2}):
                pk = [p(0x80124F88 + 4 * i, 4, 0x7F) for i in range(depth)] + [p(0x80124F88 + 4 * j, 4, 0)]
                mp.append(line("branch_map", dump, [0, 0, OUT_A, OUT_B, 0, depth], pk, "loop guard depth %d hit %d" % (depth, j)))
            pk = [p(0x80124F88 + 4 * i, 4, 0x7F) for i in range(depth)]
            mp.append(line("branch_map", dump, [0, 0, OUT_A, OUT_B, 0, depth], pk, "depth %d no loop" % depth))
        # designed: node 0 rewritten as a self-rejoining branch (next == prev)
        r0 = nodes
        main = u16(d, ROAD)
        for nx, a, b, note in ((-1, 10, 40, "a<b"), (-1, main - 20, 15, "wrap a>=b, next -1"),
                               (-1, main - 2, main - 1, "a<b near end"), (1, 40, 10, "a>=b, next 1 -> 0"),
                               (1, 10, 40, "a<b, next node 1"), (-1, main - 5, main - 3, "wrap result >= len")):
            for pos in (0, 7):
                for st in (0, 1):
                    pk = [p(r0 + 1, 1, nx), p(r0 + 4, 1, nx), p(r0 + 2, 2, a), p(r0 + 6, 2, b), p(r0 + 0xA, 2, 9)]
                    mp.append(line("branch_map", dump, [0, pos, OUT_A, OUT_B, st, 0], pk, "node0 linear %s pos %d stop %d" % (note, pos, st)))
                    rm.append(line("branch_remap", dump, [0, pos, OUT_A, OUT_B, st], pk, "node0 linear %s pos %d stop %d" % (note, pos, st)))
        # designed: linear node 0 whose next node is typed (stop_typed ends there)
        r1 = nodes + 16
        for st in (0, 1):
            pk = [p(r0 + 1, 1, 1), p(r0 + 4, 1, 1), p(r0 + 2, 2, 10), p(r0 + 6, 2, 40), p(r0 + 0xA, 2, 9), p(r1, 1, 1),
                  p(r1 + 1, 1, 0xFF), p(r1 + 4, 1, 0xFF)]
            mp.append(line("branch_map", dump, [0, 3, OUT_A, OUT_B, st, 0], pk, "linear -> typed node 1, stop %d" % st))
        # designed: general branch fully controlled. node 0: next -1 at main
        # point A, prev node 1; node 1: prev -1 at main point B. Then the ROM
        # helpers give pa = A, a_len = pos, pb = B, b_len = 0, m = (-1, B),
        # a_tot = P0 - pos + P1 - Q; A/B pick each wrap branch.
        S = s16(d, 0x80151CE8 + s16(d, 0x80151CE8 + 2) * 0x50 + 0x2E)
        L = main

        def gen(A, B, P0=40, P1=30, Q=5, ty0=0, ty1=0, n1next=-1, n1prev=-1, B2=0):
            return [p(r0, 1, ty0), p(r0 + 1, 1, -1), p(r0 + 2, 2, A), p(r0 + 4, 1, 1), p(r0 + 6, 2, 0), p(r0 + 0xA, 2, P0),
                    p(r1, 1, ty1), p(r1 + 1, 1, n1next), p(r1 + 2, 2, B2), p(r1 + 4, 1, n1prev), p(r1 + 6, 2, B), p(r1 + 0xA, 2, P1),
                    p(r0 + 6, 2, Q)]
        G = [(100, 90, "pb<pa, short way back"), (L - 5, 5 + S, "pb<pa, wrap shorter"), (5 + S, L - 5, "pb>pa, wrap shorter"),
             (90, 100, "pb>pa, direct"), (50, 50, "pb==pa"), (S, L - 1, "start..end"), (L - 1, S, "end..start")]
        for A, B, note in G:
            for pos in (0, 6, 39):
                for st in (0, 1):
                    mp.append(line("branch_map", dump, [0, pos, OUT_A, OUT_B, st, 0], gen(A, B), "general %s pos %d stop %d" % (note, pos, st)))
                    rm.append(line("branch_remap", dump, [0, pos, OUT_A, OUT_B, st], gen(A, B), "general %s pos %d stop %d" % (note, pos, st)))
        # merge on typed node 1 (stop_typed): m = (1, Q), b_len = Q, pb = node 1
        # next_pos B2 — every wrap branch then changes the final interpolation
        for A, B2, note in G:
            for pos in (0, 6, 39):
                for Q in (5, 17):
                    pk = gen(A, 0, Q=Q, ty1=1, B2=B2)
                    mp.append(line("branch_map", dump, [0, pos, OUT_A, OUT_B, 1, 0], pk, "typed merge %s pos %d Q %d" % (note, pos, Q)))
                    rm.append(line("branch_remap", dump, [0, pos, OUT_A, OUT_B, 1], pk, "typed merge %s pos %d Q %d" % (note, pos, Q)))
        # boundary values: a == b, wrap result == main length, next node 0
        for pk, note in (([p(r0 + 1, 1, -1), p(r0 + 4, 1, -1), p(r0 + 2, 2, 30), p(r0 + 6, 2, 30), p(r0 + 0xA, 2, 9)], "a == b"),
                         ([p(r0 + 1, 1, -1), p(r0 + 4, 1, -1), p(r0 + 2, 2, main - 4), p(r0 + 6, 2, (S + 4) & 0xFFFF), p(r0 + 0xA, 2, 9)], "wrap"),
                         ([p(r0 + 1, 1, 0), p(r0 + 4, 1, 0), p(r0 + 2, 2, 10), p(r0 + 6, 2, 40), p(r0 + 0xA, 2, 9)], "next node 0 (self loop)")):
            for pos in range(0, 10):
                mp.append(line("branch_map", dump, [0, pos, OUT_A, OUT_B, 0, 0], pk, "linear %s pos %d" % (note, pos)))
        # helper failures: first 0x800D2DCC (typed node 0, untyped next), 0x800D2E94
        # (typed node 1 with untyped next), third call (typed self-loop node 1)
        mp.append(line("branch_map", dump, [0, 6, OUT_A, OUT_B, 0, 0], gen(100, 90, ty0=1) + [p(r0 + 1, 1, 2), p(nodes + 32, 1, 0)], "2DCC fails"))
        mp.append(line("branch_map", dump, [0, 6, OUT_A, OUT_B, 0, 0], gen(100, 90, ty1=1, n1next=0), "2E94 fails"))
        mp.append(line("branch_map", dump, [0, 6, OUT_A, OUT_B, 1, 0], gen(100, 90, ty1=1, n1next=1), "third call fails (self loop)"))
        mp.append(line("branch_map", dump, [0, 6, OUT_A, OUT_B, 1, 0], gen(100, 90, ty1=1), "stop at typed node 1"))
        # final divisor a_tot + a_len = -1 (Q chosen): signed div by -1
        mp.append(line("branch_map", dump, [0, 5, OUT_A, OUT_B, 0, 0], gen(50, 50, P0=10, P1=10, Q=21), "tot -1"))
        mp.append(line("branch_map", dump, [0, 5, OUT_A, OUT_B, 0, 0], gen(50, 60, P0=10, P1=10, Q=21), "tot -1, bl 10"))
        # designed: node 0 type set / cleared under stop_typed
        for ty in (0, 1, 3):
            rm.append(line("branch_remap", dump, [0, 5, OUT_A, OUT_B, 1], [p(r0, 1, ty)], "type %d stop 1" % ty))
            rm.append(line("branch_remap", dump, [0, 5, OUT_A, OUT_B, 0], [p(r0, 1, ty)], "type %d stop 0" % ty))
    # docs/066 sec. 5: emulator states with car 0 on a branch road (the capture
    # driver's autopilot drove the local player onto Track 1 branches 8 and 6;
    # the ROM's own distance update set rec+0xFA/0xFC), every node around it
    for dump in BRANCH_STATES:
        d = load(os.path.join(DUMPS, dump))
        br, node = s16(d, 0x80152818 + 0xFA), s16(d, 0x80152818 + 0xFC)
        cnt = u16(d, u32(d, ROAD + 0xC) + 16 * br + 0xA)
        for pos in sorted({0, max(node - 5, 0), node, min(node + 5, cnt - 1), cnt - 1}):
            for st in (0, 1):
                rm.append(line("branch_remap", dump, [br, pos, OUT_A, OUT_B, st], note="real branch state: branch %d pos %d (car at %d) stop %d" % (br, pos, node, st)))
                mp.append(line("branch_map", dump, [br, pos, OUT_A, OUT_B, st, 0], note="real branch state: branch %d pos %d stop %d" % (br, pos, st)))
    return {"branch_remap": rm, "branch_map": mp}


F_TICK, F_002, F_30 = 0x3C888889, 0x3CA3D70A, 0x3D088889
REPLAY_BASES = ["m64ctl/rdram_race.bin", "m64-content/track2_race.bin", "m64-content/battle7_race.bin", "m64ctl/fr_600.bin"]


def replay():
    """mode-2 replay reader 0x800E5D64. No capture plays a replay (mode 2 is
    never entered in any dump): the stream is built at 0x807F0000 (zero in
    every base) in the ROM's own layout; slot -> owner -> +0x28 -> stream."""
    out = []
    A, B, C, V, DATA = 0x807F0000, 0x807F0010, 0x807F0040, 0x807F0080, 0x807F0100
    def stream(pl, mode, rate, pos, count, data=(), extra=()):
        pk = [p(0x80114738, 1, 0), p(0x80152698 + 4 * pl, 4, A), p(A, 4, B), p(B + 0x28, 4, C), p(C, 4, V),
              p(V + 5, 1, mode), p(V + 0x34, 4, rate), p(V + 0x4C, 4, DATA), p(V + 0x50, 4, pos), p(V + 0x54, 4, count)]
        pk += [p(DATA + i, 1, b) for i, b in data]
        return pk + list(extra)
    CAR0, REC0 = 0x8014A250, 0x80152818
    for dump in REPLAY_BASES:
        for pl in (0, 1, 3):
            car = CAR0 + pl * 0x808
            rec = REC0 + pl * 0x3B8
            L = lambda pk, note: out.append(line("replay_step", dump, [pl, 0x807F0400], pk, "player %d: %s" % (pl, note)))
            L([p(0x80114738, 1, 1)], "playback disabled")
            L([p(0x80114738, 1, 0), p(0x80152698 + 4 * pl, 4, 0)], "no slot")
            L(stream(pl, 0, F_TICK, 0, 4), "stream mode 0")
            # playback: data planes count 4, pos 1: byte, steer, gas|brake
            for b0, st, gb in ((0x1B, 0x40, 0xF0), (0x07, 0x81, 0x0F), (0x00, 0x7F, 0x5A), (0xFF, 0x00, 0xFF), (0x12, 0xC0, 0x00)):
                data = [(1, b0), (5, st), (9, gb)]
                L(stream(pl, 1, F_TICK, 1, 4, data), "playback normal rate b0 %02X steer %02X gb %02X" % (b0, st, gb))
            L(stream(pl, 1, F_TICK, 4, 4), "playback end of stream")
            L(stream(pl, 0x7F, F_TICK, 4, 4), "playback mode 0x7F end")
            for t in (1, 2, 3, 7, 8, -2, -3, -8, 0x7FFFFFFE, -0x80000000):
                L(stream(pl, 1, F_002, 0, 4, [(0, 3)], [p(0x80143FF4, 4, t)]), "50 Hz stream, ticks %d" % t)
                L(stream(pl, 1, F_30, 0, 4, [(0, 3)], [p(0x80143FF4, 4, t)]), "30 Hz stream, ticks %d" % t)
            L(stream(pl, 1, F_30, 4, 4, extra=[p(0x80143FF4, 4, 2)]), "30 Hz stream at end, phase 2")
            # 0x80124494 holds 1/60 in every dump == the tick length, so the
            # "step twice" outcome needs a tick length that differs from it
            for t in (2, 7, -2, -3, 12):
                L(stream(pl, 1, F_TICK, 0, 4, [(0, 3)], [p(0x8002AFB8, 4, F_002), p(0x80143FF4, 4, t)]),
                  "tick len 0.02, stream 1/60 (== 0x80124494), ticks %d" % t)
            L(stream(pl, 1, 0x3F800000, 0, 4, [(0, 3)], [p(0x80143FF4, 4, 2)]), "other rate 1.0, phase 2")
            L(stream(pl, 1, F_TICK, 0, 4, [(0, 3)], [p(0x8002AFB8, 4, F_002), p(0x80143FF4, 4, 2)]), "tick len == 0.02 (rate 1/60)")
            L(stream(pl, 1, F_002, 0, 4, [(0, 3)], [p(0x8002AFB8, 4, F_002), p(0x80143FF4, 4, 2)]), "tick len == rate 0.02")
            L(stream(pl, 1, F_30, 0, 4, [(0, 3)], [p(0x8002AFB8, 4, F_30), p(0x80143FF4, 4, 2)]), "tick len == rate 1/30")
            # record
            def rc(steer, brake, gas, gear=2, fa=0, fb=1, locked=0, pos=1, count=4, note=""):
                ex = [p(car + 0x720, 4, steer), p(car + 0x728, 4, brake), p(car + 0x72C, 4, gas), p(car + 0x730, 1, gear),
                      p(car + 0x731, 1, fb), p(car + 0x732, 1, fa), p(rec + 0xEF, 1, locked)]
                L(stream(pl, 0xFF, F_TICK, pos, count, [(i, 0xA5) for i in range(12)], ex), "record " + note)
            rc(0x3F000000, 0x3F800000, 0x3E800000, note="steer 0.5 brake 1 gas 0.25")
            rc(0xBF000000, 0x00000000, 0x3F400000, gear=0xFF, fa=1, fb=0, note="steer -0.5 gear -1")
            rc(0x00000000, 0x3DCCCCCD, 0x3F7FFFFF, gear=5, fa=1, fb=1, note="steer 0")
            rc(0xBF800000, 0xBF800000, 0x40000000, note="brake -1 (f2u negative), gas 2")
            rc(0x3F800000, 0x4F800000, 0x4F000000, note="brake 2^32/15ish (f2u retry), gas 2^31")
            rc(0x7FC00000, 0x7FC00000, 0x7F800000, note="NaN steer/brake, inf gas")
            rc(0x3F000000, 0x4D3EBC20, 0x4D3EBC20, note="brake/gas 2e8 (*15 in [2^31,2^32): f2u retry succeeds)")
            rc(0x3F000000, 0x3F800000, 0xBF800000, note="gas -1 (f2u negative)")
            rc(0x3F000000, 0x3F800000, 0x7FC00000, note="gas NaN")
            rc(0xC2C80000, 0x3F800000, 0x3F800000, gear=0x80, fa=0xFF, fb=0x80, note="steer -100, odd flags")
            rc(0x3F000000, 0x3F800000, 0x3E800000, locked=1, note="locked car")
            rc(0x3F000000, 0x3F800000, 0x3E800000, pos=4, note="pos == count")
            rc(0x3F000000, 0x3F800000, 0x3E800000, pos=5, note="pos > count")
            rc(0x3F000000, 0x3F800000, 0x3E800000, pos=0xFFFFFFFF, count=0xFFFFFFFE, note="unsigned compare, pos > count")
    return {"replay_step": out}


import glob, struct

def route():
    """0x800D169C route progress: every in-race dump with a route (real
    record-0 positions), plus designed positions on/behind route points, the
    progress maximum, and the uninitialised best index (stale stack slot)."""
    out = []
    STALE = 0x8083FF00 - 0x800 - 0x68 + 0x60     # ROM sp+0x60 under oracle_hand
    dumps = TRACKS + ["m64-stunt/stunt2_t04.bin", "m64-stunt/obstacle1_t04.bin", "m64-content/battle7_race.bin",
                      "m64ctl/fr_600.bin", "m64-content/car_05_race.bin"]
    fbits = lambda v: struct.unpack(">I", struct.pack(">f", v))[0]
    for dump in dumps:
        d = load(os.path.join(DUMPS, dump))
        n, pts = u16(d, 0x801407F0), u32(d, 0x801407F4)
        L = lambda pk, note: out.append("route_progress ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        L([], "real state")
        L([p(0x8014AA14, 2, 0)], "progress 0")
        L([p(0x8014AA14, 2, 0x7FFF)], "progress max")
        L([p(0x8014AA14, 2, 0x8000)], "progress -32768")
        if pts >> 24 != 0x80 or n == 0:
            continue
        for k in sorted({0, 1, 2, 3, n // 2, n // 2 + 1, n - 2, n - 1}):
            x, y, z = (s16(d, pts + 6 * k + 2 * j) for j in range(3))
            for off, tag in ((0.0, "on"), (-3.0, "behind"), (3.0, "ahead")):
                if k + 1 < n:
                    nx, ny, nz = (s16(d, pts + 6 * (k + 1) + 2 * j) for j in range(3))
                    dv = (nx - x, ny - y, nz - z)
                else:
                    dv = (0, 0, 0)
                m = max(1.0, (dv[0] ** 2 + dv[1] ** 2 + dv[2] ** 2) ** 0.5)
                pos = [x + off * dv[0] / m, y + off * dv[1] / m, z + off * dv[2] / m]
                pk = [p(0x80152820 + 4 * j, 4, fbits(pos[j])) for j in range(3)] + [p(0x8014AA14, 2, 0)]
                L(pk, "rec0 %s point %d/%d" % (tag, k, n))
        # uninitialised index: no route points / nothing closer than 0x80124174
        for stale in (0, 1, 4, 5, -1, -2):
            L([p(0x801407F0, 2, 0), p(STALE, 4, stale), p(0x8014AA14, 2, 0xFFF0)], "no route points, stale index %d" % stale)
            L([p(0x80124174, 4, 0), p(STALE, 4, stale), p(0x8014AA14, 2, 0xFFF0)], "far distance 0, stale index %d" % stale)
    return {"route_progress": out}


def reset():
    """0x800E543C car reset/respawn caller on real in-race states (every
    track, battle, stunt, attract), every car index, both actions; designed:
    elimination rule, rec+0x359 states, mode 2, slot kind 6 and speed 44."""
    out = []
    CAR0, REC0 = 0x8014A250, 0x80152818
    dumps = TRACKS + ["m64-content/battle7_race.bin", "m64-content/battle3_race.bin", "m64-stunt/stunt2_t04.bin",
                      "m64-stunt/obstacle1_t04.bin", "m64ctl/fr_600.bin", "race/attract_full_5700.bin"]
    for dump in dumps:
        if not os.path.exists(os.path.join(DUMPS, dump)):
            continue
        d = load(os.path.join(DUMPS, dump))
        ncars = max(1, min(6, s8(d, 0x80152744)))
        L = lambda args, pk, note: out.append(line("car_reset", dump, args, pk, note))
        for i in range(ncars):
            car, rec, slot = CAR0 + i * 0x808, REC0 + i * 0x3B8, 0x80153E88 + i * 8
            for act in (0, 1, 2):
                L([act, i], [], "real state, action %d car %d" % (act, i))
            L([2, i], [p(0x80142760, 1, 1), p(rec + 0x359, 1, 0)], "elimination: car %d out" % i)
            L([2, i], [p(0x80142760, 1, 1), p(rec + 0x359, 1, 1)], "elimination, already out")
            L([1, i], [p(0x80142760, 1, 1), p(rec + 0x359, 1, 0)], "elimination on, action 1")
            L([0, i], [p(rec + 0x359, 1, 0xFF)], "rec+0x359 = -1")
            L([0, i], [p(0x8014A110, 4, 2), p(car + 0x7C6, 2, 0)], "mode 2, action 0, car+0x7C6 0")
            L([1, i], [p(0x8014A110, 4, 2), p(car + 0x7C6, 2, 1)], "mode 2, action 1, car+0x7C6 1")
            for sp in (43, 44, 45, -100):
                L([1, i], [p(slot + 7, 1, 6), p(car + 0x6BC, 4, sp)], "slot kind 6, speed %d" % sp)
            L([0, i], [p(slot + 7, 1, 6)], "slot kind 6, action 0")
        # o32: only the low halves count (sign-extended 16 bits)
        L([0x00010000, 0xFFFF0000], [], "action 0x10000 (=0), index 0xFFFF0000 (=0)")
        L([0x7FFF0001, 0x00010001], [], "action 0x7FFF0001 (=1), index 0x10001 (=1)")
        L([0xABCD0002, 0], [p(0x80142760, 1, 1), p(REC0 + 0x359, 1, 0)], "action 0xABCD0002 (=2), elimination")
    return {"car_reset": out}


def respawn():
    """0x800D3B28 respawn placement on every car of real states (6 tracks,
    battles = arena path, stunt, obstacle, attract = state 8), plus designed:
    elimination gate, first placement (+0x6C0 = 0), modes 0-6, arena relocate
    timing, speed clamp, finish-line limit (last lap), negative speed."""
    out = []
    CAR0, REC0 = 0x8014A250, 0x80152818
    dumps = TRACKS + ["m64-content/battle7_race.bin", "m64-content/battle3_race.bin", "m64-content/battle1_race.bin",
                      "m64-stunt/stunt2_t04.bin", "m64-stunt/obstacle1_t04.bin", "m64ctl/fr_600.bin",
                      "race/attract_full_5700.bin", "race/attract_full_2700.bin", "m64-content/car_05_race.bin"] + BRANCH_STATES
    fb = lambda v: struct.unpack(">I", struct.pack(">f", v))[0]
    for dump in dumps:
        if not os.path.exists(os.path.join(DUMPS, dump)):
            continue
        d = load(os.path.join(DUMPS, dump))
        ncars = max(1, min(6, s8(d, 0x80152744)))
        for i in range(ncars):
            car, rec = CAR0 + i * 0x808, REC0 + i * 0x3B8
            slot = s16(d, car + 0x7C6) if 0 <= s16(d, car + 0x7C6) < 8 else i
            sk = 0x80153E88 + slot * 8 + 7
            now = f32(d, car + 0x714)
            L = lambda pk, note: out.append(line("respawn_place", dump, [car], pk, "car %d: %s" % (i, note)))
            L([], "real state")
            L([p(0x80142760, 1, 1), p(car + 0x6CC, 1, 0)], "elimination, no reset request (returns)")
            L([p(0x80142760, 1, 1), p(car + 0x6CC, 1, 1)], "elimination, reset requested")
            L([p(car + 0x6C0, 4, 0)], "first placement")
            L([p(car + 0x6C0, 4, 0), p(0x801174B4, 4, 8)], "first placement, attract state")
            L([p(car + 0x6C0, 4, 0), p(car + 0x6D0, 2, 7)], "first placement, camera 7")
            L([p(car + 0x6C0, 4, fb(1.0)), p(car + 0x714, 4, fb(5.0))], "placed at 1.0, now 5.0")
            for m in range(7):
                L([p(0x8014A110, 4, m), p(car + 0x6C0, 4, fb(1.0))], "mode %d" % m)
                L([p(0x8014A110, 4, m), p(car + 0x6C0, 4, 0), p(car + 0x6D0, 2, 2)], "first placement, mode %d" % m)
            L([p(car + 0x6BC, 4, 0xFFFFFFFF)], "speed -1")
            L([p(0x801241A0, 4, fb(10.0))], "speed clamp 146 (limit 10)")
            L([p(0x80151CEC, 2, s16(d, car + 0x7E4)), p(0x80152734, 2, s8(d, car + 0x7E8) + 1)], "last lap: finish-line limit")
            L([p(0x80151CEC, 2, s16(d, car + 0x7E4)), p(0x80152734, 2, s8(d, car + 0x7E8) + 1), p(0x8014A110, 4, 4)], "last lap, mode 4")
            L([p(car + 0x7E4, 2, (s16(d, car + 0x7E2) + 1) & 0xFFFF)], "next cp = cp + 1")
            L([p(car + 0x7E4, 2, (s16(d, car + 0x7E2) - 1) & 0xFFFF)], "next cp = cp - 1")
            L([p(rec + 0x309, 1, 1)], "rec+0x309 set (scale)")
            # arena (slot kind 6) on any state
            L([p(sk, 1, 6)], "slot kind 6 (arena path)")
            L([p(sk, 1, 6), p(0x801407B0, 1, 1), p(car + 0x6CD, 1, 0), p(0x80117360 + slot * 4, 4, fb(now - 5.0))], "arena relocate (2 s passed)")
            L([p(sk, 1, 6), p(0x801407B0, 1, 1), p(car + 0x6CD, 1, 0), p(0x80117360 + slot * 4, 4, fb(now - 1.0))], "arena, 1 s passed")
            L([p(sk, 1, 6), p(0x801407B0, 1, 1), p(car + 0x6CD, 1, 1)], "arena, +0x6CD set")
            L([p(sk, 1, 6), p(0x80117360 + slot * 4, 4, fb(now + 5.0))], "arena, last hit in the future")
            L([p(sk, 1, 6), p(0x801407B0, 1, 1), p(0x80142760, 1, 1), p(car + 0x6CC, 1, 1), p(car + 0x6CD, 1, 0),
               p(0x80117360 + slot * 4, 4, fb(now - 5.0))], "arena, elimination on (no relocate)")
            L([p(sk, 1, 6), p(0x8014A110, 4, 2)], "arena, mode 2")
            L([p(sk, 1, 6), p(0x801407B0, 1, 1)], "arena on")
            L([p(sk, 1, 6), p(car + 0x6C0, 4, 0)], "arena first placement")
            L([p(sk, 1, 0)], "slot kind 0")
    return {"respawn_place": out}


def frame():
    """0x800EC0DC / 0x800FA9B4 per-frame race update on real states of every
    mode (tracks, battles = mode 6 with the overlay resident, stunt = 4,
    obstacle, attract), plus designed: mode-2 extra local players, every
    rec+0xED state per car, sfx on/off, car+0x7CC == 2, replay sign, marker
    index, slot kinds, HUD flag."""
    pl, up = [], []
    CAR0, REC0 = 0x8014A250, 0x80152818
    dumps = TRACKS + ["m64-content/battle7_race.bin", "m64-content/battle3_race.bin", "m64-stunt/stunt2_t04.bin",
                      "m64-stunt/obstacle1_t04.bin", "m64ctl/fr_600.bin", "race/attract_full_5700.bin", "m64-content/car_05_race.bin"] + BRANCH_STATES
    A, B, C, V = 0x807F0000, 0x807F0010, 0x807F0040, 0x807F0080
    for dump in dumps:
        if not os.path.exists(os.path.join(DUMPS, dump)):
            continue
        d = load(os.path.join(DUMPS, dump))
        mode = s32(d, 0x8014A110)
        P = lambda pk, note: pl.append("frame_players ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        U = lambda pk, note: up.append("frame_update ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        P([], "real state")
        for nh in (1, 2, 3, 4):
            P([p(0x8014A110, 4, 2), p(0x8014A108, 2, nh)], "mode 2, %d local players" % nh)
        P([p(0x8014A110, 4, 0), p(0x8014A108, 2, 3)], "mode 0, 3 local players")
        U([], "real state (mode %d)" % mode)
        for m in (0, 1, 2, 3, 4, 5):
            if m != mode:
                U([p(0x8014A110, 4, m)], "mode %d" % m)
        U([p(0x80114650, 1, 1)], "HUD flag set")
        U([p(0x80114650, 1, 0)], "HUD flag clear")
        ncars = max(1, min(6, s8(d, 0x80152744)))
        for i in range(ncars):
            car, rec = CAR0 + i * 0x808, REC0 + i * 0x3B8
            for ed in (0xFF, 1, 0):
                for sfx in (0, 1):
                    U([p(rec + 0xED, 1, ed), p(0x8010FFC0, 1, sfx)], "car %d rec+0xED %d sfx %d" % (i, ed if ed < 128 else ed - 256, sfx))
            U([p(rec + 0xED, 1, 0xFF), p(car + 0x7CC, 1, 2), p(0x8010FFC0, 1, 1)], "car %d re-placed, +0x7CC 2, sfx" % i)
            U([p(rec + 0xED, 1, 0xFF), p(car + 0x7CC, 1, 2), p(0x8010FFC0, 1, 1), p(0x8014A110, 4, 2),
               p(0x80152698 + 4 * i, 4, 0)], "car %d re-placed, mode 2, no replay" % i)
            for sign in (1, 0xFF):
                U([p(rec + 0xED, 1, 0xFF), p(car + 0x7CC, 1, 2), p(0x8010FFC0, 1, 1), p(0x8014A110, 4, 2), p(car + 0x7C6, 2, i),
                   p(0x80152698 + 4 * i, 4, A), p(A, 4, B), p(B + 0x28, 4, C), p(C, 4, V), p(V + 5, 1, sign)],
                  "car %d re-placed, mode 2, replay mode %d" % (i, 1 if sign == 1 else -1))
            U([p(rec + 0xED, 1, 0xFF), p(0x8014A110, 4, 4)], "car %d re-placed, mode 4" % i)
            for mk in (0xFF, 0, 2):
                U([p(rec + 0xED, 1, 0xFF), p(rec + 0x35C, 1, mk)], "car %d re-placed, marker %d" % (i, mk if mk < 128 else -1))
                U([p(rec + 0xED, 1, 1), p(rec + 0x35C, 1, mk)], "car %d placed flag 1, marker %d" % (i, mk if mk < 128 else -1))
            U([p(rec + 0xED, 1, 0xFF), p(0x801174B4, 4, 0x400000), p(car + 0x7C6, 2, 0), p(0x8014A108, 2, 1)], "car %d re-placed, human slot" % i)
            U([p(rec + 0xED, 1, 0xFF), p(0x801174B4, 4, 0x400008)], "car %d re-placed, attract bit" % i)
            # mutation discriminators (docs/066 sec. 7)
            U([p(rec + 0xED, 1, 0xFF), p(0x801174B4, 4, 0x400001), p(car + 0x7C6, 2, 0), p(0x8014A108, 2, 1)], "car %d re-placed, state bit 0" % i)
            U([p(rec + 0xED, 1, 0xFF), p(0x801174B4, 4, 0x400000), p(car + 0x7C6, 2, 1), p(0x8014A108, 2, 2)], "car %d re-placed, human slot 1" % i)
            U([p(rec + 0xED, 1, 0xFF), p(rec + 0x35C, 1, 2), p(rec + 0x35D, 1, 1), p(rec + 0x35E, 1, 3)] +
              [p(0x80150B70 + 2 * 0x98 + 0x24 + 4 * k, 4, 0x41200000 + k) for k in range(3)], "car %d re-placed, marker 2 poisoned, view 1/3" % i)
            U([p(rec + 0xED, 1, 1), p(rec + 0x35C, 1, 1), p(rec + 0x35D, 1, 1), p(rec + 0x35E, 1, 3), p(car + 0x7C6, 2, 1),
               p(0x801392D8 + 4, 4, 0xFFFFFFFF)], "car %d placed flag, slot 1 flags all bits, view 1/3" % i)
            U([p(rec + 0xED, 1, 0xFF), p(car + 0x7CC, 1, 2), p(0x8010FFC0, 1, 1), p(0x8014A110, 4, 2), p(car + 0x7C6, 2, i),
               p(0x80152698 + 4 * i, 4, A), p(A, 4, B), p(B + 0x28, 4, C), p(C, 4, V), p(V + 5, 1, 0)], "car %d re-placed, mode 2, replay mode byte 0" % i)
            for k in (0, 6, 1):
                U([p(0x80153E88 + 8 * i + 7, 1, k), p(car + 0x7C6, 2, i)], "slot %d kind %d" % (i, k))
                U([p(0x80153E88 + 8 * i + 7, 1, k), p(car + 0x7C6, 2, i), p(0x8014A110, 4, 2)], "slot %d kind %d, mode 2" % (i, k))
    return {"frame_players": pl, "frame_update": up}


def _lcg(x):
    return (x * 0x41C64E6D + 0x3039) & 0xFFFFFFFF


def _choice_seed(want):
    """a seed whose second LCG draw gives camera choice `want` (0..10),
    away from the float boundaries."""
    for seed in range(1, 1 << 22):
        r2 = _lcg(_lcg(seed))
        v = ((r2 >> 16) & 0x7FFF) * 11 / 32768.0
        if int(v) == want and 0.05 < v - int(v) < 0.95:
            return seed
    raise SystemExit("no seed")


def player():
    """0x800EB90C per-viewport player update: real states (attract = camera
    director, race = pad camera), plus designed: every camera choice (LCG
    seed), hold-time/clock conditions, time-since gate, mode 4 lock, pad
    lock/press/wrap, handle state, two viewports, wheel contact counts,
    mode-2 viewed-car cycle, model object update gates."""
    out = []
    CAR0, REC0 = 0x8014A250, 0x80152818
    fb = lambda v: struct.unpack(">I", struct.pack(">f", v))[0]
    attract = ["race/attract_full_3700.bin", "race/attract_full_1700.bin", "m64ctl/fr_600.bin", "race/attract_full_5700.bin"]
    racing = ["m64ctl/rdram_race.bin", "m64-content/track2_race.bin", "m64-content/track5_race.bin", "m64-stunt/stunt2_t04.bin",
              "m64-content/battle7_race.bin", "m64-content/car_05_race.bin", "m64-stunt/obstacle1_t04.bin"]
    seeds = {c: _choice_seed(c) for c in range(11)}
    for dump in attract + racing:
        d = load(os.path.join(DUMPS, dump))
        L = lambda pk, note: out.append("player_update ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        c = u8(d, 0x80150B70 + 0x94)
        car, rec = CAR0 + c * 0x808, REC0 + c * 0x3B8
        s = max(0, s8(d, rec + 0x35C))
        clock = f32(d, 0x801543CC)
        L([], "real state")
        # attract camera director (state bit 8)
        due = [p(0x801174B4, 4, 8), p(0x801106A4 + 4 * s, 4, fb(clock - 5.0)), p(0x801106B4 + 4 * s, 4, fb(1.0)),
               p(0x8002EB9C, 4, (u32(d, 0x8002EB64) + 600) & 0xFFFFFFFF)]
        for ch, seed in seeds.items():
            for m in (0, 2, 3):
                L(due + [p(0x8011735C, 4, seed), p(rec + 0x35D, 1, m)], "attract: due, choice %d, mode %d" % (ch, m))
        L(due + [p(rec + 0x35D, 1, 4)], "attract: due, mode 4 (locked)")
        L(due + [p(0x8002EB9C, 4, u32(d, 0x8002EB64))], "attract: due, time-since 0 (<= 3 s)")
        L(due + [p(0x8002EB9C, 4, (u32(d, 0x8002EB64) + 180) & 0xFFFFFFFF)], "attract: due, time-since exactly 3 s")
        L(due + [p(0x801106B4 + 4 * s, 4, fb(10.0))], "attract: hold not over")
        L(due + [p(0x801106B4 + 4 * s, 4, fb(5.0))], "attract: hold == elapsed")
        L(due + [p(0x801106B4 + 4 * s, 4, fb(10.0)), p(0x801106A4 + 4 * s, 4, fb(clock + 1.0))], "attract: clock went back")
        L(due + [p(0x801106B4 + 4 * s, 4, fb(10.0)), p(0x801106A4 + 4 * s, 4, fb(clock + 1.0)), p(rec + 0x35D, 1, 4)],
          "attract: clock went back, mode 4")
        L(due + [p(rec + 0x35C, 1, 2), p(0x801106A4 + 8, 4, fb(clock - 5.0)), p(0x801106B4 + 8, 4, fb(1.0)),
                 p(0x8011735C, 4, seeds[1])], "attract: view index 2, choice 1")
        # pad camera (state without bit 8)
        if u32(d, 0x8014A118 + 0x48) >> 24 != 0x80:
            continue                     # attract dumps: no input handle (pad path dereferences it)
        ctrl = u8(d, 0x8014A118)
        pad = [p(0x801174B4, 4, 0x400000), p(0x80110680 + ctrl, 1, 0), p(0x8014A118 + 0x34, 4, 0x10), p(0x8014A118 + 4, 4, 0x10)]
        for m in (0, 1, 2, 3, 4, 5, 10, 0xFF):
            L(pad + [p(rec + 0x35D, 1, m)], "pad: press, mode %d" % (m if m < 128 else -1))
        L(pad + [p(0x8014A118 + 4, 4, 0x20)], "pad: no matching press")
        L(pad + [p(0x80110680 + ctrl, 1, 1)], "pad: controller lock")
        L(pad + [p(0x80110680 + ctrl, 1, 0x80), p(rec + 0x35D, 1, 4)], "pad: controller lock, mode 4")
        L(pad + [p(rec + 0x35D, 1, 4), p(0x8014A118 + 4, 4, 0)], "pad: mode 4, no press")
        h0 = u32(d, u32(d, 0x8014A118 + 0x48))
        for hv in (0, 1):
            for m in (0, 1, 2):
                L(pad + [p(h0 + 0x2C, 4, hv), p(rec + 0x35D, 1, m)], "pad: handle state %d, mode %d -> %d" % (hv, m, m + 1))
        L(pad + [p(rec + 0x35D, 1, 1), p(rec + 0x35C, 1, 1)], "pad: mode 1 -> 2, view index 1")
        L(pad + [p(rec + 0x35D, 1, 0), p(rec + 0x35C, 1, 2)], "pad: mode 0 -> 1, view index 2")
        # two viewports (second one on car 1, input struct 1)
        L(pad + [p(0x80151AD0, 2, 2), p(0x80150B70 + 0x98 + 0x94, 1, 1), p(0x8014A118 + 0x4C + 0x48, 4, u32(d, 0x8014A118 + 0x48)),
                 p(0x8014A118 + 0x4C + 0x34, 4, 1), p(0x8014A118 + 0x4C + 4, 4, 1), p(REC0 + 0x3B8 + 0x35D, 1, 1),
                 p(REC0 + 0x3B8 + 0x35C, 1, 1)], "two viewports, both pressed")
        L([p(0x80151AD0, 2, 0)], "no viewports")
        # wheel contacts
        for n in range(5):
            pk = [p(car + 0x5EC + 4 * w, 4, fb(1.0 if w < n else 9.0)) for w in range(4)]
            pk += [p(car + 0x5CC + 4 * w, 4, fb(0.5 + w)) for w in range(4)]
            L(pk, "%d wheels in contact" % n)
        L([p(car + 0x5EC + 4 * w, 4, fb(4.0)) for w in range(4)], "wheel heights exactly 4.0")
        L([p(car + 0x5EC + 4 * w, 4, fb(3.0)) for w in range(4)] + [p(rec + 0x35C, 1, 3)], "4 wheels, view index 3")
        # mode-2 viewed-car cycle
        cyc = [p(0x8014A110, 4, 2), p(0x8015697C, 4, 2), p(0x8015699C, 4, 4)]
        L(cyc, "mode 2: viewed-car cycle (next active)")
        L(cyc + [p(0x80150C04, 1, 5)], "mode 2: cycle wraps from car 5")
        L(cyc + [p(CAR0 + 0x808 + 0x7C8, 2, 0), p(CAR0 + 2 * 0x808 + 0x7C8, 2, 0), p(0x80150C04, 1, 0),
                 p(REC0 + 0x3B8 + 0x35C, 1, 0xFF), p(REC0 + 2 * 0x3B8 + 0x35C, 1, 0)], "mode 2: skip inactive, stop at index >= 0")
        L(cyc + [p(CAR0 + 0x808 + 0x7C8, 2, 0), p(0x80150C04, 1, 0), p(REC0 + 0x3B8 + 0x35C, 1, 0xFF)], "mode 2: skip one inactive")
        L(cyc + [p(0x801543CA, 2, 2), p(0x80150C04, 1, 1)], "mode 2: car count 2, wrap")
        L([p(0x8014A110, 4, 2), p(0x8015697C, 4, 0)], "mode 2, flag A clear")
        L([p(0x8014A110, 4, 2), p(0x8015697C, 4, 2), p(0x8015699C, 4, 0)], "mode 2, flag B clear")
        L([p(0x8015697C, 4, 2), p(0x8015699C, 4, 4), p(0x8014A110, 4, 0)], "flags set, mode 0")
        # model object update gates
        for i in range(2):
            ci, ri = CAR0 + i * 0x808, REC0 + i * 0x3B8
            L([p(ci + 0x7C8, 2, 0)], "car %d inactive" % i)
            L([p(ri + 0xF4, 4, 0xFFFFFFFF)], "car %d no model" % i)
            L([p(ci + 0x7CC, 1, 2)], "car %d +0x7CC == 2" % i)
            L([p(ci + 0x7DF, 1, 1)], "car %d hidden" % i)
            L([p(ri + 0xF4, 4, 0x00010000 | (u32(d, ri + 0xF4) & 0xFFFF))], "car %d model index high half set (s16 used)" % i)
        # mutation discriminators (docs/066 sec. 8): values that differ from
        # what the function writes, so a missing / misplaced store is visible
        for i in range(2):
            ri = REC0 + i * 0x3B8
            m_ = s32(d, ri + 0xF4)
            if 0 <= m_ < 0x400:
                obj = u32(d, 0x8012E700 + (m_ & 0xFFFF) * 0x44 + 8)
                if obj >> 24 == 0x80:
                    L([p(obj + 0x24 + 4 * k, 4, 0x5A5A5A5A) for k in range(3)], "car %d object position poisoned" % i)
                    L([p(ri + 8 + 4 * k, 4, fb(100.0 * (k + 1))) for k in range(3)], "car %d moved (object follows)" % i)
        C6, R6 = CAR0 + 6 * 0x808, REC0 + 6 * 0x3B8
        L([p(C6 + 0x7C8, 2, 1), p(R6 + 0xF4, 4, s32(d, REC0 + 0xF4) & 0xFFFFFFFF), p(C6 + 0x7CC, 1, 0), p(C6 + 0x7DF, 1, 0)],
          "memory past car 5 looks active (loop bound 6)")
        L([p(0x8014A110, 4, 2), p(0x8015697C, 4, 2), p(0x8015699C, 4, 4), p(0x80150C04, 1, 0), p(CAR0 + 0x808 + 0x7C8, 2, 0x0100),
           p(CAR0 + 0x808 + 0x7CA, 2, 0), p(REC0 + 0x3B8 + 0x35C, 1, 0xFF)], "mode 2: next car active as 0x0100 (s16 at +0x7C8)")
        # exact boundaries: hold == elapsed (16 - 11 == 5), time-since == 3.0 (192 * 2^-6)
        L([p(0x801174B4, 4, 8), p(0x801543CC, 4, fb(16.0)), p(0x801106A4 + 4 * s, 4, fb(11.0)), p(0x801106B4 + 4 * s, 4, fb(5.0)),
           p(0x8002EB9C, 4, (u32(d, 0x8002EB64) + 600) & 0xFFFFFFFF), p(0x8011735C, 4, seeds[0]), p(rec + 0x35D, 1, 2)], "attract: hold exactly == elapsed")
        L([p(0x801174B4, 4, 8), p(0x801543CC, 4, fb(16.0)), p(0x801106A4 + 4 * s, 4, fb(10.0)), p(0x801106B4 + 4 * s, 4, fb(5.0)),
           p(0x8002AFB8, 4, fb(0.015625)), p(0x8002EB9C, 4, (u32(d, 0x8002EB64) + 192) & 0xFFFFFFFF), p(0x8011735C, 4, seeds[0]),
           p(rec + 0x35D, 1, 2)], "attract: time-since exactly 3.0")
        if u32(d, 0x8014A118 + 0x48) >> 24 == 0x80:
            pad = [p(0x801174B4, 4, 0x400000), p(0x8014A118 + 0x34, 4, 0x10), p(0x8014A118 + 4, 4, 0x10)]
            h0 = u32(d, u32(d, 0x8014A118 + 0x48))
            L(pad + [p(0x8014A118, 1, 1), p(0x80110681, 1, 1), p(0x8011067F, 1, 0), p(0x80110680, 1, 0)], "pad: controller 1 locked (0x80110680[1])")
            for sidx in (0, 1):
                L(pad + [p(h0 + 0x2C, 4, 0), p(rec + 0x35D, 1, 0), p(rec + 0x35C, 1, sidx)] + [p(0x801526A8 + 12 * sidx + 4 * k, 4, 0x5A5A5A5A) for k in range(3)],
                  "pad: mode 0 -> 1, vector %d poisoned" % sidx)
                L(pad + [p(h0 + 0x2C, 4, 0), p(rec + 0x35D, 1, 1), p(rec + 0x35C, 1, sidx)] + [p(0x80150B70 + 0x98 * sidx + 0x84 + 4 * k, 4, 0x5A5A5A5A) for k in range(3)],
                  "pad: mode 1 -> 2, viewport %d position poisoned" % sidx)
    return {"player_update": out}


def init():
    """0x800EC2F8 race/car init on real states (every mode: race, attract,
    pre-GO grid, battle, stunt, obstacle, car select), plus designed: slot
    owner kinds 0..8, present flag, pad kinds 1/2, slot count 0..6, local
    player counts, attract bit, route length 1 (inlined next-checkpoint
    wrap), body indices, input flags +0x42, the preserved +0x718 field."""
    out = []
    S0, CAR0 = 0x80153E88, 0x8014A250
    fb = lambda v: struct.unpack(">I", struct.pack(">f", v))[0]
    dumps = ["m64ctl/rdram_race.bin", "race/attract_full_3700.bin", "m64-content/car_05_race.bin", "m64-content/battle7_race.bin",
             "m64-stunt/stunt2_t04.bin", "m64ctl/fr_600.bin", "m64-content/car_05_select.bin", "m64-content/track3_race.bin",
             "m64-stunt/obstacle1_t04.bin", "race/attract_full_5700.bin"]
    for dump in dumps:
        d = load(os.path.join(DUMPS, dump))
        L = lambda pk, note: out.append("race_init ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        L([], "real state")
        for n in range(0, 7):
            L([p(0x801543CA, 2, n)], "slot count %d" % n)
        for k in (0, 1, 5, 6, 7, 8, 0xFF):
            for i in (0, 1):
                L([p(S0 + 8 * i + 7, 1, k), p(S0 + 8 * i + 6, 1, 0xB0)], "slot %d kind %d present" % (i, k))
            L([p(S0 + 7, 1, k), p(S0 + 6, 1, 0x30)], "slot 0 kind %d absent" % k)
        for pk_, note in ((1, "pad kind 1"), (2, "pad kind 2"), (3, "pad kind 3"), (0xFF, "pad kind -1")):
            L([p(S0 + 7, 1, 6), p(S0 + 6, 1, 0x80), p(0x80146180, 1, pk_)], "human slot 0, " + note)
            L([p(S0 + 8 + 7, 1, 7), p(S0 + 8 + 6, 1, 0x80), p(0x80146181, 1, pk_)], "remote slot 1, " + note)
        for nh in (0, 1, 2, 3):
            L([p(0x8014A108, 2, nh), p(S0 + 7, 1, 0)], "local players %d (grid offset)" % nh)
            L([p(0x80153FD2, 2, nh)], "0x80153FD2 = %d (schedule row)" % nh)
        L([p(0x801174B4, 4, 8)], "attract bit")
        L([p(0x801174B4, 4, 0x400000)], "no attract bit")
        L([p(0x80151CE8 + 8, 2, 1), p(0x80151CE8 + 2, 2, 3)], "route count 1 -> next cp = first (3)")
        L([p(0x80151CE8 + 8, 2, 2), p(0x80151CE8 + 2, 2, 0)], "route count 2")
        for body in (0, 3, 12, 15):
            L([p(S0 + 1, 1, body), p(S0 + 7, 1, 0), p(S0 + 6, 1, 0x80)], "drone slot 0 body %d" % body)
            L([p(S0 + 1, 1, body), p(S0 + 7, 1, 6), p(S0 + 6, 1, 0x80)], "human slot 0 body %d" % body)
            L([p(S0 + 1, 1, body), p(S0 + 7, 1, 3), p(S0 + 6, 1, 0x80)], "kind 3 slot 0 body %d (bounds box row 0: car+8 not set)" % body)
        for fl in (0, 1, 2, 3, 0xFF):
            L([p(S0 + 7, 1, 6), p(S0 + 6, 1, 0x80), p(0x8014A118 + 0x42, 1, fl)], "human input flags %02X" % fl)
        L([p(CAR0 + 0x718, 4, fb(12.5)), p(CAR0 + 0x808 + 0x718, 4, 0x7FC00000)], "preserved +0x718 values")
        L([p(0x80152744, 1, 3)], "stale active count 3")
        # bounds rows: front < rear, front == rear, NaN
        b0 = 0x8011F844          # car+8 stays 0 on this path: row 0
        for fr, re_, note in ((1.0, 2.0, "front < rear"), (2.0, 2.0, "front == rear"), (3.0, 1.0, "front > rear")):
            L([p(S0 + 1, 1, 3), p(S0 + 7, 1, 3), p(S0 + 6, 1, 0x80), p(b0, 4, fb(fr)), p(b0 + 4, 4, fb(re_))], "bounds " + note)
    return {"race_init": out}


def stunt():
    """0x800C2BE0 mode-4 stunt frame update on real stunt states, plus
    designed: landing timer, crash gate, wheel contact patterns (u16 != 8),
    angular rate signs vs flip flags, spin/air-time/two-wheel detector
    states with chosen timers, landing bookkeeping, two local players."""
    out = []
    P0, C0, H0, S0 = 0x801569B8, 0x80152818, 0x8014A250, 0x80152038
    fb = lambda v: struct.unpack(">I", struct.pack(">f", v))[0]
    dumps = ["m64-stunt/stunt1_t02.bin", "m64-stunt/stunt2_t04.bin", "m64-stunt/stunt3_t08.bin", "m64-stunt/stunt4rice_t06.bin"]
    W = lambda pat: [p(H0 + 0x61C + 2 * w, 2, 8 if (pat >> w) & 1 == 0 else 1) for w in range(4)]   # bit set = wheel down
    R = lambda x, y, z: [p(C0 + 0x368, 4, fb(x)), p(C0 + 0x36C, 4, fb(y)), p(C0 + 0x370, 4, fb(z))]
    for dump in dumps:
        d = load(os.path.join(DUMPS, dump))
        clock = f32(d, 0x801543CC)
        L = lambda pk, note: out.append("stunt_frame ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        L([], "real state")
        base = [p(P0, 4, 0)]
        for pat in range(16):
            L(base + W(pat), "flags 0, wheels %X" % pat)
        # landing timer
        for t, fl in ((2.6, 0), (2.69 - 0.03333, 0), (2.68, 0), (0.0, 0), (1.0, 0x10)):
            L([p(0x8013FECB, 1, 1), p(0x8016139C, 4, fb(t)), p(P0, 4, fl)], "landing timer %.4f flags %X" % (t, fl))
        L([p(0x8013FECB, 1, 1), p(0x8016139C, 4, fb(2.69)), p(P0, 4, 0)], "landing timer exactly 2.69")
        # crash gate
        for fl in (0x15000000, 0x00800000, 0x40000000, 0x00100000, 0x1):
            L([p(P0, 4, fl), p(C0 + 0x358, 1, 1)], "flags %08X, rec+0x358 set" % fl)
            L([p(P0, 4, fl), p(H0 + 0x6C4, 2, 3)], "flags %08X, car+0x6C4 = 3" % fl)
            L([p(P0, 4, fl)], "flags %08X, no crash" % fl)
        # air time accumulation
        L([p(P0, 4, 0x10), p(H0 + 0x3F8, 2, 1), p(S0 + 0x60, 4, fb(1.5))], "air flags, car+0x3F8 set")
        L([p(P0, 4, 0x10), p(H0 + 0x3F8, 2, 0)], "air flags, car+0x3F8 clear")
        # rate flips
        for fl, rates, note in ((0x01000000, (-1.0, 0.0, 0.0), "x pos->neg"), (0x02000000, (1.0, 0.0, 0.0), "x neg->pos"),
                                (0x02000000, (-1.0, 0.0, 0.0), "x stays neg"), (0x04000000, (0.0, -1.0, 0.0), "y pos->neg"),
                                (0x08000000, (0.0, 0.0, 0.0), "y neg->0"), (0x08000000, (0.0, -2.0, 0.0), "y stays neg"),
                                (0x10000000, (0.0, 0.0, -1.0), "z pos->neg"), (0x20000000, (0.0, 0.0, 3.0), "z neg->pos"),
                                (0x20000000, (0.0, 0.0, -3.0), "z stays neg"), (0x01000000, (1.0, 1.0, 1.0), "x pos stays"),
                                (0x15000000, (-1.0, -1.0, -1.0), "all pos->neg"), (0x2A000000, (1.0, 1.0, 1.0), "all neg->pos")):
            L([p(P0, 4, fl)] + R(*rates) + W(0), "flip %s" % note)
            L([p(P0, 4, fl)] + R(*rates) + W(15), "flip %s, wheels down" % note)
        # spin detector (flag 0x80)
        for wheels, acc, rates, note in ((0, (0.3, 0.3, 0.3), (1.0, 1.0, 1.0), "air, accumulate to 3.3"),
                                         (0, (0.1, 0.1, 0.1), (0.1, 0.1, 0.1), "air, small"),
                                         (0, (2.0, 0.0, 0.0), (0.5, 0.0, 0.0), "one axis"),
                                         (0, (1.0, 1.0, 0.0), (0.6, 0.6, 0.0), "two axes 3.2"),
                                         (0, (0.4713, 1.6, 1.0), (0.0, 0.0, 0.0), "boundary axis"),
                                         (15, (2.0, 2.0, 2.0), (0.0, 0.0, 0.0), "landed (>= 3 wheels)"),
                                         (1, (2.0, 2.0, 0.0), (5.0, 5.0, 5.0), "1 wheel: no accumulation"),
                                         (0, (-2.0, -2.0, -2.0), (-0.1, 0.1, 0.0), "negative accumulators")):
            pk = [p(P0, 4, 0x80), p(P0 + 0x28, 4, fb(acc[0])), p(P0 + 0x2C, 4, fb(acc[1])), p(P0 + 0x30, 4, fb(acc[2]))] + R(*rates) + W(wheels)
            L(pk, "spin %s" % note)
        L([p(P0, 4, 0)] + R(0.5, -0.5, 0.25) + W(0), "spin start (airborne)")
        L([p(P0, 4, 0)] + R(0.5, -0.5, 0.25) + W(0) + [p(C0 + 0x358, 1, 0)], "spin start, rec+0x358 0")
        # air-time detector (flag 0x100)
        for wheels, t34, e8, note in ((1, clock - 7.5, 0, "landed after 7.5 s"), (1, clock - 4.0, 0, "landed after 4 s"),
                                      (0, clock - 9.0, 0x100000, "rec+0xE8 bit, 9 s"), (0, clock - 9.0, 0, "still in air"),
                                      (2, clock - 6.0, 0, "landed after 6.0 s"), (1, clock - 5.0, 0, "landed after exactly 5 s")):
            L([p(P0, 4, 0x100), p(P0 + 0x34, 4, fb(t34)), p(C0 + 0xE8, 4, e8)] + W(wheels), "air time: %s" % note)
        L([p(P0, 4, 0)] + W(0), "air time start")
        # two-wheel detector (flag 1)
        for wheels, t3c, note in ((15, clock - 1.0, "back on 4 after 1 s"), (1, clock - 0.6, "down to 1 after 0.6 s"),
                                  (3, clock - 0.5, "still 2"), (15, clock - 0.2, "short (0.2 s)"), (15, clock - 0.25, "exactly 0.25 s"),
                                  (7, clock - 0.4, "3 wheels after 0.4 s")):
            L([p(P0, 4, 1), p(P0 + 0x3C, 4, fb(t3c))] + W(wheels), "two wheels: %s" % note)
        for wheels, note in ((5, "left pair"), (10, "right pair"), (3, "front pair"), (12, "rear pair"), (9, "diagonal")):
            L([p(P0, 4, 0)] + W(wheels), "two-wheel start, %s" % note)
        # landing bookkeeping
        for cnt in (0, 2):
            for t54 in (-1.0, 3.0):
                for t38 in (-1.0, clock - 2.0, clock - 0.5):
                    L([p(P0, 4, 0), p(S0 + 0x18, 4, cnt), p(P0 + 0x54, 4, fb(t54)), p(P0 + 0x38, 4, fb(t38)), p(S0 + 0x60, 4, fb(2.0))] + W(15),
                      "landed, score count %d, t54 %.1f, t38 %.1f" % (cnt, t54, t38 - clock if t38 != -1.0 else -1))
        L([p(P0, 4, 0x2), p(P0 + 0x54, 4, fb(3.0))], "airborne flag 2: t54 = -1")
        L([p(P0, 4, 0), p(S0 + 0x18, 4, 1), p(P0 + 0x38, 4, fb(clock - 1.0))] + W(15), "landed, t38 exactly 1 s ago")
        # two local players (second set up as the first)
        L([p(0x8014A108, 2, 2), p(P0 + 0x7C, 4, 0x80), p(P0, 4, 0x100)] + W(0), "2 local players")
        L([p(0x8014A108, 2, 0)], "no local players")
        L([p(0x8014A108, 2, 2), p(0x8013FECB, 1, 1), p(P0 + 0x7C, 4, 0x4), p(P0, 4, 0)], "2 players, landing timer, player 2 airborne")
        # mutation discriminators (docs/066 sec. 10)
        W1 = lambda pat: [p(H0 + 0x808 + 0x61C + 2 * w, 2, 8 if (pat >> w) & 1 == 0 else 1) for w in range(4)]
        P1, C1, S1 = P0 + 0x7C, C0 + 0x3B8, S0 + 0x78
        two = [p(0x8014A108, 2, 2), p(P0, 4, 0x15000000)]
        L(two + [p(P1, 4, 0x80), p(P1 + 0x28, 4, fb(1.0)), p(P1 + 0x2C, 4, fb(1.0)), p(P1 + 0x30, 4, fb(1.0)),
                 p(C1 + 0x368, 4, fb(0.5)), p(C1 + 0x36C, 4, fb(-0.5)), p(C1 + 0x370, 4, fb(0.25))] + W1(0), "player 2 spin scores")
        L(two + [p(P1, 4, 0x80), p(P1 + 0x28, 4, fb(1.0)), p(P1 + 0x2C, 4, fb(1.0)), p(P1 + 0x30, 4, fb(1.0))] + W1(15), "player 2 spin, landed")
        L(two + [p(P1, 4, 0x100), p(P1 + 0x34, 4, fb(clock - 7.5)), p(C1 + 0xE8, 4, 0x100000)] + W1(0), "player 2 air time, rec+0xE8 bit")
        L(two + [p(P1, 4, 1), p(P1 + 0x3C, 4, fb(clock - 1.0))] + W1(15), "player 2 two-wheel end")
        L(two + [p(P1, 4, 0x10), p(H0 + 0x808 + 0x3F8, 2, 1), p(S1 + 0x60, 4, fb(1.5))] + W1(0), "player 2 air flags, car+0x3F8")
        L(two + [p(P1, 4, 0), p(S1 + 0x18, 4, 2), p(P1 + 0x54, 4, fb(-1.0)), p(P1 + 0x38, 4, fb(clock - 2.0))] + W1(15), "player 2 landed with score")
        L(two + [p(P1, 4, 0x02000000)] + R(0.0, 0.0, 0.0) + [p(C1 + 0x368, 4, fb(1.0))] + W1(0), "player 2 x flip")
        L(two + [p(0x8013FECB, 1, 1), p(P1, 4, 0x8), p(0x8016139C, 4, fb(1.0))], "player 2 airborne resets the landing timer")
        L([p(P0, 4, 0x10), p(H0 + 0x3F8, 2, 1), p(S0 + 0x60, 4, fb(1.5))] + W(0), "air flags, car+0x3F8 set, wheels up")
        L([p(P0, 4, 0x01000000), p(0x80156BC8, 4, 7), p(0x80156BD8, 4, 7), p(0x80156CE4, 4, 7)] + R(1.0, 1.0, 1.0) + W(15), "flip outputs poisoned (cleared)")
        L([p(P0, 4, 0), p(S0 + 0x18, 4, 0x01000000), p(S0 + 0x1C, 4, 0), p(P0 + 0x54, 4, fb(-1.0)), p(P0 + 0x38, 4, fb(clock - 2.0)),
           p(S0 + 0x60, 4, fb(2.0))] + W(15), "score count 0x01000000 (word at +0x18)")
        L([p(P0, 4, 0x200), p(P0 + 0x54, 4, fb(3.0))] + W(15), "flag 0x200 only (mask 0x1F7)")
        L([p(P0, 4, 0x00100000), p(C0 + 0x358, 1, 1)] + W(15), "flag 0x00100000 (not in 0xC08FFFFF... crash mask) rec+0x358")
        L([p(P0, 4, 0x80), p(P0 + 0x28, 4, fb(2.0)), p(P0 + 0x2C, 4, fb(2.0)), p(P0 + 0x30, 4, fb(2.0))] + W(7), "spin, 3 wheels (>= 3 clears)")
        L([p(P0, 4, 0x80 | 0x70), p(P0 + 0x28, 4, fb(1.2)), p(P0 + 0x2C, 4, fb(1.2)), p(P0 + 0x30, 4, fb(0.7416))] + W(0), "spin, sum exactly pi")
        L([p(P0, 4, 0x80), p(P0 + 0x28, 4, 0x3EF14639), p(P0 + 0x2C, 4, fb(2.0)), p(P0 + 0x30, 4, fb(2.0))] + W(1), "spin, axis exactly 0.4713")
        L([p(P0, 4, 1), p(P0 + 0x3C, 4, fb(clock - 0.25)), p(0x801543CC, 4, fb(16.0)), p(P0 + 0x3C, 4, fb(15.75))] + W(15), "two wheels, exactly 0.25 s")
        L([p(0x8013FECB, 1, 1), p(0x8016139C, 4, fb(2.69 - 0.0333333351)), p(0x8002EB94, 4, fb(0.0333333351)), p(P0, 4, 0)], "landing timer reaches 2.69")
    return {"stunt_frame": out}


def drone():
    """0x800F93A0 drone catch-up on real states (every track, attract,
    pre-GO grid, obstacle, battle with 1 car), plus designed race orders:
    places, distances (rec+0x100) and positions chosen to drive every lerp
    branch for the first / last / middle place, humans paired (< 70 units)
    or not, adjacent-drone claims, difficulty 0..5, mode 3 handicap,
    clock < 5 s, race-over and last-human flags, scale approach limits."""
    out = []
    CAR0, REC0 = 0x8014A250, 0x80152818
    fb = lambda v: struct.unpack(">I", struct.pack(">f", v))[0]
    dumps = ["m64ctl/rdram_race.bin", "m64-content/track2_race.bin", "m64-content/track3_race.bin", "m64-content/track5_race.bin",
             "m64-content/track6_race.bin", "m64ctl/ai_live.bin", "m64ctl/full_a.bin", "m64ctl/fr_1500.bin", "m64-content/car_05_race.bin",
             "race/attract_full_3700.bin", "m64-stunt/obstacle1_t04.bin", "m64-content/battle7_race.bin", "m64-content/track2rice_race.bin"]

    def order(places, dists, humans=(0,), pos=None, extra=()):
        pk = []
        for c in range(6):
            pk += [p(CAR0 + c * 0x808 + 0x7C6, 2, c), p(REC0 + c * 0x3B8 + 0xEE, 1, places[c]),
                   p(REC0 + c * 0x3B8 + 0x100, 4, fb(dists[c])), p(CAR0 + c * 0x808 + 0x7CC, 1, 2 if c in humans else 1),
                   p(CAR0 + c * 0x808 + 0x7CA, 2, 0 if c in humans else 1), p(CAR0 + c * 0x808 + 0x7EC, 4, fb(1.0)),
                   p(CAR0 + c * 0x808 + 0x7F0, 4, fb(1.0))]
            if pos is not None:
                pk += [p(REC0 + c * 0x3B8 + 8 + 4 * k, 4, fb(pos[c][k])) for k in range(3)]
        return pk + [p(0x80152744, 1, 6), p(0x801174B4, 4, 0x400000), p(0x801543CC, 4, fb(30.0)),
                     p(0x8013FECB, 1, 0), p(0x80152718, 1, 0), p(0x80152015, 1, 0)] + list(extra)
    far = [(1000.0 * c, 0.0, 0.0) for c in range(6)]
    for dump in dumps:
        d = load(os.path.join(DUMPS, dump))
        L = lambda pk, note: out.append("drone_catchup ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        L([], "real state")
        L([p(0x801543CC, 4, fb(2.0))], "clock 2 s (grid boost)")
        L([p(0x801543CC, 4, fb(5.0))], "clock exactly 5 s")
        L([p(0x801174B4, 4, 8)], "attract bit")
        for df in range(6):
            L([p(0x80152030, 1, df)], "difficulty %d" % df)
        for col, hi in ((0, 0), (3, 0), (2, 1)):
            L([p(0x8014A110, 4, 3), p(0x8014978C, 1, col), p(0x80152570, 1, hi)], "mode 3 handicap col %d high %d" % (col, hi))
        if d[0x80152744 & 0x1FFFFFFF] != 6:
            continue
        # human (car 0) in each place, every distance regime
        P = [0, 1, 2, 3, 4, 5]
        for hp in range(6):
            pl = [hp] + [x for x in P if x != hp]
            for gap in (-400.0, -200.0, -100.0, -30.0, 0.0, 50.0, 100.0, 300.0, 600.0):
                ds = [1000.0 - 100.0 * pl[c] for c in range(6)]
                ds[0] += gap
                L(order(pl, ds, pos=far), "human place %d, gap %g" % (hp, gap))
        # drones with spread distances: first / last / middle regimes
        for spread in (10.0, 100.0, 180.0, 250.0, 400.0, 700.0):
            pl = [5, 0, 1, 2, 3, 4]
            ds = [1000.0 - spread * pl[c] for c in range(6)]
            L(order(pl, ds, pos=far), "human last, drone spread %g" % spread)
            pl = [0, 1, 2, 3, 4, 5]
            ds = [2000.0 - spread * pl[c] for c in range(6)]
            L(order(pl, ds, pos=far), "human first, drone spread %g" % spread)
        # middle drone with neighbours far apart / close; human count ahead vs behind
        for ahead in (True, False):
            pl = [1 if ahead else 4, 0, 2, 3, 5, 1 if not ahead else 4]
            for dd, dd2 in ((-100.0, 100.0), (-200.0, 100.0), (-100.0, 200.0), (-400.0, 400.0), (-160.0, 50.0), (-20.0, 300.0), (-300.0, -200.0)):
                ds = [0.0] * 6
                base = 3000.0
                for c in range(6):
                    ds[c] = base - 500.0 * pl[c]
                c3 = 3                          # car 3 at place 3: neighbours at places 2 and 4
                prev = pl.index(2); nxt = pl.index(4)
                ds[prev] = ds[c3] - dd; ds[nxt] = ds[c3] - dd2
                L(order(pl, ds, pos=far), "middle drone, ahead %d, dd %g dd2 %g" % (ahead, dd, dd2))
        # two humans (cars 0, 1): paired (close) or apart; claims of adjacent drones
        for sep in (10.0, 69.0, 71.0, 500.0):
            pos = [(0.0, 0.0, 0.0), (sep, 0.0, 0.0)] + [(1000.0 * c, 0.0, 0.0) for c in range(2, 6)]
            for pl in ([0, 1, 2, 3, 4, 5], [2, 4, 0, 1, 3, 5], [5, 4, 0, 1, 2, 3], [1, 3, 0, 2, 4, 5]):
                ds = [1000.0 - 100.0 * pl[c] for c in range(6)]
                L(order(pl, ds, humans=(0, 1), pos=pos), "2 humans sep %g places %s" % (sep, pl))
        # human between two free drones: the nearer one claims
        for near_prev in (True, False):
            pos = [(0.0, 0.0, 0.0)] + [(1000.0, 0.0, 0.0)] * 5
            pl = [2, 0, 1, 3, 4, 5]
            pos = list(pos); pos[2] = (5.0 if near_prev else 50.0, 0.0, 0.0); pos[3] = (50.0 if near_prev else 5.0, 0.0, 0.0)
            L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=pos), "claim, nearer %s" % ("ahead" if near_prev else "behind"))
            # targeted drone paired already (>1): brake path
        pl = [2, 0, 1, 3, 4, 5]
        L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=far, extra=[]), "claim default")
        L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=far, extra=[p(0x8013FECB, 1, 1)]), "race over A")
        L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=far, extra=[p(0x80152718, 1, 1)]), "race over B")
        L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=far, extra=[p(0x80152015, 1, 1)]), "last-human flag, human place 2")
        L(order([5, 0, 1, 2, 3, 4], [1000.0 - 100.0 * x for x in [5, 0, 1, 2, 3, 4]], pos=far, extra=[p(0x80152015, 1, 1)]), "last-human flag, human last")
        # approach limits: current scale/boost far above / below / equal
        for cur in (0.5, 0.999, 1.0, 1.005, 2.0):
            pk = order(pl, [1000.0 - 100.0 * x for x in pl], pos=far)
            pk += sum(([p(CAR0 + c * 0x808 + 0x7EC, 4, fb(cur)), p(CAR0 + c * 0x808 + 0x7F0, 4, fb(cur))] for c in range(6)), [])
            L(pk, "approach from %g" % cur)
        # no drones / one car
        L(order(pl, [0.0] * 6, humans=(0, 1, 2, 3, 4, 5), pos=far), "all human (no drones)")
        L([p(0x80152744, 1, 1)], "one car")
        L([p(0x80152744, 1, 0)], "no cars")
        # a place nobody holds (order[] entry stays stale) and a duplicate place
        L(order([0, 0, 1, 2, 3, 4], [1000.0 - 100.0 * x for x in [0, 0, 1, 2, 3, 4]], pos=far), "duplicate place 0, place 5 unheld")
        # mutation discriminators (docs/066 sec. 11). The locals live in the
        # oracle's shadow stack above RDRAM (ROM sp = 0x8083FF00 - 0x800 -
        # 0x1D8): stale garbage there makes a missing initialisation visible.
        F = 0x8083FF00 - 0x800 - 0x1D8
        stale = [p(F + 0x194 + 2 * c, 2, 7) for c in range(6)] + [p(F + 0xBC + 28 * c, 4, fb(1.0)) for c in range(6)]
        pl = [2, 0, 1, 3, 4, 5]
        L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=far, extra=stale), "stale pair counts / diagonal on the stack")
        L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=[(0.0, 0.0, 0.0)] + [(30.0, 20.0, -10.0)] * 5, extra=stale), "stale stack, all close")
        # exact distance boundaries (car 3 at place 3; car 0 the human)
        def mid(dd, dd2, humans=(0,), hpl=0, extra=()):
            pl = [hpl] + [x for x in range(6) if x != hpl]
            ds = [3000.0 - 500.0 * pl[c] for c in range(6)]
            c3 = pl.index(3); prev = pl.index(2); nxt = pl.index(4)
            ds[prev] = ds[c3] - dd; ds[nxt] = ds[c3] - dd2
            return order(pl, ds, humans=humans, pos=far, extra=extra)
        for dd, dd2 in ((-150.0, 100.0), (-100.0, 150.0), (-100.0, 100.0), (-150.0, 150.0), (-160.0, 150.0), (-150.0, 400.0)):
            L(mid(dd, dd2), "middle drone exact dd %g dd2 %g" % (dd, dd2))
            L(mid(dd, dd2, hpl=5), "middle drone exact dd %g dd2 %g, human last" % (dd, dd2))
        for gap in (-20.0, 200.0, -150.0, 0.0):
            for hp in (0, 5):
                pl = [hp] + [x for x in range(6) if x != hp]
                ds = [1000.0 - 100.0 * pl[c] for c in range(6)]
                fst, lst = pl.index(0 if hp else 1), pl.index(5 if hp != 5 else 4)
                # first place drone vs place 1, last place drone vs place n-2, claimed drone vs the human
                ds[pl.index(1)] = ds[fst] - gap if hp else ds[pl.index(1)]
                L(order(pl, ds, pos=far), "exact gap %g, human place %d" % (gap, hp))
            pl = [5, 0, 1, 2, 3, 4]
            ds = [1000.0 - 300.0 * x for x in pl]
            ds[1] = ds[2] + gap                     # place 0 vs place 1
            L(order(pl, ds, pos=far), "first drone exact lead %g" % gap)
            ds = [1000.0 - 300.0 * x for x in pl]
            ds[0] = ds[5] + gap                     # human last (car 0), drone place 4 vs place 3
            ds[5] = ds[4] + gap
            L(order(pl, ds, pos=far), "last drone exact gap %g" % gap)
        # claimed drone (index2 != index) exact -20 boundary
        pl = [2, 0, 1, 3, 4, 5]
        ds = [1000.0 - 100.0 * x for x in pl]
        ds[0] = ds[1] + 20.0
        L(order(pl, ds, pos=[(0.0, 0.0, 0.0)] + [(1000.0 * c, 0.0, 0.0) for c in range(1, 6)]), "claimed drone exactly 20 behind")
        # two humans, one ahead and one behind a middle drone (ahead == behind)
        for hp in ((1, 4), (0, 5), (2, 4)):
            pl = [hp[0], hp[1]] + [x for x in range(6) if x not in hp]
            ds = [3000.0 - 500.0 * pl[c] for c in range(6)]
            L(order(pl, ds, humans=(0, 1), pos=far), "humans at places %d and %d, spread drones" % hp)
            L(order(pl, ds, humans=(0, 1), pos=far, extra=[p(0x80152015, 1, 1)]), "humans at places %d and %d, last-human flag" % hp)
        # 3-D asymmetric positions: pairing threshold and nearer-drone claims
        hpos = (1000.0, 500.0, -200.0)
        for a, b in (((5.0, 40.0, -3.0), (30.0, 1.0, 20.0)), ((-30.0, 2.0, 1.0), (3.0, -29.0, 4.0)), ((0.0, 0.0, 49.0), (48.0, 0.0, 0.0))):
            pos = [hpos] + [(5000.0, 0.0, 0.0)] * 5
            pos[2] = tuple(hpos[k] + a[k] for k in range(3)); pos[3] = tuple(hpos[k] + b[k] for k in range(3))
            pl = [2, 0, 1, 3, 4, 5]
            L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=pos), "3-D claim %s / %s" % (a, b))
        for off in ((0.0, 69.0, 0.0), (0.0, 0.0, 70.0), (40.0, 40.0, 40.0), (-49.0, 0.0, 49.0), (49.6, 49.6, 0.0)):
            pos = [(0.0, 0.0, 0.0), off] + [(5000.0 + 1000.0 * c, 0.0, 0.0) for c in range(2, 6)]
            L(order([0, 1, 2, 3, 4, 5], [1000.0 - 100.0 * x for x in range(6)], humans=(0, 1), pos=pos), "humans offset %s" % (off,))
        # 5 cars (loop bounds: car 5 present in memory but not counted)
        pk = order([0, 1, 2, 3, 4, 0], [1000.0 - 100.0 * x for x in [0, 1, 2, 3, 4, 0]], pos=far)
        L(pk + [p(0x80152744, 1, 5)], "5 cars counted, car 5 present")
        L(pk + [p(0x80152744, 1, 5), p(CAR0 + 5 * 0x808 + 0x7CC, 1, 2)], "5 cars counted, car 5 human-kind")
        # mode 3 handicap table with distinct entries
        rows = []
        for c in range(6):
            rows += [p(0x80154484 + c * 0x4C + 2 * k, 2, (3 * c + k) & 0xFFFF) for k in range(14)]
        for col, hi in ((0, 0), (2, 1), (5, 0)):
            L(order(pl, [1000.0 - 100.0 * x for x in pl], pos=far, extra=rows + [p(0x8014A110, 4, 3), p(0x8014978C, 1, col), p(0x80152570, 1, hi)]),
              "mode 3 distinct handicap, col %d high %d" % (col, hi))
    return {"drone_catchup": out}


def state():
    """0x800FBF88 race state handler on real states (racing, pre-GO grid,
    attract, battle, stunt, obstacle), with the state word set to every
    phase it handles, plus designed: first pre-GO frame, HUD-off flag, GO
    deadline per mode (stunt / battle parameters), the 3-s ping timer, the
    end checks per mode (deadline passed or not, race-over flag, elimination,
    finished players, stunt score / laps limits, battle frag limits, team),
    and the results / finish phases."""
    out = []
    CAR0, REC0 = 0x8014A250, 0x80152818
    fb = lambda v: struct.unpack(">I", struct.pack(">f", v))[0]
    dumps = ["m64ctl/rdram_race.bin", "m64-content/track2_race.bin", "m64-content/car_05_race.bin", "race/attract_full_3700.bin",
             "m64-content/battle7_race.bin", "m64-stunt/stunt2_t04.bin", "m64-stunt/obstacle1_t04.bin", "m64ctl/fr_1500.bin"]
    for dump in dumps:
        d = load(os.path.join(DUMPS, dump))
        eb64 = u32(d, 0x8002EB64)
        PAST = p(0x8002EB9C, 4, eb64)                       # 0x800015BC: (EB9C - EB64) < 1 -> passed
        LEFT = p(0x8002EB9C, 4, (eb64 + 600) & 0xFFFFFFFF)
        clock = f32(d, 0x801543CC)
        L = lambda pk, note: out.append("race_state ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        L([], "real state")
        ST = lambda v: p(0x801174B4, 4, v)
        # pre-GO grid
        for first in (0, 1):
            for hud in (0, 1):
                L([ST(0x200000), p(0x801146F0, 1, first), p(0x80114650, 1, hud)], "pre-GO, first %d, HUD-off %d" % (first, hud))
        # GO per mode
        for m in range(8):
            L([ST(0x100000), p(0x8014A110, 4, m)], "GO, mode %d" % m)
        for bc, t in ((0, 3), (1, 0), (2, 0)):
            L([ST(0x100000), p(0x8014A110, 4, 4), p(0x801407BC, 4, bc), p(0x80140804, 4, t)], "GO, stunt type %d" % bc)
        for b08, t in ((1, 5), (0, 0), (2, 0)):
            L([ST(0x100000), p(0x8014A110, 4, 6), p(0x80140B08, 4, b08), p(0x80140BD8, 4, t)], "GO, battle type %d" % b08)
        # racing: ping timer, end checks
        R = [ST(0x400000), p(0x80142699, 1, 0), p(0x8014401C, 4, fb(clock))]
        L(R, "racing, ping not due")
        L([ST(0x400000), p(0x8014401C, 4, fb(clock - 4.0)), p(0x80142699, 1, 0)], "racing, ping due")
        L(R + [p(0x80142699, 1, 1)], "racing, abort flag 0x80142699")
        for m in (0, 1, 2, 3, 5, 7):
            for dl in (PAST, LEFT):
                for ov in (0, 1):
                    L(R + [p(0x8014A110, 4, m), dl, p(0x8013FECB, 1, ov)], "racing mode %d, deadline %s, over %d" % (m, "passed" if dl is PAST else "left", ov))
        # race over: finishers / elimination
        for el in (0, 1):
            for fin in (0, 1):
                L(R + [p(0x8013FECB, 1, 1), p(0x80142760, 1, el), p(REC0 + 0x358, 1, fin), p(REC0 + 0xEF, 1, fin), LEFT],
                  "over, elimination %d, player finished %d" % (el, fin))
        L(R + [p(0x8013FECB, 1, 1), p(0x8014A110, 4, 4), PAST], "over, mode 4, deadline passed")
        # laps modes: local player finished (rec+0xEF) and team flag
        slot = u8(d, 0x8014A118)
        for ef in (0, 1):
            for team in (s8(d, CAR0 + 0x7E8), 99):
                for el in (0, 1):
                    L(R + [p(0x8014A110, 4, 0), p(0x8013FECB, 1, 0), p(REC0 + slot * 0x3B8 + 0xEF, 1, ef), p(0x80152734, 2, team & 0xFFFF),
                           p(0x80142760, 1, el)], "laps end: finished %d team %d elim %d" % (ef, team, el))
        # other modes: team / replay quiet
        for team in (s8(d, CAR0 + slot * 0x808 + 0x7E8), 99):
            L(R + [p(0x8014A110, 4, 5), PAST, p(0x80152734, 2, team & 0xFFFF)], "mode 5 deadline, team %d" % team)
            L(R + [p(0x8014A110, 4, 2), PAST, p(0x80152734, 2, team & 0xFFFF), p(0x80152698 + 4 * slot, 4, 0)], "mode 2 deadline, no replay, team %d" % team)
            A, B, C, V = 0x807F0000, 0x807F0010, 0x807F0040, 0x807F0080
            for sign in (1, 0xFF):
                L(R + [p(0x8014A110, 4, 2), PAST, p(0x80152734, 2, team & 0xFFFF), p(0x80152698 + 4 * slot, 4, A), p(A, 4, B), p(B + 0x28, 4, C),
                       p(C, 4, V), p(V + 5, 1, sign)], "mode 2 deadline, replay mode %d, team %d" % (1 if sign == 1 else -1, team))
        # stunt end rules
        for bc in (0, 1, 2, 3):
            for dl in (PAST, LEFT):
                L(R + [p(0x8014A110, 4, 4), p(0x801407BC, 4, bc), dl, p(0x8013FECB, 1, 0)], "stunt end type %d deadline %s" % (bc, "passed" if dl is PAST else "left"))
        for sc, lim in ((5, 5), (4, 5), (9, 2)):
            L(R + [p(0x8014A110, 4, 4), p(0x801407BC, 4, 1), p(0x80152038 + 0x14, 4, sc), p(0x80140A00, 4, lim)], "stunt score %d limit %d" % (sc, lim))
        h = u32(d, REC0 + 0x380)
        if h >> 24 == 0x80:
            for laps, lim in ((3, 3), (2, 3), (5, 1)):
                L(R + [p(0x8014A110, 4, 4), p(0x801407BC, 4, 2), p(h + 0x40, 2, laps), p(0x80140AD8, 4, lim)], "stunt laps %d limit %d" % (laps, lim))
        # battle end rules
        for b08 in (0, 1, 2):
            for dl in (PAST, LEFT):
                L(R + [p(0x8014A110, 4, 6), p(0x80140B08, 4, b08), dl], "battle type %d deadline %s" % (b08, "passed" if dl is PAST else "left"))
        for frags, lim, warned in ((2, 3, 0), (3, 3, 0), (2, 3, 1), (0, 1, 0), (5, 9, 0)):
            L(R + [p(0x8014A110, 4, 6), p(0x80140B08, 4, 0), p(REC0 + 0x3A3, 1, frags), p(0x80142510, 4, lim), p(0x80114654, 1, warned),
                   p(0x8012E67C, 1, 0)], "battle frags %d limit %d warned %d" % (frags, lim, warned))
        # results and finish phases, setup phases
        L([ST(0x1000000)], "results phase")
        L([ST(0x2000000)], "finish phase")
        L([ST(0x800000)], "finish alt phase")
        L([ST(0x80000)], "setup phase")
        L([ST(0x40000)], "setup begin phase")
        L([ST(0x600000)], "two bits: pre-GO wins")
        L([ST(0)], "no race bit")
        L([ST(0x400000), p(0x80151AD0, 2, 2)], "racing, 2 viewports")
        # mutation discriminators (docs/066 sec. 7). stub=: callees mipsi cannot
        # run (OS message queues -> eret) replaced by the same stub on both sides
        SB = "stub=800C9BE0,800FAF6C,800B6138,800C813C"
        LS = lambda pk, stubs, note: out.append("race_state ${DUMPS}/%s%s %s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", stubs, note))
        L([ST(1)], "state bit 0 only (no handler)")
        L([ST(0x400001), p(0x8014401C, 4, fb(clock))], "racing + bit 0")
        for v0 in (0, 1):
            LS([ST(0x40000), p(0x801174BC, 4, 0), p(0x80150EFC, 1, 3), p(0x80150F14, 1, 0x55), p(0x801146F0, 1, 0)],
               SB + ",800FB2C8:%X" % v0, "setup begin (stubbed OS callees), setup result %d" % v0)
            LS([ST(0x80000), p(0x801146F0, 1, 0), p(0x801174B8, 4, 0)], SB + ",800FB2C8:%X" % v0, "setup (stubbed), result %d" % v0)
        LS([ST(0x80000), p(0x801146F0, 1, 0), p(0x801174B8, 4, 0), p(0x80114650, 1, 1)], SB + ",800FB2C8:1", "setup ok, HUD-off flag")
        # race over with 0x800E7DD0 forced true (all finished), mode 4 / 0
        for m in (4, 0, 6):
            LS(R + [p(0x8013FECB, 1, 1), p(0x8014A110, 4, m), p(0x80142760, 1, 1), p(0x801174B8, 4, 0), LEFT], "stub=800E7DD0:1,800D510C,800D58CC,800C813C",
               "over, 0x800E7DD0 true, mode %d" % m)
        # exact 3-s ping boundary (13 + 3 == 16)
        L([ST(0x400000), p(0x801543CC, 4, fb(16.0)), p(0x8014401C, 4, fb(13.0)), p(0x80142699, 1, 0)], "ping exactly 3 s")
        # poisoned outputs: 0x80143F10 team flag, battle tally buffer, rec+0xE8 bits
        L(R + [p(0x8014A110, 4, 0), p(0x8013FECB, 1, 0), p(REC0 + slot * 0x3B8 + 0xEF, 1, 1), p(0x80143F10, 4, 7), p(0x80152734, 2, 99)], "laps end, team flag poisoned")
        L([ST(0x1000000)] + [p(REC0 + c * 0x3B8 + 0xE8, 4, 0xFFFFFFFF) for c in range(6)], "results, rec+0xE8 all bits")
        # two local players (second input struct on car 1)
        two = [p(0x8014A108, 2, 2), p(0x8014A118 + 0x4C, 1, 1)]
        L(R + two + [p(0x8014A110, 4, 0), p(0x8013FECB, 1, 0), p(REC0 + slot * 0x3B8 + 0xEF, 1, 1), p(REC0 + 0x3B8 + 0xEF, 1, 0)], "2 players, laps end, player 2 not finished")
        L(R + two + [p(0x8014A110, 4, 0), p(0x8013FECB, 1, 0), p(REC0 + slot * 0x3B8 + 0xEF, 1, 1), p(REC0 + 0x3B8 + 0xEF, 1, 1),
                     p(0x80152734, 2, s8(d, CAR0 + 0x808 + 0x7E8) & 0xFFFF), p(0x80143F10, 4, 7)], "2 players finished, team of car 1")
        L(R + two + [p(0x8014A110, 4, 5), PAST, p(0x80152734, 2, s8(d, CAR0 + slot * 0x808 + 0x7E8) & 0xFFFF)], "2 players, mode 5 deadline, player 1 on team")
        L(R + two + [p(0x8014A110, 4, 4), p(0x801407BC, 4, 1), p(0x80152038 + 0x78 + 0x14, 4, 9), p(0x80140A00, 4, 5), p(0x80152038 + 0x14, 4, 0)],
          "2 players, stunt score: player 2 reaches the limit")
        h1 = u32(d, REC0 + 0x3B8 + 0x380)
        if h >> 24 == 0x80 and h1 >> 24 == 0x80:
            L(R + two + [p(0x8014A110, 4, 4), p(0x801407BC, 4, 2), p(h + 0x40, 2, 3), p(h1 + 0x40, 2, 1), p(0x80140AD8, 4, 3)], "2 players, stunt laps: only player 1")
        L(R + two + [p(0x8013FECB, 1, 1), p(0x80142760, 1, 0), p(REC0 + 0x3B8 + 0x358, 1, 1), LEFT], "2 players, over: player 2 not tracked")
        L(R + [p(0x8014A110, 4, 2), PAST, p(0x80152734, 2, 99), p(0x80152698 + 4 * slot, 4, 0x807F0000), p(0x807F0000, 4, 0x807F0010),
               p(0x807F0010 + 0x28, 4, 0x807F0040), p(0x807F0040, 4, 0x807F0080), p(0x807F0080 + 5, 1, 0)], "mode 2 deadline, replay mode byte 0")
        L([ST(0x200000), p(0x801146F0, 1, 0), p(0x80114650, 1, 0), p(CAR0 + 0x7C6, 2, 2)], "pre-GO, car 0 slot 2")
        if s32(d, 0x8014A110) == 6:
            for buf, team, frags in ((0x33, 0, 2), (0, 1, 2), (0x7F, 2, 1)):
                L(R + [p(0x80140B08, 4, 0)] + [p(0x8015256C + j, 1, buf) for j in range(4)] + [p(0x8012E67C, 1, team), p(REC0 + 0x3A3, 1, frags),
                       p(0x80142510, 4, 3), p(0x80114654, 1, 0)], "battle tally: buffer %02X team %d frags %d" % (buf, team, frags))
            L(R + [p(0x80140B08, 4, 1), PAST, p(0x80143F54, 4, 0x5A5A5A5A)], "battle type 1 deadline, viewport flags poisoned")
    return {"race_state": out}


def countdown():
    """0x800FBF2C countdown digit / GO request, 0x800FBE60 GO reset, 0x800FBED8
    time limit, on real states (pre-GO grids, races, attract, battle, stunt)
    plus designed: time left to the deadline around the 0/1 digit edges,
    car counts, mode 2 with every course index and table values."""
    cd, gr, tl = [], [], []
    fb = lambda v: struct.unpack(">I", struct.pack(">f", v))[0]
    dumps = ["m64-content/car_05_race.bin", "m64-content/car_00_race.bin", "m64ctl/rdram_race.bin", "race/attract_full_3700.bin",
             "m64-content/battle7_race.bin", "m64-stunt/stunt2_t04.bin", "m64-content/track3_race.bin"]
    for dump in dumps:
        d = load(os.path.join(DUMPS, dump))
        eb64 = u32(d, 0x8002EB64)
        C = lambda pk, note: cd.append("countdown ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        G = lambda pk, note: gr.append("go_reset ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        T = lambda pk, note: tl.append("time_limit ${DUMPS}/%s%s # %s" % (dump, (" poke=" + ",".join(pk)) if pk else "", note))
        C([], "real state")
        for ticks in (0, 1, -1, -59, -60, -61, 60, 120, 210, -600, 1000):
            C([p(0x8002EB9C, 4, (eb64 + ticks) & 0xFFFFFFFF), p(0x80152032, 2, 0x7777)], "deadline in %d ticks" % ticks)
        C([p(0x8002EB9C, 4, (eb64 + 60) & 0xFFFFFFFF), p(0x801247F8, 4, fb(-1.0))], "pool constant -1.0")
        C([p(0x8002EB9C, 4, (eb64 + 3) & 0xFFFFFFFF), p(0x8002AFB8, 4, fb(0.5)), p(0x801174B8, 4, 0)], "tick length 0.5")
        G([], "real state")
        for n in (0, 1, 3, 6, -1):
            G([p(0x80152744, 1, n), p(0x80152018, 4, 0x5A5A5A5A), p(0x80152031, 1, 0x5A)], "car count %d" % n)
        G([p(0x80152818 + 8 + 4 * k, 4, fb(10.0 * (k + 1))) for k in range(3)] + [p(0x80152818 + 0x108, 4, 0x5A5A5A5A)], "car 0 moved, +0x108 poisoned")
        T([], "real state")
        for m in range(7):
            T([p(0x8014A110, 4, m)], "mode %d" % m)
        for k in (-1, 0, 1, 5, 6, 7, 0x7F):
            T([p(0x8014A110, 4, 2), p(0x8014978C, 1, k)] + [p(0x80111754 + 4 * j, 4, fb(100.0 + 10 * j)) for j in range(6)], "mode 2 course %d" % k)
    return {"race_state_update": cd, "go_reset": gr, "time_limit": tl}


def _fbits(v):
    import struct
    return struct.unpack(">I", struct.pack(">f", v))[0]


DIST_EXTRA = ["race/branch_state_b8n28.bin", "race/branch_state_b6n93.bin",   # more frames on branches 8 / 6
              "race/attract_full_1700.bin", "race/attract_full_5700.bin", "m64ctl/fr_600.bin"]


def distance():
    """0x800ECC18 race distance update (race.c) incl. its branch path (the
    0x800D3430 call): every track's in-race state, the four states with the
    local player on a Track 1 branch (real: the ROM's own distance update put
    it there), attract states; designed: the car moved onto points of every
    branch (searched from the main road or along the branch), onto main-road
    nodes outside / inside the 5-node window, far away (lost), laps and
    checkpoint variants, locked / untracked records."""
    out = []
    CAR0, REC0 = 0x8014A250, 0x80152818
    for dump in TRACKS + BRANCH_STATES + DIST_EXTRA:
        path = os.path.join(DUMPS, dump)
        if not os.path.exists(path):
            continue
        d = load(path)
        out.append("distance_update ${DUMPS}/%s # real state" % dump)
        ncar = s8(d, 0x80152744)
        if ncar <= 0:
            continue
        main, pts = u16(d, ROAD), u32(d, ROAD + 4)
        nb, brs = u8(d, ROAD + 8), u32(d, ROAD + 0xC)
        cars = sorted({0, ncar - 1})
        for ci in cars:
            slot = s16(d, CAR0 + ci * 0x808 + 0x7C6)
            if slot < 0 or slot > 7:
                continue
            car, rec = CAR0 + slot * 0x808, REC0 + slot * 0x3B8
            mn = s16(d, rec + 0xFE)

            def pos(x, y, z):
                return [p(car + 0x22C, 4, _fbits(x)), p(car + 0x230, 4, _fbits(y)), p(car + 0x234, 4, _fbits(z))]

            def L(pk, note):
                out.append("distance_update ${DUMPS}/%s poke=%s # car %d slot %d: %s" % (dump, ",".join(pk), ci, slot, note))
            # onto every branch (type 2 is skipped by the ROM's all-branch search)
            for a in range(nb):
                br = brs + 16 * a
                cnt, bp = u16(d, br + 0xA), u32(d, br + 0xC)
                for j in sorted({0, cnt // 2, max(cnt - 1, 0)}):
                    x, y, z = s16(d, bp + 6 * j), s16(d, bp + 6 * j + 2), s16(d, bp + 6 * j + 4)
                    L(pos(x + 0.75, y + 0.5, z - 0.25) + [p(rec + 0xFA, 2, -1)], "on branch %d pt %d, searched from main" % (a, j))
                    L(pos(x + 0.75, y + 0.5, z - 0.25) + [p(rec + 0xFA, 2, a), p(rec + 0xFC, 2, max(j - 2, 0))],
                      "on branch %d pt %d, along branch from %d" % (a, j, max(j - 2, 0)))
                    if j == cnt // 2:
                        L(pos(x + 30.0, y, z + 30.0) + [p(rec + 0xFA, 2, a), p(rec + 0xFC, 2, j)], "near branch %d pt %d (d2 ~1800)" % (a, j))
                        L(pos(x, y, z) + [p(rec + 0xFA, 2, a), p(rec + 0xFC, 2, max(cnt - 3, 0))], "branch %d, node near end (window clamp)" % a)
                        L(pos(x, y, z) + [p(br, 1, 2), p(rec + 0xFA, 2, -1)], "branch %d typed 2 (skipped)" % a)
            # main road nodes in / out of the 5-node window, node != mainnode
            for m in sorted({(mn + 2) % main, (mn + 12) % main, (mn + 60) % main, (mn + main // 2) % main}):
                x, y, z = s16(d, pts + 6 * m), s16(d, pts + 6 * m + 2), s16(d, pts + 6 * m + 4)
                L(pos(x + 1.5, y, z + 1.5), "main node %d (mainnode %d)" % (m, mn))
                L(pos(x + 1.5, y, z + 1.5) + [p(rec + 0xFA, 2, -1), p(rec + 0xFC, 2, (m + main - 1) % main)], "main node %d, node %d != mainnode" % (m, (m + main - 1) % main))
            L(pos(90000.0, 0.0, 90000.0), "lost (far from every node)")
            L(pos(90000.0, 0.0, 90000.0) + [p(rec + 0xFA, 2, 0), p(rec + 0xFC, 2, 0)], "lost on branch 0")
            for laps in (0, 1, 2, 3):
                L([p(car + 0x7E8, 1, laps)], "laps %d" % laps)
            ncp = s16(d, 0x80151CE8 + 8)
            if ncp > 2:
                L([p(car + 0x7E2, 2, ncp - 1), p(car + 0x7E4, 2, 0), p(car + 0x7E8, 1, 1)], "last cp %d next 0 (wrap)" % (ncp - 1))
                L([p(car + 0x7E2, 2, 1), p(car + 0x7E4, 2, 2), p(car + 0x7E8, 1, 2)], "cp 1 -> 2, lap 2")
            L([p(rec + 0xEF, 1, 1)], "record locked")
            L([p(rec + 0x358, 1, 1)], "untracked (rec+0x358)")
            # --- mutation discriminators (docs/066 sec. 13) ---
            # the remap result observed: checkpoint window opened to the whole
            # road (last cp 0, next cp -1 < last), car on branch points
            wide = [p(car + 0x7E2, 2, 0), p(car + 0x7E4, 2, -1), p(car + 0x7E8, 1, 0)]
            for a in range(nb):
                br = brs + 16 * a
                cnt, bp = u16(d, br + 0xA), u32(d, br + 0xC)
                for j in sorted({cnt // 3, cnt // 2, max(cnt - 2, 0)}):
                    x, y, z = s16(d, bp + 6 * j), s16(d, bp + 6 * j + 2), s16(d, bp + 6 * j + 4)
                    L(pos(x + 0.75, y, z + 0.25) + wide + [p(rec + 0xFA, 2, -1)], "branch %d pt %d, whole-road window, from main" % (a, j))
                    L(pos(x + 0.75, y, z + 0.25) + wide + [p(rec + 0xFA, 2, a), p(rec + 0xFC, 2, max(j - 1, 0))],
                      "branch %d pt %d, whole-road window, along branch" % (a, j))
                    # window clamp near the branch end (cnt - node < 6 boundary)
                    for back in (5, 6, 7):
                        if j == max(cnt - 2, 0) and cnt - back >= 0:
                            L(pos(x, y, z) + wide + [p(rec + 0xFA, 2, a), p(rec + 0xFC, 2, cnt - back)],
                              "branch %d end, node cnt-%d" % (a, back))
                # the map fails (typed node, untyped next): the ROM's locals keep the inputs
                if cnt > 2 and nb > 1:
                    c = (a + 1) % nb
                    x, y, z = s16(d, bp + 6 * (cnt // 2)), s16(d, bp + 6 * (cnt // 2) + 2), s16(d, bp + 6 * (cnt // 2) + 4)
                    for ty, cty in ((1, 0), (1, 1), (3, 0)):
                        L(pos(x, y, z) + wide + [p(rec + 0xFA, 2, a), p(rec + 0xFC, 2, cnt // 2), p(br, 1, ty), p(br + 1, 1, c),
                                                 p(brs + 16 * c, 1, cty)],
                          "branch %d typed %d -> node %d typed %d (map may fail)" % (a, ty, c, cty))
            # exact threshold distances: straight above a main node in the window
            m = (mn + 2) % main
            x, y, z = s16(d, pts + 6 * m), s16(d, pts + 6 * m + 2), s16(d, pts + 6 * m + 4)
            for up in (50, 100, 200, 199, 201):
                L(pos(x, y + up, z), "main node %d + %d up (d2 = %d)" % (m, up, up * up))
                L(pos(x, y + up, z) + wide, "main node %d + %d up, whole-road window" % (m, up))
            # exact ties: midpoint of two consecutive main nodes (integer coordinates)
            ties = 0
            for k in range(main - 1):
                q0 = [s16(d, pts + 6 * k + 2 * c) for c in range(3)]
                q1 = [s16(d, pts + 6 * (k + 1) + 2 * c) for c in range(3)]
                if all((q0[c] + q1[c]) % 2 == 0 for c in range(3)) and q0 != q1:
                    mid = [(q0[c] + q1[c]) // 2 for c in range(3)]
                    L(pos(*mid) + [p(rec + 0xFE, 2, (k - 1) % main), p(rec + 0xFC, 2, (k - 1) % main), p(rec + 0xFA, 2, -1)] + wide,
                      "tie: midpoint of main nodes %d/%d (window)" % (k, k + 1))
                    L(pos(*mid) + [p(rec + 0xFE, 2, (k - 40) % main), p(rec + 0xFC, 2, (k - 1) % main), p(rec + 0xFA, 2, -1)] + wide,
                      "tie: midpoint of main nodes %d/%d (from node, mainnode far)" % (k, k + 1))
                    ties += 1
                    if ties >= 3:
                        break
            # node != mainnode widening: mainnode far behind, node just behind the car
            for m in sorted({(mn + 40) % main, (mn + 200) % main}):
                x, y, z = s16(d, pts + 6 * m), s16(d, pts + 6 * m + 2), s16(d, pts + 6 * m + 4)
                for nd in ((m - 2) % main, (m - 4) % main, (m + 1) % main):
                    L(pos(x + 1.5, y, z - 1.5) + wide + [p(rec + 0xFA, 2, -1), p(rec + 0xFC, 2, nd)],
                      "main node %d, node %d, mainnode %d" % (m, nd, mn))
            # laps > 0 with the last checkpoint before the finish (second segment loop)
            if ncp > 3:
                for fin, lc, loop in ((3, 2, 0), (3, 2, 1), (ncp - 1, 1, 0), (2, 1, 1)):
                    L([p(0x80151CE8 + 4, 2, fin), p(0x80151CE8 + 2, 2, loop), p(car + 0x7E2, 2, lc), p(car + 0x7E4, 2, -1),
                       p(car + 0x7E8, 1, 1)], "laps 1, finish cp %d, last cp %d, loop %d" % (fin, lc, loop))
            if slot > 0:
                L([p(rec - 0x100, 4, _fbits(5.0)), p(car + 0x7E8, 1, 1)], "word before REC_DIST of this record's neighbour poisoned")
    return {"distance_update": out}


def finish():
    """0x800D1CE0 finish placing (race.c race_finish_place; production callers:
    0x800D24C8, the elimination path of 0x800E543C) on real race states:
    every slot finishing with 0..all records locked, finish times in every
    order (incl. ties), records out of the running order with laps short,
    human finishers (music fade when every local player is in; mode 2 =
    player 0 only), and fields of 7 / 8 cars where the ROM's frame arrays
    alias (times[7] = list[0..1]; the fade path saves k over list[7])."""
    out = []
    CAR0, REC0 = 0x8014A250, 0x80152818
    bases = ["m64ctl/rdram_race.bin", "m64-content/track2_race.bin", "race/attract_full_3700.bin",
             "m64-content/track5_race.bin", "race/branch_state_b6.bin", "m64ctl/fr_600.bin"]
    import random
    rng = random.Random(0x1CE0)
    for dump in bases:
        path = os.path.join(DUMPS, dump)
        if not os.path.exists(path):
            continue
        d = load(path)
        n0 = s8(d, 0x80152744)
        if n0 <= 0:
            continue

        def L(slot, t, pk, note):
            out.append("finish_place ${DUMPS}/%s poke=%s args=%X,%X # %s" % (dump, ",".join(pk), slot, _fbits(t), note))
        # random fields: 2..6 cars (the game's real maximum; with 7 or 8 cars the
        # ROM's rank update 0x800D1AB0 indexes its slot-indexed dist[] over its
        # own list[] and faults on the garbage slot -> not ROM-reachable)
        for n in sorted({min(n0, 6), 2, 4, 5, 6}):
            for it in range(24):
                pk = [p(0x80152744, 1, n)]
                slots = list(range(8))
                if it % 2:                       # permute the slots of the n racing cars (slots >= 6
                    head = slots[:n]             # in the rank list fault the ROM: see above)
                    rng.shuffle(head)
                    slots = head + slots[n:]
                for i in range(8):
                    pk.append(p(CAR0 + i * 0x808 + 0x7C6, 2, slots[i]))
                nlock = rng.randrange(0, n + 1) if it > 1 else (n if it == 0 else 0)
                locked = set(rng.sample(range(8), min(nlock, 8)))
                me = rng.randrange(n)
                for s_ in range(8):
                    r = REC0 + s_ * 0x3B8
                    pk += [p(r + 0xEF, 1, 1 if s_ in locked else rng.choice((0, 0, -1))),
                           p(r + 0xF0, 4, _fbits(rng.choice((60.0, 61.5, 75.25, 90.0, 61.5, 120.125)))),
                           p(r + 0x359, 1, 1 if rng.randrange(5) == 0 else 0),
                           p(r + 0x100, 4, _fbits(rng.uniform(100.0, 9000.0))),
                           p(r + 0xEE, 1, 0x7F)]
                    c = CAR0 + s_ * 0x808
                    pk += [p(c + 0x7CC, 1, 2 if rng.randrange(3) == 0 else 1), p(c + 0x7E8, 1, rng.randrange(0, 4))]
                pk += [p(0x80152734, 2, 3), p(0x8014A108, 2, rng.choice((1, 2))), p(0x8014A110, 4, rng.choice((0, 1, 2, 2))),
                       p(0x80152718, 1, rng.choice((0, 0, 1))), p(0x801543CA, 2, n)]
                slot = slots[me] if it % 3 else me
                L(slot, rng.choice((58.0, 61.5, 200.0)), pk, "n %d, %d locked, random #%d" % (n, nlock, it))
        # 7 cars, all locked (rank update returns at once: no unlocked record),
        # the finisher human and the last local player in -> fade path, which
        # saves k over list[7]. (8 locked records: times[7] overwrites list[0..1]
        # and the ROM faults on the garbage slot -- not ROM-reachable.)
        for slot in (0, 3, 6):
            for mode, nh in ((0, 1), (2, 2), (0, 2), (2, 1)):
                for fade in (0, 1):
                    pk = [p(0x80152744, 1, 7)] + [p(CAR0 + i * 0x808 + 0x7C6, 2, i) for i in range(8)]
                    for s_ in range(7):
                        r = REC0 + s_ * 0x3B8
                        pk += [p(r + 0xEF, 1, 1), p(r + 0xF0, 4, _fbits(100.0 - 3.0 * s_)), p(r + 0x359, 1, 1 if s_ == 2 else 0),
                               p(r + 0xEE, 1, 0x7F), p(CAR0 + s_ * 0x808 + 0x7CC, 1, 2 if s_ in (slot, 0) else 1)]
                    pk += [p(0x8014A108, 2, nh), p(0x8014A110, 4, mode), p(0x80152718, 1, fade), p(0x801543CA, 2, 7), p(0x80152734, 2, 3)]
                    L(slot, 50.0, pk, "7 cars all locked, finisher %d human, mode %d, humans %d, fade done %d" % (slot, mode, nh, fade))
    return {"finish_place": out}


def main():
    only = set(sys.argv[1:])               # optional: generate only these targets
    sets = {}
    sets.update(frame())
    sets.update(player())
    sets.update(init())
    sets.update(stunt())
    sets.update(drone())
    sets.update(state())
    sets.update(countdown())
    sets.update(respawn())
    sets.update(reset())
    sets.update(route())
    sets.update(branch())
    sets.update(replay())
    sets.update(distance())
    sets.update(finish())
    for t, ls in sets.items():
        if only and t not in only:
            continue
        out = os.path.join(HERE, "cases_race_%s.txt" % t)
        with open(out, "w") as f:
            f.write("# generated by gen_cases_race.py (docs/066)\n" + "\n".join(ls) + "\n")
        print("wrote %s (%d lines)" % (out, len(ls)))


if __name__ == "__main__":
    main()
