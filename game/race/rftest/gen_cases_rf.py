#!/usr/bin/env python3
"""gen_cases_rf.py — case files of the raceframe oracle (docs/082).

  cases_rf_real.txt   real calls on emulator states:
                        anim / pos / orient: every 0x800C0AC0 task of the physics object
                          list 0x800B0868 (cap=800B0868:K: the ROM list walk runs in mipsi to
                          the K-th entry of the target), on the in-race polls
                          dumps/crash10/states and the first race frames dumps/load10/emu;
                        quad: the per-car draw pass 0x800B1F30(i) (cap=800B1F30, a0 = car i) of
                          the battle first race frames v06..v13;
                        layers: 0x800DFBA0 for every car of every state (IPA s0 = car);
                        layer: its real calls inside 0x800DFBA0 (cap=800DFBA0, preg s0 = car).
  cases_rf_pert.txt   designed perturbations (post-capture pokes at the target's entry, or
                      pokes of a direct call), each line commented with the branch it is for.
                      State-dependent values (pointers, flags, times) are read from the dump.
usage: gen_cases_rf.py [DUMPS]   (default <repo>/dumps)"""
import array, gzip, math, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
DUMPS = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'dumps')
EMU = os.path.join(DUMPS, 'load10', 'emu')
SD = os.path.join(DUMPS, 'crash10', 'states')
CARS, CS = 0x8014A250, 0x808
RECS, RS = 0x80152818, 0x3B8
LIST = 0x801391F0
LAYERS = 0x801406C0

_cache = {}


def load(path):
    if path in _cache:
        return _cache[path]
    d = gzip.open(path).read() if path.endswith('.gz') else open(path, 'rb').read()
    if d[0xE6AF8:0xE6AFA] != b'\x27\xbd':
        w = array.array('I', d); w.byteswap(); d = w.tobytes()
    _cache.clear(); _cache[path] = d
    return d


def rd(m, a, n): return m[(a & 0x7FFFFF):(a & 0x7FFFFF) + n]
def u8(m, a): return rd(m, a, 1)[0]
def s8(m, a): return struct.unpack('>b', rd(m, a, 1))[0]
def u16(m, a): return struct.unpack('>H', rd(m, a, 2))[0]
def s16(m, a): return struct.unpack('>h', rd(m, a, 2))[0]
def u32(m, a): return struct.unpack('>I', rd(m, a, 4))[0]
def s32(m, a): return struct.unpack('>i', rd(m, a, 4))[0]
def f32(m, a): return struct.unpack('>f', rd(m, a, 4))[0]
def fh(x): return '%08X' % struct.unpack('>I', struct.pack('>f', x))[0]
def car(i): return CARS + i * CS
def rec(i): return RECS + i * RS
def pt(path, i): return path + i * 0x44


def tasks(m, fn):
    out, t, n = [], u32(m, LIST), 0
    while t and n < 600:
        if u32(m, t + 0x14) == fn:
            out.append(t)
        t = u32(m, t); n += 1
    return out


def dumpname(path):
    return '${DUMPS}/' + os.path.relpath(path, DUMPS)


real, pert = [], []
# The audio command queue 0x801427A8 holds the audio thread (prio 10) waiting in every capture;
# a send to it wakes that thread and the game thread yields (eret into __osDispatchThread),
# which mipsi has no scheduler for. The sound cases run with the thread not waiting
# (mtqueue = __osThreadTail 0x8002C3D0: the audio thread busy), a state the game passes
# through every audio frame.
NOWAIT = '801427A8:4:8002C3D0'


def P(line, why):
    pert.append(line + '  # ' + why)


def anim_info(m, task):
    obj = u32(m, task + 0xC); ar = u32(m, obj + 0x6C); ph = u32(m, ar)
    return obj, ar, ph


# ---------------------------------------------------------------------------- states
crash = sorted(f for f in os.listdir(SD) if f.endswith('.bin'))
grids = sorted(f for f in os.listdir(EMU) if f.endswith('_grid.bin.gz'))

# ---- anim / pos / orient real: every anim task, every 3rd crash state + every grid
for f in crash[::3] + ['GRID/' + g for g in grids]:
    path = os.path.join(EMU, f[5:]) if f.startswith('GRID/') else os.path.join(SD, f)
    m = load(path)
    at = tasks(m, 0x800C0AC0)
    for k in range(1, len(at) + 1):
        real.append('anim %s cap=800B0868:%d' % (dumpname(path), k))
    for k in range(1, min(len(at), 12) + 1):
        real.append('pos %s cap=800B0868:%d' % (dumpname(path), k))
        real.append('orient %s cap=800B0868:%d' % (dumpname(path), k))

# ---- layers real: every car, every 3rd crash state and every grid
for f in crash[::3] + ['GRID/' + g for g in grids]:
    path = os.path.join(EMU, f[5:]) if f.startswith('GRID/') else os.path.join(SD, f)
    m = load(path)
    n = max(1, min(8, s32(m, 0x8014A0FC) if 0 < s32(m, 0x8014A0FC) <= 8 else 8))
    for i in range(8):
        real.append('layers %s a=car:%d poke=%s' % (dumpname(path), i, NOWAIT))
        real.append('layer %s cap=800DFBA0 preg=s0:%X poke=%s' % (dumpname(path), car(i), NOWAIT))

# ---- quad real: battle first race frames, every car record with a quad task
for g in grids:
    path = os.path.join(EMU, g)
    m = load(path)
    if s32(m, 0x8014A110) != 6:
        continue
    for i in range(8):
        if u32(m, rec(i) + 0x22C) == 0x8008C884:
            real.append('quad %s a=%d cap=800B1F30' % (dumpname(path), i))

# ---------------------------------------------------------------------------- designed: anim
base = os.path.join(SD, 'carcar_p1380.bin')
B = dumpname(base)
m = load(base)
at = tasks(m, 0x800C0AC0)
objs = [anim_info(m, t) for t in at]


def anim_lines(k, pokes, why, extra=''):
    P('anim %s cap=800B0868:%d ppoke=%s%s' % (B, k, ','.join(pokes), extra), why)


GDT = f32(m, 0x8002EB94)
for k in range(1, len(at) + 1):
    task = at[k - 1]
    obj, ar, ph = objs[k - 1]
    fl = u32(m, ph + 0x10); npts = s16(m, ph + 0x14); path = u32(m, ph + 0x1C); seg = s16(m, ar + 0xC)
    mrec = 0x80117530 + s16(m, obj + 0x10) * 0x30
    # removal / gates
    P('anim %s cap=800B0868:%d reg=a1:0' % (B, k), 'mode 0: task removal 0x8009079C')
    anim_lines(k, ['801174B4:4:0'], 'run gate off (neither 0x7C0000 nor 8)')
    anim_lines(k, ['801174B4:4:8'], 'run gate bit 3 only')
    anim_lines(k, ['801170FC:4:1'], 'pause word set')
    anim_lines(k, ['%X:4:%X' % (ph + 0x10, fl | 0x100)], 'PTHD stopped')
    anim_lines(k, ['%X:1:%X' % (obj + 4, u8(m, obj + 4) & ~2 & 0xFF)], 'liveness bit clear: removal (0x80090088 unless PTHD 0x8000)')
    anim_lines(k, ['%X:1:%X' % (obj + 4, u8(m, obj + 4) & ~2 & 0xFF), '%X:4:%X' % (ph + 0x10, fl | 0x8000)],
               'removal with PTHD 0x8000 (no 0x80090088)')
    # segment stepping: t past T for each direction / flags at several segments
    for sg in sorted(set([0, 1, max(0, npts // 2), max(0, npts - 2), max(0, npts - 1)])):
        if sg >= npts:
            continue
        T = f32(m, pt(path, sg) + 0x38)
        nxt = pt(path, sg + 1) if sg + 1 < npts else 0
        for dirn in (4, 8):
            for flags in (0, 1, 2, 0x80, 0x4000, 0x20, 0x21, 0x22, 0xA0, 0x4020):
                f = (fl & ~0x40C3 & ~0x100 & ~0x20) | flags
                pk = ['%X:2:%X' % (ar + 0xC, sg), '%X:2:%X' % (ar + 0xE, dirn), '%X:4:%s' % (ar + 4, fh(T)),
                      '%X:4:%X' % (ph + 0x10, f)]
                anim_lines(k, pk, 'step seg %d dir %d PTHD %#x' % (sg, dirn, flags))
            if nxt:
                kf = u32(m, nxt + 0x40)
                pk = ['%X:2:%X' % (ar + 0xC, sg), '%X:2:%X' % (ar + 0xE, dirn), '%X:4:%s' % (ar + 4, fh(T)),
                      '%X:4:%X' % (nxt + 0x40, kf | 0x40)]
                anim_lines(k, pk, 'next key STOP flag seg %d dir %d' % (sg, dirn))
        # two segments in one frame (t = T + next T), zero-length segment
        if sg + 1 < npts:
            T2 = f32(m, pt(path, sg + 1) + 0x38)
            anim_lines(k, ['%X:2:%X' % (ar + 0xC, sg), '%X:2:4' % (ar + 0xE), '%X:4:%s' % (ar + 4, fh(T + T2 + 0.001))],
                       'two segments in one frame')
    if k > 6:
        continue
    # key flags of the current key: HOLDPOS / NOSCALE / NOROT combos (move/orient/sfx choice)
    pk0 = pt(path, seg)
    kf0 = u32(m, pk0 + 0x40)
    for kb in (0, 2, 4, 0x10, 0x14, 0x16, 0x12, 0x08, 0x10000000, 0x20):
        for st in (0, 0x100):
            anim_lines(k, ['%X:4:%X' % (pk0 + 0x40, (kf0 & ~0x1000003E) | kb), '%X:4:%X' % (ph + 0x10, (fl & ~0x100) | st)] if not st else
                       ['%X:4:%X' % (pk0 + 0x40, (kf0 & ~0x1000003E) | kb)],
                       'key flags %#x' % kb)
    # model texture-frame animation: id 0x169 / 0x16D / other, timer expiry, frame wrap
    for mid in (0x169, 0x16D, 0x100, -1):
        for tm in (0.001, 1.0):
            for fr in (0, 2):
                pk = ['%X:2:%X' % (mrec + 0x14, mid & 0xFFFF), '%X:4:%s' % (task + 0x10, fh(tm)),
                      '%X:2:%X' % (task + 4, fr), '%X:2:3' % (obj + 0x5A), '%X:2:%X' % (obj + 0x58, 5),
                      '%X:2:%X' % (obj + 0x50, 7 if fr == 0 else 6)]
                anim_lines(k, pk, 'tex anim id %#x timer %g frame %d' % (mid & 0xFFFF, tm, fr))
                anim_lines(k, pk + ['%X:4:%X' % (ph + 0x10, fl | 0x8000)], 'tex anim with PTHD 0x8000 (no display write)')
    # moving collision body (model type 4), both directions
    for dirn in (4, 8):
        anim_lines(k, ['%X:2:4' % (mrec + 0x10), '%X:2:%X' % (ar + 0xE, dirn), '%X:4:%s' % (ar + 0x10, fh(12.5))],
                   'collision body dir %d' % dirn)
    # scale interpolation: NOSCALE clear, last key wraps, REV
    for dirn in (4, 8):
        for sg in (0, max(0, npts - 1)):
            p_ = pt(path, sg)
            anim_lines(k, ['%X:2:%X' % (ar + 0xC, sg), '%X:2:%X' % (ar + 0xE, dirn), '%X:4:%X' % (p_ + 0x40, (u32(m, p_ + 0x40) & ~0x12) | 0x2),
                           '%X:4:%s' % (p_ + 0x18, fh(1.5)), '%X:4:%s' % (pt(path, (sg + 1) % npts) + 0x1C, fh(0.5)),
                           '%X:4:%s' % (ar + 4, fh(0.0))],
                       'scale interpolation seg %d dir %d' % (sg, dirn))

# trigger state machine (PTHD 0x40): link = another object's PTHD (0x18), lar = its AnimRec
for k in range(1, min(len(at), 5) + 1):
    obj, ar, ph = objs[k - 1]
    lobj, lar, lph = objs[k % len(objs)]
    fl = u32(m, ph + 0x10) & ~0x7FFF00 & ~0x1C0
    lfl = u32(m, lph + 0x10)
    for bits in (0x4000, 0x4200, 0x4400, 0x4100, 0x4600, 0x4500, 0x2000 | 0x100000, 0x2000 | 0x100000 | 0x8000, 0x600,
                 0x700, 0x1600, 0x1600 | 0x200000, 0x600 | 0x200000, 0x600 | 0x200000 | 0x8000, 0x1600 | 0x8000,
                 0x200, 0x400, 0x2000, 0x100000):
        for lbit in (0, 0x100):
            for ldir in (4, 8):
                pk = ['%X:4:%X' % (ph + 0x10, fl | 0x40 | bits), '%X:4:%X' % (ph + 0x18, lph),
                      '%X:4:%X' % (lph + 0x10, (lfl & ~0x100) | lbit), '%X:4:%X' % (lph + 0x20, lar),
                      '%X:2:%X' % (lar + 0xE, ldir), '%X:2:%X' % (ar + 0xE, 4 if ldir == 8 else 8)]
                anim_lines(k, pk, 'trigger PTHD %#x link bit %#x link dir %d' % (bits, lbit, ldir))

# ---------------------------------------------------------------------------- designed: pos / orient
for k in range(1, min(len(at), 6) + 1):
    obj, ar, ph = objs[k - 1]
    fl = u32(m, ph + 0x10); npts = s16(m, ph + 0x14); path = u32(m, ph + 0x1C)
    for sg in sorted(set([0, max(0, npts - 2), max(0, npts - 1)])):
        p_ = pt(path, sg)
        kf = u32(m, p_ + 0x40)
        T = f32(m, p_ + 0x38)
        for dirn in (4, 8):
            for kb in (0, 8, 0x10000000, 0x20):
                for pf in (0, 2, 0x80, 0x82, 0x20, 0x22):
                    for tt in (0.25, 0.75):
                        pk = ['%X:2:%X' % (ar + 0xC, sg), '%X:2:%X' % (ar + 0xE, dirn),
                              '%X:4:%X' % (p_ + 0x40, (kf & ~0x10000028) | kb), '%X:4:%X' % (ph + 0x10, (fl & ~0xA3) | pf),
                              '%X:4:%s' % (ar + 4, fh(T * tt))]
                        if kb == 0 and pf == 0 and tt == 0.25:
                            pk.append('%X:4:%s' % (pt(path, (sg + 1) % npts) + 0x3C, fh(f32(m, p_ + 0x3C) * 0.5 + 3.0)))
                        P('pos %s a=%X poke=%s' % (B, obj, ','.join(pk)), 'pos seg %d dir %d key %#x PTHD %#x tt %g' % (sg, dirn, kb, pf, tt))
                        P('orient %s a=%X poke=%s' % (B, obj, ','.join(pk)), 'orient seg %d dir %d key %#x PTHD %#x tt %g' % (sg, dirn, kb, pf, tt))
        # last key with a nonzero duration: the next key wraps to 0 only for a looping path
        for pf in (0, 2):
            P('orient %s a=%X poke=%X:2:%X,%X:4:%s,%X:4:%X,%X:4:%X,%X:4:%s' % (B, obj, ar + 0xC, npts - 1, pt(path, npts - 1) + 0x38, fh(2.0),
                                                                           pt(path, npts - 1) + 0x40, u32(m, pt(path, npts - 1) + 0x40) & ~0x20,
                                                                           ph + 0x10, (fl & ~0x3) | pf, ar + 4, fh(0.5)),
              'orient last key T 2.0 PTHD loop %d' % pf)
        # zero-length segment (orient: T == 0)
        P('orient %s a=%X poke=%X:2:%X,%X:4:0,%X:4:%X' % (B, obj, ar + 0xC, sg, p_ + 0x38, p_ + 0x40, kf & ~0x20), 'orient T == 0')
    # game mode 5: sfx only near the player (inside / outside the squared distance)
    p_ = pt(path, s16(m, ar + 0xC))
    for d in (1.0, 5000.0):
        pk = ['%X:4:%X' % (ph + 0x10, fl | 0x20), '8014A110:4:5',
              '80152820:4:%s' % fh(f32(m, obj + 0x38) + d), '80152824:4:%s' % fh(f32(m, obj + 0x3C)),
              '80152828:4:%s' % fh(f32(m, obj + 0x40))]
        P('pos %s a=%X poke=%s' % (B, obj, ','.join(pk)), 'pos sfx mode 5 player at %g ft' % d)
        P('orient %s a=%X poke=%s' % (B, obj, ','.join(pk)), 'orient sfx mode 5 player at %g ft' % d)
        P('anim %s cap=800B0868:%d ppoke=%s' % (B, k, ','.join(pk)), 'anim with sfx mode 5 player at %g ft' % d)

# ---------------------------------------------------------------------------- designed: layers / layer
LIVE = {}
for f in ('carcar_p1380.bin', 'wall_p1702.bin', 'jump_p1700.bin' if os.path.exists(os.path.join(SD, 'jump_p1700.bin')) else 'wall_p2002.bin'):
    path = os.path.join(SD, f); m2 = load(path)
    eb, msk = u32(m2, 0x80110244), s32(m2, 0x80146104)
    hs = [s32(m2, eb + e * 68 + 12) for e in range(min(msk + 1, 64))] if 0 <= msk < 4096 else []
    LIVE[path] = [h for e, h in enumerate(hs) if h >= 0 and (h & msk) == e][:3]
for f in ('carcar_p1380.bin', 'wall_p1702.bin', 'jump_p1700.bin' if os.path.exists(os.path.join(SD, 'jump_p1700.bin')) else 'wall_p2002.bin'):
    path = os.path.join(SD, f); m2 = load(path); D = dumpname(path)
    for i in (0, 1, 3):
        c = car(i)
        slot = s16(m2, c + 0x7C6)
        L = LAYERS + slot * 0x3C
        for surf in ((0, 0, 0, 0), (1, 1, 1, 1), (2, 2, 3, 3), (0, 1, 2, 3), (1, 1, 0, 2), (2, 3, 2, 1), (4, 4, 4, 4),
                     (0, 0, 1, 2), (3, 0, 0, 0), (1, 0, 0, 0), (0, 2, 2, 2), (5, 1, 2, 0)):
            for rpm in (0, 200, -640, 4000, 100000 & 0x7FFF, -32768):
                lv_ = LIVE.get(path, [5, 6, 7]) + [5, 6, 7]
                for hdl in ((-1, -1, -1), tuple(lv_[:3]), (-1, lv_[1], lv_[2]), (lv_[0], -1, lv_[2]), (lv_[0], lv_[1], -1)):
                    if hdl != (-1, -1, -1) and rpm not in (200, 4000):
                        continue
                    pk = [NOWAIT] + ['%X:2:%X' % (c + 0x61C + 2 * w, surf[w]) for w in range(4)]
                    pk.append('%X:2:%X' % (c + 0x758, rpm & 0xFFFF))
                    pk += ['%X:4:%X' % (L + 0x14 * j, hdl[j] & 0xFFFFFFFF) for j in range(3)]
                    pk += ['%X:4:%s' % (c + 0x7F8 + 4 * w, fh([0.1, 0.9, 0.3, 0.0][w])) for w in range(4)]
                    P('layers %s a=car:%d poke=%s' % (D, i, ','.join(pk)), 'surfaces %s rpm %d handles %s' % (surf, rpm, hdl))
        for thr in (0.0, 10.0):
            pk = [NOWAIT] + ['%X:2:2' % (c + 0x61C + 2 * w) for w in range(4)] + ['%X:2:%X' % (c + 0x758, 600)]
            pk += ['%X:4:%X' % (L + 0x14 * j, 0xFFFFFFFF if j == 1 else 9) for j in range(3)]
            pk.append('80124374:4:%s' % fh(thr))
            P('layers %s a=car:%d poke=%s' % (D, i, ','.join(pk)), 'layer 1 start, threshold [0x80124374] = %g' % thr)
        # live sound handles of this state (entity table [0x80110244], 0x44-byte entries, id at
        # +0xC; a handle h is live when entry[h & [0x80146104]].id == h): client_sync /
        # 0x80091CA4 act only on a live handle
        eb, msk = u32(m2, 0x80110244), s32(m2, 0x80146104)
        live = [s32(m2, eb + e * 68 + 12) for e in range(min(msk + 1, 64)) if 0 <= msk < 4096]
        live = [h for e, h in enumerate(live) if h >= 0 and (h & msk) == e][:3] or [9, 10, 11]
        # 0x800DFB08 direct: level / style equal or different
        for j in range(3):
            st = L + 0x14 * j
            lv0, sy0 = f32(m2, st + 4), f32(m2, st + 8)
            for lv, sy, why in ((lv0, sy0, 'both equal'), (lv0 + 0.5, sy0, 'level differs'), (lv0, sy0 + 0.25, 'style differs'),
                                (lv0 + 0.5, sy0 + 0.25, 'both differ')):
                P('layer %s a=%X,f:%r,f:%r poke=%s,%X:4:%X' % (D, st, lv, sy, NOWAIT, st, 9 + j), 'state %d: %s' % (j, why))
                for h in live:
                    for cap in (1, 2):
                        P('layer %s a=%X,f:%r,f:%r poke=%s,%X:4:%X,80142738:4:%X,%X:4:%s,%X:4:%s' % (
                            D, st, lv, sy, NOWAIT, st, h, cap, st - 4, fh(lv0 + 0.5), st + 12, fh(sy0 + 0.25)),
                          'state %d: %s, live handle %#x, lock capacity %d, neighbours = the new values' % (j, why, h, cap))
                    P('layer %s a=%X,f:%r,f:%r poke=%s,%X:4:%X' % (D, st, lv0, sy0, NOWAIT, st, h),
                      'state %d: values equal (no call), live handle %#x' % (j, h))

# ---------------------------------------------------------------------------- designed: quad
for g in ('v06_grid.bin.gz', 'v09_grid.bin.gz', 'v12_grid.bin.gz'):
    path = os.path.join(EMU, g); m3 = load(path); D = dumpname(path)
    for i in range(8):
        if u32(m3, rec(i) + 0x22C) != 0x8008C884:
            continue
        task = rec(i) + 0x218
        k = s16(m3, task + 4)
        view = 0x80150B70 + k * 0x98
        vx, vy, vz = f32(m3, view + 0x24), f32(m3, view + 0x28), f32(m3, view + 0x2C)
        r, c = rec(i), car(i)
        gate = ['801613A8:1:1', '801174B4:4:400000']
        P('quad %s a=%X,0 poke=801613A8:1:0' % (D, task), 'hidden: [0x801613A8] == 0')
        P('quad %s a=%X,0 poke=801613A8:1:1,801174B4:4:200000' % (D, task), 'hidden: gate bit 22 clear')
        for r358 in (0, 1):
            for c6c4 in (0xFFFF, 0):
                for mode in (6, 0):
                    P('quad %s a=%X,0 poke=%s,%X:1:%X,%X:2:%X,8014A110:4:%X' % (D, task, ','.join(gate), r + 0x358, r358, c + 0x6C4, c6c4, mode),
                      'visibility rec+0x358 %d car+0x6C4 %#x mode %d' % (r358, c6c4, mode))
        # colours: battle alpha from rec+0x3A1 / table; car kind 2 / other; mode 2 alpha; 0x801613C0 cap
        for kind in (2, 1):
            for bit in (0, 1):
                for a2 in (1, 2, 0):
                    for a1v in (0x10, 0x90):
                        for mode in (6, 2, 0):
                            for capf in (0, 1):
                                if mode != 6 and (bit or a2):
                                    continue
                                pk = gate + ['%X:1:0' % (r + 0x358), '%X:2:FFFF' % (c + 0x6C4), '8014A110:4:%X' % mode,
                                             '%X:1:%X' % (c + 0x7CC, kind), '%X:4:%X' % (r + 0x38C, (u32(m3, r + 0x38C) & ~1) | bit),
                                             '%X:1:%X' % (r + 0x3A2, a2), '%X:1:%X' % (r + 0x3A1, a1v), '%X:1:1' % (r + 0x3A0),
                                             '%X:1:%X' % (0x801613C0 + s16(m3, c + 0x7C6) * 4 + k, capf), '8011B57B:1:%X' % (0x75 if capf else 0x30)]
                                P('quad %s a=%X,0 poke=%s' % (D, task, ','.join(pk)),
                                  'colour kind %d bit %d 3A2 %d 3A1 %#x mode %d cap %d' % (kind, bit, a2, a1v, mode, capf))
        # battle angle bands: car placed around the view on a circle; camera count 1 / 2
        for ncam in (1, 2):
            for th in range(0, 360, 10):
                for rad in (30.0, 400.0):
                    x = vx + rad * math.cos(math.radians(th)); z = vz + rad * math.sin(math.radians(th))
                    pk = gate + ['%X:1:0' % (r + 0x358), '%X:2:FFFF' % (c + 0x6C4), '8014A110:4:6', '8017A63C:1:%X' % ncam,
                                 '%X:4:%s' % (r + 8, fh(x)), '%X:4:%s' % (r + 0xC, fh(vy - 3.0)), '%X:4:%s' % (r + 0x10, fh(z))]
                    P('quad %s a=%X,0 poke=%s' % (D, task, ','.join(pk)), 'battle angle %d deg radius %g cameras %d' % (th, rad, ncam))
        # non-battle modes on the same records (path 0x8008CEF0)
        for mode in (0, 2, 4):
            for th in (0, 135, 270):
                x = vx + 50 * math.cos(math.radians(th)); z = vz + 50 * math.sin(math.radians(th))
                pk = gate + ['%X:1:0' % (r + 0x358), '%X:2:FFFF' % (c + 0x6C4), '8014A110:4:%X' % mode,
                             '%X:4:%s' % (r + 8, fh(x)), '%X:4:%s' % (r + 0x10, fh(z))]
                P('quad %s a=%X,0 poke=%s' % (D, task, ','.join(pk)), 'non-battle mode %d angle %d' % (mode, th))

hdr = '# GENERATED by gen_cases_rf.py (docs/082)\n'
open(os.path.join(HERE, 'cases_rf_real.txt'), 'w').write(hdr + '\n'.join(real) + '\n')
open(os.path.join(HERE, 'cases_rf_pert.txt'), 'w').write(hdr + '\n'.join(pert) + '\n')
print('real %d, pert %d' % (len(real), len(pert)))
