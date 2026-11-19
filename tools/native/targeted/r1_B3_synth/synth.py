#!/usr/bin/env python3
# synth.py: hand-made base cases (DCC1 records) for B3 functions that no session calls. Words are physical addresses with
# their entry and exit values; the exit values follow the reference port (checked by running the reference tree through the
# identity harness). Perturbation then varies them with the reference as the oracle.
import struct, random, os, sys

OUT = os.environ.get('SYNTH_OUT', 'cases/synth')
os.makedirs(OUT, exist_ok=True)
rnd = random.Random(2049)
SP = 0x80825AE8


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def f2u(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def u2f(u):
    return struct.unpack('<f', struct.pack('<I', u))[0]


def ph(a):
    return a & 0x1FFFFFFF


class Rec:
    def __init__(self, addr, args, retk, ret, words, kids=()):
        self.addr, self.args, self.retk, self.ret, self.words, self.kids = addr, args, retk, ret, words, list(kids)

    def pack(self, seq):
        b = b'DCC1' + struct.pack('<4I', self.addr, seq, SP, len(self.args))
        b += struct.pack('<2I', ord(self.retk) | (ord('g') << 8), 0)
        for a in self.args:
            b += struct.pack('<IQ', ord('i'), a & 0xFFFFFFFF)
        b += struct.pack('<3IQ', self.ret & 0xFFFFFFFF, 0, 0, 0)
        ws = self.words
        b += struct.pack('<I', len(ws))
        for a, e, x in ws:
            b += struct.pack('<3I', a, e & 0xFFFFFFFF, x & 0xFFFFFFFF)
        b += struct.pack('<I', len(self.kids))
        for k in self.kids:
            kaddr, kargs, kret = k
            b += struct.pack('<2I', kaddr, len(kargs))
            for a in kargs:
                b += struct.pack('<IQ', ord('i'), a & 0xFFFFFFFF)
            b += struct.pack('<3IQ', kret & 0xFFFFFFFF, 0, 0, 0)
            b += struct.pack('<I', 0) + struct.pack('<I', 0)
        return b


def write(addr, recs):
    with open(os.path.join(OUT, '%08X.dcc' % addr), 'wb') as f:
        for i, r in enumerate(recs):
            f.write(r.pack(i))


VOICES = 0x8004BEB8
VOICE = 416

# ---- synth_mcmd_set_flag_40000 (state, command): flags |= 0x40000
recs = []
for n in (0, 1, 7, 33):
    st = VOICES + n * VOICE
    fl = rnd.getrandbits(32)
    recs.append(Rec(0x80023710, [st, 0x80056228], 'i', 0, [(ph(st + 36), fl, fl | 0x40000)]))
write(0x80023710, recs)

# ---- synth_mcmd_untrap_event: trap20 = trap1C = 0
recs = []
for n in (0, 2, 9, 31):
    st = VOICES + n * VOICE
    a, b = rnd.getrandbits(32), rnd.getrandbits(32)
    recs.append(Rec(0x80021F68, [st, 0x80056228], 'i', 0, [(ph(st + 28), a, 0), (ph(st + 32), b, 0)]))
write(0x80021F68, recs)


# ---- synth_var_get (voice, isController, index) -> s16
def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


recs = []
for n, ctrl, idx in [(0, 0, 0), (0, 0, 1), (3, 0, 14), (3, 0, 15), (5, 0, 16), (5, 0, 17), (5, 0, 31), (6, 0, 47), (1, 0, 8), (2, 1, 3), (2, 1, 20)]:
    st = VOICES + n * VOICE
    if ctrl:
        v = rnd.getrandbits(32)
        recs.append(Rec(0x80023AD4, [st, ctrl, idx], 'i', s16(v), [], [(0x800215A8, [st, idx], v)]))
        continue
    i = idx & 31
    if i < 16:
        wa = st + 384 + (i // 2) * 4
        half = (i & 1)
    else:
        wa = 0x8004BE98 + ((i - 16) // 2) * 4
        half = (i - 16) & 1
    w = rnd.getrandbits(32)
    val = (w & 0xFFFF) if half else (w >> 16)
    recs.append(Rec(0x80023AD4, [st, ctrl, idx], 'i', s16(val), [(ph(wa), w, w)]))
write(0x80023AD4, recs)

# ---- synth_var_set (voice, isController, index, value)
recs = []
for n, ctrl, idx, val in [(0, 0, 0, 5), (0, 0, 1, -7), (3, 0, 14, 0x1234), (3, 0, 15, -1), (5, 0, 16, 99), (5, 0, 17, -32768), (5, 0, 31, 32767), (6, 0, 47, 3), (1, 0, 8, 0), (2, 1, 3, 77), (2, 1, 20, -5)]:
    st = VOICES + n * VOICE
    if ctrl:
        recs.append(Rec(0x80023B50, [st, ctrl, idx, val], 'v', 0, [], [(0x8002165C, [st, idx, val], 0)]))
        continue
    i = idx & 31
    if i < 16:
        wa = st + 384 + (i // 2) * 4
        half = (i & 1)
    else:
        wa = 0x8004BE98 + ((i - 16) // 2) * 4
        half = (i - 16) & 1
    w = rnd.getrandbits(32)
    v = val & 0xFFFF
    x = ((w & 0xFFFF0000) | v) if half else ((w & 0xFFFF) | (v << 16))
    recs.append(Rec(0x80023B50, [st, ctrl, idx, val], 'v', 0, [(ph(wa), w, x)]))
write(0x80023B50, recs)

# ---- vid_list_find (key) -> node address
recs = []
for trial in range(8):
    nn = rnd.choice([0, 1, 2, 4, 6])
    keys = sorted(rnd.sample(range(1, 60), nn))
    base = 0x80050A50
    slots = rnd.sample(range(32), nn)
    words = []
    head = (base + slots[0] * 16) if nn else 0
    words.append((ph(0x80050C50), head, head))
    for i, k in enumerate(keys):
        a = base + slots[i] * 16
        nxt = (base + slots[i + 1] * 16) if i + 1 < nn else 0
        words.append((ph(a), nxt, nxt))
        words.append((ph(a + 8), k, k))
    for q in (keys[0] if nn else 5, (keys[-1] + 1) if nn else 7, (keys[nn // 2] if nn else 9), 61):
        ret = 0
        for i, k in enumerate(keys):
            if q == k:
                ret = base + slots[i] * 16
                break
            if q < k:
                break
        recs.append(Rec(0x8001EAA0, [q], 'i', ret, list(words)))
write(0x8001EAA0, recs)

# ---- voice_free_list_init ()
recs = []
for count in (1, 2, 5, 16, 31, 32):
    cw = (count << 24) | rnd.getrandbits(24)
    words = [(ph(0x8004FA18), cw, cw)]
    for i in range(32):
        e = rnd.getrandbits(32)
        if i < count:
            x = (((i - 1) & 255) << 24) | (((i + 1) & 255) << 16) | 1
            if i == 0:
                x = (255 << 24) | (x & 0xFFFFFF)
            if i == count - 1:
                x = (x & 0xFF00FFFF) | (255 << 16)
        else:
            x = e
        words.append((ph(0x80050440 + 4 * i), e, x))
    pw = rnd.getrandbits(32)
    xw = (0 << 24) | (((count - 1) & 255) << 16) | (pw & 0xFFFF)
    words.append((ph(0x800504C0), pw, xw))
    recs.append(Rec(0x8001F7EC, [], 'v', 0, words))
write(0x8001F7EC, recs)

# ---- records_remove_owner (id)
recs = []
for trial in range(10):
    pool = [-1, 3, 4, 5, 6, 7]
    ids = [[rnd.choice(pool) for _ in range(15)] for _ in range(12)]
    wts = [[f32(rnd.random() * 10) for _ in range(15)] for _ in range(12)]
    q = rnd.choice([3, 4, 5, 6, 7, 99])    # -1 would loop forever in the original (the last slot is -1 again after each shift)
    words = []
    nid = [row[:] for row in ids]
    nwt = [row[:] for row in wts]
    for g in range(12):
        for li in range(3):
            I = nid[g]
            Wt = nwt[g]
            for slot in range(5):
                pass
            slot = 0
            while slot < 5:
                if q == I[li * 5 + slot]:
                    idx = slot
                    while idx < 4:
                        Wt[li * 5 + idx] = Wt[li * 5 + idx + 1]
                        I[li * 5 + idx] = I[li * 5 + idx + 1]
                        idx += 1
                    Wt[li * 5 + idx] = 0.0
                    I[li * 5 + idx] = -1
                    slot -= 1
                slot += 1
    for g in range(12):
        for j in range(15):
            words.append((ph(0x80151690 + g * 60 + j * 4), ids[g][j] & 0xFFFFFFFF, nid[g][j] & 0xFFFFFFFF))
            words.append((ph(0x80150F88 + g * 96 + 4 + j * 4), f2u(wts[g][j]), f2u(nwt[g][j])))
    recs.append(Rec(0x80094A54, [q], 'v', 0, words))
write(0x80094A54, recs)

# ---- gate_node_cross_find (who, route) -> s32
RG = 0x801407F8      # road_graph: branch count (u8) at +0, branch table pointer at +4
CP = 0x80151CF4      # checkpoints, 80 bytes each
recs = []
BR = 0x80300000
PT = 0x80310000


def mkcase(who, route, nbranch, branches, cps):
    words = []
    cnt_word = (nbranch << 24) | rnd.getrandbits(24)
    words.append((ph(RG), cnt_word, cnt_word))
    words.append((ph(RG + 4), BR, BR))
    ptr = PT
    ptstore = {}
    for bi, (typ, pts) in enumerate(branches):
        ba = BR + bi * 16
        words.append((ph(ba), typ << 24, typ << 24))
        words.append((ph(ba + 8), len(pts), len(pts)))
        words.append((ph(ba + 12), ptr, ptr))
        for pi, (x, z) in enumerate(pts):
            pa = ptr + pi * 6
            for off, v in ((0, x), (4, z)):
                ptstore[pa + off] = v & 0xFFFF
        ptr += len(pts) * 6 + 6
    byw = {}
    for a, v in ptstore.items():
        wa = a & ~3
        w = byw.get(wa, 0)
        if a & 2:
            w = (w & 0xFFFF0000) | v
        else:
            w = (w & 0xFFFF) | (v << 16)
        byw[wa] = w
    for wa, w in byw.items():
        words.append((ph(wa), w, w))
    for ci, (pos, nrm, r2) in enumerate(cps):
        ca = CP + ci * 80
        for j in range(3):
            words.append((ph(ca + 4 * j), f2u(pos[j]), f2u(pos[j])))
            words.append((ph(ca + 12 + 4 * j), f2u(nrm[j]), f2u(nrm[j])))
        words.append((ph(ca + 24), r2 & 0xFFFFFFFF, r2 & 0xFFFFFFFF))
    # reference result
    if route >= nbranch:
        ret = -1
    else:
        typ, pts = branches[route]
        if typ == 2:
            ret = 0 if who == 0 else -1
        else:
            pos, nrm, r2 = cps[who]
            nx, nz = nrm[0], nrm[2]
            first = True
            prev = 0
            ret = -1
            for i, (x, z) in enumerate(pts):
                dx = f32(f32(float(s16(x))) - pos[0])
                dz = f32(f32(float(s16(z))) - pos[2])
                d2 = f32(f32(dx * dx) + f32(dz * dz))
                if d2 <= f32(float(r2)):
                    dot = f32(f32(dx * nx) + f32(dz * nz))
                    side = -1 if dot < 0.0 else 1
                    if first:
                        prev = side
                        first = False
                    elif prev != side:
                        ret = i
                        break
    return Rec(0x800BA46C, [who, route], 'i', ret, words)


for trial in range(24):
    nb = rnd.choice([1, 2, 3])
    branches = []
    for b in range(nb):
        typ = rnd.choice([0, 0, 1, 2])
        n = rnd.randint(0, 7)
        branches.append((typ, [(rnd.randint(-300, 300), rnd.randint(-300, 300)) for _ in range(n)]))
    cps = []
    for c in range(4):
        pos = [f32(rnd.uniform(-200, 200)), f32(rnd.uniform(-10, 10)), f32(rnd.uniform(-200, 200))]
        ang = rnd.uniform(0, 6.28)
        import math
        nrm = [f32(math.cos(ang)), 0.0, f32(math.sin(ang))]
        cps.append((pos, nrm, rnd.choice([40000, 90000, 250000, 1000])))
    who = rnd.randint(0, 3)
    route = rnd.choice([0, nb - 1, nb, nb + 2] if nb else [0])
    recs.append(mkcase(who, route, nb, branches, cps))
write(0x800BA46C, recs)
print('written to', OUT)
