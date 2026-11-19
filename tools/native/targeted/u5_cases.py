#!/usr/bin/env python3
"""tools/native/targeted/u5_cases.py SEED_DIR [FUNCTION ...] -- seeds of lane r1-U5-pointers-audio-core (see synth.py for the method).

Writes SEED_DIR/s/<ROM ADDR>.dcc for the functions below (all of them when none is named). Each generator builds memory images from the
layout of the structure the code reads (written here from the code, not taken from any recording) and picks arguments on both sides
of every comparison the function makes.
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402
import synth as S  # noqa: E402

GEN = {}


def gen(name, addr):
    def deco(f):
        GEN[name] = (addr, f)
        return f
    return deco


MAGIC = 0xFEDCBA98
LOCK_QUEUE = 0x80152770


# ---- the game heap: Heap header (36 bytes) + 32-byte Block headers (game/memory/heap_*.c)
def heap_image(m, h, blocks, tbl=None, tbl2=None, max_handles=16):
    """blocks: [(payload size, used, tag, owner)]; returns the block header addresses.
    tbl = (count, slots address): the heap's own first handle table; tbl2 = (table address, count, slots address): a second one"""
    first = (h + 67) & ~31
    addrs = []
    a = first
    for size, used, tag, owner in blocks:
        addrs.append(a)
        a += 32 + size
    end = a
    m.u32(h + 0, MAGIC)
    m.u32(h + 4, 0)
    m.u32(h + 8, first)
    m.u32(h + 12, addrs[-1])
    m.u32(h + 16, end)
    m.u16(h + 20, max_handles)
    m.u32(h + 24, tbl[0] if tbl else 0)
    m.u32(h + 28, tbl[1] if tbl else 0)
    m.u32(h + 32, tbl2[0] if tbl2 else 0)
    for i, (size, used, tag, owner) in enumerate(blocks):
        b = addrs[i]
        m.u32(b + 0, MAGIC)
        m.u32(b + 4, addrs[i + 1] if i + 1 < len(addrs) else 0)
        m.u32(b + 8, addrs[i - 1] if i else 0)
        m.u32(b + 12, size)
        m.u32(b + 16, owner)
        m.u8(b + 20, used)
        m.u8(b + 21, tag)
        m.u8(b + 22, 0)
    if tbl2:
        m.u32(tbl2[0] + 0, tbl2[1])
        m.u32(tbl2[0] + 4, tbl2[2])
        m.u32(tbl2[0] + 8, 0)
    return addrs, end


@gen('heap_block_find', 0x80095EF4)
def g_heap_block_find():
    out = []
    for variant in range(4):
        m = S.Mem()
        h = 0x80300000
        slots, slots2, t2 = 0x80310000, 0x80310100, 0x80310200
        sizes = [(96, 1, 0, 0), (64, 1, 1, 0), (160, 0, 0, 0), (96, 1, 2, 0), (32, 1, 1, 0), (800, 0, 0, 0)]
        blocks, end = heap_image(m, h, sizes, tbl=(8, slots), tbl2=(t2, 4, slots2) if variant & 1 else None)
        for i in range(8):
            m.u32(slots + 4 * i, blocks[i % len(blocks)] + 32 + (4 * i if variant & 2 else 0))
        for i in range(4):
            m.u32(slots2 + 4 * i, blocks[(i + 3) % len(blocks)] + 32)
        # an address in a payload, a block header address (the boundary), one below the first block, one past the end
        for b in range(len(blocks)):
            for tag in (sizes[b][2], (sizes[b][2] + 1) & 3):
                out.append(S.seed(0x80095EF4, 'i', [h, blocks[b] + 32 + 4, tag], m))
            out.append(S.seed(0x80095EF4, 'i', [h, blocks[b], sizes[b][2]], m))
            out.append(S.seed(0x80095EF4, 'i', [h, blocks[b] + 31 + sizes[b][0] + 32 - 31, sizes[b][2]], m))
        out.append(S.seed(0x80095EF4, 'i', [h, blocks[0] - 1, 0], m))
        out.append(S.seed(0x80095EF4, 'i', [h, end, 0], m))
        # handle addresses: a slot of the first table, a slot of the second, the word after the last slot of a table
        for i in (0, 3, 7):
            out.append(S.seed(0x80095EF4, 'i', [h, slots + 4 * i, sizes[i % len(blocks)][2]], m))
        out.append(S.seed(0x80095EF4, 'i', [h, slots + 32, 0], m))
        out.append(S.seed(0x80095EF4, 'i', [h, slots - 4, 0], m))
        for i in (0, 2, 3):
            out.append(S.seed(0x80095EF4, 'i', [h, slots2 + 4 * i, sizes[(i + 3) % len(blocks)][2]], m))
        out.append(S.seed(0x80095EF4, 'i', [h, slots2 + 16, 0], m))
    return out


@gen('heap_alloc_at', 0x800A0FDC)
def g_heap_alloc_at():
    out = []
    h = 0x80300000
    for variant in range(6):
        m = S.Mem()
        # free blocks of different sizes between used ones; the lock calls and heap_find are the recorded callee calls
        sizes = [[(96, 1, 0, 0), (1024, 0, 0, 0), (64, 1, 0, 0), (96, 0, 0, 0), (256, 1, 0, 0), (2048, 0, 0, 0)],
                 [(2048, 0, 0, 0), (96, 1, 0, 0), (192, 0, 0, 0)],
                 [(96, 1, 0, 0), (320, 0, 0, 0), (96, 1, 0, 0), (96, 1, 0, 0)],
                 [(512, 0, 0, 0)],
                 [(96, 0, 0, 0), (96, 1, 0, 0), (1024, 0, 0, 0)],
                 [(96, 1, 0, 0), (96, 0, 0, 0), (96, 0, 0, 0), (4096, 0, 0, 0)]][variant]
        blocks, end = heap_image(m, h, sizes)
        kids = lambda addr: [D.kid(0x80007270, [LOCK_QUEUE, 0, 1], 0), D.kid(0x80095F8C, [addr], h), D.kid(0x800075E0, [LOCK_QUEUE, 0, 0], 0)]
        for bi, b in enumerate(blocks):
            payload = b + 32
            size = sizes[bi][0]
            # the payload start (nothing to carve in front), a carve of exactly 32..96 bytes in front (the gap joins the block
            # before it when under 64), and sizes around the 64-byte split limit
            for off in (0, 32, 64, 96, 128, 160, 32 * 5):
                if off + 32 > size:
                    continue
                addr = payload + off
                for want in (32, 64, 96, size - off - 32 if size - off - 32 > 0 else 32, size - off - 63, size - off - 64, size - off - 65):
                    if want <= 0 or off + want > size:
                        continue
                    out.append(S.seed(0x800A0FDC, 'i', [addr, want], m, kids(addr)))
    return out


@gen('heap_block_alloc', 0x80097384)
def g_heap_block_alloc():
    out = []
    h = 0x80300000
    for variant in range(5):
        m = S.Mem()
        sizes = [[(96, 1, 0, 0), (64, 0, 0, 0), (512, 0, 0, 0), (96, 1, 0, 0), (4096, 0, 0, 0)],
                 [(64, 0, 0, 0), (96, 1, 0, 0), (2048, 0, 0, 0)],
                 [(96, 1, 0, 0), (96, 1, 0, 0), (1024, 0, 0, 0)],
                 [(128, 0, 0, 0), (128, 0, 0, 0), (128, 0, 0, 0)],
                 [(8192, 0, 0, 0)]][variant]
        blocks, end = heap_image(m, h, sizes)
        free = [s for s in sizes if not s[1]]
        cand = {1, 31, 32, 33, 63, 64, 65, 95, 96, 97, 128, 160, 224, 480, 512, 513}
        for s in free:
            for d in (-97, -96, -65, -64, -63, -33, -32, -31, 0):
                cand.add(s[0] + d)
        for size in sorted(c for c in cand if 0 < c <= max(s[0] for s in free)):
            for owner, tag in ((0, 1), (0x80310040, 3), (0, 0)):
                out.append(S.seed(0x80097384, 'i', [h, size, owner, tag], m))
    return out


@gen('heap_init', 0x800E7B44)
def g_heap_init():
    out = []
    for h, end in ((0x80300000, 0x80340000), (0x80300020, 0x80300400), (0x80300044, 0x80301000), (0x80380000, 0x80380100), (0x80300000, 0x80300C00)):
        first = (h + 67) & ~31
        for count, a in ((16, 16), (1, 8), (64, 128), (0, 0), (3, 1), (200, 2), (33, 7)):
            if first + 32 + ((count * 4 + 31) & ~31) > end:
                continue
            m = S.Mem()
            m.u32(h + 16, end)
            slots = first + 32
            kids = [D.kid(0x80002790, [slots, 0, count * 4], slots)] if count > 0 else []
            out.append(S.seed(0x800E7B44, 'v', [h, count, a], m, kids))
    return out



# ---- SoundMacro commands: synth_mcmd_* (state = VoiceState of the voice table 0x8004BEB8, 416 bytes; command = 2 words)
VT = 0x8004BEB8
VSTRIDE = 416
CMD = 0x80250000
VS = {'command00': (0, 4), 'current04': (4, 4), 'saved08': (8, 4), 'saved0C': (12, 4), 'next_identifier': (16, 4), 'parent_identifier': (20, 4),
      'trap1C': (28, 4), 'trap20': (32, 4), 'flags': (36, 4), 'age28': (40, 4), 'ageSpeed2C': (44, 2), 'channel2E': (46, 1),
      'volume_curve': (47, 1), 'volume30': (48, 4), 'originalVolume34': (52, 4), 'panning38': (56, 4), 'panDelta3C': (60, 4),
      'status49': (73, 1), 'channel': (74, 1), 'set': (75, 1), 'external4C': (76, 1), 'base_key': (78, 2), 'key': (80, 2),
      'identifier': (96, 4), 'loop68': (104, 2), 'bend_range_down': (106, 1), 'bend_range_up': (107, 1), 'pitch_step_delta': (124, 4),
      'state98': (152, 1), 'depth99': (153, 1), 'flag9A': (154, 1), 'pan_ramp_time': (168, 4), 'pan_target': (172, 4),
      'allocationBA': (186, 2), 'activeBD': (189, 1), 'groupBE': (190, 1), 'cents': (192, 1), 'sample5C': (92, 4), 'time90': (144, 4)}


def vs_addr(i, name=None):
    return VT + i * VSTRIDE + (VS[name][0] if name else 0)


def vs_put(m, i, name, v):
    off, w = VS[name]
    a = VT + i * VSTRIDE + off
    {1: m.u8, 2: m.u16, 4: m.u32}[w](a, v)


def vs_random(m, r, i, fields=None, small=()):
    """the fields (all of VS when None) of voice i, random: bytes 0..255, halves 16 bit, words 32 bit; `small` ones stay below 64"""
    for name, (off, w) in VS.items():
        if fields is not None and name not in fields:
            continue
        v = r.getrandbits(8 * w)
        if name in small:
            v = v % 64
        vs_put(m, i, name, v)


def cmd_put(m, w0, w1, addr=CMD):
    m.u32(addr, w0)
    m.u32(addr + 4, w1)


def r32(r, n=1):
    return r.getrandbits(32) & ((1 << (32 * n)) - 1)


def mcmd(name, addr, extra_args=(), n=60, fields=None, small=(), kids=None, cmdgen=None, post=None, retk='i'):
    """n seeds: voice 3 with random fields, a random command; kids(state words, w0, w1, r) gives the callee log"""
    def g():
        r = random.Random(addr)
        out = []
        for k in range(n):
            m = S.Mem()
            vs_random(m, r, 3, fields, small)
            if cmdgen:
                w0, w1 = cmdgen(r, k)
            else:
                w0, w1 = r32(r), r32(r)
            cmd_put(m, w0, w1)
            if post:
                post(m, r, k)
            ex = list(extra_args(r, k)) if callable(extra_args) else list(extra_args)
            try:
                kk = kids(m, w0, w1, r, k, ex) if kids else []
            except TypeError:
                kk = kids(m, w0, w1, r, k) if kids else []
            out.append(S.seed(addr, retk, [vs_addr(3), CMD] + ex, m, kk))
        return out
    GEN[name] = (addr, g)


def vget(m, i, name):
    off, w = VS[name]
    a = VT + i * VSTRIDE + off
    word = m.get32(a & ~3)
    if w == 4:
        return word
    if w == 2:
        return (word >> (16 - 8 * (a & 2))) & 0xFFFF
    return (word >> (24 - 8 * (a & 3))) & 0xFF


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s8(v):
    v &= 0xFF
    return v - 0x100 if v & 0x80 else v


A_VOICESETPRIO, A_DATAGETMACRO, A_SNDRAND, A_HWISACTIVE = 0x8001EF8C, 0x80016C20, 0x8001E790, 0x8001467C
A_VARGET, A_VARSET, A_MACSTART, A_FXCOPY, A_VOLCURVE = 0x80023AD4, 0x80023B50, 0x80024988, 0x8001B744, 0x8002321C
A_INPMOD, A_SNDCONVMS = 0x800214C8, None

mcmd('synth_mcmd_add_priority', 0x80022514,
     kids=lambda m, w0, w1, r, k: [D.kid(A_VOICESETPRIO, [vs_addr(3), min(255, max(0, s16(vget(m, 3, 'channel2E') + s16(w0 >> 16)))) & 0xFF])],
     small=('channel2E',), cmdgen=lambda r, k: ((r32(r) & 0xFFFF) | (r.choice([0, 1, 5, 100, 250, 255, 0xFFFF, 0xFF00, 0x8000, 0x7FFF]) << 16), r32(r)))
mcmd('synth_mcmd_age_cnt_vel', 0x800224B0, n=60)
mcmd('synth_mcmd_piano_pan', 0x80023190, n=60)
mcmd('synth_mcmd_pitch_wheel_range', 0x800225DC, n=20)
mcmd('synth_mcmd_set_reverb', 0x80023734, n=20)
mcmd('synth_mcmd_set_priority', 0x80022580, kids=lambda m, w0, w1, r, k: [D.kid(A_VOICESETPRIO, [vs_addr(3), (w0 >> 8) & 255])], n=20)
def pitch_post(m, r, k):
    for i in range(0, 13, 2):                  # the semitone ratio table (13 u16 from 0x8002D460), ~ 4096 * 2^(i / 12)
        hi = round(4096 * 2 ** (i / 12))
        lo = round(4096 * 2 ** ((i + 1) / 12)) if i + 1 < 13 else 0
        m.u32(0x8002D460 + 2 * i, (hi << 16) | lo)
    vs_put(m, 3, 'sample5C', (r.getrandbits(8) << 24) | r.choice([1, 100, 440, 1000, 2000, 0xFFFF, r.randrange(1, 0xFFFFFF)]))


mcmd('synth_mcmd_set_pitch', 0x80022CD4, n=100,
     cmdgen=lambda r, k: ((r32(r) & 0xFF) | (r.choice([1, 100, 440, 1000, 2000, 0xFFFF, 0x8000, 65535]) << 8) | (r.getrandbits(8) << 24), r32(r)),
     post=pitch_post)

A_MACKEYOFF, A_SNDCONVMS, A_MCMDEND = 0x80021700, 0x8001E930, 0x80021BC0
A_FXSETVOL = 0x8001B7C0


def macro_addr(r):
    return r.choice([0, 0x80260000 + 8 * r.randrange(1000)])


def cmd_ids(r):
    return r.choice([0, 1, 2, 0x7F, 0xFF, 0x1234, 0xFFFF, r.getrandbits(16)])


mcmd('synth_mcmd_send_flag', 0x800225AC, n=40,
     cmdgen=lambda r, k: ((r32(r) & 0xFFFF00FF) | ((k % 16) << 8) , r32(r)))
mcmd('synth_mcmd_set_var', 0x80023D70, n=40,
     kids=lambda m, w0, w1, r, k: [D.kid(A_VARSET, [vs_addr(3), (w0 >> 8) & 255, (w0 >> 16) & 255, s16(w1) & 0xFFFFFFFF])])
def key_post(m, r, k):
    if k % 3 == 0:                              # the boundary: the key equals the threshold byte
        vs_put(m, 3, 'key', (m.get32(CMD) >> 8) & 255)


mcmd('synth_mcmd_split_key', 0x80021C58, n=60, small=(), post=key_post,
     cmdgen=lambda r, k: ((cmd_ids(r) << 16) | (r.choice([0, 20, 60, 127, 255, r.getrandbits(8)]) << 8) | r.getrandbits(8), r32(r)),
     kids=lambda m, w0, w1, r, k: ([D.kid(A_DATAGETMACRO, [(w0 >> 16) & 0xFFFF], macro_addr(r))] if vget(m, 3, 'key') >= ((w0 >> 8) & 255) else []))
mcmd('synth_mcmd_split_vel', 0x80021CDC, n=60,
     cmdgen=lambda r, k: ((cmd_ids(r) << 16) | (r.choice([0, 20, 60, 127, 255, r.getrandbits(8)]) << 8) | r.getrandbits(8), r32(r)),
     kids=lambda m, w0, w1, r, k: ([D.kid(A_DATAGETMACRO, [(w0 >> 16) & 0xFFFF], macro_addr(r))] if (vget(m, 3, 'volume30') >> 16) >= ((w0 >> 8) & 255) else []))
mcmd('synth_mcmd_trap_event', 0x80021F08, n=40,
     cmdgen=lambda r, k: ((cmd_ids(r) << 16) | r.getrandbits(16), r32(r)),
     kids=lambda m, w0, w1, r, k: [D.kid(A_DATAGETMACRO, [(w0 >> 16) & 0xFFFF], macro_addr(r))])


def split_rnd_kids(m, w0, w1, r, k):
    rnd = r.getrandbits(16)
    if k % 3 == 0:                              # the boundary: the low byte equals the threshold
        rnd = (rnd & 0xFF00) | ((w0 >> 8) & 255)
    kids = [D.kid(A_SNDRAND, [], rnd)]
    if (rnd & 255) >= ((w0 >> 8) & 255):
        kids.append(D.kid(A_DATAGETMACRO, [(w0 >> 16) & 0xFFFF], macro_addr(r)))
    return kids


mcmd('synth_mcmd_split_rnd', 0x80021DF8, n=60,
     cmdgen=lambda r, k: ((cmd_ids(r) << 16) | (r.choice([0, 20, 128, 255, r.getrandbits(8)]) << 8) | r.getrandbits(8), r32(r)),
     kids=split_rnd_kids)


def split_mod_kids(m, w0, w1, r, k):
    kids = []
    if vget(m, 3, 'channel') != 255:
        mod = r.getrandbits(16)
        if k % 3 == 0:                          # the boundary: modulation >> 7 equals the threshold
            mod = (((w0 >> 8) & 255) << 7) | (mod & 127)
        kids.append(D.kid(A_INPMOD, [vs_addr(3)], mod))
        if ((mod & 0xFFFF) >> 7) & 255 >= ((w0 >> 8) & 255):
            kids.append(D.kid(A_DATAGETMACRO, [(w0 >> 16) & 0xFFFF], macro_addr(r)))
    return kids


mcmd('synth_mcmd_split_mod', 0x80021D5C, n=60,
     cmdgen=lambda r, k: ((cmd_ids(r) << 16) | (r.choice([0, 20, 100, 255, r.getrandbits(8)]) << 8) | r.getrandbits(8), r32(r)),
     post=lambda m, r, k: vs_put(m, 3, 'channel', r.choice([255, 0, 7, r.getrandbits(8)])),
     kids=split_mod_kids)


def goto_kids(m, w0, w1, r, k):
    addr = macro_addr(r)
    kids = [D.kid(A_DATAGETMACRO, [(w0 >> 16) & 0xFFFF], addr)]
    if addr == 0:
        kids.append(D.kid(A_MCMDEND, [vs_addr(3), CMD], r.choice([0, 1])))
    return kids


mcmd('synth_mcmd_goto', 0x80021E74, n=40, kids=goto_kids)


def ifc_kids(m, w0, w1, r, k, ex):
    return [D.kid(A_VARGET, [vs_addr(3), (w0 >> 8) & 255, (w0 >> 16) & 255], r.choice([0, 1, 5, 0xFFFF, 0x8000, r.getrandbits(16)])),
            D.kid(A_VARGET, [vs_addr(3), (w0 >> 24) & 255, w1 & 255], r.choice([0, 1, 5, 0xFFFF, 0x8000, r.getrandbits(16)]))]


mcmd('synth_mcmd_if_compare', 0x80023DB8, n=80, extra_args=lambda r, k: [k % 2], kids=ifc_kids)


def vcalc_kids(m, w0, w1, r, k, ex):
    op = ex[0]
    L = r.choice([0, 1, 5, 300, 0xFFFF, 0x8000, 0x7FFF, r.getrandbits(16)])
    kids = [D.kid(A_VARGET, [vs_addr(3), (w0 >> 24) & 255, w1 & 255], L)]
    if op == 4:
        right = s16(w1 >> 8)
    else:
        R_ = r.choice([0, 1, 5, 300, 0xFFFF, 0x8000, 0x7FFF, r.getrandbits(16)])
        kids.append(D.kid(A_VARGET, [vs_addr(3), (w1 >> 8) & 255, (w1 >> 16) & 255], R_))
        right = s16(R_)
    left = s16(L)
    if op in (0, 4):
        res = left + right
    elif op == 1:
        res = left - right
    elif op == 2:
        res = left * right
    else:
        res = 0 if right == 0 else int(left / right)
    res = max(-32768, min(32767, res))
    kids.append(D.kid(A_VARSET, [vs_addr(3), (w0 >> 8) & 255, (w0 >> 16) & 255, res & 0xFFFFFFFF]))
    return kids


mcmd('synth_mcmd_var_calc', 0x80023BDC, n=100, extra_args=lambda r, k: [k % 5], kids=vcalc_kids)


def vol_kids(m, w0, w1, r, k):
    v = vget(m, 3, 'volume30')
    orig = vget(m, 3, 'originalVolume34')
    base = v if ((w1 >> 8) & 255) == 0 else orig
    v = ((((w0 >> 8) & 255) * base) & 0xFFFFFFFF) >> 7
    v = (v + (((w0 >> 16) & 255) << 16)) & 0xFFFFFFFF
    if v > 8323072:
        v = 8323072
    curve = (((w0 >> 24) & 255) << 8) | (w1 & 255)
    return [D.kid(A_VOLCURVE, [v, curve], r.choice([v, 0, r.getrandbits(23)]))]


mcmd('synth_mcmd_scale_volume', 0x800232A4, n=60, kids=vol_kids)


def loop_kids(m, w0, w1, r, k):
    kids = []
    loop = vget(m, 3, 'loop68')
    flags = vget(m, 3, 'flags')
    if loop == 0:
        if (w0 >> 16) & 1:
            kids.append(D.kid(A_SNDRAND, [], r.getrandbits(16)))
            # the divisor (w1 >> 16) must not be 0 (the original faults); the value is the kid's
            loop = (kids[-1]['ret'][0] & 0xFFFF) % ((w1 >> 16) & 0xFFFF)
        else:
            loop = (w1 >> 16) & 0xFFFF
        again = loop == 65535
        if not again:
            loop = (loop + 1) & 0xFFFF
    else:
        again = loop == 65535
    if not again:
        loop = (loop - 1) & 0xFFFF
        again = loop != 0
    if again:
        if ((w0 >> 8) & 1) and not (flags & 0x40000000) and (flags & 8):
            pass
        elif ((w0 >> 24) & 1) and not (flags & 32):
            kids.append(D.kid(A_HWISACTIVE, [vget(m, 3, 'identifier') & 255], r.choice([0, 1])))
    return kids


def loop_cmd(r, k):
    w0 = r32(r)
    w1 = (r.choice([1, 2, 3, 0xFFFF, r.getrandbits(16) | 1]) << 16) | r.getrandbits(16)
    return w0, w1


mcmd('synth_mcmd_loop', 0x80021F84, n=120, cmdgen=loop_cmd, kids=loop_kids,
     post=lambda m, r, k: vs_put(m, 3, 'loop68', r.choice([0, 0, 1, 2, 3, 0xFFFF, r.getrandbits(16)])))


def play_kids(m, w0, w1, r, k):
    macro = ((w1 >> 24) & 255) | ((w0 >> 16) << 16) | (((w1 >> 16) & 255) << 8)
    macro &= 0xFFFFFFFF
    key = vget(m, 3, 'base_key') + s8((w0 >> 8) & 255)
    key = 0 if key < 0 else (127 if key > 127 else key)
    ext = vget(m, 3, 'external4C')
    if ext:
        key |= 128
    child = r.choice([0xFFFFFFFF, 3, 5, r.randrange(32), 0xFFFFFFFF])
    kids = [D.kid(A_MACSTART, [macro, vget(m, 3, 'allocationBA'), key & 255, (vget(m, 3, 'volume30') >> 16) & 255, (vget(m, 3, 'panning38') >> 16) & 255,
                               vget(m, 3, 'channel'), vget(m, 3, 'set'), w1 & 0xFFFF, vget(m, 3, 'volume_curve'), 0, vget(m, 3, 'groupBE')], child)]
    if child != 0xFFFFFFFF and ext:
        kids.append(D.kid(A_FXCOPY, [VT + (child & 255) * VSTRIDE, vs_addr(3)]))
    return kids


def play_post(m, r, k):
    vs_put(m, 3, 'next_identifier', r.choice([0xFFFFFFFF, 0xFFFFFFFF, r.randrange(32), 0xFFFFFF00 | r.randrange(32)]))


mcmd('synth_mcmd_play_macro', 0x80022160, n=80, kids=play_kids, post=play_post)


def pan_kids(m, w0, w1, r, k):
    t = (w0 >> 16) & 0xFFFF
    return [D.kid(A_SNDCONVMS, [vs_addr(3, 'pan_ramp_time')], 0, chg=[(vs_addr(3, 'pan_ramp_time'), t * 3 if t else 0)])]


mcmd('synth_mcmd_panning', 0x800230B0, n=60, kids=pan_kids,
     cmdgen=lambda r, k: ((r.choice([0, 1, 5, 300, 0xFFFF]) << 16) | (r.getrandbits(8) << 8) | r.getrandbits(8), r32(r)))


def keyoff_post(m, r, k):
    n = r.choice([0, 1, 4, 20, 32])
    m.u8(0x8004FA18, n)
    for i in range(32):
        m.u32(VT + i * VSTRIDE + 96, r.choice([0xFFFFFFFF, r.getrandbits(32)]))
    w0 = m.get32(CMD)
    ident = (((((w0 >> 8) & 255) + vget(m, 3, 'base_key')) << 8) | ((w0 >> 16) << 16)) & 0xFFFFFFFF
    if n and k % 2 == 0:                        # a voice whose identifier is the key-off identifier
        j = r.randrange(n)
        m.u32(VT + j * VSTRIDE + 96, ident | j)


def keyoff_kids(m, w0, w1, r, k):
    n = (m.get32(0x8004FA18) >> 24) & 255
    base = vget(m, 3, 'base_key')
    ident = (((((w0 >> 8) & 255) + base) << 8) | ((w0 >> 16) << 16)) & 0xFFFFFFFF
    kids = []
    for i in range(n):
        if (ident | i) == m.get32(VT + i * VSTRIDE + 96):
            kids.append(D.kid(A_MACKEYOFF, [ident | i], 0))
    return kids


def keyoff_cmd(r, k):
    return r32(r), r32(r)


mcmd('synth_mcmd_send_keyoff', 0x80022324, n=60, cmdgen=keyoff_cmd, post=keyoff_post, kids=keyoff_kids)

# ---- sequence engine note lists (SequenceNode pool seq_nodes 0x800426B0 x256 of 24 bytes; free list head 0x80043EB0; seq.current_context 0x8004BE80;
#      SequenceContext 0x80043EB8 + c * 4088: note_head +3960 (active), note_tail +3964 (key-off))
NODES = 0x800426B0
SEQ_FREE = 0x80043EB0
SEQ_CUR = 0x8004BE80
CTXS = 0x80043EB8


def node_addr(i):
    return NODES + 24 * i


def seq_lists(r, ctx=2, na=None, np_=None, nf=None):
    """a memory image with an active list, a key-off list and a free list over distinct pool nodes; returns (mem, active, pending, free)"""
    m = S.Mem()
    ids = list(range(256))
    r.shuffle(ids)
    na = r.choice([0, 1, 2, 5]) if na is None else na
    np_ = r.choice([0, 1, 3, 6]) if np_ is None else np_
    nf = r.choice([0, 1, 2, 7]) if nf is None else nf
    lists = []
    for n in (na, np_, nf):
        lists.append([ids.pop() for _ in range(n)])
    for lst in lists:
        for j, i in enumerate(lst):
            m.u32(node_addr(i) + 0, node_addr(lst[j + 1]) if j + 1 < len(lst) else 0)
            m.u32(node_addr(i) + 4, node_addr(lst[j - 1]) if j else 0)
            m.u32(node_addr(i) + 8, r.getrandbits(32))
    c = CTXS + ctx * 4088
    m.u32(c + 3960, node_addr(lists[0][0]) if lists[0] else 0)
    m.u32(c + 3964, node_addr(lists[1][0]) if lists[1] else 0)
    m.u32(SEQ_FREE, node_addr(lists[2][0]) if lists[2] else 0)
    m.u32(SEQ_CUR, c)
    return m, lists[0], lists[1], lists[2]


def seq_note_op(name, addr, which):
    def g():
        r = random.Random(addr)
        out = []
        for k in range(60):
            m, act, pend, free = seq_lists(r)
            lst = act if which == 'active' else pend
            if not lst:
                m, act, pend, free = seq_lists(r, na=3 if which == 'active' else None, np_=3 if which != 'active' else None)
                lst = act if which == 'active' else pend
            node = r.choice(lst)
            out.append(S.seed(addr, 'v', [node_addr(node)], m))
        return out
    GEN[name] = (addr, g)


seq_note_op('seq_note_free', 0x80017410, 'active')
seq_note_op('seq_keyoff_note_free', 0x80017470, 'pending')
seq_note_op('seq_note_to_keyoff', 0x800174D0, 'active')


@gen('seq_note_alloc', 0x800173B4)
def g_seq_note_alloc():
    r = random.Random(0x800173B4)
    out = []
    for k in range(40):
        m, act, pend, free = seq_lists(r)
        out.append(S.seed(0x800173B4, 'i', [], m))
    return out


@gen('seq_notes_release', 0x8001729C)
def g_seq_notes_release():
    r = random.Random(0x8001729C)
    out = []
    for k in range(60):
        m, act, pend, free = seq_lists(r)
        out.append(S.seed(0x8001729C, 'v', [CTXS + 2 * 4088], m))
    return out


# ---- synth_input_eval(voice, input): input = the 18-byte control block of the voice at +196 (4 sources of controller, combine, s16 scale; count at +16)
A_MIDICTRL = 0x80020A04


@gen('synth_input_eval', 0x80021150)
def g_synth_input_eval():
    r = random.Random(0x80021150)
    out = []
    for k in range(120):
        m = S.Mem()
        vs_random(m, r, 3, ('channel', 'set', 'lfo170') if False else ('channel', 'set'))
        m.u16(vs_addr(3) + 368, r.getrandbits(16))          # lfo170
        m.u16(vs_addr(3) + 380, r.getrandbits(16))          # lfo17C
        base = vs_addr(3) + 196
        count = r.choice([0, 1, 2, 3, 4, 4])
        kids = []
        value = 0
        m.u8(base + 16, count)
        for i in range(count):
            controller = r.choice([1, 10, 128, 131, 132, 160, 161, 7, 64, 130, r.getrandbits(8)])
            combine = r.choice([0, 1, 2])
            scale = r.choice([256, -256, 100, 1000, -32768, 32767, r.getrandbits(16) - 32768, 0, 25600])
            m.u8(base + 4 * i, controller)
            m.u8(base + 4 * i + 1, combine)
            m.u16(base + 4 * i + 2, scale)
            if controller not in (160, 161):
                ret = r.choice([0, 8192, 16383, 0xFFFF, r.getrandbits(16), r.getrandbits(14)])
                kids.append(D.kid(A_MIDICTRL, [controller, vget(m, 3, 'channel'), vget(m, 3, 'set')], ret))
        out.append(S.seed(0x80021150, 'i', [vs_addr(3), base], m, kids))
    return out

A_TRANSEXCTRL = 0x80021548


@gen('synth_input_select', 0x80023754)
def g_synth_input_select():
    r = random.Random(0x80023754)
    out = []
    for k in range(120):
        m = S.Mem()
        vs_random(m, r, 3, ('flags',))
        base = vs_addr(3) + 196 + 18 * r.randrange(0, 2)          # a control block of the voice (the first two blocks of 9)
        count = r.choice([0, 1, 2, 3, 4])
        m.u8(base + 16, count)
        for i in range(4):
            m.u8(base + 4 * i, r.getrandbits(8))
            m.u8(base + 4 * i + 1, r.choice([0, 1, 2]))
            m.u16(base + 4 * i + 2, r.getrandbits(16))
        flag = 1 << r.randrange(32)
        if k % 2 == 0:
            vs_put(m, 3, 'flags', vget(m, 3, 'flags') | flag)
        else:
            vs_put(m, 3, 'flags', vget(m, 3, 'flags') & ~flag & 0xFFFFFFFF)
        w0 = r32(r)
        w1 = (r32(r) & ~0xFF) | r.choice([0, 1, 2, 3, r.getrandbits(8)])
        cmd_put(m, w0, w1)
        flags = vget(m, 3, 'flags')
        c = count
        if not (flags & flag) or (w1 & 255) == 0:
            c = 0
        kids = [D.kid(A_TRANSEXCTRL, [(w0 >> 8) & 255], r.getrandbits(8))] if c < 4 else []
        out.append(S.seed(0x80023754, 'v', [vs_addr(3), base, CMD, flag], m, kids))
    return out

# ---- small leaf functions of the audio code
def rfloat(r):
    return r.choice([0.0, 1.0, -1.0, 0.5, 3.0, -7.25, 1e-3, 1e3, r.uniform(-100, 100), r.uniform(-1, 1), r.uniform(-1e6, 1e6)])


@gen('salNormalizeVector', 0x80024C9C)
def g_sal_normalize():
    r = random.Random(0x80024C9C)
    out = []
    for k in range(60):
        m = S.Mem()
        a = 0x80260000
        for i in range(3):
            m.f32(a + 4 * i, 0.0 if k % 15 == 0 else rfloat(r))
        out.append(S.seed(0x80024C9C, 'f', [a], m))
    return out


@gen('salApplyMatrix', 0x80024BF0)
def g_sal_apply_matrix():
    r = random.Random(0x80024BF0)
    out = []
    for k in range(60):
        m = S.Mem()
        mat, vin, vout = 0x80260000, 0x80260100, 0x80260200 if k % 4 else 0x80260100
        for i in range(12):
            m.f32(mat + 4 * i, rfloat(r))
        for i in range(3):
            m.f32(vin + 4 * i, rfloat(r))
            m.f32(0x80260200 + 4 * i, rfloat(r))
        out.append(S.seed(0x80024BF0, 'v', [mat, vin, vout], m))
    return out


@gen('data_layer_compare', 0x80016F58)
def g_layer_compare():
    r = random.Random(0x80016F58)
    out = []
    for k in range(60):
        m = S.Mem()
        l, rr = 0x80260000, 0x80260040
        kl = r.choice([0, 1, 5, 0x7FFF, 0x8000, 0xFFFF, r.getrandbits(16)])
        kr = kl if k % 4 == 0 else r.choice([0, 1, 5, 0x7FFF, 0x8000, 0xFFFF, r.getrandbits(16)])
        m.u32(l, r32(r))
        m.u16(l + 4, kl)
        m.u32(rr, r32(r))
        m.u16(rr + 4, kr)
        out.append(S.seed(0x80016F58, 'i', [l, rr], m))
    return out


@gen('inpFXCopyCtrl', 0x80020DA8)
def g_inp_fx_copy():
    r = random.Random(0x80020DA8)
    out = []
    ctrls = [0, 1, 31, 32, 63, 64, 100, 127, 128, 129, 130, 131, 132, 133, 134 - 1, 70, 90]
    for k in range(120):
        m = S.Mem()
        d, s = r.randrange(32), r.randrange(32)
        vs_put(m, 3, 'identifier', r.getrandbits(24) << 8 | d)
        vs_put(m, 5, 'identifier', r.getrandbits(24) << 8 | s)
        # the default set's channels: random bytes over both records
        for ch in (d, s):
            base = 0x80055000 + ch * 134
            for off in range(134):
                m.u8(base + off, r.getrandbits(8))
        out.append(S.seed(0x80020DA8, 'v', [ctrls[k % len(ctrls)], vs_addr(3), vs_addr(5)], m))
    return out

A_FRQ2PITCH, A_MCMDWAIT = 0x80014D30, 0x8002193C


def sweep_kids(m, w0, w1, r, k, ex):
    delta = s16(w0 >> 16)
    arg = delta if delta >= 0 else -delta
    return [D.kid(A_FRQ2PITCH, [arg & 0xFFFFFFFF], r.choice([0, 1, 100, 0x1000, r.getrandbits(15)])),
            D.kid(A_MCMDWAIT, [vs_addr(3), CMD], r.choice([0, 1]))]


mcmd('synth_mcmd_pitch_sweep', 0x8002300C, n=80, extra_args=lambda r, k: [k % 2], kids=sweep_kids,
     cmdgen=lambda r, k: ((r.choice([0, 1, 100, 0x7FFF, 0x8000, 0xFFFF, r.getrandbits(16)]) << 16) | r.getrandbits(16), r32(r)))


def main():
    outdir = sys.argv[1]
    want = sys.argv[2:] or sorted(GEN)
    by_addr = {}
    for n in want:
        addr, f = GEN[n]
        by_addr[addr] = f()
        print('%-28s 0x%08X %d seeds' % (n, addr, len(by_addr[addr])))
    S.write_seeds(outdir, by_addr)


if __name__ == '__main__':
    main()
