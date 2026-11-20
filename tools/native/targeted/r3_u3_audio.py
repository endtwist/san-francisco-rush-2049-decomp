#!/usr/bin/env python3
"""tools/native/targeted/r3_u3_audio.py -- targeted cases (entry only; the reference records the result) for the audio units of round 3
(U3-pointers-audio): the MusyX 3D emitter units and the units after them that no session reaches (or reaches only with an empty list).

  r3_u3_audio.py --cases DIR --ref-tree TREE [FUNCTION ...]

For each function the seeds below state the arguments, the words the call reads and the callee calls it makes (the callees are answered
from the log: every one of them is a registry function of its own); seed_cases.py's machinery has the reference (the unconverted port) run
each seed and keeps the record it wrote as DIR/targeted/<ADDR>.dcc. Nothing in a seed is an expectation: where a seed has to declare a
callee call's arguments, they are computed here from the entry words the way the function computes them (operands are small integers
and dyadic fractions, exact in float32, so a fused multiply-add changes nothing). No address here is ROM data."""
import argparse
import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import dcc_lib as D  # noqa: E402
import seed_cases as S  # noqa: E402
import r2_b4_lib as L  # noqa: E402

SP = 0x8081A000
M32 = 0xFFFFFFFF
fb, bf, f32 = L.fb, L.bf, L.f32


def kf(addr, args, ret=0, chg=(), retf=None):
    """a callee call with ('i', v) / ('f', x) arguments, an integer return `ret` or a float return `retf`"""
    k = L.kid_args(D, addr, args, chg)
    if retf is not None:
        k['ret'] = (0, 0, fb(retf), 0)
    else:
        k['ret'] = (ret & M32, 0, 0, 0)
    return k


# ---- the 3D sound state (game/audio/musyx/s3d_*.c): the emitter list head at 0x8004FD50, the listener list head at 0x8004FD54, the group
# table (12-byte records from 0x8004FDA0: identifier, start queue, running list), the start-queue nodes (28 bytes from 0x8004FF28), the
# running nodes (12 bytes from 0x800502B0) and the three byte counters
S3D = 0x8004FD50
GROUP0, LARGE0, SMALL0 = 0x8004FDA0, 0x8004FF28, 0x800502B0
GROUP_COUNT, QUEUE_COUNT, RUN_COUNT = 0x8004FF20, 0x800502A8, 0x80050430
SKEYOFF, SFX_VOL, SFX_PAN, SFX_SPAN, SFX_DOP, SFXSTART = 0x8001B8C4, 0x8001B7C0, 0x8001B29C, 0x8001B3A0, 0x8001B4A4, 0x8001B1D0
CLAMP7, CLAMP14, FXCHECK, SQRTF = 0x8001CC9C, 0x8001CCC0, 0x800201D0, 0x8000E3C0
CALC, STARTADD, RUNADD, FXPARAMS, EMSTART = 0x8001C860, 0x8001DA74, 0x8001D944, 0x8001CCDC, 0x8001DC08
SHUTDOWN, REMOVE, APPLYMAT, NORMVEC = 0x8001D084, 0x8001D4CC, 0x80024BF0, 0x80024C9C
DISABLE, ENABLE = 0x80014594, 0x800145DC
ENGINE_INIT = None            # set below: the word that holds snd_engine.initialized


def group(i):
    return GROUP0 + 12 * i


def large(i):
    return LARGE0 + 28 * i


def small(i):
    return SMALL0 + 12 * i


def emitter(words, e, nxt=0, prev=0, flags=0, pos=(0.0, 0.0, 0.0), vel=(0.0, 0.0, 0.0), maxd=0.0, vmax=0.0, vmin=0.0, curve=0.0,
            handle=M32, grp=0, sound=0, counter=0, fade=0.0):
    words[e] = nxt
    words[e + 4] = prev
    words[e + 8] = flags
    for k in range(3):
        words[e + 12 + 4 * k] = fb(pos[k])
        words[e + 24 + 4 * k] = fb(vel[k])
    words[e + 36] = fb(maxd)
    words[e + 40] = fb(vmax)
    words[e + 44] = fb(vmin)
    words[e + 48] = fb(curve)
    words[e + 52] = handle & M32
    words[e + 56] = grp
    words[e + 60] = ((sound & 0xFFFF) << 16) | (counter & 0xFFFF)
    words[e + 64] = fb(fade)
    return words


def counts(words, groups=0, queue=0, running=0):
    words[GROUP_COUNT] = groups << 24
    words[QUEUE_COUNT] = queue << 24
    words[RUN_COUNT] = running << 24
    return words


def f2i_u32(x):
    """pp_f2i_u32 of an exactly representable value: truncation, negative -> 0xFFFFFFFF (the game's conversion)"""
    w = int(x)
    return M32 if w < 0 else w


# ---- s3d_emitter_shutdown(emitter)
def s3d_emitter_shutdown(D):
    out = []
    E, N, P = 0x80300000, 0x80300100, 0x80300200
    n = 0
    for nxt in (0, N):
        for prev in (0, P):
            for flags in (0x1234567, 0x0001FFFF, 0xFFFFFFFF, 0):
                for handle in (M32, 5, 0):
                    n += 1
                    w = {}
                    emitter(w, E, nxt=nxt, prev=prev, flags=flags, handle=handle)
                    w[N + 4] = 0x11111111
                    w[P] = 0x22222222
                    w[S3D] = E if prev == 0 else P
                    kids = [kf(SKEYOFF, [('i', handle)], 0)] if handle != M32 else []
                    out.append({'args': [E], 'words': w, 'kids': kids})
    return out


# ---- s3d_fx_params_set(emitter, vol, xPan, yPan, zPan, doppler)
def s3d_fx_params_set(D):
    out = []
    E = 0x80300000
    vals = [(0.5, 0.25, 0.0, -0.5, 1.0), (1.0, -1.0, 2.0, 1.0, 0.0), (0.0, 0.0, 0.0, 0.0, 0.0), (2.0, 1.0, 5.0, -1.0, 4.0),
            (0.75, 3.0, 1.0, 3.0, 8.0), (0.125, -0.5, -3.0, 0.5, 0.5), (1.5, -4.0, 0.0, 4.0, 0.25)]
    for flags in (0, 1048576, 0x100001, 0xFFEFFFFF):
        for fade in (0.0, 0.5, 1.0):
            for handle in (7, 0x10001, M32):
                for (vol, xp, yp, zp, dop) in vals:
                    w = {}
                    emitter(w, E, flags=flags, handle=handle, fade=fade)
                    a_vol = f32(f32(fade * vol) * 127.0) if flags & 1048576 else f32(vol * 127.0)
                    a_pan = f32(f32(1.0 + xp) * 64.0)
                    a_span = f32(f32(1.0 - zp) * 64.0)
                    a_dop = f32(dop * 8192.0)
                    kids = []
                    # each argument is the value the previous clamp call returned (the clamp is a callee: its answer is declared)
                    r1, r2, r3, r4 = (int(abs(a_vol)) & 0x7F), 63, 127, 0x3FFF & f2i_u32(a_dop)
                    kids.append(kf(CLAMP7, [('i', f2i_u32(a_vol) & 0xFF)], r1))
                    kids.append(kf(SFX_VOL, [('i', handle), ('i', r1 & 0xFF)], 0))
                    kids.append(kf(CLAMP7, [('i', f2i_u32(a_pan) & 0xFF)], r2))
                    kids.append(kf(SFX_PAN, [('i', handle), ('i', r2 & 0xFF)], 0))
                    kids.append(kf(CLAMP7, [('i', f2i_u32(a_span) & 0xFF)], r3))
                    kids.append(kf(SFX_SPAN, [('i', handle), ('i', r3 & 0xFF)], 0))
                    kids.append(kf(CLAMP14, [('i', f2i_u32(a_dop))], r4))
                    kids.append(kf(SFX_DOP, [('i', handle), ('i', r4 & 0xFFFF)], 0))
                    out.append({'args': [E, ('f', fb(vol)), ('f', fb(xp)), ('f', fb(yp)), ('f', fb(zp)), ('f', fb(dop))], 'words': w, 'kids': kids})
    return out


# ---- s3d_running_emitter_add(emitter, distance): no callee
def s3d_running_emitter_add(D):
    out = []
    E = 0x80300000
    # an empty table: the group is created; a group that exists (found at index 0, 1, 31); distances against nodes already in the list
    for groups, found_at, gid in ((0, None, 7), (1, None, 7), (1, 0, 7), (3, 0, 7), (3, 1, 7), (3, 2, 7), (3, None, 9), (31, 30, 7), (31, None, 7), (32, 31, 7),
                                  (32, 0, 7), (5, 2, 0), (5, None, 0)):
        for run in (0, 31):
            for dists in ([], [4.0], [1.0, 3.0], [2.0, 2.0], [3.0, 1.0]):
                for dist in (0.5, 2.0, 3.0, 5.0):
                    if run + 1 > 32:
                        continue
                    w = {}
                    emitter(w, E, grp=gid)
                    counts(w, groups=groups, running=run)
                    for g in range(groups):
                        w[group(g)] = gid if g == found_at else 100 + g
                        w[group(g) + 4] = 0
                        w[group(g) + 8] = 0
                    target = found_at if found_at is not None else groups
                    if target < 32 and dists:
                        # the group's running list is made of nodes 0.. len(dists)-1 of the node array (ascending order as the game keeps it)
                        base = 0
                        if found_at is not None:
                            w[group(found_at) + 8] = small(base)
                            for k, d in enumerate(dists):
                                w[small(base + k)] = small(base + k + 1) if k + 1 < len(dists) else 0
                                w[small(base + k) + 4] = fb(d)
                                w[small(base + k) + 8] = E
                    out.append({'args': [E, ('f', fb(dist))], 'words': w, 'kids': []})
    return out


# ---- s3d_starting_emitter_add(emitter, distance, first, second, third, fourth): no callee
def s3d_starting_emitter_add(D):
    out = []
    E = 0x80300000
    for groups, found_at, gid in ((0, None, 7), (1, None, 7), (1, 0, 7), (3, 1, 7), (3, 2, 7), (3, None, 9), (31, None, 7), (32, 31, 7), (32, None, 7),
                                  (32, 0, 7), (4, None, 0)):
        for queue in (0, 5, 32):
            for dists in ([], [5.0], [5.0, 3.0], [2.0, 2.0], [1.0, 3.0]):
                for dist in (0.5, 3.0, 6.0):
                    w = {}
                    emitter(w, E, grp=gid)
                    counts(w, groups=groups, queue=queue)
                    for g in range(groups):
                        w[group(g)] = gid if g == found_at else 100 + g
                        w[group(g) + 4] = 0
                        w[group(g) + 8] = 0
                    if found_at is not None and dists and queue >= len(dists):
                        w[group(found_at) + 4] = large(0)
                        for k, d in enumerate(dists):
                            w[large(k)] = large(k + 1) if k + 1 < len(dists) else 0
                            w[large(k) + 4] = fb(d)
                    out.append({'args': [E, ('f', fb(dist)), ('f', fb(1.0)), ('f', fb(2.0)), ('f', fb(3.0)), ('f', fb(4.0))], 'words': w, 'kids': []})
    return out


ENGINE = 0x8002C630           # snd_engine.initialized (byte 0 of the word)


def chain(words, base, flags_list, handles, head=True, step=0x100, **kw):
    """emitters base, base+step, ... linked in order; the list head word points at the first"""
    addrs = [base + step * i for i in range(len(flags_list))]
    for i, (fl, h) in enumerate(zip(flags_list, handles)):
        emitter(words, addrs[i], nxt=addrs[i + 1] if i + 1 < len(addrs) else 0, prev=addrs[i - 1] if i else 0, flags=fl, handle=h, **kw)
    if head:
        words[S3D] = addrs[0] if addrs else 0
    return addrs


# ---- sndRemoveEmitter(emitter)
def sndRemoveEmitter(D):
    out = []
    E, N, P = 0x80300000, 0x80300100, 0x80300200
    for engine in (0, 1, 2, 255):
        for nxt in (0, N):
            for prev in (0, P):
                for flags in (0x1234567, 0x0001FFFF):
                    for handle in (M32, 5):
                        w = {ENGINE: engine << 24}
                        emitter(w, E, nxt=nxt, prev=prev, flags=flags, handle=handle)
                        w[N + 4] = 0x11111111
                        w[P] = 0x22222222
                        w[S3D] = E if prev == 0 else P
                        kids = []
                        if engine & 0xFF:
                            kids.append(kf(DISABLE, [], 0))
                            if handle != M32:
                                kids.append(kf(SKEYOFF, [('i', handle)], 0))
                            kids.append(kf(ENABLE, [], 0))
                        out.append({'args': [E], 'words': w, 'kids': kids})
    return out


# ---- s3d_emitters_remove_all()
def s3d_emitters_remove_all(D):
    out = []
    base = 0x80300000
    for engine in (0, 1):
        for n in (0, 1, 2, 3, 5):
            for pat in range(3):
                handles = [M32 if (pat == 0 or (pat == 2 and i % 2 == 0)) else 10 + i for i in range(n)]
                w = {ENGINE: engine << 24}
                fl = [0x10003 + i for i in range(n)]
                chain(w, base, fl, handles)
                kids = []
                if engine:
                    for i in range(n):
                        kids.append(kf(DISABLE, [], 0))
                        if handles[i] != M32:
                            kids.append(kf(SKEYOFF, [('i', handles[i])], 0))
                        kids.append(kf(ENABLE, [], 0))
                out.append({'args': [], 'words': w, 'kids': kids})
    return out


LOWER, UPPER = bf(0x3DA3D70A), bf(0x3E19999A)       # the two thresholds of s3d_emitters_start (rodata words, compiled in the native code)


def up(x, k=1):
    return bf(fb(x) + k)


# ---- s3d_emitters_start(): groups with a start queue and a running pointer
def s3d_emitters_start(D):
    out = []
    EM = 0x80300000
    cnt = [0]

    def seed(groups, count=None):
        """groups: list of dict(active=[dists] or None, queue=[dict(dist, p, flags, counter, sound, handle_answer)])"""
        w = {}
        kids = []
        n_nodes = 0
        n_small = 0
        live = len(groups) if count is None else count
        for g, G in enumerate(groups):
            kids_g = kids if g < live else []
            w[group(g)] = 100 + g
            act = G['active']
            if act:
                w[group(g) + 8] = small(n_small)
                for k, d in enumerate(act):
                    w[small(n_small + k)] = small(n_small + k + 1) if k + 1 < len(act) else 0
                    w[small(n_small + k) + 4] = fb(d)
                first_small = n_small
                n_small += len(act)
            else:
                w[group(g) + 8] = 0
                first_small = None
            q = G['queue']
            w[group(g) + 4] = large(n_nodes) if q else 0
            active_i = 0 if act else None
            for k, e in enumerate(q):
                ea = EM + 0x100 * (n_nodes + k)
                node = large(n_nodes + k)
                w[node] = large(n_nodes + k + 1) if k + 1 < len(q) else 0
                w[node + 4] = fb(e['dist'])
                for j, p in enumerate(e['p']):
                    w[node + 8 + 4 * j] = fb(p)
                w[node + 24] = ea
                emitter(w, ea, flags=e['flags'], counter=e['counter'], sound=e['sound'], handle=0x77777777, fade=0.25, grp=100 + g)
                # the function's walk
                counter = e['counter']
                if active_i is not None:
                    diff = f32(e['dist'] - act[active_i])
                    if diff <= LOWER:
                        continue
                    if diff <= UPPER:
                        counter = (counter + 1) & 0xFFFF
                        if counter < 20:
                            continue
                    else:
                        counter = 0
                h = e['answer']
                kids_g.append(kf(SFXSTART, [('i', e['sound']), ('i', 127), ('i', 64)], h))
                if h != M32:
                    kids_g.append(kf(FXPARAMS, [('i', ea), ('f', e['dist'])] + [('f', p) for p in e['p']], 0))
                    if active_i is not None:
                        active_i = active_i + 1 if active_i + 1 < len(act) else None
            n_nodes += len(q)
        counts(w, groups=live, queue=n_nodes, running=n_small)
        w[0x8002D904] = 0x3E19999A      # the two thresholds: rodata the unconverted port reads (compiled into the native code)
        w[0x8002D908] = 0x3DA3D70A
        return {'args': [], 'words': w, 'kids': kids}

    def E(dist, p=(0.5, 0.25, 0.125, 2.0), flags=0x20000, counter=0, sound=0x30, answer=9):
        cnt[0] += 1
        return dict(dist=dist, p=p, flags=flags, counter=counter, sound=sound + cnt[0] % 5, answer=answer)
    out.append(seed([]))
    # one group, no active entry: every queued emitter starts (handle answers: success and failure)
    for ans in (9, M32):
        for k in (1, 2, 3):
            out.append(seed([dict(active=None, queue=[E(1.0 + i, answer=ans) for i in range(k)])]))
    out.append(seed([dict(active=None, queue=[E(3.0, answer=9), E(2.0, answer=M32), E(1.0, answer=9)])]))
    # an active entry: the margin at, below and above both thresholds, the counter at 18, 19, 20 and 0xFFFF
    for margin in (LOWER, up(LOWER, -1), up(LOWER, 1), UPPER, up(UPPER, -1), up(UPPER, 1), 0.0, 1.0, -1.0):
        for counter in (0, 18, 19, 20, 0xFFFF):
            for ans in (9, M32):
                out.append(seed([dict(active=[2.0], queue=[E(f32(2.0 + margin), counter=counter, answer=ans)])]))
    # an active list consumed by the starts: the running pointer moves on after each success and stops at the end of the list
    for act in ([2.0, 3.0], [1.0, 2.0, 3.0]):
        out.append(seed([dict(active=act, queue=[E(f32(a + 1.0), answer=9) for a in act] + [E(7.0, answer=9)])]))
        out.append(seed([dict(active=act, queue=[E(f32(a + 1.0), answer=M32) for a in act])]))
        out.append(seed([dict(active=act, queue=[E(f32(act[0] + 1.0), answer=9), E(f32(act[0] + 1.0), counter=25, answer=9),
                                                 E(f32(act[1] + 1.0), counter=19, answer=9), E(9.0, answer=M32)])]))
    # several groups: counts, empty queues, an active list in one and none in the next
    out.append(seed([dict(active=[1.0], queue=[E(5.0)]), dict(active=None, queue=[E(2.0), E(3.0, answer=M32)]), dict(active=[4.0], queue=[])]))
    out.append(seed([dict(active=None, queue=[]), dict(active=[0.5], queue=[E(0.55, counter=30), E(9.0)]), dict(active=[2.0, 3.0], queue=[E(4.0)])]))
    out.append(seed([dict(active=[1.0], queue=[E(1.0 + 0.125 * j, counter=j * 7) for j in range(6)])]))
    for flg in (0, 2, 0xFFFFFFFF, 0x20002, 0x100000):
        out.append(seed([dict(active=None, queue=[E(1.0, flags=flg, answer=M32)])]))
    # the margin exactly at each threshold (the active distance 0.0 keeps the subtraction exact), with the counter on both sides of 20
    for margin in (LOWER, UPPER):
        for counter in (0, 18, 19, 20):
            out.append(seed([dict(active=[0.0], queue=[E(margin, counter=counter)])]))
    # a group record beyond the group count is not walked
    out.append(seed([dict(active=None, queue=[E(1.0)]), dict(active=None, queue=[E(2.0)])], count=1))
    out.append(seed([dict(active=None, queue=[]), dict(active=[0.5], queue=[E(3.0)])], count=1))
    return out


def sqrt32(x):
    return f32(math.sqrt(x))


# ---- s3d_emitter_calc(emitter, &vol, &dop, &px, &py, &pz): listeners at 0x80310000 + 0x100 * i
def s3d_emitter_calc(D):
    out = []
    EA = 0x80300000
    LS = 0x80310000
    OUT = SP + 0x200                   # the five result words (the caller's frame in the real game)
    FP = ((SP - 0xC8) & ~7) + 0xA0      # vec

    def seed(e, ls, ans):
        """e: dict of emitter fields; ls: list of listener dicts; ans: list of (apply_result, normalized or None) per listener"""
        w = {}
        emitter(w, EA, flags=e['flags'], pos=e['pos'], vel=e['vel'], maxd=e['maxd'], vmax=e['vmax'], vmin=e['vmin'], curve=e['curve'])
        for i, l in enumerate(ls):
            a = LS + 0x100 * i
            if i < len(ans) and ans[i][0] is not None:
                # the matrix is the identity with the translation that moves the emitter's position to the wanted vector (the callee runs for real)
                l = dict(l, mat=[1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0] + [f32(ans[i][0][k] - e['pos'][k]) for k in range(3)])
            w[a] = LS + 0x100 * (i + 1) if i + 1 < len(ls) else 0
            w[a + 4] = 0
            w[a + 8] = l['flags']
            for k in range(3):
                w[a + 12 + 4 * k] = fb(l['pos'][k])
                w[a + 24 + 4 * k] = fb(l['vel'][k])
            for k in range(12):
                w[a + 72 + 4 * k] = fb(l['mat'][k])
            w[a + 120] = fb(l['front'])
            w[a + 124] = fb(l['back'])
            w[a + 128] = fb(l['speed'])
            w[a + 132] = fb(l['gain'])
        w[S3D + 4] = LS if ls else 0
        # result slots at entry: values a previous call left (they are overwritten or kept)
        for k in range(5):
            w[OUT + 4 * k] = fb(7.0 + k)
        kids = []
        vol = 0.0
        dop = 1.0
        zsum = ax = ay = 0.0
        n = 0
        step = bf(0x3C888889)
        step32 = f32
        for i, l in enumerate(ls):
            n += 1
            dx = f32(e['pos'][0] - l['pos'][0])
            dy = f32(e['pos'][1] - l['pos'][1])
            dz = f32(e['pos'][2] - l['pos'][2])
            arg = f32(f32(f32(dx * dx) + f32(dy * dy)) + f32(dz * dz))
            d = sqrt32(arg)
            kids.append(kf(SQRTF, [('f', arg)], retf=d))
            if not (d <= e['maxd']):
                continue
            t = f32(d / e['maxd'])
            c = e['curve']
            mn = e['vmin']
            g = f32(1.0 - f32(f32(f32(1.0 - c) * t) + f32(f32(c * t) * t)))
            vol = f32(vol + f32(l['gain'] * f32(mn + f32(f32(e['vmax'] - mn) * g))))
            fl = e['flags']
            if fl & 0x80000:
                continue
            if (fl & 8) or (l['flags'] & 1):
                vx = f32(l['vel'][0] - e['vel'][0])
                vy = f32(l['vel'][1] - e['vel'][1])
                vz = f32(l['vel'][2] - e['vel'][2])
                arg2 = f32(f32(f32(vx * vx) + f32(vy * vy)) + f32(vz * vz))
                dv = sqrt32(arg2)
                kids.append(kf(SQRTF, [('f', arg2)], retf=dv))
                if 0.0 < dv:
                    nx = f32(f32(e['pos'][0] + f32(e['vel'][0] * step)) - f32(l['pos'][0] + f32(l['vel'][0] * step)))
                    ny = f32(f32(e['pos'][1] + f32(e['vel'][1] * step)) - f32(l['pos'][1] + f32(l['vel'][1] * step)))
                    nz = f32(f32(e['pos'][2] + f32(e['vel'][2] * step)) - f32(l['pos'][2] + f32(l['vel'][2] * step)))
                    arg3 = f32(f32(f32(nx * nx) + f32(ny * ny)) + f32(nz * nz))
                    d2 = sqrt32(arg3)
                    kids.append(kf(SQRTF, [('f', arg3)], retf=d2))
                    sp = l['speed']
                    dop = f32(sp / f32(sp - dv)) if d2 < d else f32(sp / f32(sp + dv))
            if d == 0.0:
                continue
            # salApplyMatrix and salNormalizeVector are called directly (dc-direct): the reference runs them for real
        return {'args': [EA, OUT, OUT + 4, OUT + 8, OUT + 12, OUT + 16], 'words': w, 'kids': kids}

    def emt(flags=0, pos=(3.0, 4.0, 0.0), vel=(0.0, 0.0, 0.0), maxd=8.0, vmax=1.0, vmin=0.25, curve=0.5):
        return dict(flags=flags, pos=pos, vel=vel, maxd=maxd, vmax=vmax, vmin=vmin, curve=curve)

    IDENT = [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0]

    def lst(pos=(0.0, 0.0, 0.0), vel=(0.0, 0.0, 0.0), flags=0, front=4.0, back=2.0, speed=340.0, gain=0.5):
        return dict(pos=pos, vel=vel, flags=flags, mat=IDENT, front=front, back=back, speed=speed, gain=gain)
    N0 = ((0.0, 0.0, 0.0), None)
    out.append(seed(emt(), [], []))                                  # no listener: only vol and dop are written
    # one listener: z of the transformed vector at, above and below the front range; behind, at and past the back range
    for res in ([1.0, 2.0, 3.0], [1.0, 2.0, 4.0], [1.0, 2.0, 5.0], [1.0, 2.0, 0.0], [1.0, 2.0, -1.0], [1.0, 2.0, -2.0], [1.0, 2.0, -3.0],
                [0.0, 0.0, 0.0], [0.0, 0.0, 1.0], [0.0, 1.0, 0.0], [1.0, 0.0, 0.0], [0.0, 0.0, -1.0]):
        norm = [0.5, 0.25, 0.125]
        for curve in (0.0, 0.5, 1.0):
            out.append(seed(emt(curve=curve), [lst()], [(res, norm)]))
    # distance against the maximum: inside, exactly at, outside; zero distance
    for pos, maxd in (((3.0, 4.0, 0.0), 5.0), ((3.0, 4.0, 0.0), 4.0), ((3.0, 4.0, 0.0), 6.0), ((0.0, 0.0, 0.0), 6.0), ((0.0, 0.0, 12.0), 12.0), ((6.0, 8.0, 0.0), 10.0)):
        out.append(seed(emt(pos=pos, maxd=maxd), [lst()], [([1.0, 2.0, 3.0], [0.5, 0.25, 0.125])]))
    # flags: silenced (0x80000), doppler on the emitter (8) or the listener (1), both, neither
    for ef in (0, 0x80000, 8, 0x80008, 1, 0x20000):
        for lf in (0, 1):
            out.append(seed(emt(flags=ef), [lst(flags=lf)], [([1.0, 2.0, 3.0], [0.5, 0.25, 0.125])]))
    # doppler: the relative speed zero or not, the emitter coming closer or going away (the 1/60 s step moves both by their velocity)
    for ev, lv in (((0.0, 0.0, 0.0), (0.0, 0.0, 0.0)), ((0.0, 0.0, 1.0), (0.0, 0.0, 0.0)), ((3.0, 4.0, 0.0), (0.0, 0.0, 0.0)), ((-3.0, -4.0, 0.0), (0.0, 0.0, 0.0)),
                   ((0.0, 0.0, 0.0), (3.0, 4.0, 0.0)), ((0.0, 0.0, 0.0), (-3.0, -4.0, 0.0)), ((6.0, 8.0, 0.0), (6.0, 8.0, 0.0)), ((60.0, 0.0, 0.0), (0.0, 0.0, 0.0)),
                   ((-60.0, 0.0, 0.0), (0.0, 0.0, 0.0)), ((0.0, 60.0, 0.0), (0.0, 0.0, 60.0))):
        for ef in (8, 0):
            out.append(seed(emt(flags=ef, vel=ev), [lst(vel=lv, flags=1)], [([1.0, 2.0, 3.0], [0.5, 0.25, 0.125])]))
    # two and three listeners: sums over the listeners, some out of range, one at zero distance, results averaged by the count
    la = lst(pos=(0.0, 0.0, 0.0), gain=0.5)
    lb = lst(pos=(3.0, 4.0, 0.0), gain=1.0)
    lc = lst(pos=(30.0, 40.0, 0.0), gain=0.25)
    ld = lst(pos=(0.0, 3.0, 4.0), gain=2.0, front=8.0, back=1.0)
    ra = ([1.0, 2.0, 3.0], [0.5, 0.25, 0.125])
    rb = ([2.0, 1.0, -1.0], [0.125, 0.5, 0.25])
    rc = ([0.0, 0.0, 0.0], None)
    rd = ([0.5, 0.5, 6.0], [0.25, 0.75, 0.5])
    out.append(seed(emt(), [la, lb], [ra, rb]))
    out.append(seed(emt(), [lc, la], [ra, rb]))
    out.append(seed(emt(), [la, lb, lc], [ra, rb, ra]))
    out.append(seed(emt(), [lb, ld, la], [rd, ra, rb]))
    out.append(seed(emt(pos=(0.0, 0.0, 0.0)), [la, lb], [ra, rb]))
    out.append(seed(emt(), [la], [rc]))
    out.append(seed(emt(flags=8, vel=(3.0, 4.0, 0.0)), [la, lb, ld], [ra, rb, rd]))
    out.append(seed(emt(flags=0x80000), [la, lb], [ra, rb]))
    # random but exact operands (quarters): curves, ranges, velocities, speeds and listener sets, to give every arithmetic site a different value
    import random
    rng = random.Random(20261119)

    def q(lo, hi):
        return rng.randrange(int(lo * 4), int(hi * 4) + 1) / 4.0
    for _ in range(160):
        e = emt(flags=rng.choice((0, 8, 0x80000, 0x20000, 1)), pos=(q(-8, 8), q(-8, 8), q(-8, 8)), vel=(q(-4, 4), q(-4, 4), q(-4, 4)),
                maxd=rng.choice((4.0, 8.0, 16.0, 32.0)), vmax=q(0, 2), vmin=q(0, 1), curve=rng.choice((0.0, 0.25, 0.5, 0.75, 1.0, 1.5, -0.5)))
        ls = []
        ans = []
        for _k in range(rng.choice((1, 1, 2, 3))):
            ls.append(lst(pos=(q(-8, 8), q(-8, 8), q(-8, 8)), vel=(q(-4, 4), q(-4, 4), q(-4, 4)), flags=rng.choice((0, 1)), front=q(1, 8), back=q(1, 8),
                          speed=rng.choice((340.0, 8.0, 16.0, 64.0)), gain=q(0, 2)))
            ans.append(rng.choice(((None, None), ([q(-2, 2), q(-2, 2), q(-8, 8)], [0.5, 0.25, 0.125]), ([q(-2, 2), q(-2, 2), 0.0], [0.25, 0.5, 0.75]),
                                   ([0.0, 0.0, 0.0], None))))
        out.append(seed(e, ls, ans))
    return out


DATAGETLAYER, LEGATO, MACSTART, VIDMAKENEW, DATAGETKEYMAP, DATAGETFX = 0x80016F80, 0x80019ED0, 0x80024988, 0x8001ECE0, 0x80016EE0, 0x80017040
SYNTHSTARTSOUND, SYNTHLAYERSTART = 0x8001A270, 0x80019F48
LAYER_FN, STARTSOUND_FN, FXSTART_FN = 0x80019F48, 0x8001A270, 0x8001B1D0
RES = 0x80320000                      # sound data: layer table / keymap / fx descriptors (resource memory outside the model)


def clamp(x, lo, hi):
    return lo if x < lo else (hi if x > hi else x)


def put_bytes(words, addr, data):
    data = bytes(data)
    for i, b in enumerate(data):
        a = addr + i
        w = a & ~3
        sh = 24 - 8 * (a & 3)
        words[w] = (words.get(w, 0) & ~(0xFF << sh)) | (b << sh)


def s8(x):
    return x - 256 if x > 127 else x


# ---- synth_layer_start(packed, allocation, key, volume, panning, channel, set, offset, section, group)
def synth_layer_start(D):
    import itertools
    out = []
    SLOT = (SP - 8) & ~7 & M32
    keys = set()

    def seed(packed, alloc, key, volume, panning, channel, set_, offset, section, group, entries, legato=None, starts=None, found=True):
        """entries: list of (id, low, high, transpose, volume, priority, pan); legato: {entry index: answer}; starts: list of macStart answers"""
        w = {}
        data = bytearray()
        for (i_, lo, hi, tr, vo, pr, pn) in entries:
            data += bytes([i_ >> 8, i_ & 255, lo, hi, tr & 255, vo, (pr >> 8) & 255, pr & 255, pn, 0, 0, 0])
        put_bytes(w, RES, data)
        kids = []
        lid = (packed >> 16) & 0xFFFF
        kids.append(kf(DATAGETLAYER, [('i', lid), ('i', SLOT)], RES if found else 0, [(SLOT, (len(entries) & 0xFFFF) << 16)] if found else []))
        result = M32
        previous = 0
        si = iter(starts or [])
        if found:
            for n, (i_, lo, hi, tr, vo, pr, pn) in enumerate(entries):
                k = key & 127
                if i_ == 0xFFFF or lo > k or hi < k:
                    continue
                note = clamp(k + s8(tr & 255), 0, 127)
                ans = (legato or {}).get(n, M32)
                kids.append(kf(LEGATO, [('i', note), ('i', channel), ('i', set_)], ans))
                if ans != M32:
                    break
                prio = (packed >> 8) & 255
                if (pn & 128) == 0:
                    pan = clamp(pn - 64 + panning, 0, 127)
                else:
                    pan = 128
                scaled = (volume * vo // 127) & 0xFF
                prio = clamp(prio + (pr if pr < 32768 else pr - 65536), 0, 255)
                nxt = (packed & 255) | (prio << 8) | (i_ << 16)
                if (i_ & 0xC000) == 0:
                    a = [('i', nxt), ('i', alloc), ('i', (note | (key & 128)) & 255), ('i', scaled), ('i', pan & 255), ('i', channel), ('i', set_),
                         ('i', offset), ('i', section), ('i', 0), ('i', group)]
                    if result == M32:
                        p = next(si, M32)
                        kids.append(kf(MACSTART, a, p))
                        previous = p
                        if p != M32:
                            kids.append(kf(VIDMAKENEW, [('i', 0x8004BEB8 + (p & 255) * 416)], 0x70000 + n))
                            result = 0x70000 + n
                    else:
                        c = next(si, M32)
                        kids.append(kf(MACSTART, a, c))
                        if c != M32:
                            previous = c
        key_ = (tuple(sorted(w.items())), str([(k['addr'], k['args'], k['ret'], k['chg']) for k in kids]), (packed, alloc, key, volume, panning, channel, set_, offset, section, group))
        if key_ in keys:
            return
        keys.add(key_)
        out.append({'args': [packed, alloc, key, volume, panning, channel, set_, offset, section, group], 'words': w, 'kids': kids})

    P = (0x0021 << 16) | (100 << 8) | 7
    E = lambda i_, lo=0, hi=127, tr=0, vo=127, pr=0, pn=64: (i_, lo, hi, tr, vo, pr, pn)
    base = dict(alloc=0x21, key=60, volume=100, panning=64, channel=3, set_=1, offset=0, section=2, group=5)
    seed(P, entries=[E(0x0100)], starts=[0x10003], **base)
    seed(P, entries=[], found=True, **base)
    seed(P, entries=[E(0x0100)], found=False, **base)
    seed(P, entries=[E(0x0100), E(0x0101), E(0x0102)], starts=[0x10003, 0x10104, 0x10205], **base)
    seed(P, entries=[E(0x0100), E(0x0101), E(0x0102)], starts=[M32, 0x10104, 0x10205], **base)
    seed(P, entries=[E(0x0100), E(0x0101), E(0x0102)], starts=[0x10003, M32, 0x10205], **base)
    seed(P, entries=[E(0x0100), E(0x0101)], legato={0: 0x55}, starts=[0x10003], **base)
    seed(P, entries=[E(0x0100), E(0x0101)], legato={1: 0x66}, starts=[0x10003, 0x10104], **base)
    # key ranges: below, at and above the key, 0xFFFF id, keymap / layer ids (0x4000 / 0x8000: no macro start), key with bit 7
    for key in (60, 188):
        for lo, hi in ((0, 127), (60, 60), (61, 127), (0, 59), (0, 60), (60, 127)):
            b = dict(base, key=key)
            seed(P, entries=[E(0x0100, lo, hi)], starts=[0x10003], **b)
    seed(P, entries=[E(0xFFFF), E(0x0100)], starts=[0x10003], **base)
    seed(P, entries=[E(0x4100), E(0x0100)], starts=[0x10003], **base)
    seed(P, entries=[E(0x8100), E(0x0100), E(0x0101)], starts=[0x10003, 0x10104], **base)
    seed(P, entries=[E(0xC100)], **base)
    # transpose: positive past 127, negative below 0; pan with bit 7, below and above the 0..127 range; volume scaling; priority sums
    for tr in (0, 5, 100, -5, -100, 67, -60, -61, 128 - 60):
        seed(P, entries=[E(0x0100, tr=tr)], starts=[0x10003], **base)
    for pn, panning in ((64, 64), (0, 0), (0, 127), (127, 127), (0x80, 10), (0xFF, 90), (200, 0), (10, 5), (100, 100)):
        seed(P, entries=[E(0x0100, pn=pn)], starts=[0x10003], **dict(base, panning=panning))
    for vo, volume in ((127, 127), (0, 100), (50, 50), (127, 1), (255, 255), (3, 7)):
        seed(P, entries=[E(0x0100, vo=vo)], starts=[0x10003], **dict(base, volume=volume))
    for pr in (0, 10, -10, 300, -300, 155, -100, 0x7FFF, -0x8000):
        for prio in (100, 0, 255):
            seed((0x0021 << 16) | (prio << 8) | 7, entries=[E(0x0100, pr=pr)], starts=[0x10003], **base)
    for key in (0, 127, 128, 255):
        seed(P, entries=[E(0x0100, tr=3)], starts=[0x10003], **dict(base, key=key))
    for packed in (0x00210007, 0x80210007, 0x0021FF07, 0xFFFF0000, 0x00000001):
        seed(packed, entries=[E(0x0100), E(0x0101)], starts=[0x10003, 0x10104], **base)
    return out


# ---- synthStartSound(packed, key, volume, panning, channel, set, offset, section, group, priorityOffset)
def synthStartSound(D):
    out = []
    KM = RES
    keys = set()

    def seed(packed, key, volume, panning, channel, set_, offset, section, group, poff, keymap=None, km_found=True, legato=M32, legato2=M32, ms=0x10003, ls=0x10007):
        w = {}
        kids = []
        i16 = (packed >> 16) & 0xFFFF
        prio = clamp(((packed >> 8) & 255) + poff, 0, 255)
        p2 = (packed & 0xFFFF00FF) | (prio << 8)
        kind = i16 & 0xC000
        if kind == 0:
            kids.append(kf(LEGATO, [('i', key), ('i', channel), ('i', set_)], legato))
            if legato == M32:
                kids.append(kf(MACSTART, [('i', p2), ('i', (p2 >> 16) & 0xFFFF), ('i', key), ('i', volume), ('i', panning), ('i', channel), ('i', set_), ('i', offset), ('i', section), ('i', 1), ('i', group)], ms))
        elif kind == 0x4000:
            data = bytearray()
            for e in (keymap or []):
                data += bytes(e)
            put_bytes(w, KM, data)
            kids.append(kf(DATAGETKEYMAP, [('i', i16)], KM if km_found else 0))
            if km_found:
                index = key & 127
                ent = (keymap or [[0xFF, 0xFF, 0, 0, 0, 0, 0, 0]] * 256)
                e = ent[index] if index < len(ent) else [0] * 8
                eid = (e[0] << 8) | e[1]
                if eid != 0xFFFF:
                    pn_byte = ent[key][3] if key < len(ent) else 0
                    if (e[3] & 128) == 0:
                        pan = pn_byte - 64 + panning
                        pn = 0 if pan < 0 else (127 if pan > 127 else pan)
                    else:
                        pn = 128
                    note = clamp((key & 127) + s8(e[2]), 0, 127)
                    prio2 = clamp(prio + (((e[4] << 8) | e[5]) - (65536 if e[4] & 128 else 0)), 0, 255)
                    p3 = (p2 & 255) | (prio2 << 8) | (eid << 16)
                    if (eid & 0xC000) == 0:
                        kids.append(kf(LEGATO, [('i', note), ('i', channel), ('i', set_)], legato2))
                        if legato2 == M32:
                            kids.append(kf(MACSTART, [('i', p3), ('i', i16), ('i', (note | (key & 128)) & 255), ('i', volume), ('i', pn & 255), ('i', channel), ('i', set_), ('i', offset), ('i', section), ('i', 1), ('i', group)], ms))
                    else:
                        kids.append(kf(LAYER_FN, [('i', p3), ('i', i16), ('i', (note | (key & 128)) & 255), ('i', volume), ('i', pn & 255), ('i', channel), ('i', set_), ('i', offset), ('i', section), ('i', group)], ls))
        elif kind == 0x8000:
            kids.append(kf(LAYER_FN, [('i', p2), ('i', (p2 >> 16) & 0xFFFF), ('i', key), ('i', volume), ('i', panning), ('i', channel), ('i', set_), ('i', offset), ('i', section), ('i', group)], ls))
        key_ = (tuple(sorted(w.items())), str([(k['addr'], k['args'], k['ret']) for k in kids]), (packed, key, volume, panning, channel, set_, offset, section, group, poff))
        if key_ in keys:
            return
        keys.add(key_)
        out.append({'args': [packed, key, volume, panning, channel, set_, offset, section, group, poff], 'words': w, 'kids': kids})

    for packed in (0x00210007, 0x00210107, 0x0021FF07, 0xFF21FF07):
        for poff in (0, 5, -5, 300, -300):
            for lg in (M32, 0x44):
                seed(packed, 60, 100, 64, 3, 1, 0, 2, 5, poff, legato=lg)
    for key in (0, 127, 128, 255):
        seed(0x00210007, key, 100, 64, 3, 1, 0, 2, 5, 0)
    # a keymap: entry for key 60: id 0x0123 / transpose / pan / priority; the pan is read at `key`, not at the masked index (key >= 128)
    def km(entry60, pan_at=None, pan_hi=None):
        e = [[0xFF, 0xFF, 0, 0, 0, 0, 0, 0] for _ in range(256)]
        e[60] = entry60
        e[188 & 255] = [0, 5, 0, pan_hi if pan_hi is not None else 70, 0, 0, 0, 0]
        e[188 - 128] = entry60
        return e
    for eid in (0x0123, 0x4123, 0x8123, 0xFFFF, 0xC123):
        for tr in (0, 10, -10, 100, -100):
            for pn in (64, 0, 127, 0x80, 0xC0):
                seed((0x4021 << 16) | (100 << 8) | 7, 60, 100, 64, 3, 1, 0, 2, 5, 0, keymap=km([eid >> 8, eid & 255, tr & 255, pn, 0, 20, 0, 0]))
    for pr in (0, 20, -20, 300, -300):
        for poff in (0, 7):
            seed((0x4021 << 16) | (100 << 8) | 7, 60, 100, 64, 3, 1, 0, 2, 5, poff, keymap=km([0x01, 0x23, 0, 64, pr >> 8 & 255, pr & 255, 0, 0]))
    for key in (60, 188, 124, 128 + 60):
        for pan_hi in (70, 0xFF, 10):
            for pan in (0, 20, 127):
                seed((0x4021 << 16) | (100 << 8) | 7, key, 100, pan, 3, 1, 0, 2, 5, 0, keymap=km([0x01, 0x23, 0, 64, 0, 0, 0, 0], pan_hi=pan_hi))
    seed((0x4021 << 16) | (100 << 8) | 7, 60, 100, 64, 3, 1, 0, 2, 5, 0, keymap=None, km_found=False)
    seed((0x4021 << 16) | (100 << 8) | 7, 61, 100, 64, 3, 1, 0, 2, 5, 0, keymap=km([0x01, 0x23, 0, 64, 0, 0, 0, 0]))
    for lg in (M32, 0x44):
        for ms in (0x10003, M32):
            seed((0x4021 << 16) | (100 << 8) | 7, 60, 100, 64, 3, 1, 0, 2, 5, 0, keymap=km([0x01, 0x23, 0, 64, 0, 0, 0, 0]), legato2=lg, ms=ms)
    for ls in (0x10007, M32):
        seed((0x4021 << 16) | (100 << 8) | 7, 60, 100, 64, 3, 1, 0, 2, 5, 0, keymap=km([0x81, 0x23, 0, 64, 0, 0, 0, 0]), ls=ls)
    for packed in (0x80210007, 0x8021FF07, 0xC0210007):
        for poff in (0, 9, -300):
            seed(packed, 60, 100, 64, 3, 1, 0, 2, 5, poff)
    return out


# ---- synthFXStart(identifier, first, second)
def synthFXStart(D):
    out = []
    keys = set()
    FXD = RES

    def seed(ident, first, second, desc, found=True, ret=0x10003):
        w = {}
        put_bytes(w, FXD, desc)
        kids = [kf(DATAGETFX, [('i', ident)], FXD if found else 0)]
        if found:
            f = first if first != 255 else desc[6]
            s_ = second if second != 255 else desc[7]
            packed = ((desc[2] << 8 | desc[3]) << 16) | (desc[5] << 8) | desc[4]
            kids.append(kf(SYNTHSTARTSOUND, [('i', packed), ('i', (desc[8] | 128) & 255), ('i', f), ('i', s_), ('i', 255), ('i', 255), ('i', 0), ('i', 255), ('i', desc[9]), ('i', 0)], ret))
        key_ = (tuple(sorted(w.items())), str([(k['addr'], k['args'], k['ret']) for k in kids]), (ident, first, second))
        if key_ in keys:
            return
        keys.add(key_)
        out.append({'args': [ident, first, second], 'words': w, 'kids': kids})
    D1 = [0, 0, 0x01, 0x23, 0x45, 0x67, 0x30, 0x31, 0x08, 0x09, 0, 0]
    D2 = [0, 0, 0x81, 0x23, 0x00, 0x00, 0x7F, 0x00, 0x00, 0xFF, 0, 0]
    for desc in (D1, D2):
        for first in (0, 100, 254, 255):
            for second in (0, 64, 255):
                for ret in (0x10003, M32):
                    seed(7, first, second, desc, ret=ret)
    seed(7, 100, 64, D1, found=False)
    seed(0xFFFF, 255, 255, D1)
    seed(0x1234, 1, 2, [0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 1, 2, 0xFF, 0x80, 0, 0])
    return out


LOOKUP, SNDFREE, EVFREE, NODEFREE, VOICEACTIVE, SNDPLAY = 0x80091BA8, 0x80091C04, 0x80098874, 0x80095800, 0x800987E8, 0x80092360
SCHED_FN = 0x800988D8


# ---- sound_emitter_schedule(): the event (sound emitter) chain at 0x80149868, the sound node table behind snd_handle_lookup
def sound_emitter_schedule(D):
    import random
    rng = random.Random(7)
    out = []
    keys = set()
    EVB = 0x80330000
    NODE = 0x80340000

    def seed(evs, clock):
        """evs: list of dict(stop, start, delay, idx, ids[4], data, func, mode, link, node=(state, msgs, voice) or None, active, play=handle, play_node)"""
        w = {0x80152748: fb(clock), 0x80149868: EVB if evs else 0}
        kids = []
        addrs = [EVB + 0x100 * i for i in range(len(evs))]
        for i, e in enumerate(evs):
            a = addrs[i]
            w[a] = addrs[i + 1] if i + 1 < len(evs) else 0
            w[a + 12] = (e['stop'] << 8)
            w[a + 16] = fb(e['start'])
            w[a + 20] = fb(e['delay'])
            w[a + 24] = e['idx'] << 24
            for k in range(4):
                w[a + 28 + 4 * k] = e['ids'][k] & M32
            w[a + 44] = e['data'] & M32
            w[a + 48] = e['func'] & M32
            w[a + 52] = e['mode'] << 24
            w[a + 56] = e['link'] & M32
            if e['node'] is not None:
                n = NODE + 68 * (i + 1)
                w[n + 16] = e['node'][0]
                w[n + 26] = (e['node'][1] << 8)
                w[n + 60] = e['node'][2]
        for i, e in enumerate(evs):
            a = addrs[i]
            def release():
                kids.append(kf(SNDFREE, [('i', e['link'] & M32)], 0))
                kids.append(kf(EVFREE, [('i', a)], 0))
            if e['stop'] != 0:
                release()
                continue
            if e['link'] == -1:
                f0 = e['start']
                f14 = f32(f0 + e['delay'])
                f12 = f14
                if clock < f0:
                    f12 = f32(f14 - 14400.0)
                if f12 < clock:
                    release()
                    continue
            nn = (NODE + 68 * (i + 1)) if e['node'] is not None else 0
            kids.append(kf(LOOKUP, [('i', e['link'] & M32)], nn))
            advance = True
            if nn:
                st, msgs, voice = e['node']
                advance = False
                if st == 2 and msgs == 0:
                    kids.append(kf(VOICEACTIVE, [('i', voice)], e['active']))
                    if e['active'] == 0:
                        advance = True
                        kids.append(kf(NODEFREE, [('i', nn)], 0))
            if advance:
                idx = e['idx']
                ids = list(e['ids']) + [e['data'], e['func']]
                if ids[idx] == -1:
                    while True:
                        idx = (idx + 1) & 255
                        if not (idx < 4 and ids[idx] == -1):
                            break
                if idx >= 4:
                    kids.append(kf(EVFREE, [('i', a)], 0))
                else:
                    kids.append(kf(SNDPLAY, [('i', ids[idx] & M32), ('i', e['data'] & M32), ('i', e['func'] & M32), ('i', e['mode'])], e['play']))
                    kids.append(kf(LOOKUP, [('i', e['play'] & M32)], NODE + 0x2000 + 68 * i))
        key = (tuple(sorted(w.items())), str([(k['addr'], k['args'], k['ret']) for k in kids]))
        if key in keys:
            return
        keys.add(key)
        out.append({'args': [], 'words': w, 'kids': kids})

    def E(stop=0, start=10.0, delay=5.0, idx=0, ids=(11, -1, -1, -1), data=1, func=2, mode=3, link=-1, node=None, active=0, play=0x60):
        return dict(stop=stop, start=start, delay=delay, idx=idx, ids=list(ids), data=data, func=func, mode=mode, link=link, node=node, active=active, play=play)
    seed([], 1.0)
    for clock in (0.0, 9.0, 10.0, 12.0, 15.0, 16.0, 100.0, 14399.0):
        for start, delay in ((10.0, 5.0), (14395.0, 10.0), (14399.0, 5.0), (0.0, 0.0), (5.0, 14400.0)):
            seed([E(start=start, delay=delay)], clock)
    for stop in (0, 1, 255):
        for link in (-1, 5):
            seed([E(stop=stop, link=link, node=(2, 0, 9) if link != -1 else None)], 12.0)
    # the sound of the emitter is alive or gone, ended or running: the node state, the pending command count, the voice
    for st in (0, 1, 2, 3):
        for msgs in (0, 1):
            for active in (0, 1):
                seed([E(link=5, node=(st, msgs, 9), active=active)], 12.0)
    seed([E(link=5, node=None)], 12.0)
    # the ids: the next one that is not -1, none left, the index at 4 or 5
    for idx in range(0, 6):
        for ids in ((11, 12, 13, 14), (-1, -1, -1, -1), (-1, 12, -1, -1), (-1, -1, 13, -1), (-1, -1, -1, 14), (11, -1, 13, -1), (11, 12, 13, 14)):
            for data, func in ((1, 2), (-1, -1), (-1, 7)):
                seed([E(link=5, node=None, idx=idx, ids=ids, data=data, func=func, play=0x70 + idx)], 12.0)
    # chains of emitters
    for _ in range(40):
        n = rng.choice((2, 3, 4))
        evs = []
        for k in range(n):
            evs.append(E(stop=rng.choice((0, 0, 1)), start=rng.choice((10.0, 14395.0)), delay=5.0, idx=rng.choice((0, 1, 2, 3, 4)),
                         ids=[rng.choice((11, -1)) for _ in range(4)], link=rng.choice((-1, 5, 6)), node=rng.choice((None, (2, 0, 9), (2, 1, 9), (1, 0, 9))),
                         active=rng.choice((0, 1)), play=0x80 + k))
        seed(evs, rng.choice((9.0, 12.0, 16.0)))
    return out


SNDSTARTCMD = 0x800D5C90
CARSFX_FN = 0x800FEA00


# ---- car_sfx_play_at(sound, slot, position, mode): game_car[slot] position / matrix, the pan tables, snd_start_cmd's answer
def car_sfx_play_at(D):
    out = []
    keys = set()
    CAR = 0x80152818
    POS = 0x80819F00                      # the caller's position vector (a word triple on the stack)

    def seed(sound, slot, pos, carpos, mat, mode, enable=1, kind=6, ret=0x1234):
        w = {0x8010FFC0: enable << 24}
        w[0x80153E88 + slot * 8 + 4] = kind
        c = CAR + 952 * slot
        for k in range(3):
            w[c + 8 + 4 * k] = fb(carpos[k])
            w[POS + 4 * k] = fb(pos[k])
        for k in range(9):
            w[c + 44 + 4 * k] = fb(mat[k])
        for d in range(0, 16, 2):         # the two pan tables: s16 pairs in words
            w[0x8011F020 + 2 * d] = ((100 + d) << 16) | (100 + d + 1)
            w[0x8011F040 + 2 * d] = ((200 + d) << 16) | (200 + d + 1)
        kids = []
        if enable != 0 and kind == 6:
            off = [f32(pos[k] - carpos[k]) for k in range(3)]
            loc = [f32(f32(f32(off[0] * mat[k * 3 + 0]) + f32(off[1] * mat[k * 3 + 1])) + f32(off[2] * mat[k * 3 + 2])) for k in range(3)]
            fwd = f32(loc[2] * loc[2])
            side = f32(loc[0] * loc[0])
            mag = f32(fwd + side)
            direction = 0
            if mag > 1.0:
                fwd = f32(fwd * (1.0 if loc[2] >= 0.0 else -1.0))
                side = f32(side * (1.0 if loc[0] >= 0.0 else -1.0))
                thr = f32(f32(f32(0.924) * f32(0.924)) * mag)
                if thr < side:
                    direction = 4
                elif side < -thr:
                    direction = 8
                if thr < fwd:
                    direction |= 1
                elif fwd < -thr:
                    direction |= 2
            if sound == 6:
                kids.append(kf(SNDSTARTCMD, [('i', sound), ('i', slot), ('i', 1), ('i', mode), ('f', 1.0), ('f', 0.0), ('f', 0.0)], ret))
            else:
                p1 = float(s8_16(((100 + (direction & ~1)) if direction % 2 == 0 else (100 + (direction & ~1) + 1))))
                p2 = float(200 + direction)
                kids.append(kf(SNDSTARTCMD, [('i', sound), ('i', slot), ('i', 1), ('i', mode), ('f', 1.0), ('f', float(100 + direction)), ('f', p2)], ret))
        key = (tuple(sorted(w.items())), str([(k['addr'], k['args'], k['ret']) for k in kids]), (sound, slot, mode))
        if key in keys:
            return
        keys.add(key)
        out.append({'args': [sound, slot, POS, mode], 'words': w, 'kids': kids})

    I3 = [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0]
    SW = [0.0, 0.0, 1.0, 0.0, 1.0, 0.0, 1.0, 0.0, 0.0]          # swaps x and z
    NEG = [-1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, -1.0]
    for mat in (I3, SW, NEG):
        for dxz in ((0, 0), (1, 0), (0, 1), (0.5, 0.5), (0, 3), (3, 0), (0, -3), (-3, 0), (3, 3), (3, -3), (-3, 3), (-3, -3), (2, 1), (1, 2), (4, 1), (1, 4),
                    (-4, 1), (1, -4), (-1, 4), (4, -1), (0.75, 0.75), (1.5, 0.25), (0.25, 1.5), (5, 0.5), (0.5, -5), (-5, -0.5)):
            for sound in (6, 7):
                seed(sound, 1, (10.0 + dxz[0], 5.0, 20.0 + dxz[1]), (10.0, 5.0, 20.0), mat, 2)
    for slot in (0, 1, 5):
        for mode in (0, 3, 255):
            seed(7, slot, (13.0, 5.0, 23.0), (10.0, 5.0, 20.0), I3, mode)
    seed(7, 1, (13.0, 5.0, 23.0), (10.0, 5.0, 20.0), I3, 2, enable=0)
    seed(7, 1, (13.0, 5.0, 23.0), (10.0, 5.0, 20.0), I3, 2, kind=5)
    seed(7, 1, (13.0, 5.0, 23.0), (10.0, 5.0, 20.0), I3, 2, kind=7)
    for ret in (0, M32, 77):
        seed(6, 2, (13.0, 5.0, 23.0), (10.0, 5.0, 20.0), I3, 2, ret=ret)
    # the offset's y component reaches the local vector through a matrix row that couples it
    YC = [1.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0]
    for dy in (0.0, 2.0, -3.0):
        for dxz in ((0, 0), (3, 3), (-3, 3), (3, -3), (0, 4), (4, 0)):
            seed(7, 1, (10.0 + dxz[0], dy, 20.0 + dxz[1]), (10.0, 0.0, 20.0), YC, 2)
    # a side or forward share exactly at the threshold (0.924^2 times the squared length): the comparison is true on neither side of the limit
    # (the side values were found by searching the floats around the analytic solution; the exact forms are checked by the reference run)
    for z, sv in ((3.0, 7.2490973472595215), (4.0, 9.665462493896484), (6.0, 14.498194694519043), (16.0, 38.66184997558594)):
        for xs in (1.0, -1.0):
            for zs in (1.0, -1.0):
                seed(7, 1, (xs * sv, 0.0, zs * z), (0.0, 0.0, 0.0), I3, 2)      # side at the limit
                seed(7, 1, (zs * z, 0.0, xs * sv), (0.0, 0.0, 0.0), I3, 2)      # forward at the limit
    return out


def s8_16(x):
    return x


S3DHANDLE = 0x8001DDE0
FADE_STEP = bf(0x3E99999A)


# ---- s3dHandle(): the per-frame update of every emitter in the list, with the callees' answers declared per emitter
def s3dHandle(D):
    import random
    rng = random.Random(20261119)
    out = []
    FP = (SP - 24) & ~7 & M32          # the five results of s3d_emitter_calc: volume +0, pans +4 / +8 / +12, doppler +16
    keys = set()

    def seed(ems, pre=(0, 0, 0)):
        w = {0x8002D90C: 0x3E99999A}
        counts(w, *pre)
        addrs = [0x80300000 + 0x100 * i for i in range(len(ems))]
        for i, e in enumerate(ems):
            emitter(w, addrs[i], nxt=addrs[i + 1] if i + 1 < len(ems) else 0, prev=addrs[i - 1] if i else 0, flags=e['flags'],
                    handle=e['handle'], sound=e['sound'], fade=e['fade'])
        w[S3D] = addrs[0] if ems else 0
        kids = []
        fr = [0.0, 0.0, 0.0, 0.0, 0.0]      # volume, pan x, pan y, pan z, doppler (the frame slots keep their value between emitters)
        for i, e in enumerate(ems):
            ea = addrs[i]
            f, h, fade = e['flags'], e['handle'], e['fade']
            if f & 262144:
                if h != M32:
                    kids.append(kf(SKEYOFF, [('i', h)], 0))
                continue
            if f & 131073:
                v, px, py, pz, dop = e['calc']
                kids.append(kf(CALC, [('i', ea), ('i', FP + 0), ('i', FP + 16), ('i', FP + 4), ('i', FP + 8), ('i', FP + 12)], 0,
                               [(FP + 0, fb(v)), (FP + 4, fb(px)), (FP + 8, fb(py)), (FP + 12, fb(pz)), (FP + 16, fb(dop))]))
                fr = [v, px, py, pz, dop]
            fl = [('f', fr[0]), ('f', fr[1]), ('f', fr[2]), ('f', fr[3]), ('f', fr[4])]
            if not (f & 524288):
                if f & 131072:
                    if fr[0] == 0.0 and (f & 4):
                        f |= 524288
                        f &= ~131072
                    elif f & 1:
                        kids.append(kf(STARTADD, [('i', ea)] + fl, e['add']))
                        if e['add']:
                            continue
                    else:
                        kids.append(kf(SFXSTART, [('i', e['sound']), ('i', 127), ('i', 64)], e['start']))
                        h = e['start']
                        if h == M32:
                            if not (f & 2):
                                f |= 262144
                                f &= ~131072
                            else:
                                continue
                else:
                    kids.append(kf(FXCHECK, [('i', h)], e['check']))
                    h = e['check']
                    if h == M32:
                        if f & 2:
                            f |= 131072
                        else:
                            f |= 262144
                if h != M32:
                    if f & 1:
                        kids.append(kf(RUNADD, [('i', ea), ('f', fr[0])], 0))
                    if fr[0] == 0.0 and (f & 4):
                        kids.append(kf(SKEYOFF, [('i', h)], 0))
                        h = M32
                        if f & 2:
                            f |= 524288
                        else:
                            f |= 262144
                    else:
                        kids.append(kf(FXPARAMS, [('i', ea)] + fl, 0))
                if f & 1048576:
                    fade = f32(fade + FADE_STEP)
                    if fade >= 1.0:
                        f &= ~1048576
            else:
                if fr[0] != 0.0:
                    f &= ~524288
                    f |= 131072
        kids.append(kf(EMSTART, [], 0))
        key = (tuple(sorted(w.items())), str([(k['addr'], k['args'], k['ret'], k['chg']) for k in kids]))
        if key in keys:
            return
        keys.add(key)
        out.append({'args': [], 'words': w, 'kids': kids})

    def em(flags, handle, fade=0.25, sound=0x31, calc=None, start=9, add=0, check=5):
        return dict(flags=flags, handle=handle, fade=fade, sound=sound, calc=calc or (0.5, 0.25, -0.5, 1.0, 2.0), start=start, add=add, check=check)
    seed([])
    seed([], pre=(3, 2, 1))
    calcs = [(0.5, 0.25, -0.5, 1.0, 2.0), (0.0, 0.0, 0.0, 0.0, 1.0), (1.0, 1.0, 0.0, -1.0, 0.5)]
    bits = [1, 2, 4, 8, 131072, 262144, 524288, 1048576]
    for _ in range(150):
        n = rng.choice((1, 1, 2, 3))
        ems = []
        for i in range(n):
            f = 0
            for b in bits:
                if rng.random() < 0.5:
                    f |= b
            ems.append(em(f, rng.choice((M32, 5, 7)), fade=rng.choice((0.0, 0.5, 0.7, 0.75, 1.0)), sound=0x30 + rng.randrange(8),
                          calc=rng.choice(calcs), start=rng.choice((9, M32)), add=rng.choice((0, 1)), check=rng.choice((5, M32))))
        seed(ems, pre=rng.choice(((0, 0, 0), (3, 2, 1))))
    return out


# ---- the car sound units and the sound command units (snd_play, snd_start_cmd, car_sounds_start, car_sound_update, profile_track_option_set)
LOCK, CMDQ = 0x80142728, 0x801427A8
RECV, SEND = 0x80007270, 0x800075E0
CMD_ALLOC, LAYER_INIT = 0x80091B00, 0x800D54BC
SND_PLAY, SND_FREE, VOICE3D, IMPACT_RESET = 0x80092360, 0x80091C04, 0x800AED64, 0x800D5BB0
ENGINE_UPD, VOLUME_SET, HIER_UPD, SURFACE, IMPACT_FB = 0x800E0050, 0x80091E5C, 0x80091F34, 0x800DFBA0, 0x800DEF68
CARS_BASE = 0x8014A250
REF141 = 0x801141B0
FREE_L, WAIT_L, WAIT_HEAD = 0x80143FF8, 0x80144C50, 0x80144C58
SHIFT, MASK, SERIAL, CODES = 0x801460F8, 0x80146104, 0x80110254, 0x8011F5CC
NODES = 0x80310000
CMD0 = 0x80142DD8


def put16(words, addr, val):
    w = addr & ~3
    sh = 16 - 8 * (addr & 2)
    words[w] = (words.get(w, 0) & ~(0xFFFF << sh)) | ((val & 0xFFFF) << sh)


def node_at(k):
    return NODES + 68 * k


def snd_lists(w, nfree, wait, serial, shift=4, mask=0xF, index=0):
    w[FREE_L] = 0x00010000
    w[FREE_L + 4] = nfree + 3
    w[FREE_L + 8] = node_at(0)
    w[FREE_L + 12] = node_at(nfree - 1)
    for k in range(nfree):
        w[node_at(k)] = node_at(k + 1) if k + 1 < nfree else 0
        w[node_at(k) + 4] = node_at(k - 1) if k else 0
        w[node_at(k) + 12] = 0x00000A00 + k
    w[WAIT_L] = 0x00010000
    w[WAIT_L + 4] = wait
    w[WAIT_HEAD] = node_at(10) if wait else 0
    w[WAIT_L + 12] = node_at(10 + wait - 1) if wait else 0
    for k in range(wait):
        w[node_at(10 + k)] = node_at(10 + k + 1) if k + 1 < wait else 0
        w[node_at(10 + k) + 4] = node_at(10 + k - 1) if k else 0
    w[SHIFT], w[MASK], w[SERIAL] = shift, mask, serial
    w[CODES + (index & ~3)] = 0x01020304


def snd_kids(cmd):
    return [kf(RECV, [('i', LOCK), ('i', 0), ('i', 1)], 0), kf(CMD_ALLOC, [], cmd, [(cmd, 0xFFFF0001)]),
            kf(SEND, [('i', LOCK), ('i', 0), ('i', 0)], 0), kf(SEND, [('i', CMDQ), ('i', cmd), ('i', 0)], 0)]


def snd_play(D):
    out = []
    for nfree in (1, 2):
        for wait in (0, 1, 2):
            for serial, shift, mask in ((3, 4, 0xF), (15, 4, 0xF), (0x7FFFFFF, 4, 0xF), (1, 28, 0xFFFFFFF)):
                for index in (0, 5, 40, 276):
                    for value, mode in ((0, 0), (1, 3), (2, 255)):
                        w = {}
                        snd_lists(w, nfree, wait, serial, shift, mask, index)
                        out.append({'args': [index, 77, value, mode], 'words': w, 'kids': snd_kids(CMD0 + 24 * 3)})
    return out


def snd_start_cmd(D):
    out = []
    vals = (-2.0, -1.0, -0.5, 0.0, 0.5, 1.0, 2.0)
    for x in vals:
        for y in vals:
            for z in (-1.0, 0.0, 1.0, 1.5):
                w = {}
                snd_lists(w, 2, 1, 3, 4, 0xF, 5)
                out.append({'args': [5, 77, 1, 3, ('f', fb(x)), ('f', fb(y)), ('f', fb(z))], 'words': w, 'kids': snd_kids(CMD0 + 24 * 3)})
    for nfree, wait, serial, shift, mask, index in ((1, 0, 15, 4, 0xF, 0), (2, 2, 0x7FFFFFF, 4, 0xF, 40), (1, 1, 1, 28, 0xFFFFFFF, 276)):
        w = {}
        snd_lists(w, nfree, wait, serial, shift, mask, index)
        out.append({'args': [index, 9, 2, 255, ('f', fb(0.25)), ('f', fb(-0.25)), ('f', fb(0.75))], 'words': w, 'kids': snd_kids(CMD0)})
    return out


# ---- car_sounds_start(vehicle): the Car record at CARS_BASE + 2056 * slot
def car_sounds_start(D):
    out = []
    DEFS = 0x8010FD80
    for slot in (0, 1, 3, 4, 5):
        for enable, disabled in ((1, 0), (0, 0), (1, 1)):
            for category in (0, 5, 8):
                for kind in (2, 0, 3):
                    for objs in ((-1, -1), (7, -1), (-1, 9), (7, 9)):
                        w = {0x8010FFC0: enable << 24}
                        c = CARS_BASE + 2056 * slot
                        put16(w, c + 1990, slot)
                        put_bytes(w, c + 1600, [disabled])
                        put_bytes(w, c + 12, [category])
                        put_bytes(w, c + 1996, [kind])
                        d = DEFS + 64 * category
                        w[d] = objs[0] & M32
                        w[d + 32] = objs[1] & M32
                        kids = []
                        if enable and not disabled:
                            st = 0x80140420 + 84 * slot
                            for i in range(2):
                                kids.append(kf(LAYER_INIT, [('i', st + 4 + 20 * i)], 0))
                                if objs[i] != -1:
                                    if kind == 2:
                                        kids.append(kf(0x800D5C90, [('i', objs[i] & M32), ('i', slot), ('i', 0), ('i', 0), ('f', 0.0), ('f', 0.0), ('f', 0.0)], 0x500 + i))
                                    else:
                                        kids.append(kf(VOICE3D, [('i', REF141), ('i', REF141), ('f', 400.0), ('f', 0.0), ('f', 1.0), ('f', 0.0), ('i', objs[i] & M32),
                                                                 ('i', slot), ('i', 0), ('i', 128)], 0x600 + i))
                            kids.append(kf(LAYER_INIT, [('i', st + 64)], 0))
                            kids.append(kf(LAYER_INIT, [('i', 0x80140640 + 20 * slot)], 0))
                            if slot < 4:
                                for j in range(3):
                                    kids.append(kf(LAYER_INIT, [('i', 0x801406C0 + 60 * slot + 20 * j)], 0))
                                kids.append(kf(IMPACT_RESET, [('i', slot)], 0))
                        out.append({'args': [c], 'words': w, 'kids': kids})
    return out


# ---- car_sound_update(vehicle)
def car_sound_update(D):
    out = []
    TIMER = 0x8002EB90
    WEIGHT = 0x8011F060
    HIT = 0x801115CD
    seen = set()

    def seed(slot, enable=1, toggle=0, ready=1, kind=2, contacts=(1, 1, 1, 1), power=(0.0, 0.0, 0.0, 0.0), weights=(1.0, 1.0, 1.0, 1.0), handle=-1,
             lvl=0.0, sty=0.0, timer=10.0, last=0.0, flags=0, edge=0, other=0, car_type=1, hit=3, bog=0, h407=-1, ret=0x321):
        w = {0x8010FFC0: enable << 24}
        c = CARS_BASE + 2056 * slot
        put16(w, c + 1990, slot)
        put_bytes(w, c + 1996, [kind])
        put_bytes(w, 0x8010FFCC + slot, [toggle])
        put_bytes(w, 0x8010FFC4 + slot, [ready])
        for i in range(4):
            put16(w, c + 1564 + 2 * i, contacts[i])
            w[c + 2040 + 4 * i] = fb(power[i])
            w[WEIGHT + 4 * i] = fb(weights[i])
        e = 0x80140640 + 20 * slot
        w[e], w[e + 4], w[e + 8] = handle & M32, fb(lvl), fb(sty)
        w[TIMER] = fb(timer)
        w[0x80110020 + 4 * slot] = fb(last)
        w[c + 2004] = flags
        w[0x8014A118 + 76 * slot + 4] = edge
        w[0x8014A118 + 76 * slot + 56] = other
        put_bytes(w, c + 8, [car_type])
        put_bytes(w, HIT + slot * 13 + car_type, [hit])
        put16(w, c + 1628, bog)
        w[0x801407C0 + 4 * slot] = h407 & M32
        kids = []
        if enable and not toggle and ready:
            kids.append(kf(ENGINE_UPD, [('i', c)], 0))
            if kind == 2:
                style, level = 0.5, 0.0
                for i in range(4):
                    if contacts[i] == 0:
                        wt = f32(power[i] * weights[i])
                        v = f32(f32(wt - f32(weights[i] / 2.0)) + 1.0)
                        style = v if style < v else style
                        v = f32(wt * f32(0.6))
                        level = v if level < v else level
                h = handle
                if h == -1 and level > 0.0:
                    h = ret
                    kids.append(kf(SND_PLAY, [('i', 36), ('i', slot), ('i', 2), ('i', 2)], ret))
                if h != -1:
                    if level <= 0.0:
                        kids.append(kf(SND_FREE, [('i', h & M32)], 0))
                        kids.append(kf(LAYER_INIT, [('i', e)], 0))
                    else:
                        if level != f32(lvl):
                            kids.append(kf(VOLUME_SET, [('i', h & M32), ('f', level)], 0))
                        if style != f32(sty):
                            kids.append(kf(HIER_UPD, [('i', h & M32), ('f', style)], 0))
                kids.append(kf(SURFACE, [('i', c)], 0))
                kids.append(kf(IMPACT_FB, [('i', c)], 0))
                l = last if f32(timer) >= f32(last) else 0.0
                if not (flags & 16) and (edge & other) and f32(timer - l) > f32(0.1):
                    kids.append(kf(SND_PLAY, [('i', hit + 26), ('i', slot), ('i', 1), ('i', 4)], 0x777))
                if bog == 1:
                    kids.append(kf(SND_PLAY, [('i', 25), ('i', slot), ('i', 2), ('i', 1)], 0x888))
                elif bog == 3:
                    kids.append(kf(SND_FREE, [('i', h407 & M32)], 0))
        key = (tuple(sorted(w.items())), str([(k['addr'], k['args'], k['ret']) for k in kids]))
        if key in seen:
            return
        seen.add(key)
        out.append({'args': [c], 'words': w, 'kids': kids})

    seed(0, enable=0)
    seed(0, toggle=1)
    seed(1, ready=0)
    seed(2, kind=0)
    seed(2, kind=3)
    for slot in (0, 1, 3):
        for contacts in ((0, 1, 1, 1), (1, 0, 1, 1), (1, 1, 0, 1), (1, 1, 1, 0), (0, 0, 0, 0), (1, 1, 1, 1)):
            for power in ((0.0,) * 4, (1.0, 2.0, 3.0, 4.0), (-1.0, -2.0, 0.5, 0.25), (0.25, 0.25, 0.25, 0.25), (4.0, 0.5, 0.0, 2.0)):
                for handle, lvl, sty in ((-1, 0.0, 0.0), (5, 0.0, 0.0), (5, 1.5, 1.0), (5, 0.5, 0.5)):
                    seed(slot, contacts=contacts, power=power, handle=handle, lvl=lvl, sty=sty)
    for weights in ((1.0, 2.0, 0.5, 4.0), (0.0, 0.0, 0.0, 0.0), (2.0, 2.0, 2.0, 2.0)):
        seed(1, contacts=(0, 0, 0, 0), power=(1.0, 2.0, 3.0, 4.0), weights=weights, handle=5, lvl=1.0, sty=1.0)
    # the one-shot: the timer against the last time, the words against each other and the flag, the car type row
    for timer, last in ((10.0, 0.0), (10.0, 9.9375), (10.0, 9.875), (1.0, 5.0), (10.0, 10.0), (10.0, 9.9)):
        for flags in (0, 16, 0x1F):
            for edge, other in ((0, 0), (1, 1), (6, 2), (4, 3)):
                for car_type in (0, 1, 12):
                    seed(2, timer=timer, last=last, flags=flags, edge=edge, other=other, car_type=car_type, hit=car_type % 5)
    for bog in (0, 1, 2, 3, 4, -1):
        for slot in (0, 3):
            seed(slot, bog=bog, h407=7 if slot else -1)
    return out


# ---- profile_track_option_set(code, value, cell): the profile behind the cell
def profile_track_option_set(D):
    out = []
    S, O, H, F, N = 0x80300000, 0x80300100, 0x80300200, 0x80300400, 0x80300500
    for code in range(0x12, 0x23):
        for stored, val in ((0, 5), (5, 5), (-3, 5), (7, -128), (-128, -128), (0, 127), (127, -1), (-1, 0xFF)):
            w = {S: O, O + 0x2C: H, O + 8: N, H: F}
            idx = code - 0x15
            slot = None
            if 0 <= idx < 11 and idx != 4:
                slot = idx if idx < 4 else idx - 1
                put_bytes(w, F + 0x50 + slot, [stored & 0xFF])
            w[F + 0x48] = 0x11223344
            w[F + 0x4C] = 0x01020304
            w[F + 0x58] = 0x090A0B0C
            kids = []
            if slot is not None:
                sv = s8(stored & 0xFF)
                nv = s8(val & 0xFF)
                if sv != nv:
                    kids.append(kf(0x800B466C, [('i', F + 0x4C), ('i', 0x10), ('i', nv & M32), ('i', F)], 0x5A5A0001 + code))
                    kids.append(kf(0x800A2504, [('i', N), ('i', F + 0x48), ('i', 0x14), ('i', F)], 0))
            out.append({'args': [code, val & M32, S], 'words': w, 'kids': kids})
    return out


def from_recorded(D, addr, edits, limit=24):
    """seeds made of recorded calls of the function (entry words, callee log) with changed arguments; `edits` is a list of {argument index: value}"""
    import glob
    out = []
    seen = set()
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '%08X.dcc' % addr))):
        if '/targeted/' in f or '/perturbed/' in f:
            continue
        for c in D.read(f):
            args = [a[1] for a in c['args']]
            key = tuple(args) + tuple(len(c['kids']) for _ in (0,))
            if key in seen or len(c['kids']) < 3:
                continue
            seen.add(key)
            words = {a: e for a, e, x in c['w']}
            for ed in edits:
                na = list(args)
                for i, v in ed.items():
                    na[i] = v
                out.append({'args': na, 'words': dict(words), 'kids': c['kids']})
            if len(seen) >= limit:
                return out
    return out


# ---- macStart: the offset (the program counter starts `offset` commands in), the section and the group, which no session varies
def macStart(D):
    return from_recorded(D, 0x80024988, [{7: 1}, {7: 5, 8: 3}, {7: 0xFFFF, 8: 0xFF, 10: 9}, {7: 2, 3: 100, 4: 20}])


# ---- synth_voices_update: the fader groups (volume fade and pause fade) of the 32 channels, a fade ending exactly on this tick, and the action
# (stop, pause, mute) its mode asks the sequencer for
def synth_voices_update(D):
    import glob
    SEQ_STOP, SEQ_PAUSE, SEQ_MUTE = 0x80018D40, 0x80018C2C, 0x800190AC
    CH, TICK = 0x8004F300, 0x8004BE90
    base = None
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '8001A658.dcc'))):
        if '/targeted/' in f or '/perturbed/' in f:
            continue
        for c in D.read(f):
            if len(c['kids']) >= 1:
                base = c
                break
        if base:
            break
    out = []
    if base is None:
        return out
    words0 = {a: e for a, e, x in base['w']}
    for a in list(words0):
        if CH <= a < CH + 40 * 32:
            del words0[a]
    tick = 4
    rows = []
    for time in (tick, tick + 1, tick - 1, 256 * 4 + tick, 256 * 4, 3, 0):
        for mode in (0, 1, 2, 3):
            for target, delta in ((1000, 2), (10, 5), (0, 0)):
                rows.append((time, mode, target, delta))
    k = 0
    while k < len(rows):
        group = rows[k:k + 4]
        k += 4
        w = dict(words0)
        w[TICK] = tick
        kids = list(base['kids'][:-1])
        for i in range(32):
            a = CH + 40 * i
            for o in range(0, 40, 4):
                w[a + o] = 0
        for i, (time, mode, target, delta) in enumerate(group):
            a = CH + 40 * i
            w[a + 4], w[a + 8], w[a + 12], w[a + 16] = target, delta, time & M32, 0x60 + i
            w[a + 20] = (7 << 24) | (mode << 16)
            # the pause fader: the same numbers, shifted
            w[a + 28], w[a + 32], w[a + 36] = target, delta, (time + 1) & M32
            if time != 0:
                v1 = (time - tick) & M32
                if not (v1 < 0x80000000 and v1 > 0):
                    if mode == 1:
                        kids.append(kf(SEQ_STOP, [('i', 0x60 + i)], 0))
                    elif mode == 2:
                        kids.append(kf(SEQ_PAUSE, [('i', 0x60 + i)], 0))
                    elif mode == 3:
                        kids.append(kf(SEQ_MUTE, [('i', 0x60 + i), ('i', 0), ('i', 0)], 0))
        kids.append(base['kids'][-1])
        out.append({'args': [a_[1] for a_ in base['args']], 'words': w, 'kids': kids})
    return out


# ---- seqCrossFade(request, result, unlocked): no session calls it
def seqCrossFade(D):
    out = []
    R = 0x80300000
    RES = SP + 0x100
    FP = (SP - 32) & ~7
    GETID, SEQVOL, SNDVOL, CONT, SNDCONT, MUTE, SNDMUTE, SPEED, SNDSPEED, PLAY, SNDPLAY = (0x80017644, 0x80019194, 0x80019370, 0x80018FEC, 0x8001906C,
                                                                                         0x800190AC, 0x80019144, 0x80018F20, 0x80018FA4, 0x8001558C, 0x800156E8)
    seen = set()

    def seed(flags, unlocked, has_result, idx, nidx, play_ret, ident=0x00070005, nid=0x00090006, dur=300, ndur=200, chan=77, first=0x1111, second=0x2222,
             value=1234, stream=0x80321000, group=5, program=6):
        w = {R: ident, R + 4: dur << 16, R + 8: nid, R + 12: ndur << 16, R + 16: stream, R + 20: (group << 16) | program, R + 24: chan << 24,
             R + 28: first, R + 32: second, R + 36: (value << 16) | (flags << 8)}
        w[RES] = 0x12345678
        kids = [kf(GETID, [('i', ident)], idx)]
        if idx != M32:
            if idx < 8 and (flags & 4):
                pass
            elif not (flags & 4):
                vol = SEQVOL if unlocked else SNDVOL
                mode = 2 if flags & 1 else (3 if flags & 64 else 1)
                kids.append(kf(vol, [('i', 0), ('i', dur), ('i', ident), ('i', mode)], 0))
                if has_result:
                    if flags & 2:
                        kids.append(kf(GETID, [('i', nid)], nidx))
                        if nidx != M32:
                            kids.append(kf(CONT if unlocked else SNDCONT, [('i', nid)], 0))
                            kids.append(kf(vol, [('i', chan), ('i', ndur), ('i', nid), ('i', 0)], 0))
                            if flags & 16:
                                kids.append(kf(MUTE if unlocked else SNDMUTE, [('i', nid), ('i', first), ('i', second)], 0))
                            if flags & 32:
                                kids.append(kf(SPEED if unlocked else SNDSPEED, [('i', nid), ('i', value)], 0))
                    else:
                        if unlocked:
                            kids.append(kf(PLAY, [('i', group), ('i', program), ('i', stream), ('i', FP), ('i', 1)], play_ret))
                        else:
                            kids.append(kf(SNDPLAY, [('i', group), ('i', program), ('i', stream), ('i', FP)], play_ret))
                        if play_ret != M32 and (flags & 128):
                            kids.append(kf(MUTE if unlocked else SNDMUTE, [('i', play_ret & M32), ('i', 0), ('i', 0)], 0))
        key = (tuple(sorted(w.items())), str([(k['addr'], k['args'], k['ret']) for k in kids]), unlocked, has_result)
        if key in seen:
            return
        seen.add(key)
        out.append({'args': [R, RES if has_result else 0, unlocked], 'words': w, 'kids': kids})

    for flags in (0, 1, 2, 3, 4, 5, 8, 16, 32, 64, 128, 6, 18, 34, 50, 66, 130, 24, 56, 72, 146, 240, 255, 129, 65):
        for unlocked in (1, 0):
            for has_result in (1, 0):
                for idx in (0, 7, M32):
                    for nidx in (3, M32):
                        for play_ret in (5, M32):
                            seed(flags, unlocked, has_result, idx, nidx, play_ret)
    return out


TABLE = {
    's3d_emitter_shutdown': (SHUTDOWN, 'v', s3d_emitter_shutdown),
    'sndRemoveEmitter': (REMOVE, 'i', sndRemoveEmitter),
    's3d_emitters_remove_all': (0x8001D578, 'v', s3d_emitters_remove_all),
    's3d_emitters_start': (EMSTART, 'v', s3d_emitters_start),
    's3d_emitter_calc': (CALC, 'v', s3d_emitter_calc),
    's3dHandle': (S3DHANDLE, 'v', s3dHandle),
    'synth_layer_start': (LAYER_FN, 'i', synth_layer_start),
    'synthStartSound': (STARTSOUND_FN, 'i', synthStartSound),
    'synthFXStart': (FXSTART_FN, 'i', synthFXStart),
    'car_sfx_play_at': (CARSFX_FN, 'i', car_sfx_play_at),
    'sound_emitter_schedule': (SCHED_FN, 'v', sound_emitter_schedule),
    's3d_fx_params_set': (FXPARAMS, 'v', s3d_fx_params_set),
    's3d_running_emitter_add': (RUNADD, 'v', s3d_running_emitter_add),
    's3d_starting_emitter_add': (STARTADD, 'i', s3d_starting_emitter_add),
    'macStart': (0x80024988, 'i', macStart),
    'synth_voices_update': (0x8001A658, 'v', synth_voices_update),
    'seqCrossFade': (0x80019490, 'v', seqCrossFade),
    'snd_play': (0x80092360, 'i', snd_play),
    'snd_start_cmd': (0x800D5C90, 'i', snd_start_cmd),
    'car_sounds_start': (0x800D5E64, 'v', car_sounds_start),
    'car_sound_update': (0x800E05F0, 'v', car_sound_update),
    'profile_track_option_set': (0x800B4738, 'ov', profile_track_option_set),
}


def run(cases, ref_tree, fn, dc_tree=None):
    addr, ret, seeds = TABLE[fn]
    tpl = {'addr': addr, 'sym': fn.encode(), 'retk': 0x6F76 if ret == 'ov' else S.RETK[ret], 'sp': SP}
    sd = seeds(D)
    tmp = tempfile.mkdtemp(prefix='seedcases')
    try:
        os.makedirs(os.path.join(tmp, 'seed'))
        D.write(os.path.join(tmp, 'seed', '%08X.dcc' % addr), [S.make_seed(tpl, x, 1000 + i) for i, x in enumerate(sd)])
        env = dict(os.environ, DC_PERTURB_EXACT='1')
        cmd = [sys.executable, os.path.join(HERE, '..', 'dc.py'), '--tree', dc_tree or ref_tree, '--cases', tmp, '--ref-tree', ref_tree,
               '--build', os.path.join(tmp, 'build'), '--perturb', '1', '0x%08X' % addr]
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        out = os.path.join(tmp, 'perturbed', '%08X.dcc' % addr)
        if not os.path.exists(out) or os.path.getsize(out) == 0:
            print('%s: the reference produced no case\n%s' % (fn, (r.stdout + r.stderr)[-1500:]))
            return
        got = D.read(out)
        dest = os.path.join(cases, 'targeted')
        os.makedirs(dest, exist_ok=True)
        D.write(os.path.join(dest, '%08X.dcc' % addr), got)
        print('%s: %d of %d seeds recorded by the reference' % (fn, len(got), len(sd)))
    finally:
        if os.environ.get('R3_KEEP'):
            print('kept', tmp)
        else:
            shutil.rmtree(tmp, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--cases', required=True)
    ap.add_argument('--ref-tree', required=True)
    ap.add_argument('--dc-tree', default=None)
    ap.add_argument('fns', nargs='*')
    a = ap.parse_args()
    for fn in a.fns or sorted(TABLE):
        run(a.cases, a.ref_tree, fn, a.dc_tree)


if __name__ == '__main__':
    main()
