#!/usr/bin/env python3
"""tools/port2/musyx/designed.py — designed perturbation cases (docs/056 sec. 9: V3 for
paths no captured state reaches) for the MusyX engine residue, on REAL dumps.

Every line is a `direct` differential of the function on a real RDRAM dump with a
`patch=` state perturbation (applied after load, identical for REF = ROM code in
mipsi and CAND = the C port; callees run as ROM code on both sides). Each group
is commented with the ROM path it targets. Runs only through the shared oracle
(gamecore/ported/rt/oracle.c, via tools/port/w2_evidence.sh): the batch's own
oracle_w2.c has no patch= support.

Writes gamecore/wave2/musyx/cases_designed.txt.  usage: designed.py
"""
import glob, gzip, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import designed_audio as DA  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
OUTP = os.path.join(ROOT, 'gamecore/wave2/musyx/cases_designed.txt')

VOICES, STRIDE, NVOICE = 0x8004BEB8, 0x1A0, 0x8004FA18


def load(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d)
        b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]
        d = bytes(b)
    return d


def u32(d, a):
    return struct.unpack_from('>I', d, a & 0x7FFFFF)[0]


def active_voices(d):
    out = []
    for i in range(d[NVOICE & 0x7FFFFF]):
        v = VOICES + i * STRIDE
        pc = u32(d, v + 4)
        if u32(d, v) and 0x80000000 <= pc < 0x80800000:
            out.append(v)
    return out


def ph(p):
    return '${ROOT}/' + os.path.relpath(p, ROOT)


def vm_cases(dump, lines, all_ops):
    d = load(dump)
    vs = active_voices(d)
    if not vs:
        return
    D = ph(dump)

    def L(v, ops, why):
        lines.append('direct func_80023E9C %s 0x%08X patch=%s  # %s' % (D, v, ','.join(ops), why))
    for v in vs[:2]:
        f = u32(d, v + 0x24)
        pc = u32(d, v + 4)
        W = lambda off, val: 'w:%08X:%X' % (v + off, val & 0xFFFFFFFF)
        L(v, [W(0x9C, 0)], 'not waiting: run the real macro from pc')
        L(v, [W(0x24, (f & ~0x43) | 2)], 'flag bit 1: voice (re)start path')
        L(v, [W(0x24, (f & ~0x43) | 1)], 'flag bit 0: func_80014AF0 then restart path')
        L(v, [W(0x24, (f & ~0x43) | 0x0A)], 'restart path with flag bit 3 set (kept: flags = old & 8)')
        L(v, [W(0x24, (f & ~0x43) | 0x0B), W(0x4E, 0xFFFF)], 'restart path, bits 0+3, key-group bytes +0x4E/+0x4F = FF')
        L(v, [W(0x24, f | 0x41)], 'flag bits 0+6: release path (func_8001F6EC)')
        poison = [0x1C, 0x40, 0x44, 0x48, 0x68, 0x8C, 0x90, 0x98, 0xA0, 0xA4, 0xB8, 0xBC, 0xC0,
                  0x16C, 0x170, 0x178, 0x17C] + list(range(0x180, 0x1A0, 4))
        L(v, [W(0x24, (f & ~0x43) | 0x0A)] + [W(o, 0x5A5A5A5A) for o in poison],
          'restart path with every field it stores pre-set to 5A5A5A5A (wrong offset / dropped store visible)')
        L(v, [W(0x24, f | 0x08), W(0x20, u32(d, v))], 'pending jump +0x20 taken (bit 3, bit 30 clear)')
        L(v, [W(0x24, f | 0x40000008), W(0x20, u32(d, v))], 'pending jump blocked by flag bit 30')
        L(v, [W(0x24, f & ~0x08), W(0x20, u32(d, v))], 'pending jump blocked: bit 3 clear')
        L(v, [W(0x24, f | 0x0C)], 'waiting: key-off (bit 2 + bit 3) ends the wait')
        L(v, [W(0x24, (f | 0x04) & ~0x08)], 'waiting: bit 2 without bit 3')
        L(v, [W(0x24, f & ~0x100000)], 'waiting: sample-end check off (bit 20 clear)')
        L(v, [W(0x9C, 0x100)], 'waiting: deadline already reached')
        L(v, [W(0x9C, 0x7FFFFFF0)], 'waiting: deadline in the future')
        L(v, [W(0x9C, 0)] + ['w:%08X:15' % (pc + 8 * k) for k in range(34)],
          '34 no-op commands (opcode 0x15): 32-command slice limit')
        L(v, [W(0x9C, 0), 'w:%08X:7F' % pc], 'opcode 0x7F >= 0x72: no-op, continue')
        L(v, [W(0x9C, 0), 'w:%08X:80000015' % pc], 'opcode byte with bit 7 set (masked to 0x15)')
    if all_ops:
        v = vs[0]
        pc = u32(d, v + 4)
        for op in range(0x72):
            L(v, ['w:%08X:0' % (v + 0x9C), 'w:%08X:%X' % (pc, op), 'w:%08X:0' % (pc + 4)],
              'dispatch opcode 0x%02X (operand word 0)' % op)


def list_cases(dump, lines):
    """func_80012234: sample-cache node find-or-allocate (list 0x80038344, free 0x80038348)"""
    d = load(dump)
    D = ph(dump)
    head, fr = u32(d, 0x80038344), u32(d, 0x80038348)
    nodes, n = [], head
    while n and len(nodes) < 200:
        nodes.append(n)
        n = u32(d, n)
    if not nodes:
        return
    st = lambda n: struct.unpack_from('>H', d, (n + 0x10) & 0x7FFFFF)[0]
    L = lambda arg, ops, why: lines.append('direct func_80012234 %s 0x%08X%s  # %s' % (
        D, arg, (' patch=' + ','.join(ops)) if ops else '', why))
    s2 = [n for n in nodes if st(n) == 2]
    s0 = [n for n in nodes if st(n) == 0]
    if s2:
        L(u32(d, s2[0] + 0xC), [], 'id found (state already 2)')
    if s0:
        L(u32(d, s0[-1] + 0xC), [], 'id found deep in the list (state 0 -> 2)')
    L(0xB0FEDCB0, [], 'id absent, free list %s' % ('non-empty: pop + push front' if fr else 'empty'))
    if fr:
        L(0xB0FEDCB0, ['w:%08X:0' % fr],
          'id absent, free list of one node (next = 0)')
    L(0xB0FEDCB0, ['w:80038348:0'], 'id absent, free list empty: reuse the first state-0 node')
    L(0xB0FEDCB0, ['h:80038028:8001'], 'id absent, record count 0x8001 (u16 index, not s16)')
    L(0xB0FEDCB0, ['w:80038348:0', 'w:80038344:%X' % (s0[0] if s0 else head)],
      'free list empty, active list starts at a state-0 node')


def spill_cases(dump, lines):
    """func_80014CFC / func_80014D08: hooks that only spill a0/a1 to the caller's home slots"""
    D = ph(dump)
    for nm in ('func_80014CFC', 'func_80014D08'):
        lines.append('direct %s %s 0x12345678 0x9ABCDEF0  # spill a0/a1 to the caller home slots' % (nm, D))
        lines.append('direct %s %s 0x80038344 0  # spill a0/a1 to the caller home slots' % (nm, D))


# SoundMacro command handlers (the VM's jump table, see overrides/func_80023E9C.c):
# (opcode, handler, extra a2 or None)
HANDLERS = [(0x00, 0x80021BC0, None), (0x01, 0x80021BF0, None), (0x02, 0x80021C58, None),
            (0x03, 0x80021CDC, None), (0x04, 0x8002193C, None), (0x05, 0x80021F84, None),
            (0x06, 0x80021E74, None), (0x07, 0x80021B9C, None), (0x08, 0x80022160, None),
            (0x09, 0x80022324, None), (0x0A, 0x80021D5C, None), (0x0B, 0x80023190, None),
            (0x0C, 0x80022F24, None), (0x0D, 0x800232A4, None), (0x0E, 0x800230B0, None),
            (0x0F, 0x80023520, None), (0x10, 0x80022874, None), (0x11, 0x80022A40, None),
            (0x12, 0x80022A78, None), (0x13, 0x80021DF8, None), (0x14, 0x80023544, None),
            (0x17, 0x80023564, None), (0x18, 0x80022678, None), (0x19, 0x800225FC, None),
            (0x1A, 0x8002279C, None), (0x1B, 0x800239A4, None), (0x1C, 0x80022A98, None),
            (0x1D, 0x8002300C, 0), (0x1E, 0x8002300C, 1), (0x1F, 0x80022CD4, None),
            (0x28, 0x80021F08, None), (0x29, 0x80021F68, None), (0x30, 0x800223D0, None),
            (0x31, 0x8002243C, None), (0x32, 0x800225AC, None), (0x33, 0x800225DC, None),
            (0x34, 0x80023734, None), (0x35, 0x80023710, None), (0x36, 0x80022580, None),
            (0x37, 0x80022514, None), (0x38, 0x8002245C, None), (0x39, 0x800224B0, None),
            (0x40, 0x80023818, None), (0x41, 0x80023844, None), (0x42, 0x80023870, None),
            (0x43, 0x8002389C, None), (0x44, 0x800238C8, None), (0x45, 0x800238F4, None),
            (0x46, 0x80023920, None), (0x47, 0x8002394C, None), (0x48, 0x80023978, None),
            (0x50, 0x80022C58, None), (0x60, 0x80023BDC, 0), (0x61, 0x80023BDC, 1),
            (0x62, 0x80023BDC, 2), (0x63, 0x80023BDC, 3), (0x64, 0x80023BDC, 4),
            (0x65, 0x80023D70, None), (0x70, 0x80023DB8, 0), (0x71, 0x80023DB8, 1)]
# operand patterns: word0 bits 8..31 (opcode in bits 0..6), word1
OPERANDS = [(0x000000, 0x00000000), (0x010203, 0x00010002), (0x7F0040, 0x7FFF0010),
            (0xFF00FF, 0xFFFFFFFF), (0x00FFFF, 0x00000100), (0x123456, 0x80000000),
            (0x000100, 0x00000001), (0x400010, 0x01000000),
            (0x000001, 0x00000002), (0x000002, 0x00010000), (0x000003, 0x00030003), (0x000080, 0x0000FFFF),
            (0x008000, 0x00800080), (0x010000, 0xFFFF0000), (0x0000FF, 0x00000004), (0x050505, 0x00050005),
            (0x800000, 0x40000000), (0x00007F, 0x00000003), (0xC00000, 0x7FFFFFFF), (0x200020, 0x00020001)]


def handler_name(addr):
    import csv
    if not hasattr(handler_name, 'm'):
        handler_name.m = {int(r['addr'], 16): r['name'] for r in csv.DictReader(
            open(os.path.join(ROOT, 'tools/plan/inventory/functions.csv'))) if r['image'] == 'static'}
    return handler_name.m.get(addr, 'func_%08X' % addr)


def handler_cases(dump, lines, nvoice):
    """every macro command handler called directly: (voice, 0x80056228 = command buffer[, sub-op])
    on real voices, the command buffer patched with the opcode + operand patterns"""
    d = load(dump)
    D = ph(dump)
    for v in active_voices(d)[:nvoice]:
        for op, h, a2 in HANDLERS:
            for hi, w1 in OPERANDS:
                ops = 'w:80056228:%X,w:8005622C:%X' % ((hi << 8) | op, w1)
                lines.append('direct %s %s 0x%08X 0x80056228%s patch=%s  # opcode 0x%02X operands %06X/%08X' % (
                    handler_name(h), D, v, '' if a2 is None else ' %d' % a2, ops, op, hi, w1))


# GSM 06.10 decoder (func_80026360 LAR decode + short-term synthesis, func_80026558 frame decode):
# speech is never played in the captured flows (docs/046 sec. 6), so the decoder state and the
# coded parameters are designed values written into an RDRAM area of the real dump.
GSM_ST, GSM_IN, GSM_OUT = 0x80700000, 0x80700400, 0x80700800


def gsm_params(seed):
    import random
    r = random.Random(seed)
    larc = [r.randrange(64), r.randrange(64), r.randrange(32), r.randrange(32),
            r.randrange(16), r.randrange(16), r.randrange(8), r.randrange(8)]
    nc = [r.randrange(40, 121) for _ in range(4)]
    bc = [r.randrange(4) for _ in range(4)]
    mc = [r.randrange(4) for _ in range(4)]
    xmax = [r.randrange(64) for _ in range(4)]
    xm = [r.randrange(8) for _ in range(52)]
    return larc, nc, bc, mc, xmax, xm


def gsm_cases(dump, lines, seeds):
    D = ph(dump)
    H = lambda a, v: 'h:%08X:%X' % (a, v & 0xFFFF)
    extremes = {0: ([0] * 8, 'LARc all 0 (most negative LARpp)'),
                1: ([63, 63, 31, 31, 15, 15, 7, 7], 'LARc all max'),
                2: ([0x7FFF, -0x8000, 0x7FFF, -0x8000, 0x7FFF, -0x8000, 0x7FFF, -0x8000],
                    'LARc outside the coded range (32-bit wrap of the << 10 product)')}
    for sd in seeds:
        larc, nc, bc, mc, xmax, xm = gsm_params(sd)
        if sd in extremes:
            larc = extremes[sd][0]
        for j in (0, 1):
            ops = [H(GSM_ST + 0x188, j)] + [H(GSM_IN + 2 * i, v) for i, v in enumerate(larc)]
            why = extremes[sd][1] if sd in extremes else 'random coded LARc (seed %d)' % sd
            lines.append('direct func_80026360 %s 0x%08X 0x%08X 0x%08X 0x%08X patch=%s  # %s, slot j=%d' % (
                D, GSM_ST, GSM_IN, GSM_ST, GSM_OUT, ','.join(ops), why, j))
        # frame decode: LARc @IN, Nc @IN+0x10, bc @+0x18, Mc @+0x20, xmaxc @+0x28, xMc @+0x30
        ops = [H(GSM_ST + 0x188, sd & 1)]
        for base, arr in ((0, larc), (0x10, nc), (0x18, bc), (0x20, mc), (0x28, xmax), (0x30, xm)):
            ops += [H(GSM_IN + base + 2 * i, v) for i, v in enumerate(arr)]
        lines.append('direct func_80026558 %s 0x%08X 0x%08X 0x%08X 0x%08X 0x%08X 0x%08X 0x%08X 0x%08X patch=%s  # GSM frame (seed %d)' % (
            D, GSM_ST, GSM_IN, GSM_IN + 0x10, GSM_IN + 0x18, GSM_IN + 0x20, GSM_IN + 0x28, GSM_IN + 0x30,
            GSM_OUT, ','.join(ops), sd))
        # gsm_decode (func_80026640): a 33-byte frame of random bytes (every bit field used)
        import random
        fr = random.Random(1000 + sd).randbytes(33) if sd > 1 else bytes([0xFF, 0xFF] * 16 + [0xFF]) if sd else bytes(33)
        ops = [H(GSM_ST + 0x188, sd & 1)] + ['b:%08X:%X' % (GSM_IN + 0x100 + i, b) for i, b in enumerate(fr)]
        lines.append('direct func_80026640 %s 0x%08X 0x%08X 0x%08X patch=%s  # GSM frame bytes (seed %d)' % (
            D, GSM_ST, GSM_IN + 0x100, GSM_OUT, ','.join(ops), sd))


def speech_cases(dump, lines, seeds):
    """func_800268D0: speech bit-stream frame decoder (ring of 1024 words at state+0x1A0,
    bit position +0x11C8, counters +0x18A speech / +0x18C silence) on designed streams"""
    import random
    D = ph(dump)
    for sd in seeds:
        r = random.Random(5000 + sd)
        for pos, c18a, c18c, hdr, why in (
                (0, 0, 0, 0, 'header 0: speech run, frame decoded'),
                (0, 0, 0, 1, 'header 1: silence run, out cleared'),
                (31, 0, 0, None, 'position at bit 31 of a word (1-bit refill path)'),
                (r.randrange(0, 1 << 15), 3, 0, None, 'mid-run speech frame (no header), random position'),
                (r.randrange(0, 1 << 15), 0, 2, None, 'mid-run silence frame'),
                ((1023 << 5) + r.randrange(32), 1, 0, None, 'last ring word: index wraps to 0'),
                ((1 << 15) + (5 << 5) + 7, 0, 0, None, 'position beyond the ring size (index masked & 0x3FF)'),
                (r.randrange(0, 1 << 15), 0x7FFF, 0x7FFF, None, 'both counters set: silence wins')):
            w0 = (pos >> 5) & 0x3FF
            ops = ['w:%08X:%X' % (GSM_ST + 0x11C8, pos), 'h:%08X:%X' % (GSM_ST + 0x18A, c18a),
                   'h:%08X:%X' % (GSM_ST + 0x18C, c18c), 'h:%08X:%X' % (GSM_ST + 0x188, sd & 1)]
            words = [r.getrandbits(32) for _ in range(12)]
            if hdr is not None:
                b = pos & 31
                words[0] = (words[0] & ~(1 << b)) | (hdr << b)
            ops += ['w:%08X:%X' % (GSM_ST + 0x1A0 + 4 * ((w0 + i) & 0x3FF), w) for i, w in enumerate(words)]
            lines.append('direct func_800268D0 %s 0x%08X 0x%08X patch=%s  # %s (seed %d)' % (
                D, GSM_ST, GSM_OUT, ','.join(ops), why, sd))


def emitter_cases(dump, lines, seeds):
    """func_8001C860: 3D emitter volume / doppler / pan over the listener list *0x8004FD54,
    designed emitter + listeners in an RDRAM area of the real dump (no capture has a listener)"""
    import random
    D = ph(dump)
    E, L0, OUT = 0x80710000, 0x80710100, 0x80710800
    fw = lambda a, v: 'w:%08X:%X' % (a, struct.unpack('>I', struct.pack('>f', v))[0])
    for sd in seeds:
        r = random.Random(7000 + sd)
        U = lambda a, b: r.uniform(a, b)
        for nl, eflag, lflag, why in ((0, 0, 0, 'no listener: vol 0, doppler 1, pans untouched'),
                                      (1, 0, 0, 'one listener, no doppler'),
                                      (1, 8, 0, 'emitter doppler flag 8'),
                                      (1, 0, 1, 'listener doppler flag 1'),
                                      (1, 0x80008, 1, 'emitter flag 0x80000: volume only'),
                                      (3, 8, 1, 'three listeners (average over all, in range or not)'),
                                      (2, 0, 0, 'two listeners, one at the emitter (d == 0: no pan)'),
                                      (1, 8, 0, 'zero matrix: listener-space vector 0, normalise skipped'),
                                      (1, 8, 0, 'zero relative velocity: doppler stays 1')):
            ops = ['w:8004FD54:%X' % (L0 if nl else 0), 'w:%08X:%X' % (E + 8, eflag)]
            epos = [U(-500, 500) for _ in range(3)]
            evel = [U(-80, 80) for _ in range(3)]
            for i, v in enumerate(epos + evel):
                ops.append(fw(E + 0x0C + 4 * i, v))
            ops += [fw(E + 0x24, U(200, 900)), fw(E + 0x28, U(0.5, 1.0)), fw(E + 0x2C, U(0, 0.3)), fw(E + 0x30, U(0, 1))]
            for k in range(nl):
                l = L0 + 0x90 * k
                ops += ['w:%08X:%X' % (l, (l + 0x90) if k + 1 < nl else 0), 'w:%08X:%X' % (l + 8, lflag)]
                if 'd == 0' in why and k == 1:
                    lpos = epos
                elif 'three' in why and k == 2:
                    lpos = [epos[0] + 5000, epos[1], epos[2]]           # out of range
                else:
                    lpos = [epos[j] + U(-300, 300) for j in range(3)]
                lvel = evel if 'zero relative' in why else [U(-80, 80) for _ in range(3)]
                for i, v in enumerate(lpos + lvel):
                    ops.append(fw(l + 0x0C + 4 * i, v))
                zero = 'zero matrix' in why
                mat = [0.0] * 12 if zero else [U(-1, 1) for _ in range(9)] + [U(-50, 50) for _ in range(3)]
                if zero:
                    ops += [fw(l + 0x0C + 4 * i, epos[i] + 10.0) for i in range(3)]
                for i, v in enumerate(mat):
                    ops.append(fw(l + 0x48 + 4 * i, v))
                ops += [fw(l + 0x78, U(20, 400)), fw(l + 0x7C, U(20, 400)), fw(l + 0x80, U(300, 400)), fw(l + 0x84, U(0.2, 1.0))]
            if 'zero relative' in why and sd % 3 == 0:
                # d2 == d exactly: relative offset along x, a 1e-6 relative velocity along y
                # (moves below float precision in one 1/60 s step): the "receding" branch
                why = 'equal look-ahead distance (d2 == d): receding branch'
                ops += [fw(E + 0x0C, 0.0), fw(E + 0x10, 0.0), fw(E + 0x14, 0.0),
                        fw(L0 + 0x0C, 10.0), fw(L0 + 0x10, 0.0), fw(L0 + 0x14, 0.0),
                        fw(L0 + 0x18, 0.0), fw(L0 + 0x1C, 1e-6), fw(L0 + 0x20, 0.0),
                        fw(E + 0x18, 0.0), fw(E + 0x1C, 0.0), fw(E + 0x20, 0.0),
                        fw(L0 + 0x80, 2e-6)]     # speed comparable to |dv|: the branches differ
            ops += ['w:%08X:5A5A5A5A' % (OUT + 4 * i) for i in range(5)]
            lines.append('direct func_8001C860 %s 0x%08X 0x%08X 0x%08X 0x%08X 0x%08X 0x%08X patch=%s  # %s (seed %d)' % (
                D, E, OUT, OUT + 4, OUT + 8, OUT + 12, OUT + 16, ','.join(ops), why, sd))


def alloc_cases(dump, lines, full_matrix):
    """func_8001F13C: voice allocation (prio, max instances, id, music) on the real voice /
    priority-chain / free-list state, with perturbations of the state it branches on"""
    d = load(dump)
    D = ph(dump)
    n = d[NVOICE & 0x7FFFFF]
    u16 = lambda a: struct.unpack_from('>H', d, a & 0x7FFFFF)[0]
    act = [i for i in range(n) if u16(0x80050440 + 4 * i + 2) != 1]
    ids = sorted({u16(VOICES + i * STRIDE + 0xBA) for i in act})
    common = max(ids, key=lambda x: sum(1 for i in act if u16(VOICES + i * STRIDE + 0xBA) == x)) if ids else 0x0B
    prot = ['w:%08X:%X' % (VOICES + i * STRIDE + 0x24, struct.unpack_from('>I', d, (VOICES + i * STRIDE + 0x24) & 0x7FFFFF)[0] | 2)
            for i in range(n)]
    perts = [([], 'real state'),
             (['b:8004BE94:1'], 'allocation locked'),
             (['b:800504C0:FF'], 'free list empty: steal'),
             (['b:800504C2:10', 'b:800504C3:10'], 'both classes full (in use = limit < total)'),
             (['b:800504C2:10', 'b:800504C3:10', 'b:8004FA18:10'], 'in use = limit = total: not full'),
             (prot + ['b:800504C0:FF'], 'every voice protected, free list empty'),
             (['h:80050A48:FFFF', 'b:800504C0:FF'], 'no priority level, free list empty'),
             (['b:%08X:FF' % (VOICES + i * STRIDE + 0x2E) for i in range(n)], 'every voice priority 0xFF (refused)')]
    # two priority levels: split the level chain of the lowest level in the middle and hang
    # the second half on level 5 (the steal search stops at the first level with a candidate)
    lv0 = u16(0x80050A48)
    chain, v = [], (d[(0x80050548 + lv0) & 0x7FFFFF] if lv0 != 0xFFFF else 0xFF)
    while v != 0xFF and len(chain) < 64:
        chain.append(v)
        v = d[(0x800504C8 + 4 * v + 1) & 0x7FFFFF]
    if len(chain) >= 4 and lv0 < 5:
        m = len(chain) // 2
        split = ['b:%08X:FF' % (0x800504C8 + 4 * chain[m - 1] + 1), 'b:%08X:%X' % (0x80050548 + 5, chain[m]),
                 'h:%08X:5' % (0x80050648 + 4 * lv0), 'h:%08X:FFFF' % (0x80050648 + 4 * 5)]
        perts.insert(1, (split, 'two priority levels (%d + %d voices)' % (m, len(chain) - m)))
        perts.insert(1, (split + ['w:%08X:0' % (VOICES + c * STRIDE + 0x28) for c in chain[m:]],
                         'two priority levels, the level-5 voices oldest (search stops at level %d)' % lv0))
        perts.insert(2, (split + ['b:800504C0:FF'], 'two priority levels, free list empty'))
    fh = d[0x800504C0 & 0x7FFFFF]
    if fh != 0xFF:
        e = 0x800504C0 - 0x80 + 4 * fh     # FREEL(fh) = 0x80050440 + 4 * fh
        perts.insert(1, (['b:800504C1:%X' % fh, 'b:%08X:FF' % e, 'b:%08X:FF' % (e + 1)],
                         'free list of one voice (head == tail: tail updated)'))
    if not full_matrix:
        perts = perts[:4]
    for ops, why in perts:
        cnts = {x: sum(1 for i in act if u16(VOICES + i * STRIDE + 0xBA) == x) for x in ids}
        rare = min(ids, key=lambda x: cnts[x]) if ids else 0x0C
        for idv in (common, rare, 0x7777):
            for prio in (0, 0x7F, 0xFF):
                for mi in ((0, 1, 2, 3, 5, 8, 15, 0xFF) if full_matrix else (1, 2, 0xFF)):
                    for mus in (0, 1):
                        lines.append('direct func_8001F13C %s 0x%X 0x%X 0x%X 0x%X%s  # %s, id %s, prio %d, max %d, %s' % (
                            D, 0x1200 | prio, mi, idv, mus, (' patch=' + ','.join(ops)) if ops else '', why,
                            {common: 'most playing', rare: 'least playing'}.get(idv, 'absent'), prio, mi, 'music' if mus else 'sfx'))


def cache_cases(dump, lines, nlines):
    """func_80012730: sample byte range -> cache-line pieces + PI DMA requests, on the real
    cache-line list (head 0x80038358); requests inside / across resident lines and new lines"""
    d = load(dump)
    D = ph(dump)
    u32_ = lambda a: struct.unpack_from('>I', d, a & 0x7FFFFF)[0]
    OUTR = 0x80710C00
    L = lambda a1, ln, tag, why, ops=(): lines.append('direct func_80012730 %s 0x%08X 0x%08X 0x%X 0x%08X patch=%s  # %s' % (
        D, OUTR, a1 & 0xFFFFFFFF, ln, tag, ','.join(['w:%08X:5A5A5A5A' % OUTR, 'w:%08X:5A5A5A5A' % (OUTR + 4),
                                                     'w:%08X:5A5A5A5A' % (OUTR + 8)] + list(ops)), why))
    n, seen = u32_(0x80038358), []
    while n and len(seen) < 200:
        seen.append((u32_(n + 8), u32_(n + 0xC), u32_(n + 0x10)))
        n = u32_(n + 4)
    full = [x for x in seen if x[2] == 0x600][:nlines]
    part = [x for x in seen if x[2] < 0x600][:nlines]
    for b, t, f in full + part:
        L(b + 8, min(0x40, max(f - 8, 1)), t, 'inside a resident line (fill 0x%X)' % f)
        L(b + 0x5F0, 0x40, t, 'across the end of a resident line')
        if b - t >= 0x600:
            L(b - 0x100, 0x180, t, 'starts before a resident line (tail piece)')
            L(b - 0x100, 0x80, t, 'ends just before a resident line (no overlap)')
        if f < 0x600:
            L(b + f - 0x10, 0x80, t, 'across the fill end: top-up rounded to 0x100')
            L(b + f - 0x10, 0x700 - f, t, 'across the fill end and the line end: top-up to 0x600 + new line')
    T = 0xB07F0000
    L(T + 0x10, 0x40, T, 'sample not resident: one new line, fill rounded to 0x100')
    L(T + 0x234, 0x900, T, 'sample not resident: two new lines (two pieces)')
    L(T, 0x601, T, 'sample not resident: 0x601 bytes (full line + 1-byte line)')
    L(T + 0x100, 0xD00, T, 'sample not resident: three new lines (third piece overruns the 2-entry frame arrays)')
    if seen:
        L(seen[0][0] + 0x10, 0x20, seen[0][1], 'head line (no move)')
        tl = u32_(0x80038354)
        if tl:
            L(u32_(tl + 8) + 0x10, 0x20, u32_(tl + 0xC), 'tail line moved to the front (tail pointer updated)')
    L(T + 0x10, 0x5F0, T, 'sample not resident: offset + length == 0x600 exactly (one full line)')
    L(T + 0x80, 0x1300, T, 'sample not resident: four new lines (frame arrays overrun further)')


def small_cases(dump, lines):
    """func_8001C390 (clear byte 0 of each voice's 0x18-byte record), func_8002517C (wrapper)"""
    D = ph(dump)
    d = load(dump)
    n = d[NVOICE & 0x7FFFFF]
    poison = ','.join('b:%08X:A5' % (0x8004FA50 + 0x18 * i) for i in range(max(n, 1) + 1))
    lines.append('direct func_8001C390 %s patch=%s  # every record byte 0 set: n=%d cleared, record n kept' % (D, poison, n))
    lines.append('direct func_8001C390 %s patch=b:8004FA18:0,%s  # voice count 0: nothing cleared' % (D, poison))
    lines.append('direct func_8001C390 %s patch=b:8004FA18:1,%s  # voice count 1' % (D, poison))
    lines.append('direct func_8001C390 %s patch=b:8004FA18:80,b:8004FA50:A5  # voice count 0x80 (u8, not s8: lbu)' % D)
    lines.append('direct func_8002517C %s  # wrapper call on the real queue state' % D)
    # osSendMesg(0x800586A8, 0, NOBLOCK) on a created queue (empty thread queues at 0x80700F00)
    q = 'w:800586A8:80700F00,w:800586AC:80700F00,w:80700F00:0,w:800586B4:%X,w:800586B8:8,w:800586BC:80700F10,w:80700F10:5A5A5A5A'
    for first, valid in ((0, 0), (5, 3), (7, 0), (0, 8)):
        lines.append('direct func_8002517C %s patch=%s,w:800586B0:%X  # queue created: validCount %d first %d%s' % (
            D, q % first, valid, valid, first, ' (full: -1, no write)' if valid == 8 else ''))


def main():
    lines = ['# GENERATED by tools/port2/musyx/designed.py — designed perturbations on real dumps',
             '# (shared oracle only; see the script). direct NAME DUMP ARG patch=OPS  # target']
    dumps = [os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz'),
             os.path.join(ROOT, 'dumps/m64-stunt/stunt1_t02.bin'),
             os.path.join(ROOT, 'dumps/m64-content/track5_race.bin'),
             os.path.join(ROOT, 'dumps/m64-content/cs_0.bin')]
    for k, p in enumerate(dumps):
        if os.path.exists(p):
            vm_cases(p, lines, all_ops=(k < 2))
            list_cases(p, lines)
            if k < 2:
                spill_cases(p, lines)
            handler_cases(p, lines, 2 if k < 2 else 1)
            gsm_cases(p, lines, range(k * 4, k * 4 + 4))
            small_cases(p, lines)
            speech_cases(p, lines, range(k * 2, k * 2 + 2))
            emitter_cases(p, lines, range(k * 3, k * 3 + 3))
            alloc_cases(p, lines, k < 2)
            cache_cases(p, lines, 4 if k < 2 else 2)
            # the audio-frame path of the native run (docs/063 sec. 8; designed_audio.py);
            # the stunt dump's frame callback context-switches in every variant (skipped)
            d = load(p)
            if 'stunt1' not in p:
                DA.frame_cases(ph(p), d, lines)
            DA.unlock_cases(ph(p), d, lines)
            if k < 2:
                DA.cachewalk_cases(ph(p), lines)
            DA.synth_cases(ph(p), d, lines, 2 if k < 2 else 1)
            DA.voiceupd_cases(ph(p), d, lines, 2 if k < 2 else 1)
            DA.gsm_island_cases(ph(p), d, lines, (k * 2, k * 2 + 1))
            DA.seek_cases(ph(p), d, lines)
            DA.boot_init_cases(ph(p), d, lines)
    for p in sorted(glob.glob(os.path.join(ROOT, 'dumps/musyx/rec/menuwav/rdram_f0*.bin.gz'))):
        d = load(p)
        DA.audio_cases(p, ph(p), d, lines, False)
        DA.frame_capture_cases(ph(p), d, lines)
    # song captures (tools/audio/rec/run.sh from other lanes' savestates; docs/063 sec. 9):
    # races with songs 0 / 1 / 2 / 4, stunt (song 8), battle, the jukebox (every song id), the
    # stunt round's end (results screen, song 5; docs/063 sec. 15); real frame-callback contexts
    for p in sorted(glob.glob(os.path.join(ROOT, 'dumps/musyx/songs/*/rdram_f*.bin.gz'))):
        d = load(p)
        DA.frame_capture_cases(ph(p), d, lines)
        if p.endswith('f01500.bin.gz') or 'song5_stunt_results/rdram_f10000' in p:
            DA.audio_cases(p, ph(p), d, lines, False)
    open(OUTP, 'w').write('\n'.join(lines) + '\n')
    print('%s: %d lines' % (OUTP, len(lines) - 2))


if __name__ == '__main__':
    main()
