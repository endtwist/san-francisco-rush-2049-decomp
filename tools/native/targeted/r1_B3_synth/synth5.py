#!/usr/bin/env python3
# synth5.py: targeted base cases (boundary data the sessions never have) for B3 functions whose mutants survive:
#   vibrato, portamento_apply, voiceSetPriority, snd_cmd_alloc, res_palette_find, car_part_texture_set, gate_table_load
# Exit values come from small models run on a word memory; every case is checked against the reference (identity harness).
import os, sys, random, importlib.util, os
spec = importlib.util.spec_from_file_location('synth_base', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'synth_lib.py'))
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
Rec, ph = m.Rec, m.ph
OUTDIR = sys.argv[1] if len(sys.argv) > 1 else 'cases/synth'
os.makedirs(OUTDIR, exist_ok=True)
m.OUT = OUTDIR
SP = m.SP
rnd = random.Random(5)
M32 = 0xFFFFFFFF


class Mem:
    def __init__(self, init=None):
        self.entry = {}
        self.cur = {}
        self.init = {ph(a) & ~3: v & M32 for a, v in (init or {}).items()}
        self.order = []

    def _w(self, a):
        w = ph(a) & ~3
        if w not in self.cur:
            v = self.init.get(w, 0)
            self.entry[w] = v
            self.cur[w] = v
            self.order.append(w)
        return w

    def ld32(self, a):
        return self.cur[self._w(a)]

    def st32(self, a, v):
        self.cur[self._w(a)] = v & M32

    def ld16(self, a):
        w = self.ld32(a & ~3)
        return (w & 0xFFFF) if (a & 2) else (w >> 16)

    def st16(self, a, v):
        w = self.ld32(a & ~3)
        v &= 0xFFFF
        self.st32(a & ~3, ((w & 0xFFFF0000) | v) if (a & 2) else ((w & 0xFFFF) | (v << 16)))

    def ld8(self, a):
        w = self.ld32(a & ~3)
        return (w >> (24 - 8 * (a & 3))) & 0xFF

    def st8(self, a, v):
        w = self.ld32(a & ~3)
        sh = 24 - 8 * (a & 3)
        self.st32(a & ~3, (w & ~(0xFF << sh)) | ((v & 0xFF) << sh))

    def words(self):
        return [(w, self.entry[w], self.cur[w]) for w in self.order]


def s8(v):
    v &= 0xFF
    return v - 256 if v & 0x80 else v


def s16(v):
    v &= 0xFFFF
    return v - 65536 if v & 0x8000 else v


def s32(v):
    v &= M32
    return v - (1 << 32) if v & 0x80000000 else v


def cdiv(a, b):
    q = abs(a) // abs(b)
    return -q if (a < 0) != (b < 0) else q


def out(addr, recs):
    with open(os.path.join(OUTDIR, '%08X.dcc' % addr), 'wb') as f:
        for i, r in enumerate(recs):
            f.write(r.pack(i))
    print('%08X' % addr, len(recs))


VOICES = 0x8004BEB8
VOICE = 416
CMD = 0x80056228

# ------------------------------------------------------------------------------------------- synth_mcmd_vibrato 0x80022A98
recs = []
SLOT = (SP - 8) & ~7
for key, cent, ms, per in [(-3, -5, 1, 40), (-3, 5, 0, 7), (0, -4, 1, 9), (2, -4, 0, 3), (2, 0, 1, 11), (0, 0, 0, 5), (0, 0, 1, 6), (4, 7, 1, 8), (-1, 0, 1, 12),
                           (5, -1, 0, 2), (0, 3, 1, 4), (1, 1, 0, 0), (-2, -2, 1, 0)]:
    n = rnd.randint(0, 8)
    st = VOICES + n * VOICE
    mem = Mem()
    mode = rnd.choice([0, 1, 2, 3])
    u0 = ((mode & 0xFF) << 24) | ((cent & 0xFF) << 16) | ((key & 0xFF) << 8) | 0x1C
    u4 = ((per & 0xFFFF) << 16) | ((ms & 1) << 8) | rnd.getrandbits(8)
    mem.init[ph(CMD)] = u0
    mem.init[ph(CMD + 4)] = u4
    for off in (36, 108, 112, 120):
        mem.init[ph(st + off) & ~3] = rnd.getrandbits(32)
    mem.ld32(CMD)
    mem.ld32(CMD + 4)
    fl = mem.ld32(st + 36)
    fl = (fl | 0x8000) if (mode & 3) else (fl & ~0x8000 & M32)
    mem.st32(st + 36, fl)
    p = per & 0xFFFF
    if ms:
        conv = (p * 256) & M32
        kid = (0x8001E930, [SLOT], 0, [(ph(SLOT), conv)])
    else:
        conv = (p * rnd.randint(1, 9)) & M32
        kid = (0x8001E940, [SLOT, st], 0, [(ph(SLOT), conv)])
    if conv:
        mem.st32(st + 36, mem.ld32(st + 36) | 0x4000)
        mem.st32(st + 112, conv)
        k, c = s8(key), s8(cent)
        if k < 0:
            mem.st8(st + 121, -c if c < 0 else c)
            mem.st8(st + 120, -k)
            mem.st32(st + 108, conv // 2)
        else:
            if c < 0:
                if k == 0:
                    mem.st8(st + 121, -c)
                    mem.st32(st + 108, conv // 2)
                else:
                    k -= 1
                    mem.st8(st + 121, 100 - c)
                    mem.st32(st + 108, 0)
            else:
                mem.st8(st + 121, c)
                mem.st32(st + 108, 0)
            mem.st8(st + 120, k)
    else:
        mem.st32(st + 36, mem.ld32(st + 36) & ~0x4000 & M32)
    recs.append(Rec(0x80022A98, [st, CMD], 'i', 0, mem.words(), [kid]))
out(0x80022A98, recs)

# --------------------------------------------------------------------------------- synth_portamento_apply 0x80019AD4
recs = []
TICKS = 0x8004BE90
for trial in range(24):
    n = rnd.randint(0, 8)
    st = VOICES + n * VOICE
    flags = rnd.choice([0, 0x800, 0x800 | rnd.getrandbits(8), 0x7FF & rnd.getrandbits(11)])
    start = rnd.choice([0, rnd.getrandbits(20), rnd.getrandbits(8) << 8])
    end = (start + rnd.choice([0, 0x80, 0x100, 0x1000, rnd.getrandbits(16) << 8])) & M32
    if rnd.random() < 0.15:
        end = rnd.getrandbits(32)
    cur = rnd.getrandbits(24) << rnd.choice([0, 4, 8])
    target = rnd.getrandbits(24) << rnd.choice([0, 4, 8])
    if rnd.random() < 0.2:
        target = cur
    ticks = rnd.choice([1, 2, 30, 100, rnd.getrandbits(10)])
    mem = Mem({st + 36: flags, st + 140: start, st + 144: end, st + 148: cur, TICKS: ticks})
    fl = mem.ld32(st + 36)
    t = target
    if fl & 2048:
        e = mem.ld32(st + 144)
        s = mem.ld32(st + 140)
        duration = ((e - s) & M32) >> 8
        if duration > 0:
            prev = mem.ld32(st + 148)
            tk = mem.ld32(TICKS)
            c = mem.ld32(st + 148)
            delta = (s32((t - c) & M32) >> 8) & M32
            prod = (tk * delta) & M32
            inc = cdiv(s32(prod), duration)
            mem.st32(st + 148, c + inc)
            c = mem.ld32(st + 148)
            if (prev < t and c < t) or (prev > t and c > t):
                t = c
                mem.st32(st + 140, s + tk)
            else:
                mem.st32(st + 140, e)
    recs.append(Rec(0x80019AD4, [st, target], 'i', t, mem.words()))
# the glide lands exactly on the target (inc = ticks * ((target - current) >> 8) / duration = target - current, with ticks != duration * 256 so
# that the new start is not the old end): the two compares of
# `previous < target && current < target` and `previous > target && current > target` are at their boundary
for cur, target, duration, ticks in [(0, 261, 1, 261), (0x10, 0x10 + 261, 1, 261), (0x300, 0x300 + 261, 2, 522), (258, 0, 1, 129), (0x1000 + 258, 0x1000, 1, 129), (0x400 + 258, 0x400, 2, 258)]:
    n = 3
    st = VOICES + n * VOICE
    start = 0x40
    end = start + (duration << 8)
    mem = Mem({st + 36: 0x800, st + 140: start, st + 144: end, st + 148: cur, TICKS: ticks})
    t = target
    mem.ld32(st + 36)
    e, s_, c0, tk = mem.ld32(st + 144), mem.ld32(st + 140), mem.ld32(st + 148), mem.ld32(TICKS)
    dur = ((e - s_) & M32) >> 8
    inc = cdiv(s32((tk * ((s32((t - c0) & M32) >> 8) & M32)) & M32), dur)
    mem.st32(st + 148, c0 + inc)
    c = mem.ld32(st + 148)
    if (c0 < t and c < t) or (c0 > t and c > t):
        t = c
        mem.st32(st + 140, s_ + tk)
    else:
        mem.st32(st + 140, e)
    recs.append(Rec(0x80019AD4, [st, target], 'i', t, mem.words()))
out(0x80019AD4, recs)

# ------------------------------------------------------------------------------------- voiceSetPriority 0x8001EF8C
recs = []
LINKS = 0x800504C8
CHHEAD = 0x80050548
GROUPS = 0x80050648
GHEAD = 0x80050A48
tries = 0
while len(recs) < 60 and tries < 2000:
    tries += 1
    n = rnd.randint(0, 8)
    st = VOICES + n * VOICE
    ident = (rnd.getrandbits(16) << 8) | n
    index = ident & 255
    channel = rnd.randint(0, 5)
    active = rnd.choice([0, 0, 1])
    init = {st + 96: ident}
    mem = Mem(init)
    # link of this voice
    mem.init[ph(LINKS + index * 4) & ~3] = (rnd.getrandbits(16) << 16) | (active)
    mem.init[ph(st + 44) & ~3] = (rnd.getrandbits(16) << 16) | (rnd.getrandbits(8) << 8) | rnd.getrandbits(8)
    ch2e = rnd.randint(0, 5)
    mem.init[ph(st + 44) & ~3] = (mem.init[ph(st + 44) & ~3] & ~0xFF00) | (ch2e << 8)
    head = rnd.choice([255, 255, rnd.randint(0, 31)])
    mem.init[ph(CHHEAD + channel) & ~3] = 0
    for k in range(0, 8):
        mem.init[ph(CHHEAD + k) & ~3] = (rnd.choice([255, rnd.randint(0, 31)]) << 24) | (rnd.choice([255, rnd.randint(0, 31)]) << 16) | (rnd.choice([255, rnd.randint(0, 31)]) << 8) | rnd.choice([255, rnd.randint(0, 31)])
    # force the channel head byte
    sh = 24 - 8 * (channel & 3)
    w = mem.init[ph(CHHEAD + channel) & ~3 & ~3]
    mem.init[ph(CHHEAD + channel) & ~3] = (w & ~(0xFF << sh)) | (head << sh)
    gh = rnd.choice([0xFFFF, channel, max(channel - 1, 0), channel + 1, 0, 2, 3])
    mem.init[ph(GHEAD) & ~3] = (gh << 16) | rnd.getrandbits(16)
    for x in range(0, 8):
        nx = rnd.choice([0xFFFF, rnd.randint(0, 6)])
        pv = rnd.choice([0xFFFF, rnd.randint(0, 6)])
        mem.init[ph(GROUPS + x * 4)] = (nx << 16) | pv
    kids = []
    # model (the reference reads these words in this order)
    ident_v = mem.ld32(st + 96)
    idx = ident_v & 255
    link = LINKS + idx * 4
    if mem.ld16(link + 2) == 1:
        if channel == mem.ld8(st + 46):
            recs.append(Rec(0x8001EF8C, [st, channel], 'v', 0, mem.words()))
            continue
        kids.append((0x8001EE9C, [st], 0))
    mem.st16(link + 2, 1)
    mem.st8(link + 0, 255)
    mem.st8(link + 1, mem.ld8(CHHEAD + channel))
    ok = True
    if mem.ld8(CHHEAD + channel) != 255:
        mem.st8(LINKS + mem.ld8(CHHEAD + channel) * 4, idx)
    else:
        gl = mem.ld16(GHEAD)
        if gl != 65535:
            if channel >= mem.ld16(GHEAD):
                cur = mem.ld16(GHEAD)
                prev = 0
                steps = 0
                while cur != 65535 and channel >= cur:
                    prev = cur
                    cur = mem.ld16(GROUPS + cur * 4)
                    steps += 1
                    if steps > 300 or cur >= 256:
                        ok = False
                        break
                if not ok:
                    continue
                mem.st16(GROUPS + prev * 4, channel)
                mem.st16(GROUPS + channel * 4, cur)
                mem.st16(GROUPS + channel * 4 + 2, prev)
                if cur != 65535:
                    mem.st16(GROUPS + cur * 4 + 2, channel)
            else:
                h = mem.ld16(GHEAD)
                mem.st16(GROUPS + channel * 4, h)
                mem.st16(GROUPS + channel * 4 + 2, 65535)
                mem.st16(GROUPS + h * 4 + 2, channel)
                mem.st16(GHEAD, channel)
        else:
            mem.st16(GROUPS + channel * 4, 65535)
            mem.st16(GROUPS + channel * 4 + 2, 65535)
            mem.st16(GHEAD, channel)
    mem.st8(CHHEAD + channel, idx)
    mem.st8(st + 46, channel)
    recs.append(Rec(0x8001EF8C, [st, channel], 'v', 0, mem.words(), kids))
out(0x8001EF8C, recs)

# ------------------------------------------------------------------------------------------- snd_cmd_alloc 0x80091B00
recs = []
SLOTS = 0x80142DD8
for pattern in ['full', 'full', 'first', 'last', 'mid', 'none']:
    mem = Mem()
    used = [1] * 128
    if pattern == 'first':
        used[0] = 0
    elif pattern == 'last':
        used[127] = 0
    elif pattern == 'mid':
        used[40] = 0
        used[90] = 0
    elif pattern == 'none':
        used = [0] * 128
    for i in range(128):
        mem.init[ph(SLOTS + 24 * i)] = (rnd.getrandbits(16) << 16) | (rnd.getrandbits(8) << 8) | used[i]
    ret = 0
    for i in range(128):
        if mem.ld8(SLOTS + 24 * i + 3) == 0:
            mem.st8(SLOTS + 24 * i + 3, 1)
            mem.st16(SLOTS + 24 * i, 0xFFFF)
            ret = SLOTS + 24 * i
            break
    recs.append(Rec(0x80091B00, [], 'i', ret, mem.words()))
out(0x80091B00, recs)

# ------------------------------------------------------------------------------------------ res_palette_find 0x800B0F68
recs = []
NAME = 0x80825B40
OUTW = 0x80825B60
KEY = (SP - 32) & ~7
BANKS = 0x80138670
LANG = 0x80140BDC
for trial in range(40):
    lang = rnd.choice([1, 2, 3, 5, 24])
    lo = rnd.choice([-1, 0, 0, 1, 2])
    hi = rnd.choice([-1, -1, 0, 0, 1, lang - 1, lang, lang + 3])
    mem = Mem({LANG: lang << 24})
    out_entry = rnd.getrandbits(32)
    mem.init[ph(OUTW)] = out_entry
    kids = [(0x800A473C, [KEY, NAME], 0)]
    l, h = lo, hi
    if l < 0:
        l = 0
    if h < 0 or h >= mem.ld8(LANG):
        h = s8(mem.ld8(LANG) - 1)
    found = 0
    i = l
    pal_of = {}
    while i <= h:
        loaded = rnd.choice([0, 1, 1])
        kids.append((0x80092D80, [i], loaded))
        if loaded:
            pal = 0x80400000 + 0x1000 * i
            cnt = rnd.randint(1, 20)
            mem.init[ph(BANKS + 8 * i)] = pal
            mem.init[ph(BANKS + 8 * i + 4)] = cnt
            pal_w = mem.ld32(BANKS + 8 * i)
            cnt_w = mem.ld32(BANKS + 8 * i + 4)
            hit = rnd.choice([0, 0, 1])
            f = (pal_w + 24 * rnd.randint(0, cnt_w - 1)) if hit else 0
            kids.append((0x80092C58, [KEY, pal_w, cnt_w, 24, 0x8009508C], f))
            if f:
                found = f
                pal_of['v'] = pal_w
                break
        i += 1
    mem.ld32(OUTW)
    if found == 0:
        mem.st16(OUTW, 0)
        ret = 0
    else:
        idv = (cdiv(s32((found - pal_of['v']) & M32), 24) | (i << 10)) & 0xFFFF
        mem.st16(OUTW, idv)
        ret = found
    recs.append(Rec(0x800B0F68, [NAME, OUTW, lo & M32, hi & M32], 'i', ret, mem.words(), kids))
out(0x800B0F68, recs)

# ------------------------------------------------------------------------------------ car_part_texture_set 0x800B2658
recs = []
CPS = 0x80139320
for part, car, tex in [(2, 0, -1), (0, 1, -1), (12, 3, -1), (5, 2, -1), (1, 0, 11), (3, 2, 11), (4, 1, -2), (0, 0, 12), (6, 3, 30), (7, 1, -7)]:
    mem = Mem()
    kids = []
    if not (tex < -1 or tex >= 11):
        node = rnd.getrandbits(16)
        mem.init[ph(CPS + (car * 13 + part) * 64 + 20)] = node
        mask = [1, 2, 4, 8][car]
        mem.ld32(CPS + (car * 13 + part) * 64 + 20)
        kids.append((0x8008AE8C, [node, 0, mask], 0))
    recs.append(Rec(0x800B2658, [part & M32, car & M32, tex & M32], 'v', 0, mem.words(), kids))
out(0x800B2658, recs)

# ---------------------------------------------------------------------------------------------- gate_table_load 0x800BADE0
recs = []
HDR = 0x80151CE8
PTR = 0x80153F20
BLOB = 0x80284E60
for trial in range(40):
    count = rnd.choice([0, 1, 2, 3, 5, 10])
    blob = bytearray(rnd.getrandbits(8) for _ in range(812))
    # hdr: +8 count
    blob[8:10] = count.to_bytes(2, 'big')
    pat = rnd.choice(['f0', 'f01', 'f012', 'fl', 'none', 'late'])
    for i in range(10):
        flags = 0
        if pat == 'f0':
            flags = 7 if i == 0 else 0
        elif pat == 'f01':
            flags = 7 if i in (0, 1) else rnd.choice([0, 7])
        elif pat == 'f012':
            flags = rnd.getrandbits(3)
            if i == 0:
                flags = 7
        elif pat == 'late':
            flags = 0 if i < 2 else 7
        elif pat == 'fl':
            flags = rnd.getrandbits(3)
        if pat == 'none':
            flags = 0
        o = 12 + 80 * i + 28
        blob[o:o + 2] = ((flags | (rnd.getrandbits(4) << 3)) & 0xFFFF).to_bytes(2, 'big')
    hdr = bytearray(blob)
    # model
    def put16(o, v):
        hdr[o:o + 2] = (v & 0xFFFF).to_bytes(2, 'big')
    def get16(o):
        return int.from_bytes(hdr[o:o + 2], 'big')
    put16(6, 0xFFFF)
    put16(2, get16(6))
    put16(4, get16(2))
    put16(0, 90)
    cnt = s16(get16(8))
    for i in range(cnt):
        o = 12 + 80 * i
        fin, loop, arm = s16(get16(4)), s16(get16(2)), s16(get16(6))
        fl = s16(get16(o + 28))
        if fin < 0 and (fl & 1):
            put16(4, i)
        if loop < 0 and (fl & 4):
            put16(2, i)
        if arm < 0 and (fl & 2):
            put16(6, i)
        for j in range(20):
            put16(o + 34 + 2 * j, 0)
        put16(o + 32, 45)
        put16(o + 30, get16(o + 32))
    for off in (4, 2, 6):
        if s16(get16(off)) < 0:
            put16(off, 0)
    words = [(ph(PTR), BLOB, BLOB)]
    chg = []
    inn = []
    for w in range(203):
        bw = int.from_bytes(blob[4 * w:4 * w + 4], 'big')
        hw = int.from_bytes(hdr[4 * w:4 * w + 4], 'big')
        words.append((ph(BLOB + 4 * w), bw, bw))
        words.append((ph(HDR + 4 * w), 0, hw))
        if bw:
            chg.append((ph(HDR + 4 * w), bw))
        inn.append((ph(BLOB + 4 * w), bw))
    recs.append(Rec(0x800BADE0, [], 'v', 0, words, [(0x80007C68, [HDR, BLOB, 812], HDR, chg)]))
out(0x800BADE0, recs)

# ------------------------------------------------------------------------------------- synth_mcmd_random_note 0x80023564
# The recorded cases cannot see what the function writes into the command: the callee set_note rewrites the same command words in its
# recording. Here the callee changes nothing, so the command words at exit (and the words the callee reads) are the function's own.
recs = []
rn = random.Random(23564)
for trial in range(24):
    n = rn.randint(0, 8)
    st = VOICES + n * VOICE
    relative = trial % 2
    use_rand_detune = (trial // 2) % 2
    lo_note = rn.choice([0, 5, 60, 120, 127])
    hi_note = rn.choice([0, 7, 70, 127, 30])
    if trial in (4, 5):
        lo_note = hi_note = 64
    detune_cmd = rn.getrandbits(8)
    u0 = (rn.getrandbits(8) << 24 | detune_cmd << 16 | lo_note << 8 | 0x17) & M32
    u0 = (u0 & 0x00FFFFFF) | (hi_note << 24)
    u4 = (rn.getrandbits(16) << 16) | ((1 if relative else 0) << 8) | (1 if use_rand_detune else 0)
    note = rn.choice([0, 3, 60, 100, 127, 128 + 5])
    mem = Mem({CMD: u0, CMD + 4: u4, st + 80: (note << 16) | rn.getrandbits(16)})
    w0 = mem.ld32(CMD)
    w4 = mem.ld32(CMD + 4)
    rd = w4 & 255
    kids = []
    if ((w4 >> 8) & 255) == 0:
        low = (w0 >> 8) & 255
        high = (w0 >> 24) & 255
        if low > high:
            low, high = high, low
    else:
        nt = mem.ld16(st + 80)
        lower = s16(nt - ((w0 >> 8) & 255))
        upper = s16(nt + ((w0 >> 24) & 255))
        low = (0 if lower < 0 else (127 if lower > 127 else lower)) & 255
        high = (0 if upper < 0 else (127 if upper > 127 else upper)) & 255
    if rd:
        r1 = rn.getrandbits(32)
        kids.append((0x8001E790, [], r1))
        detune = ((r1 & 0xFFFF) % 201 - 100) & 255
    else:
        detune = (w0 >> 16) & 255
    r2 = rn.getrandbits(32)
    kids.append((0x8001E790, [], r2))
    nu0 = ((detune << 16) | 25 | ((low + ((r2 & 0xFFFF) % (high - low + 1))) * 256)) & M32
    mem.st32(CMD, nu0)
    mem.st32(CMD + 4, 0)
    kids.append((0x800225FC, [st, CMD], 0))
    recs.append(Rec(0x80023564, [st, CMD], 'i', 0, mem.words(), kids))
out(0x80023564, recs)
