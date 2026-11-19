"""tools/native/targeted/b2_uncalled_cases.py -- targeted cases of round 1, batch B2 for the functions no session calls (loaded by b2_cases.py).

  seq_note_pool_init, sndConvertTicks, sndInit, synthGetTicksPerSecond, synthInitPortamento, synthSetMusicVolumeType, seqMute, seqSpeed,
  seqVolume, sndSeqContinue, sndSeqMute, sndSeqSpeed, sndSeqVolume, synthKillAllVoices

There is no recording to take a record header from: the header is made here (void or int return kind, a shadow stack pointer, the
frame word the function is given where it is given one). The expectations are computed by a small memory model (class Mem: words as the
game reads them, every word a case reads or writes is recorded as touched) that follows the ORIGINAL code, not the native source; the
unconverted port has to pass every case (diffcheck without --state on the reference tree) before the native code is checked.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402

RET_V, RET_I = 26486, 26473          # the return kinds the recorder writes for void and int functions
HW_DISABLE, HW_ENABLE = 0x80014594, 0x800145DC
CTX, CTXS = 0x43EB8, 0xFF8             # the 8 sequence contexts (physical), stride
VOICE, VOICES = 0x4BEB8, 416           # the 32 synth voices
CHAN = 0x4F300                         # the 32 volume channels (40 bytes)
NEG1 = 0xFFFFFFFF


class Mem:
    """words as the game reads them; get/put at 1, 2 or 4 bytes; every word touched is part of the case"""

    def __init__(self):
        self.e, self.c, self.t = {}, {}, set()

    def _w(self, a):
        self.t.add(a & ~3)
        return self.c.get(a & ~3, 0)

    def get(self, a, n):
        w = self._w(a)
        sh = 32 - 8 * ((a & 3) + n)
        return (w >> sh) & ((1 << (8 * n)) - 1)

    def put(self, a, n, v):
        w = self._w(a)
        sh = 32 - 8 * ((a & 3) + n)
        m = ((1 << (8 * n)) - 1) << sh
        self.c[a & ~3] = (w & ~m) | ((v << sh) & m)

    def ent(self, a, n, v):
        self.put(a, n, v)
        self.e[a & ~3] = self.c[a & ~3]

    def words(self):
        return {a: (self.e.get(a, 0), self.c.get(a, 0)) for a in sorted(self.t)}


def mk(addr, ret_kind, args, mem, kids, seq, ret=0, sp=0x8083C240):
    return {'addr': addr, 'seq': seq, 'sp': sp, 'retk': ret_kind, 'sym': b'',
            'args': [(D.KIND_I, a & 0xFFFFFFFF) for a in args], 'ret': (ret & 0xFFFFFFFF, 0, 0, 0),
            'w': [[a, e, x] for a, (e, x) in mem.words().items()], 'kids': kids}


def irq(kids):
    return [D.kid(HW_DISABLE)] + kids + [D.kid(HW_ENABLE)]


def div_u32(a, b):
    return (a & 0xFFFFFFFF) // b if b else 0xFFFFFFFF


def seq_pool_init():
    m = Mem()
    for i in range(256):
        n = 0x426B0 + 24 * i
        m.ent(n, 4, 0xDEAD0000 + i)
        m.ent(n + 4, 4, 0xBEEF0000 + i)
    m.ent(0x43EB0, 4, 0x12345678)
    for i in range(256):
        n = 0x426B0 + 24 * i
        m.put(n, 4, 0x800426B0 + 24 * (i + 1) if i < 255 else 0)
        m.put(n + 4, 4, 0x800426B0 + 24 * (i - 1) if i else 0)
    m.put(0x43EB0, 4, 0x800426B0)
    return [mk(0x800171C0, RET_V, [], m, [], 2000)]


def conv_ticks():
    out = []
    seq = 2100
    for v, rate, k in ((1000, 120 * 8 * 1536 // 240, 0), (0, 3, 5), (0x1234, 1, 31), (0xFFFF, 0x7FFFFFFF, 2), (77, 0x1D4C00, 1)):
        m = Mem()
        slot = 0x83C238
        m.ent(slot, 4, v)
        r = ((div_u32((v << 16) & 0xFFFFFFFF, rate) * 1000) & 0xFFFFFFFF) >> 5
        m.put(slot, 4, r)
        st = 0x8004BEB8 + VOICES * k
        out.append(mk(0x8001E940, RET_V, [0x80000000 | slot, st], m, [D.kid(0x80019AA8, [st], rate)], seq, sp=0x8083C200))
        seq += 1
    return out


def ticks_per_second():
    out = []
    seq = 2200
    for sset, k in ((0, 0), (3, 1), (8, 7), (255, 31), (5, 2)):
        m = Mem()
        st = VOICE + VOICES * k
        m.ent(st + 75, 1, sset)
        idx = 8 if sset == 255 else sset
        for j in range(9):
            m.ent(0x4FA20 + 4 * j, 4, 1000 + 7 * j)
        m.get(0x4FA20 + 4 * idx, 4)
        out.append(mk(0x80019AA8, RET_I, [0x80000000 | st], m, [], seq, ret=1000 + 7 * idx))
        seq += 1
    return out


def init_portamento():
    out = []
    seq = 2300
    for flags in (0x80000, 0, 0x2000, 0x80000 | 0x2000):
        for mode in (1, 0, 2):
            for ch in (255, 6):
                m = Mem()
                st = VOICE + VOICES * 3
                m.ent(st + 36, 4, flags)
                m.ent(st + 152, 1, mode)
                m.ent(st + 140, 4, 0x11111111)
                m.ent(st + 144, 4, 0x22222222)
                m.ent(st + 148, 4, 0x33333333)
                m.ent(st + 193, 1, 0x7B)
                m.ent(st + 74, 1, ch)
                m.ent(st + 75, 1, 2)
                f = m.get(st + 36, 4)
                if not (f & 0x80000):
                    if m.get(st + 152, 1) == 1:
                        m.put(st + 140, 4, 0 if not (f & 0x2000) else m.get(st + 144, 4))
                    else:
                        m.put(st + 140, 4, m.get(st + 144, 4))
                    m.put(st + 148, 4, m.get(st + 193, 1) << 16)
                kids = [D.kid(0x80020FDC, [ch, 2, 1])] if ch != 255 else []
                out.append(mk(0x80019BE4, RET_V, [0x80000000 | st], m, kids, seq))
                seq += 1
    return out


def music_volume_type():
    out = []
    seq = 2400
    for init, ch, val in ((0, 4, 2), (1, 0, 3), (1, 17, 1), (1, 31, 0), (0, 9, 255)):
        m = Mem()
        m.ent(0x2C630, 1, init)
        a = CHAN + 40 * ch + 20
        m.ent(a, 1, 0x55)
        if m.get(0x2C630, 1):
            m.put(a, 1, val)
        out.append(mk(0x8001C19C, RET_V, [ch, val], m, [], seq))
        seq += 1
    return out


IDS = [0x100, 0x101, 0x102, 0x103, 0x104, 0x105, 0x106, 0x107]
INACT = [0, 1, 0, 0, 1, 0, 0, 0]


def contexts(m):
    for i in range(8):
        m.ent(CTX + CTXS * i + 0, 4, IDS[i])
        m.ent(CTX + CTXS * i + 0xFC1, 1, INACT[i])


def find(m, identifier):
    for i in range(8):
        if m.get(CTX + CTXS * i + 0xFC1, 1) == 0 and m.get(CTX + CTXS * i, 4) == (identifier & 0x7FFFFFFF):
            return i
    return -1


ADDR = {('mute', 0): 0x800190AC, ('speed', 0): 0x80018F20, ('volume', 0): 0x80019194,
        ('mute', 1): 0x80019144, ('speed', 1): 0x80018FA4, ('volume', 1): 0x80019370, ('continue', 1): 0x8001906C}


def seq_cases(kind, wrap):
    """kind: mute, speed, volume, continue; wrap: the sndSeq* entry (tests the engine flag, brackets the call in irq off / on)"""
    out = []
    seq = 2500 + 100 * 'mute speed volume continue'.split().index(kind) + (50 if wrap else 0)
    addr = ADDR[(kind, 1 if wrap else 0)]
    for init in ((1, 0) if wrap else (1,)):
        for ident in (0x100, 0x80000100, 0x102, 0x80000102, 0x107, 0x80000107, 0x999, 0x80000999, 0x101, 0x80000101, 0x104):
            for variant in (range(4) if kind == 'volume' else range(1)):
                m = Mem()
                if wrap:
                    m.ent(0x2C630, 1, init)
                contexts(m)
                kids = []
                if kind == 'mute':
                    args = [ident, 0xAAAA0001 + variant, 0xBBBB0002]
                elif kind == 'speed':
                    args = [ident, 0x1234 + variant]
                elif kind == 'volume':
                    args = [0x40 + variant, 0x0123, ident, variant]
                else:
                    args = [ident]
                active = (init == 1) if wrap else True
                i = find(m, ident) if active else -1
                base = CTX + CTXS * max(i, 0)
                queued = bool(ident & 0x80000000)
                if i >= 0:
                    if kind == 'mute':
                        if not queued:
                            m.ent(base + 0x110, 4, 0x55555555)
                            m.ent(base + 0x114, 4, 0x66666666)
                            m.put(base + 0x110, 4, args[1])
                            m.put(base + 0x114, 4, args[2])
                        else:
                            m.ent(base + 0xFE4, 4, 1)
                            m.ent(base + 0xFE8, 4, 2)
                            m.ent(base + 0xFEE, 1, 0x81)
                            m.put(base + 0xFE4, 4, args[1])
                            m.put(base + 0xFE8, 4, args[2])
                            m.put(base + 0xFEE, 1, m.get(base + 0xFEE, 1) | 16)
                    elif kind == 'speed':
                        if not queued:
                            m.ent(base + 0xFC2, 2, 0x100)
                            m.put(base + 0xFC2, 2, args[1])
                        else:
                            m.ent(base + 0xFEC, 2, 0x99)
                            m.ent(base + 0xFEE, 1, 0x01)
                            m.put(base + 0xFEC, 2, args[1])
                            m.put(base + 0xFEE, 1, m.get(base + 0xFEE, 1) | 32)
                    elif kind == 'continue':
                        if not queued:
                            m.ent(base + 0xFC0, 1, 0)
                            m.put(base + 0xFC0, 1, 1)
                        else:
                            m.ent(base + 0xFEE, 1, 0xFF)
                            m.put(base + 0xFEE, 1, m.get(base + 0xFEE, 1) & ~8 & 0xFF)
                    else:
                        value, dur, _, flags = args
                        if not queued:
                            m.ent(base + 0xFC4, 1, 0x21)
                            chan = m.get(base + 0xFC4, 1)
                            kids.append(D.kid(0x8001B9F8, [value, dur, chan, flags, ident]))
                            for j in range(64):
                                m.ent(base + 0x528 + j, 1, 0x21 if j % 5 == 0 else (0x30 + j))
                            for j in range(64):
                                cj = m.get(base + 0x528 + j, 1)
                                if cj != chan:
                                    kids.append(D.kid(0x8001B9F8, [value, dur, cj, 0, 0]))
                        else:
                            m.ent(base + 0xFE0, 1, 0x70)
                            m.ent(base + 0xFF0, 4, 0x77)
                            m.ent(base + 0xFEE, 1, 0x10)
                            f = flags & 15
                            if f == 0:
                                m.put(base + 0xFE0, 1, value)
                            elif f == 1:
                                m.put(base + 0xFF0, 4, 0)
                            elif f == 2:
                                m.put(base + 0xFE0, 1, value)
                                m.put(base + 0xFEE, 1, m.get(base + 0xFEE, 1) | 8)
                            elif f == 3:
                                m.put(base + 0xFE0, 1, value)
                                m.put(base + 0xFEE, 1, m.get(base + 0xFEE, 1) | 128)
                if wrap and active:
                    kids = irq(kids)
                out.append(mk(addr, RET_V, args, m, kids, seq))
                seq += 1
    return out


def snd_init():
    out = []
    seq = 2900
    slot = 0x83C238
    for voices in (0, 20, 32, 33, 255):
        for res in (0, 5):
            m = Mem()
            m.ent(0x2C630, 1, 1)
            m.ent(0x4FA18, 1, 0x7F)
            m.ent(0x4FA19, 1, 0x7F)
            m.ent(0x4FA1A, 1, 0x7F)
            m.ent(slot, 4, 0x13579BDF)
            freq, s1, s2, cnt, flags = 32000, 24, 8, 0x300, 0x100000
            m.put(slot, 4, freq)
            m.put(0x2C630, 1, 0)
            vc = voices if voices <= 32 else 32
            m.put(0x4FA18, 1, vc)
            m.put(0x4FA19, 1, s1)
            m.put(0x4FA1A, 1, s2)
            newrate = 22050
            kids = [D.kid(0x800143C0, [0x80000000 | slot, vc, cnt, flags], res, [(slot, newrate)])]
            m.put(slot, 4, newrate)
            if res == 0:
                kids.append(D.kid(0x800107E0, [newrate], 0))
            out.append(mk(0x80010840, RET_I, [freq, voices, s1, s2, cnt, flags], m, kids, seq, ret=res))
            seq += 1
    return out


def vid_remove(m, v):
    """the original's vidRemoveVoiceReferences body after voiceResetLastStarted"""
    if m.get(v + 96, 4) == NEG1:
        return
    par, nxt, node = m.get(v + 20, 4), m.get(v + 16, 4), m.get(v + 24, 4)
    n = node & 0x1FFFFFFF
    if par != NEG1:
        m.put(VOICE + VOICES * (par & 255) + 16, 4, nxt)
        if nxt != NEG1:
            m.put(VOICE + VOICES * (nxt & 255) + 20, 4, par)
    elif nxt != NEG1:
        m.put(n + 12, 4, nxt)
        nv = VOICE + VOICES * (nxt & 255)
        m.put(nv + 20, 4, NEG1)
        m.put(nv + 24, 4, node)
    else:
        prev, nex = m.get(n + 4, 4), m.get(n, 4)
        if prev != 0:
            m.put((prev & 0x1FFFFFFF), 4, nex)
        else:
            m.put(0x50C50, 4, nex)
        if nex != 0:
            m.put((nex & 0x1FFFFFFF) + 4, 4, prev)
        free = m.get(0x50C54, 4)
        m.put(n, 4, free)
        if free != 0:
            m.put((free & 0x1FFFFFFF) + 4, 4, node)
        m.put(n + 4, 4, 0)
        m.put(0x50C54, 4, node)


def kill_all():
    out = []
    seq = 3000
    NODE = 0x80050A50
    for preserve in (0, 1):
        for scene in range(6):
            m = Mem()
            m.ent(0x4FA18, 1, 3)
            kids = []
            for i in range(3):
                v = VOICE + VOICES * i
                m.ent(v, 4, 0 if i == 0 else 0x80021000)
                m.ent(v + 76, 1, 1 if i == 1 else 0)
                m.ent(v + 36, 4, 0x77 + 8 * i)
                m.ent(v + 40, 4, 0x1234)
                m.ent(v + 96, 4, NEG1)
                m.ent(v + 16, 4, NEG1)
                m.ent(v + 20, 4, NEG1)
                m.ent(v + 24, 4, NODE + 16 * (4 + i))
            v2 = VOICE + 2 * VOICES
            if scene >= 1:
                m.ent(v2 + 96, 4, 0x205)
            if scene == 1:
                m.ent(v2 + 20, 4, 0x201)
                m.ent(v2 + 16, 4, 0x200)
                m.ent(VOICE + 1 * VOICES + 16, 4, 0x205)
                m.ent(VOICE + 0 * VOICES + 20, 4, 0x205)
            elif scene == 2:
                m.ent(v2 + 16, 4, 0x200)
                m.ent(v2 + 24, 4, NODE + 16 * 5)
                m.ent(NODE - 0x80000000 + 16 * 5 + 12 & 0x1FFFFFFF, 4, 0x205)
            elif scene >= 3:
                nb = (NODE & 0x1FFFFFFF) + 16 * 5
                m.ent(v2 + 24, 4, NODE + 16 * 5)
                m.ent(nb, 4, NODE + 16 * 6 if scene != 5 else 0)
                m.ent(nb + 4, 4, NODE + 16 * 4 if scene != 5 else 0)
                m.ent(0x50C50, 4, NODE)
                m.ent(0x50C54, 4, NODE + 16 * 9 if scene != 5 else 0)
                m.ent((NODE & 0x1FFFFFFF) + 16 * 4, 4, 0x1111)
                m.ent((NODE & 0x1FFFFFFF) + 16 * 6 + 4, 4, 0x2222)
                m.ent((NODE & 0x1FFFFFFF) + 16 * 9 + 4, 4, 0x3333)
                if scene == 4:
                    m.ent(nb + 4, 4, 0)             # no previous node: the head moves
            for i in range(3):
                v = VOICE + VOICES * i
                saddr = 0x80000000 | v
                if m.get(v, 4) != 0:
                    if (not preserve) or not m.get(v + 76, 1):
                        kids.append(D.kid(0x80021844, [saddr]))
                        vid_remove(m, v)
                        m.put(v + 36, 4, m.get(v + 36, 4) & ~3 & 0xFFFFFFFF)
                        m.put(v + 40, 4, 0)
                        kids.append(D.kid(0x8001F6EC, [saddr]))
                        m.put(v, 4, 0)
                        m.put(v + 36, 4, m.get(v + 36, 4) & ~3 & 0xFFFFFFFF)
                    else:
                        continue
                kids.append(D.kid(0x80014B3C, [i]))
            out.append(mk(0x8001FAE4, RET_V, [preserve], m, kids, seq))
            seq += 1
    return out


SEQ_CONTEXT_PTR = 0x4BE80            # seq.current_context


def master_time_advance():
    out = []
    seq = 3100
    for k, timing, frac, low, whole, high in ((2, 0x80123456, 0x9000, 0x8000, 3, 100), (0, 0, 5, 6, 7, 8), (7, 1, 0x1234, 1, 0, 0),
                                              (3, 0x80222222, 0xFFFF, 0xFFFF, 0x7FFFFFFF, 0xFFFFFFFF), (1, 4, 0, 0, 0xFFFFFFFE, 9)):
        m = Mem()
        base = CTX + CTXS * k
        m.ent(SEQ_CONTEXT_PTR, 4, 0x80000000 | base)
        m.ent(base + 0xF68, 4, timing)
        m.ent(base + 0x118, 4, frac)
        m.ent(base + 0xF70, 4, low)
        m.ent(base + 0x11C, 4, whole)
        m.ent(base + 0xF74, 4, high)
        if m.get(base + 0xF68, 4):
            v = (m.get(base + 0x118, 4) + m.get(base + 0xF70, 4)) & 0xFFFFFFFF
            m.put(base + 0xF70, 4, v & 0xFFFF)
            v >>= 16
            m.put(base + 0xF74, 4, (m.get(base + 0xF74, 4) + v + m.get(base + 0x11C, 4)) & 0xFFFFFFFF)
        out.append(mk(0x80018AEC, RET_V, [], m, [], seq))
        seq += 1
    return out


def fade_out_active():
    out = []
    seq = 3200
    for idx in (0, 9, 31):
        for typ in (4, 0, 3):
            for tm in (0, 7):
                for delta in (0x80000000, 0xFFFFFFFF, 0, 5):
                    m = Mem()
                    a = CHAN + 40 * idx
                    m.ent(a + 20, 1, typ)
                    m.ent(a + 12, 4, tm)
                    m.ent(a + 8, 4, delta)
                    r = 1 if (m.get(a + 20, 1) != 4 and m.get(a + 12, 4) != 0 and (m.get(a + 8, 4) & 0x80000000)) else 0
                    out.append(mk(0x8001BDB8, RET_I, [idx], m, [], seq, ret=r))
                    seq += 1
    return out


GROUP_KIDS = [0x800150C8, 0x800152A8, 0x80015120, 0x80015178, 0x800151D0]       # remove: macros, sdir, curves, keymaps, layers
INSERT_KIDS = [0x80014F14, 0x80015228, 0x80014F80, 0x80014FEC, 0x80015058]      # insert: macros, sdir, curves, keymaps, layers
OFFS = [0x10, 0x20, 0x30, 0x44, 0x58, 0x6C]


def put_group(m, g, next_offset, ident, typ):
    m.ent(g, 4, next_offset)
    m.ent(g + 4, 4, (ident << 16) | typ)
    for k in range(6):
        m.ent(g + 8 + 4 * k, 4, OFFS[k])


def pop_group():
    out = []
    seq = 3300
    for typ in (1, 0, 2):
        for n in (1, 3, 128):
            m = Mem()
            m.ent(0x2C630, 1, 1)
            m.ent(0x38390, 2, n)
            g = 0x1A2000 + 0x200 * n
            put_group(m, g, 0x100, 0x0123 + n, typ)
            m.ent(0x38398 + 4 * (n - 1), 4, 0x80000000 | g)
            m.put(0x38390, 2, n - 1)
            kids = [D.kid(GROUP_KIDS[k], [0x80000000 | (g + OFFS[k] + 8)]) for k in range(5)]
            if typ == 1:
                kids.append(D.kid(0x80015348, [0x0123 + n]))
            out.append(mk(0x800154A4, RET_I, [], m, kids, seq, ret=1))
            seq += 1
    for init, n in ((0, 3), (1, 0)):
        m = Mem()
        m.ent(0x2C630, 1, init)
        m.ent(0x38390, 2, n)
        out.append(mk(0x800154A4, RET_I, [], m, [], seq, ret=0))
        seq += 1
    return out


def push_group():
    out = []
    seq = 3400
    resources, records, address = 0x801A5380, 0x801A2260, 0x39B40
    for typ in (1, 0):
        for n in (0, 5, 127):
            m = Mem()
            m.ent(0x2C630, 1, 1)
            m.ent(0x38390, 2, n)
            g = 0x1A3000
            g2 = g + 0x100
            put_group(m, g, 0x100, 0x77, 0)
            put_group(m, g2, 0x100, 0x0456, typ)
            m.ent(0x38398 + 4 * n, 4, 0x1111)
            m.put(0x38398 + 4 * n, 4, 0x80000000 | g2)
            m.put(0x38390, 2, n + 1)
            part = [0x80000000 | (g2 + OFFS[k] + 8) for k in range(6)]
            kids = [D.kid(INSERT_KIDS[0], [part[0], resources]), D.kid(INSERT_KIDS[1], [part[1], address, records]),
                    D.kid(INSERT_KIDS[2], [part[2], resources]), D.kid(INSERT_KIDS[3], [part[3], resources]),
                    D.kid(INSERT_KIDS[4], [part[4], resources])]
            if typ == 1:
                kids.append(D.kid(0x80015318, [0x0456, part[5]]))
            out.append(mk(0x8001536C, RET_I, [0x80000000 | g, 0x0456, address, records, resources], m, kids, seq, ret=1))
            seq += 1
    # no group of that id (the list ends), the stack full (128), the engine not running
    m = Mem()
    m.ent(0x2C630, 1, 1)
    m.ent(0x38390, 2, 4)
    put_group(m, 0x1A3000, 0x100, 0x77, 0)
    put_group(m, 0x1A3100, 0xFFFFFFFF, 0x78, 0)
    out.append(mk(0x8001536C, RET_I, [0x80000000 | 0x1A3000, 0x0456, address, records, resources], m, [], seq, ret=0))
    seq += 1
    for init, n in ((1, 128), (1, 129), (0, 3)):
        m = Mem()
        m.ent(0x2C630, 1, init)
        m.ent(0x38390, 2, n)
        put_group(m, 0x1A3000, 0x100, 0x0456, 0)
        out.append(mk(0x8001536C, RET_I, [0x80000000 | 0x1A3000, 0x0456, address, records, resources], m, [], seq, ret=0))
        seq += 1
    return out


def midi_ctrl_set(addr, ctrl):
    """seq_channel_ctrl130_set / seq_channel_volume_set: inpSetMidiCtrl(ctrl, value, current sequence index byte, channel)"""
    out = []
    seq = 3500 + ctrl
    for idx, ch, val in ((0, 0, 0), (3, 5, 0x7F), (7, 15, 0xFF), (0x1F, 255, 1), (2, 9, 64)):
        m = Mem()
        m.ent(0x4BE78, 4, 0x12345600 | idx)
        out.append(mk(addr, RET_V, [ch, val], m, [D.kid(0x80020610, [ctrl, val, idx, ch])], seq))
        seq += 1
    return out


def remove_fx():
    out = []
    for i, ident in enumerate((0, 0x1234, 0xFFFF, 1)):
        out.append(mk(0x80015348, RET_V, [ident], Mem(), [D.kid(0x8001661C, [ident], 0)], 3600 + i))
    return out


def pool_find(addr, off):
    """snd_pool_find_keymap / _layer: the resource word at +off is the offset of the pool; snd_pool_find answers an address (or 0)"""
    out = []
    seq = 3700 + off
    for ident, offset, found in ((5, 0x40, 0x801A4150), (0xFFFF, 0x1000, 0), (0, 0, 0x801A4000), (77, 0x24, 0x80130000)):
        m = Mem()
        g = 0x1A4000
        m.ent(g + off, 4, offset)
        out.append(mk(addr, RET_I, [ident, 0x80000000 | g], m, [D.kid(0x80014E1C, [ident, 0x80000000 | (g + offset)], found)], seq, ret=found))
        seq += 1
    return out


def all_cases():
    """{ROM address: (name, cases)}"""
    r = {}
    r[0x800171C0] = ('seq_note_pool_init', seq_pool_init())
    r[0x8001E940] = ('sndConvertTicks', conv_ticks())
    r[0x80019AA8] = ('synthGetTicksPerSecond', ticks_per_second())
    r[0x80019BE4] = ('synthInitPortamento', init_portamento())
    r[0x8001C19C] = ('synthSetMusicVolumeType', music_volume_type())
    r[0x80010840] = ('sndInit', snd_init())
    r[0x8001FAE4] = ('synthKillAllVoices', kill_all())
    for kind, nm in (('mute', 'Mute'), ('speed', 'Speed'), ('volume', 'Volume')):
        r[ADDR[(kind, 0)]] = ('seq' + nm, seq_cases(kind, False))
        r[ADDR[(kind, 1)]] = ('sndSeq' + nm, seq_cases(kind, True))
    r[ADDR[('continue', 1)]] = ('sndSeqContinue', seq_cases('continue', True))
    r[0x800177EC] = ('seq_channel_ctrl130_set', midi_ctrl_set(0x800177EC, 130))
    r[0x80017824] = ('seq_channel_volume_set', midi_ctrl_set(0x80017824, 7))
    r[0x80015348] = ('snd_group_remove_fx', remove_fx())
    r[0x80014EBC] = ('snd_pool_find_keymap', pool_find(0x80014EBC, 8))
    r[0x80014EE8] = ('snd_pool_find_layer', pool_find(0x80014EE8, 12))
    r[0x80018AEC] = ('seq_master_time_advance', master_time_advance())
    r[0x8001BDB8] = ('synthIsFadeOutActive', fade_out_active())
    r[0x800154A4] = ('sndPopGroup', pop_group())
    r[0x8001536C] = ('sndPushGroup', push_group())
    return r
