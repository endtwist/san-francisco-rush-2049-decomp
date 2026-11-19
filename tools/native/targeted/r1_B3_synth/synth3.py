#!/usr/bin/env python3
# synth3.py: base cases for effect_node_texture_anim_step (ROM 0x80094888)
import os, sys, random, struct, importlib.util
spec = importlib.util.spec_from_file_location('synth_base', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'synth_lib.py'))
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
Rec, write, ph, f32, f2u, u2f = m.Rec, m.write, m.ph, m.f32, m.f2u, m.u2f
rnd = random.Random(94)
POOL = 0x80138880
MODEL = 0x80300100
KINDS = 0x80117530


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def hi(w):
    return (w >> 16) & 0xFFFF


def lo(w):
    return w & 0xFFFF


def case(mode, walk, dt, timer, frame, mcount, mtype, flags, mbase, mcur, mid, tex):
    n = rnd.randint(0, 20)
    obj = POOL + 24 * n
    mo = MODEL + 0x100 * rnd.randint(0, 5)
    words = {}
    ex = {}

    def put(a, entry, exit_=None):
        a = ph(a)
        words[a] = entry & 0xFFFFFFFF
        ex[a] = (entry if exit_ is None else exit_) & 0xFFFFFFFF
    kids = []
    if mode == 0:
        kids.append((0x8009079C, [obj, 1], 0))
        return Rec(0x80094888, [obj, mode], 'v', 0, [], kids)
    put(0x801170FC, walk)
    if walk != 0:
        return Rec(0x80094888, [obj, mode], 'v', 0, [(a, words[a], ex[a]) for a in words], kids)
    put(0x8002EB94, f2u(dt))
    put(obj + 12, mo)                       # link
    # +12 of the node is the link word; the model's own words below
    t1 = f32(timer - dt)
    put(obj + 16, f2u(timer), f2u(t1))
    w4 = (s16(frame) & 0xFFFF) << 16 | rnd.getrandbits(16)
    put(obj + 4, w4)
    put(mo + 12, (rnd.getrandbits(16) << 16) | (mid & 0xFFFF))        # id at +14
    put(mo + 16, ((mtype & 0xFFFF) << 16) | rnd.getrandbits(16))      # type at +16
    put(mo + 88, ((mbase & 0xFFFF) << 16) | (mcount & 0xFFFF))        # base at +88, count at +90
    put(mo + 80, ((mcur & 0xFFFF) << 16) | rnd.getrandbits(16))       # cur at +80
    if t1 > 0.0:
        return Rec(0x80094888, [obj, mode], 'v', 0, [(a, words[a], ex[a]) for a in words], kids)
    nf = s16(frame + 1)
    ex_w4 = ((nf & 0xFFFF) << 16) | (words[ph(obj + 4)] & 0xFFFF)
    ex[ph(obj + 16)] = f2u(0.0625)
    ex[ph(obj + 4)] = ex_w4
    if nf >= s16(mcount):
        kw = ((mtype & 0xFFFF) << 16) | (flags & 0xFFFF)
        put(KINDS + 48 * s16(mtype) + 0x10, kw)
        if flags & 4096:
            kids.append((0x8009079C, [obj, 1], 0))
            return Rec(0x80094888, [obj, mode], 'v', 0, [(a, words[a], ex[a]) for a in words], kids)
        if flags & 8192:
            kids.append((0x80090088, [mid & 0xFFFFFFFF, 0, 0], 0))
            kids.append((0x8009079C, [obj, 1], 0))
            return Rec(0x80094888, [obj, mode], 'v', 0, [(a, words[a], ex[a]) for a in words], kids)
        nf = 0
        ex[ph(obj + 4)] = (0 << 16) | (words[ph(obj + 4)] & 0xFFFF)
    f = s16(mbase + nf)
    if f != s16(mcur):
        # models[id].id (u16 at +20 of the 68-byte record) and the texture id table (u16 per frame)
        ma = 0x8012E700 + 68 * s16(mid) + 20
        mw = rnd.getrandbits(32)
        put(ma, mw, ((tex & 0xFFFF) << 16) | (mw & 0xFFFF))
        ta = 0x801427C0 + 2 * f
        tw_a = ta & ~3
        tw = rnd.getrandbits(32)
        put(tw_a, tw)
        texval = (tw & 0xFFFF) if (ta & 2) else (tw >> 16)
        # the stored texture id is the table entry; the model's id takes it
        ex[ph(ma)] = ((texval & 0xFFFF) << 16) | (mw & 0xFFFF)
        ex[ph(mo + 80)] = ((f & 0xFFFF) << 16) | (words[ph(mo + 80)] & 0xFFFF)
    return Rec(0x80094888, [obj, mode], 'v', 0, [(a, words[a], ex[a]) for a in words], kids)


recs = []
recs.append(case(0, 0, 0.0, 0.0, 0, 0, 0, 0, 0, 0, 0, 0))
recs.append(case(1, 5, 0.01, 0.5, 0, 4, 3, 0, 0, 0, 0, 0))
for trial in range(40):
    mode = 1
    walk = 0
    dt = f32(rnd.choice([0.01, 0.02, 0.05]))
    timer = f32(rnd.choice([0.0, 0.001, 0.02, 0.0625, 0.5]))
    frame = rnd.choice([0, 1, 2, 3, 6])
    mcount = rnd.choice([1, 3, 4, 8])
    mtype = rnd.randint(0, 130)
    flags = rnd.choice([0, 0, 0x1000, 0x2000, 0x3000, 0x0800])
    mbase = rnd.choice([0, 2, 10, 40])
    mcur = rnd.choice([0, 3, 12, 99])
    mid = rnd.randint(0, 60)
    tex = rnd.getrandbits(16)
    recs.append(case(mode, walk, dt, timer, frame, mcount, mtype, flags, mbase, mcur, mid, tex))
write(0x80094888, recs)
print('effect_node_texture_anim_step', len(recs))
