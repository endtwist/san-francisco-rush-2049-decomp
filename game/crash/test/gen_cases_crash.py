#!/usr/bin/env python3
"""gen_cases_crash.py — case files of the crash10 oracle (docs/078).

  cases_crash_real.txt   every state of dumps/crash10/states x every car in the race:
                         crash_detect at its real call inside the per-car physics step
                         0x800E3724 (cap=800E3724, a0 = car), crash_wreck_timer at its real
                         call inside the car update 0x800E56F8 (IPA: car index in s4).
  cases_crash_pert.txt   designed perturbations (post-capture pokes at the target's entry),
                         each line commented with the branch it is for. Values that depend on
                         the state (tuning floats, the car clock) are read from the dump.
usage: gen_cases_crash.py [DUMPS]   (default <repo>/dumps)"""
import math, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
DUMPS = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'dumps')
SD = os.path.join(DUMPS, 'crash10', 'states')
CARS, CS = 0x8014A250, 0x808
RECS, RS = 0x80152818, 0x3B8


def rd(m, a, n): return m[(a & 0x7FFFFF):(a & 0x7FFFFF) + n]
def f32(m, a): return struct.unpack('>f', rd(m, a, 4))[0]
def s8(m, a): return struct.unpack('>b', rd(m, a, 1))[0]
def s32(m, a): return struct.unpack('>i', rd(m, a, 4))[0]
def fh(x): return '%08X' % struct.unpack('>I', struct.pack('>f', x))[0]
def car(i): return CARS + i * CS
def rec(i): return RECS + i * RS


def main():
    states = sorted(l.split()[1] for l in open(os.path.join(SD, 'MANIFEST.sha256')))
    real, pert = [], []
    mem = {}
    for st in states:
        m = open(os.path.join(SD, st), 'rb').read()
        mem[st] = m
        n = s8(m, 0x80152744)
        for i in range(max(0, min(n, 8))):
            if s8(m, rec(i) + 0x359) >= 2: continue      # out of the race: no car update (0x800CED3C instead)
            real.append('crash_detect ${DUMPS}/crash10/states/%s a=car:%d cap=800E3724 # real call, car %d' % (st, i, i))
            real.append('crash_wreck_timer ${DUMPS}/crash10/states/%s cap=800E56F8 preg=s4:%X # real call, car %d' % (st, i, i))

    # crash_effect_spawn 0x8008EA10: real calls inside the race frame update 0x800FA9B4
    # (0x800B0180's per-car effects, and the explosion 0x800AF06C -> 0x80090308 on the poll
    # after the wreck timer set rec+0xED = -1): the K-th entry, K = 1..12, every state
    # (no crash10 state reaches it inside 0x800FA9B4: no car is skidding there, and the track
    # explosion's 0x80090308 skips it for venues < 6; the archived physai captures do, docs/067)
    pd = os.path.join(DUMPS, 'physai')
    if os.path.isdir(pd):
        for root, ds, fs in sorted(os.walk(pd)):
            ds.sort()
            for f in sorted(fs):
                if not f.endswith('.bin'): continue
                rel = os.path.relpath(os.path.join(root, f), DUMPS)
                for k in range(1, 7):
                    real.append('crash_effect_spawn ${DUMPS}/%s cap=800FA9B4:%d # real call %d in the race frame update (0x800B0180)' % (rel, k, k))

    def P(t, st, i, pokes, why, cap=True):
        c = car(i)
        cp = ('a=car:%d cap=800E3724' % i) if t == 'crash_detect' else ('cap=800E56F8 preg=s4:%X' % i)
        pert.append('%s ${DUMPS}/crash10/states/%s %s ppoke=%s # %s' % (t, st, cp, ','.join(pokes), why))

    pick = [s for s in states if s.startswith(('wall', 'jump', 'carcar'))][:6] + [s for s in states if s.startswith('flip')][:3]
    for st in pick:
        m = mem[st]
        k1, k2, k3 = f32(m, 0x80124394), f32(m, 0x80124398), f32(m, 0x8012439C)
        rAC, rB0 = f32(m, 0x801243AC), f32(m, 0x801243B0)
        mode = s32(m, 0x8014A110)
        c, r = car(0), rec(0)
        W = lambda vals: ['%X:4:%s' % (c + 0x5DC + 4 * w, fh(v)) for w, v in enumerate(vals)]
        # --- crash_detect -------------------------------------------------
        P('crash_detect', st, 0, ['%X:1:1' % (r + 0x359)], 'rec+0x359 set: early out')
        P('crash_detect', st, 0, ['%X:1:FF' % (r + 0x359)], 'rec+0x359 < 0: not an early out (bnez)')
        hi, mid, lo, no = k3 + 1.0, (k2 + k3) / 2, (k1 + k2) / 2, k1 - 1.0
        for vals, why in (([hi, mid, lo, no], 'wheel levels 3,2,1,0'), ([no, lo, mid, hi], 'wheel levels 0,1,2,3 (raise each time)'),
                          ([mid, hi, hi, lo], 'level 2 then 3, a second 3 (no raise), 1 after 3'),
                          ([lo, lo, mid, mid], 'level 1 twice, 2 twice'), ([no, no, no, no], 'no wheel above K1'),
                          ([k3, k2, k1, k3], 'exact thresholds (not above)'),
                          ([k2, no, no, no], 'wheel 0 exactly K2 (not above): level 1'),
                          ([k1, no, no, no], 'wheel 0 exactly K1 (not above): level 0')):
            P('crash_detect', st, 0, W(vals), vals and why)
        # body impact: tiny limit -> every |v| exceeds it; corner counts 0..4
        big = '%X:4:%s' % (c + 0x63C, fh(1.0))
        P('crash_detect', st, 0, [big], 'limit 1.0: body impact (corner sum from the real corners)')
        for ncorner in range(5):
            pk = [big, '%X:4:%s' % (c + 0x10, fh(5000.0))]
            for j, off in enumerate((0x64, 0x70, 0x7C, 0x88)):
                v = 3000.0 if j < ncorner else 0.0
                pk += ['%X:4:%s' % (c + off, fh(v)), '%X:4:%s' % (c + off + 4, fh(0.0)), '%X:4:%s' % (c + off + 8, fh(0.0))]
            P('crash_detect', st, 0, pk, 'limit 1.0, |car+0x10| 5000, %d corners above limit*K' % ncorner)
        P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x63C, fh(1e30))], 'limit huge: no body impact')
        P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x3F0, fh(401.0))], 'speed 401 > 400')
        P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x3F0, fh(400.0))], 'speed exactly 400 (not above)')
        for v in (10.5, -10.5, 10.0, -10.0):
            P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x50, fh(v))], 'car+0x50 = %g (spin limit +-10)' % v)
        P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x3F0, fh(401.0)), '%X:1:1' % (c + 0x640)], 'overspeed, crash byte already set')
        P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x3F0, fh(401.0)), '%X:1:2' % (c + 0x7CC), '80142B00:1:1'], 'overspeed, human, 0x80142B00 set: no crash')
        P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x3F0, fh(401.0)), '%X:1:2' % (c + 0x7CC), '80142B00:1:0'], 'overspeed, human, 0x80142B00 clear: crash')
        P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x3F0, fh(401.0)), '%X:1:1' % (c + 0x7CC)], 'overspeed, AI car (kind 1)')
        if mode != 6:
            P('crash_detect', st, 0, ['%X:4:%s' % (c + 0x3F0, fh(401.0)), '8014A110:4:6'], 'overspeed in game mode 6: no impact crash')
        # body impact, designed so the corner reduction decides the crash (docs/078 sec. 4):
        # quiet = no other crash condition (speed 0, car+0x50 0, no roof contact, crash byte 0,
        # AI kind); |car+0x10| = M, corners of magnitude C along x, n of them above lim*K
        kA0, kA4, kA8 = f32(m, 0x801243A0), f32(m, 0x801243A4), f32(m, 0x801243A8)
        kA4b = struct.unpack('>f', rd(m, 0x801243A5, 4))[0]; kA8b = struct.unpack('>f', rd(m, 0x801243A9, 4))[0]
        quiet = ['%X:4:%s' % (c + o, fh(v)) for o, v in ((0x3F0, 0.0), (0x50, 0.0), (0xE0, 0.0), (0xEC, 0.0), (0xC8, 0.0), (0xD4, 0.0))] + \
                ['%X:1:0' % (c + 0x640), '%X:1:1' % (c + 0x7CC)]
        def body(L, M, cs, why):
            pk = quiet + ['%X:4:%s' % (c + 0x63C, fh(L)), '%X:4:%s' % (c + 0x10, fh(M)), '%X:4:0' % (c + 0x14), '%X:4:0' % (c + 0x18)]
            for j, off in enumerate((0x64, 0x70, 0x7C, 0x88)):
                pk += ['%X:4:%s' % (c + off, fh(cs[j])), '%X:4:0' % (c + off + 4), '%X:4:0' % (c + off + 8)]
            P('crash_detect', st, 0, pk, 'body: ' + why)
        L = 1000.0
        cl = struct.unpack('>f', struct.pack('>f', L * kA0))[0]
        C = 400.0
        for n, K, Kb in ((4, kA4, kA4b), (3, kA8, kA8b)):
            red = n * C * K
            cs = [C] * n + [0.0] * (4 - n)
            for d, why in ((-50.0, 'reduced below the limit: no crash'), (50.0, 'still above: crash'), (0.0, 'reduced exactly to the limit')):
                body(L, L + red + d, cs, '%d corners, M = L + %d*C*K %+g: %s' % (n, n, d, why))
            if Kb == Kb and abs(Kb) < 1e6:   # between the true and a misread constant
                body(L, L + (n * C * K + n * C * Kb) / 2, cs, '%d corners, M between the K and K+1-byte reductions' % n)
            body(L, L + red - 10.0, [-C if j == 0 else v for j, v in enumerate(cs)], '%d corners, first corner along -x' % n)
        body(L, L + 2 * C * kA8 - 10.0, [C, C, 0.0, 0.0], '2 corners (no reduction): crash')
        body(L, L + 4 * C * kA4 - 10.0, [C, C, C, cl], '4th corner exactly lim*K (not above): 3-corner rule')
        body(L, L + 4 * C * kA4 - 10.0, [cl, C, C, C], '1st corner exactly lim*K')
        body(L, L + 3 * C * kA8 - 10.0, [C, cl, C, C], '2nd corner exactly lim*K')
        body(L, L + 3 * C * kA8 - 10.0, [C, C, cl, C], '3rd corner exactly lim*K')
        body(L, L + 4 * C * kA4 - 10.0, [C, C, C, (L + 1.0) * kA0], 'corner between lim*K and lim+K')
        body(L, L + 4 * C * kA4 - 10.0, [C, C, C, L * kA0 * 0.999], '4th corner just below lim*K')
        body(L, L + 1.0, [100.0] * 4, '4 corners below lim*K: no reduction, crash')
        # a limit whose lim*K is a corner magnitude 0x8008B3C8 returns exactly (sqrt(x*x) == x in f32)
        f = lambda x: struct.unpack('>f', struct.pack('>f', x))[0]
        Le = None
        for cand in range(800, 1400):
            ce = f(f(float(cand)) * kA0)
            if f(math.sqrt(f(ce * ce))) == ce: Le, cle = float(cand), ce; break
        if Le is not None:
            for j in range(4):
                cs = [C] * 4; cs[j] = cle
                body(Le, Le + 3 * C * kA8 + 5.0, cs, 'corner %d exactly lim*K (|v| == lim*K): 3 above, crash; 4 if <=' % j)
        body(L, L, [0.0] * 4, '|car+0x10| exactly the limit (not above)')
        body(L, L + 1.0, [0.0] * 4, '|car+0x10| just above the limit: crash')
        # crash byte already 2 (not 1): impact must not rewrite it; 0x641 clear
        P('crash_detect', st, 0, quiet + ['%X:4:%s' % (c + 0x3F0, fh(401.0)), '%X:1:2' % (c + 0x640), '%X:1:0' % (c + 0x641)], 'overspeed, crash byte 2 already: kept')
        P('crash_detect', st, 0, quiet + ['%X:4:%s' % (c + 0x3F0, fh(401.0)), '%X:1:0' % (c + 0x640), '%X:1:5' % (c + 0x641)], 'overspeed, crash byte 0, 0x641 set')
        # rec stride: car 1 out of the race (rec+0x359), the next byte clear
        r1 = rec(1); c1_ = car(1)
        P('crash_detect', st, 1, ['%X:1:1' % (r1 + 0x359), '%X:1:0' % (r1 + 0x35A), '%X:4:%s' % (c1_ + 0x3F0, fh(401.0)), '%X:1:0' % (c1_ + 0x640)], 'car 1 out (rec+0x359), overspeed: early out')
        P('crash_detect', st, 1, ['%X:1:0' % (r1 + 0x359), '%X:1:1' % (r1 + 0x35A), '%X:4:%s' % (c1_ + 0x3F0, fh(401.0)), '%X:1:0' % (c1_ + 0x640)], 'car 1 in, rec+0x35A set, overspeed: crash')
        # roof boundaries, one pair at a time (r 1 <-> 2 decides at speed 30, 0x2FC >= [AC])
        R = lambda off, v: '%X:4:%s' % (c + off, fh(v))
        rq = quiet + [R(0x2FC, rAC + 1.0), R(0x3F0, 30.0)]
        for off in (0xE0, 0xEC, 0xC8, 0xD4):
            P('crash_detect', st, 0, quiet + [R(off, -700.0), R(0x2FC, rAC - 1.0), R(0x3F0, 4.0)], 'roof: car+0x%X exactly -700 alone (not below)' % off)
        for a, b, oa, ob in ((0x5F0, 0x5F4, 0x5EC, 0x5F8), (0x5EC, 0x5F8, 0x5F0, 0x5F4)):
            for va, vb in ((3.0, 4.0), (5.0, 4.0), (4.0, 3.0), (4.0, 5.0), (4.0, 6.0), (4.0, 7.0), (6.0, 4.0), (4.0, 4.0)):
                P('crash_detect', st, 0, rq + [R(0xE0, -701.0), R(a, va), R(b, vb), R(oa, 0.0), R(ob, 0.0)],
                  'roof pair 0x%X/0x%X = %g/%g alone, speed 30' % (a, b, va, vb))
        P('crash_detect', st, 0, quiet + [R(0x2FC, rAC - 1.0), R(0x3F0, 4.0)], 'no roof contact (r = 0), slow, 0x2FC < [AC]')
        P('crash_detect', st, 0, quiet + [R(0xE0, -701.0), R(0x2FC, rAC), R(0x3F0, 4.0)], 'roof r=1, 0x2FC exactly [AC]')
        rB1 = struct.unpack('>f', rd(m, 0x801243B1, 4))[0]
        for v2, why in ((rB0, 'exactly [B0]'), ((rB0 + rB1) / 2 if rB1 == rB1 and abs(rB1) < 1e6 else rB0 * 0.5, 'between [B0] and the misread word')):
            P('crash_detect', st, 0, quiet + [R(0xE0, -701.0), R(0x5F0, 4.0), R(0x5F4, 4.0), R(0x2FC, v2), R(0x3F0, 60.0)], 'roof r=2, 0x2FC %s, speed 60' % why)
        P('crash_detect', st, 0, quiet + [R(0xE0, -701.0), R(0x5F0, 4.0), R(0x5F4, 4.0), R(0x2FC, rB0 - 1.0), R(0x3F0, 100.0)], 'roof r=2, speed exactly 100')
        P('crash_detect', st, 0, quiet + [R(0xE0, -701.0), R(0x5F0, 4.0), R(0x5F4, 4.0), R(0x2FC, rAC + 1.0), R(0x3F0, 40.0)], 'roof r=2, speed exactly 40')
        # roof
        R = lambda off, v: '%X:4:%s' % (c + off, fh(v))
        for off in (0xE0, 0xEC, 0xC8, 0xD4):
            P('crash_detect', st, 0, [R(off, -701.0), R(0x2FC, rAC - 1.0), R(0x3F0, 4.0), '%X:1:0' % (c + 0x640)], 'roof: car+0x%X < -700, 0x2FC < [0x801243AC], speed 4 -> crash' % off)
        P('crash_detect', st, 0, [R(0xE0, -700.0), R(0xEC, 0.0), R(0xC8, 0.0), R(0xD4, 0.0), R(0x2FC, rAC - 1.0), R(0x3F0, 4.0)], 'roof: exactly -700 (not below): r = 0')
        base = [R(0xE0, -701.0), '%X:1:0' % (c + 0x640)]
        P('crash_detect', st, 0, base + [R(0x2FC, rAC - 1.0), R(0x3F0, 4.0), '%X:1:1' % (c + 0x640)], 'roof r>0 slow, crash already set: return')
        P('crash_detect', st, 0, base + [R(0x2FC, rAC + 1.0), R(0x3F0, 4.0)], 'roof r=1, 0x2FC >= [0x801243AC]')
        P('crash_detect', st, 0, base + [R(0x2FC, rAC - 1.0), R(0x3F0, 5.0)], 'roof r=1, speed exactly 5 (not below)')
        for a5f0, a5f4, a5ec, a5f8, why in ((4.0, 4.0, 0.0, 0.0, 'r=2 (5F0/5F4)'), (0.0, 0.0, 4.0, 4.0, 'r=2 (5EC/5F8)'),
                                           (4.0, 4.0, 4.0, 4.0, 'r=3'), (4.0, 6.0, 4.0, 2.0, 'second of each pair out'),
                                           (3.0, 4.0, 5.0, 4.0, 'boundaries 3 / 5 (open interval)'),
                                           (6.0, 4.0, 2.0, 4.0, 'first of each pair out'),
                                           (4.0, 2.0, 4.0, 2.0, 'second of each pair below 3'),
                                           (4.0, 4.0, 4.0, 6.0, '5F8 above 5')):
            pk = base + [R(0x5F0, a5f0), R(0x5F4, a5f4), R(0x5EC, a5ec), R(0x5F8, a5f8)]
            P('crash_detect', st, 0, pk + [R(0x2FC, rAC + 1.0), R(0x3F0, 30.0)], 'roof %s, speed 30 < 40' % why)
            P('crash_detect', st, 0, pk + [R(0x2FC, rAC + 1.0), R(0x3F0, 40.0)], 'roof %s, speed 40, 0x2FC >= [AC]' % why)
            P('crash_detect', st, 0, pk + [R(0x2FC, rB0 - 1.0), R(0x3F0, 60.0)], 'roof %s, speed 60 < 100, 0x2FC < [B0]' % why)
            P('crash_detect', st, 0, pk + [R(0x2FC, rB0 - 1.0), R(0x3F0, 100.0)], 'roof %s, speed 100 (0x641 only)' % why)
            P('crash_detect', st, 0, pk + [R(0x2FC, rB0 + 1.0), R(0x3F0, 60.0)], 'roof %s, speed 60, 0x2FC >= [B0]' % why)
        P('crash_detect', st, 0, base + [R(0x5F0, 4.0), R(0x5F4, 4.0), R(0x2FC, rAC + 1.0), R(0x3F0, 30.0), '%X:1:1' % (c + 0x640)], 'roof r=2 speed 30, crash set: return')
        P('crash_detect', st, 0, base + [R(0x5F0, 4.0), R(0x5F4, 4.0), R(0x2FC, rB0 - 1.0), R(0x3F0, 60.0), '%X:1:1' % (c + 0x640)], 'roof r=2 speed 60, crash set: 0x641 only')
        if mode == 6:
            P('crash_detect', st, 0, base + [R(0x2FC, rAC - 1.0), R(0x3F0, 4.0)], 'roof crash in mode 6: overlay 0x803914B4(slot, slot, -1)')
            P('crash_detect', st, 1, ['%X:4:%s' % (car(1) + 0xE0, fh(-701.0)), '%X:1:0' % (car(1) + 0x640), '%X:4:%s' % (car(1) + 0x2FC, fh(rAC - 1.0)), '%X:4:%s' % (car(1) + 0x3F0, fh(4.0))], 'roof crash, car 1, mode 6 overlay')
        # --- crash_wreck_timer --------------------------------------------
        for i in (0, 1):
            c, r = car(i), rec(i)
            t = f32(m, c + 0x714)
            T = lambda w358, extra, why: P('crash_wreck_timer', st, i, ['%X:1:%X' % (r + 0x358, w358 & 0xFF)] + extra, why)
            T(0, ['%X:1:1' % (c + 0x640), '%X:1:0' % (r + 0x359)], 'state 0, crash set -> 1 (camera, rec+0xED, stamp)')
            T(0, ['%X:1:0' % (c + 0x640), '%X:1:0' % (r + 0x359)], 'state 0, no crash')
            T(0, ['%X:1:1' % (c + 0x640), '%X:1:1' % (r + 0x359)], 'state 0, crash, rec+0x359 > 0: nothing')
            T(0, ['%X:1:1' % (c + 0x640), '%X:1:FF' % (r + 0x359)], 'state 0, crash, rec+0x359 < 0: -> 1')
            for lim, md in ((2.25, 6), (3.5, 0)):
                mp = ['8014A110:4:%X' % md] if (md == 6) != (mode == 6) else []
                for d, why in ((lim + 0.5, 'past'), (lim, 'exactly at (not past)'), (lim - 0.5, 'before')):
                    T(1, mp + ['%X:4:%s' % (r + 0x10C, fh(t - d))], 'state 1, mode %d, %s %.2f s' % (md, why, lim))
            for w in (2, 3, 4, -1):
                T(w, ['%X:1:1' % (c + 0x640)], 'state %d: nothing' % w)
    # --- crash_effect_spawn: direct calls a=slot,type,alt,vec + pokes (before the call) ---
    def E(st, slot, typ, alt, vec, pokes, why):
        pk = (' poke=' + ','.join(pokes)) if pokes else ''
        pert.append('crash_effect_spawn ${DUMPS}/crash10/states/%s a=%X,%X,%X,%X%s # type %d: %s' % (st, slot, typ, alt, vec, pk, typ, why))
    for st in pick[:4] + [s for s in states if s.startswith('flip')][:2]:
        m = mem[st]
        for slot in (0, 1):
            r, c = rec(slot), car(slot)
            spd = lambda v: '%X:2:%04X' % (r + 0xF8, (v * 4) & 0xFFFF)
            on = '80143F14:1:1'
            vec = r + 0x2C          # three floats of the record (offsets along the body axes)
            for typ in range(8):
                for v, why in ((5, 'speed 5 (< 10)'), (40, 'speed 40'), (90, 'speed 90 (>= 85)'), (105, 'speed 105 (>= 100)'),
                               (120, 'speed 120 (>= 115)'), (160, 'speed 160 (>= 150)'), (-120, 'speed -120 (abs)')):
                    E(st, slot, typ, 0, vec, [on, spd(v), '%X:2:0' % (c + 0x61C + 2 * typ)], why)
                E(st, slot, typ, 0, vec, ['80143F14:1:0', spd(120)], '0x80143F14 clear')
                E(st, slot, typ, 1, vec, [on, spd(120)], 'alt -> 0x8008E408')
                E(st, slot, typ, 0, vec, [on, spd(120), '%X:2:8' % (c + 0x61C + 2 * typ)], 'sub 8')
                E(st, slot, typ, 0, vec, [on, spd(120), '%X:2:1' % (c + 0x61C + 2 * typ)], 'sub 1 (colour)')
                E(st, slot, typ, 0, vec, [on, spd(120), '8014A108:2:3'], '3 humans')
                E(st, slot, typ, 0, vec, [on, spd(120), '8014A108:2:1'], '1 human')
                E(st, slot, typ, 0, vec, [on, spd(120), '80156994:1:1'], '0x80156994 set (random model)')
                for vn in (2, 6, 0xFF):
                    E(st, slot, typ, 0, vec, [on, spd(120), '80156994:1:0', '8014978C:1:%X' % vn], '0x80156994 clear, venue byte %02X' % vn)
                E(st, slot, typ, 1, vec, ['80143F14:1:0', spd(120)], '0x80143F14 clear, alt')
                E(st, slot, typ, 0, vec, [on, spd(120), '8014978C:1:6'], 'venue 6 (random model)')
                E(st, slot, typ, 0, vec, [on, spd(120), '8014978C:1:FF'], 'venue -1 (random model)')
                for mk, ms in ((0, 0), (2, 1), (3, 2), (-1, 0)):
                    E(st, slot, typ, 0, vec, [on, spd(120), '%X:1:%X' % (r + 0x35C, mk & 0xFF), '%X:1:%X' % (r + 0x35D, ms)], 'mark %d state %d' % (mk, ms))
                for cc in range(4):
                    E(st, slot, typ, 0, vec, [on, spd(120), '%X:1:%X' % (0x80111299 + slot * 13 + m[(c + 8) & 0x7FFFFF], cc)], 'colour class %d' % cc)
            for bits in (0x40, 0x80, 0x80000, 0x00, 0xC0):
                for hum in (1, 3):
                    E(st, slot, 4, 0, vec, [on, spd(120), '%X:4:%X' % (0x801392D8 + slot * 4, bits), '8014A108:2:%X' % hum], 'flags %X humans %d' % (bits, hum))
            for bits in (0x20, 0x10, 0x30):
                E(st, slot, 4, 0, vec, [on, spd(120), '%X:4:%X' % (0x801392D8 + slot * 4, bits)], 'flags %X (0x20 / 0x10 set)' % bits)
            for fade in (0x30, 0x37, 0x38, 0xFF, 0x01):
                E(st, slot, 4, 0, vec, [on, spd(120), '%X:1:%X' % (0x8013A020 + slot, fade), '%X:4:20' % (0x801392D8 + slot * 4)], 'fade byte %02X' % fade)
            for typ, bit in ((0, 1), (1, 2), (2, 4), (3, 8), (6, 0x1000), (7, 0x2000)):
                E(st, slot, typ, 0, vec, [on, spd(120), '%X:4:%X' % (0x801392D8 + slot * 4, bit)], 'flag bit %X already set' % bit)
                E(st, slot, typ, 0, vec, [on, spd(120), '%X:4:0' % (0x801392D8 + slot * 4)], 'flag bit %X clear' % bit)
            for typ, bit in ((6, 0x4000), (7, 0x8000)):
                for v in (40, 160):
                    E(st, slot, typ, 0, vec, [on, spd(v), '%X:4:%X' % (0x801392D8 + slot * 4, bit)], 'trail bit %X set (count +5), speed %d' % (bit, v))
                    E(st, slot, typ, 0, vec, [on, spd(v), '%X:4:%X' % (0x801392D8 + slot * 4, bit | 0x1000 | 0x2000)], 'trail bit %X + toggles, speed %d' % (bit, v))
            E(st, slot, 8, 0, vec, [on, spd(120)], 'type 8 (outside the jump table)')
            # zero-length trail: the stored previous point equals the new one (f32 arithmetic of
            # the type 6 / 7 position, statement order of crash_effect.c / the ROM)
            fz = lambda x: struct.unpack('>f', struct.pack('>f', x))[0]
            R_ = lambda o: f32(m, r + o)
            for typ, bit, o, ca in ((6, 0x4000, 0, 0x80123998), (7, 0x8000, 0xC, 0x8012399C)):
                c0, c1 = f32(m, 0x80123994), f32(m, ca)
                v0, v1, v2 = R_(0x2C), R_(0x30), R_(0x34)          # vec = rec+0x2C
                x, y, z = R_(8), R_(0xC), R_(0x10)
                x = fz(fz(v1 * R_(0x38)) + x); y = fz(fz(v1 * R_(0x3C)) + y); z = fz(fz(v1 * R_(0x40)) + z)
                x = fz(fz(v2 * R_(0x44)) + x); y = fz(fz(v2 * R_(0x48)) + y); z = fz(fz(v2 * R_(0x4C)) + z)
                x = fz(fz(R_(0x44) * c0) + x); y = fz(fz(R_(0x48) * c0) + y); z = fz(fz(R_(0x4C) * c0) + z)
                x = fz(fz(v0 * R_(0x2C)) + x); y = fz(fz(v0 * R_(0x30)) + y); z = fz(fz(v0 * R_(0x34)) + z)
                x = fz(fz(R_(0x2C) * c1) + x); y = fz(fz(R_(0x30) * c1) + y); z = fz(fz(R_(0x34) * c1) + z)
                x = fz(fz(R_(0x38) * 0.5) + x); y = fz(fz(R_(0x3C) * 0.5) + y); z = fz(fz(R_(0x40) * 0.5) + z)
                tr = 0x8013C098 + slot * 24 + o
                E(st, slot, typ, 0, vec, [on, spd(40), '%X:4:%X' % (0x801392D8 + slot * 4, bit)] +
                  ['%X:4:%s' % (tr + 4 * k, fh(v)) for k, v in enumerate((x, y, z))], 'trail, previous point == new point (length 0)')
                E(st, slot, typ, 0, vec, [on, spd(40), '%X:4:%X' % (0x801392D8 + slot * 4, bit)] +
                  ['%X:4:%s' % (tr + 4 * k, fh(v + 3.0 * (k + 1))) for k, v in enumerate((x, y, z))], 'trail, previous point offset (3, 6, 9)')
            E(st, slot, 6, 0, vec, [on, spd(120), '%X:4:4000' % (0x801392D8 + slot * 4)] +
              ['%X:4:0' % (0x8013C098 + slot * 24 + 4 * k) for k in range(3)], 'trail, previous point at the origin')

    # mode 4 (stunt): the stunt overlay's 0x803914B4 is resident only in a stunt state
    # (docs/066 sec. 4 table: overlay code is resident only in its own mode's dumps)
    for st in ('m64-stunt/stunt1_t02.bin',):
        p = os.path.join(DUMPS, st)
        if not os.path.exists(p): continue
        m = open(p, 'rb').read()
        if len(m) != 0x800000: continue
        rAC = f32(m, 0x801243AC); c = car(0)
        R = lambda off, v: '%X:4:%s' % (c + off, fh(v))
        for why, pk in (('roof r>0 slow', [R(0xE0, -701.0), R(0x2FC, rAC - 1.0), R(0x3F0, 4.0)]),
                        ('roof r=2 speed 30', [R(0xE0, -701.0), R(0x5F0, 4.0), R(0x5F4, 4.0), R(0x2FC, rAC + 1.0), R(0x3F0, 30.0)]),
                        ('roof r=2 speed 60 < 100', [R(0xE0, -701.0), R(0x5F0, 4.0), R(0x5F4, 4.0), R(0x2FC, f32(m, 0x801243B0) - 1.0), R(0x3F0, 60.0)])):
            pert.append('crash_detect ${DUMPS}/%s a=car:0 cap=800E3724 ppoke=%s,%X:1:0 # mode 4 (stunt state): %s -> overlay 0x803914B4' % (st, ','.join(pk), c + 0x640, why))
    open(os.path.join(HERE, 'cases_crash_real.txt'), 'w').write('# GENERATED by gen_cases_crash.py (docs/078)\n' + '\n'.join(real) + '\n')
    open(os.path.join(HERE, 'cases_crash_pert.txt'), 'w').write('# GENERATED by gen_cases_crash.py (docs/078)\n' + '\n'.join(pert) + '\n')
    print('real %d, pert %d' % (len(real), len(pert)))


if __name__ == '__main__':
    main()
