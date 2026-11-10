#!/usr/bin/env python3
"""tools/port2/musyx/designed_audio.py — designed perturbation cases (docs/056 sec. 9) for the
audio-frame path the native run executes (docs/063 sec. 8), on REAL dumps; called by
designed.py (same line format: `direct NAME DUMP [ARGS] patch=OPS  # target`).

  func_80013DEC  audio frame callback (sequencer, subframe loop, task hand-off)
  func_80014650  engine lock release (osJamMesg on 0x80038368)
  func_8002C5E0  D-cache line walk (returns the end address)
  func_80012D18  one voice state -> SFD voice record (loop / one-shot / format / resident paths)
  func_8001A658  per-voice update (LFOs, controllers, ramps, pitch, volume chain, group faders)
  func_800277D0 / func_800278C4 / func_80027B44  the GSM 06.10 speech decoder's assembly islands
                 (RPE decoding, long-term / short-term synthesis), called directly; bulk inputs
                 (drp history, wt) are real RDRAM bytes of a sample-cache line (dense 16-bit data)

Every frame case keeps the ROM machine code runnable in mipsi (no context switch, which mipsi
cannot follow: eret): b:800382CD:0 (no task pending) skips func_800118C0's osYieldThread (host
class h, docs/063 sec. 7); w:80038370:1 + w:80038368:8002C3D0 = the engine lock is free and no
thread waits on it; the scheduler's interrupt queue, the DMA-list queue and the PI manager's
command queue get no parked waiter either (each wake would be a context switch).
"""
import struct

FRAME_SAFE = 'b:800382CD:0,w:80038370:1,w:80038368:8002C3D0,w:8002E928:8002C3D0,w:80153E68:8002C3D0'


def _u32(d, a):
    return struct.unpack_from('>I', d, a & 0x7FFFFF)[0]


def _u16(d, a):
    return struct.unpack_from('>H', d, a & 0x7FFFFF)[0]


def frame_cases(D, d, lines):
    """func_80013DEC on the dump's real engine state + the branches of its body"""
    safe = [FRAME_SAFE]
    cq = _u32(d, 0x8002C388)          # __osPiDevMgr.cmdQueue: the PI manager thread waits there
    if 0x80000000 <= cq < 0x80800000:
        safe.append('w:%08X:8002C3D0' % cq)
    L = lambda ops, why: lines.append('direct func_80013DEC %s patch=%s  # %s' % (D, ','.join(safe + ops), why))
    nb = _u16(d, 0x80038292) or 8
    L([], 'real state: subframes from cursor to the AI play position')
    L(['b:80038288:0'], 'AI play index 0: target = nbuf - 1')
    L(['b:80038288:3', 'h:80038360:1'], 'cursor < target: one forward run')
    L(['b:80038288:2', 'h:80038360:%X' % (nb - 2)], 'cursor > target: wrap (to nbuf, then from 0)')
    L(['b:80038288:4', 'h:80038360:3'], 'cursor == target: no subframe')
    L(['h:80038360:FFFF'], 'engine not started (cursor 0xFFFF): cursor = target only')
    L(['b:80038288:7', 'h:80038360:0', 'h:800382CE:1'], 'subframe cap 1 per callback')
    L(['b:80038288:0', 'h:80038360:5', 'h:800382CE:2'], 'subframe cap 2 of 2 pending')
    L(['b:80038288:4', 'h:80038360:1', 'h:800382CE:0'], 'cap 0: forward run builds nothing')
    L(['b:80038288:2', 'h:80038360:%X' % (nb + 1)], 'cursor beyond nbuf: wrap branch, first run empty')
    L(['b:80038288:2', 'h:80038360:%X' % (nb - 2), 'h:800382CE:0'], 'cap 0 in the wrap branch')
    L(['b:80038288:4', 'h:80038360:%X' % (nb - 2), 'h:800382CE:1'], 'wrap: cap reached inside the first run')
    L(['b:80038288:1', 'h:80038360:%X' % (nb - 2)], 'wrap to target 0: second run empty')
    L(['b:80038288:3', 'h:80038360:%X' % (nb - 1), 'h:800382CE:1'], 'wrap: cap reached before the second run')
    L(['b:80038288:3', 'h:80038360:%X' % (nb - 1), 'h:800382CE:3'], 'wrap: one subframe, then two from 0')
    L(['b:8002C630:1'], 'engine flag 0x8002C630 set: func_8001DDE0 / func_8001C3CC')
    L(['b:8002C630:0'], 'engine flag 0x8002C630 clear')
    L(['w:80038024:800146AC'], 'pre-frame hook *0x80038024 set (func_800146AC: returns 0)')
    L(['w:80038020:800146AC'], 'post-sequencer hook *0x80038020 set')
    L(['b:8003829E:0'], 'SFD double buffer 0 -> builds into 1')
    L(['b:8003829E:1'], 'SFD double buffer 1 -> builds into 0')


def unlock_cases(D, d, lines):
    """func_80014650: osJamMesg(0x80038368, 0, NOBLOCK) on the engine lock (1-slot queue)"""
    L = lambda ops, why: lines.append('direct func_80014650 %s patch=%s  # %s' % (D, ','.join(ops), why))
    L(['w:80038370:0', 'w:80038374:0'], 'lock held (queue empty): jam the token')
    L(['w:80038370:0', 'w:80038374:0', 'w:80038380:5A5A5A5A'], 'lock held, stale slot: token overwrites it')
    L(['w:80038370:1'], 'lock free (queue full): NOBLOCK jam returns -1, nothing written')


def cachewalk_cases(D, lines):
    """func_8002C5E0(a0, a1): return the first line address >= a1 (at least a0 + 16)"""
    for a0, a1, why in ((0x801AA690, 0x801AA6E0, 'aligned, 5 lines'), (0x801AA690, 0x801AA691, 'a1 = a0 + 1: one line'),
                        (0x801AA690, 0x801AA690, 'a1 == a0: one line (do-while)'), (0x801AA690, 0x801AA000, 'a1 < a0: one line'),
                        (0x801AA694, 0x801AA6E1, 'unaligned start: steps keep the offset'),
                        (0x801AD1E0, 0x801AD1EC, 'one 12-byte DMA request entry'), (0xFFFFFFF0, 0x10, 'wrap: a0 + 16 == 0 stops')):
        lines.append('direct func_8002C5E0 %s 0x%08X 0x%08X  # %s' % (D, a0, a1, why))


def synth_records(d):
    base, n = _u32(d, 0x80038294), _u16(d, 0x8003829C)
    if not (0x80000000 <= base < 0x80800000) or n == 0 or n > 64:
        return []
    return [base + 104 * i for i in range(n)]


def synth_cases(D, d, lines, nrec):
    """func_80012D18(record, samples, slot): real records, then designed record states. Fields
    (override header): +0 state, +1 held, +2 bit 0 resident, +4 pitch, +8 f64 position, +0x30
    length, +0x34 loop start, +0x38 loop length, +0x3C, +0x5D format"""
    recs = synth_records(d)
    act = [r for r in recs if d[r & 0x7FFFFF] != 0] or recs
    if not act:
        return
    def L(r, ops, why, slot=0):
        lines.append('direct func_80012D18 %s 0x%08X 0x%X 0x%X%s  # %s' % (
            D, r, 192, slot, (' patch=' + ','.join(ops)) if ops else '', why))
    def pos(r, x):
        b = struct.pack('>d', float(x))
        return ['w:%08X:%08X' % (r + 8, struct.unpack('>I', b[:4])[0]), 'w:%08X:%08X' % (r + 12, struct.unpack('>I', b[4:])[0])]
    for r in act[:nrec]:
        L(r, [], 'real record')
        L(r, ['b:%08X:1' % r], 'state 1 (just started): gains set, no ramp steps', 3)
        L(r, ['b:%08X:2' % r], 'state 2: ramped gains')
        L(r, ['h:%08X:0' % (r + 4)], 'pitch 0: n = 6 frames')
        L(r, ['h:%08X:FFFF' % (r + 4)], 'pitch 0xFFFF: largest window')
        for fmt in (0, 3, 1):
            for res in (0, 1):
                base = ['b:%08X:%X' % (r + 0x5D, fmt), 'h:%08X:%X' % (r + 2, res)]
                tag = 'format %d, %s' % (fmt, 'resident (cache lines via func_80012730)' if res else 'in RDRAM')
                # one-shot: no loop
                L(r, base + ['w:%08X:0' % (r + 0x38), 'w:%08X:4000' % (r + 0x30)] + pos(r, 0x100), tag + ', one-shot inside')
                L(r, base + ['w:%08X:0' % (r + 0x38), 'w:%08X:120' % (r + 0x30)] + pos(r, 0x100), tag + ', one-shot end reached')
                # looping: start 0x200, length 0x400 (end 0x600); held
                lp = ['b:%08X:1' % (r + 1), 'w:%08X:200' % (r + 0x34), 'w:%08X:400' % (r + 0x38), 'w:%08X:8000' % (r + 0x30)]
                L(r, base + lp + pos(r, 0x80), tag + ', loop: window before the loop start, inside')
                L(r, base + lp + pos(r, 0x1F0), tag + ', loop: window crosses the loop start')
                L(r, base + lp + pos(r, 0x400), tag + ', loop: window inside the loop')
                L(r, base + lp + pos(r, 0x5F8), tag + ', loop: window wraps (second piece = loop start)')
                L(r, base + lp + pos(r, 0x700), tag + ', loop: position past the loop end')
                L(r, base + lp + pos(r, 0x5FF) + ['w:%08X:8' % (r + 0x38), 'w:%08X:5F8' % (r + 0x34)], tag + ', short loop (8 samples): wraps several times')
                L(r, base + ['b:%08X:0' % (r + 1), 'w:%08X:1' % (r + 0x3C), 'w:%08X:200' % (r + 0x34),
                             'w:%08X:400' % (r + 0x38), 'w:%08X:8000' % (r + 0x30)] + pos(r, 0x5F8), tag + ', loop released (+1 0, +0x3C set): one-shot path')
        L(r, pos(r, 291.75), 'fractional position: phase = frac * 65536')
        L(r, pos(r, -5.0), 'negative position: the unsigned conversion gives 0xFFFFFFFF (bltz arm)')
        L(r, ['b:%08X:0' % (r + 1), 'w:%08X:0' % (r + 0x3C), 'w:%08X:200' % (r + 0x34), 'w:%08X:400' % (r + 0x38),
              'w:%08X:8000' % (r + 0x30)] + pos(r, 0x300), 'loop, not held, +0x3C clear: loop path')
        L(r, ['w:%08X:0' % (r + 0x38)] + pos(r, -3.0), 'one-shot, negative position')
        # position grid around the loop edges x loop lengths x pitches (window sizes)
        for ln in (0x400, 8, 1):
            for p in (0, 0x1F9, 0x1FF, 0x200, 0x201, 0x200 + ln - 7, 0x200 + ln - 1, 0x200 + ln, 0x200 + ln + 1):
                for pitch in (0, 0x1000, 0xFFFF):
                    L(r, ['b:%08X:3' % (r + 0x5D), 'b:%08X:1' % (r + 1), 'w:%08X:200' % (r + 0x34), 'w:%08X:%X' % (r + 0x38, ln),
                          'w:%08X:8000' % (r + 0x30), 'h:%08X:%X' % (r + 4, pitch)] + pos(r, p),
                      'loop edge grid: loop 0x200+0x%X, position 0x%X, pitch 0x%X' % (ln, p, pitch))


def voice_records(d):
    n = d[0x8004FA18 & 0x7FFFFF]
    return [0x8004BEB8 + 0x1A0 * i for i in range(min(n, 32))]


def voiceupd_cases(D, d, lines, nvoice):
    """func_8001A658() over the real voice table, one voice perturbed per case"""
    vs = voice_records(d)
    tick = _u32(d, 0x8004BE90) or 0x100
    L = lambda ops, why: lines.append('direct func_8001A658 %s patch=%s  # %s' % (D, ','.join(ops), why))
    lines.append('direct func_8001A658 %s  # real voice table' % D)
    L(['b:8004FA18:0'], 'no voices: group faders only')
    live = [v for v in vs if _u32(d, v) != 0] or vs
    for v in live[:nvoice]:
        fl = _u32(d, v + 0x24)
        W = lambda off, val: 'w:%08X:%X' % (v + off, val & 0xFFFFFFFF)
        B = lambda off, val: 'b:%08X:%X' % (v + off, val & 0xFF)
        H = lambda off, val: 'h:%08X:%X' % (v + off, val & 0xFFFF)
        L([W(0, 0)], 'voice %08X: no macro (pc 0): func_8001467C decides' % v)
        L([B(0xBD, 1)], 'busy voice skipped')
        L([W(0x16C, 0x10000), W(0x168, 0x1234), W(0x178, 0x8000), W(0x174, 0x7000)], 'both LFOs running')
        L([W(0x24, fl | 0x4000), W(0x70, 0x9000), W(0x6C, 0x100)], 'vibrato LFO (0x4000)')
        L([W(0x24, (fl | 0xC000)), W(0x70, 0x9000), W(0x6C, 0x100), B(0x4A, 0)], 'vibrato with mod wheel (0x8000, channel 0)')
        L([B(0x48, 3), B(0xB0, 1), W(0x7C, 0x100), B(0x49, 2), B(0xB1, 2), W(0x80, 0x200)], 'step counters: reload / accumulate')
        L([B(0x4A, 0xFF), W(0x24, fl | 0x1000)], 'no channel, controllers skipped')
        L([B(0x4A, 0), W(0x24, fl & ~0x1000)], 'channel 0: sustain / hold pedal tests')
        L([B(0x4A, 0), W(0x24, (fl & ~0x1000) | 0x800)], 'channel 0, hold flag already set')
        L([W(0x24, fl | 0x20)], 'key off (0x20 -> 0x10, func_800149BC)')
        L([W(0x24, (fl | 0x80) & ~0x40000000), B(0x4A, 0xFF)], 'release (0x80, not sustained): func_800149DC')
        L([W(0x28, 0x10000), H(0x2C, 1)], 'timer +0x28 counting down')
        L([W(0x28, 0x10), H(0x2C, 0xFFFF)], 'timer +0x28 floored at 0')
        L([W(0x24, fl | 0x10000), W(0xAC, 0x400000), W(0x3C, 0x100), W(0xA8, tick * 4)], 'pan ramp running')
        L([W(0x24, fl | 0x10000), W(0xAC, 0x400000), W(0x3C, 0x100), W(0xA8, tick)], 'pan ramp ends this tick')
        L([W(0x24, fl | 0x10000), W(0xAC, 0x10), W(0x3C, 0x100000), W(0xA8, tick * 64)], 'pan ramp clamps at 0')
        L([W(0x24, fl | 0x10000), W(0xAC, 0x7FFFFF), W(0x3C, 0xFFFF0000), W(0xA8, tick * 4)], 'pan ramp clamps at 0x7F0000')
        L([W(0x24, (fl | 0x10) & ~0x40000), B(0x4A, 0xFF)], 'pitch wheel flag, no channel')
        L([W(0x24, fl | 0x40000), B(0x4A, 0)], 'pitch wheel from channel 0')
        L([W(0x24, fl & ~0x40010), H(0xB8, 0x3000), B(0x6B, 2)], 'pitch wheel up (range +0x6B)')
        L([W(0x24, fl & ~0x40010), H(0xB8, 0x1000), B(0x6A, 12)], 'pitch wheel down (range +0x6A)')
        L([W(0x24, fl & ~0x40010), H(0xB8, 0x2000)], 'pitch wheel centred')
        L([B(0xC0, 0x9C), H(0x50, 0x3C)], 'negative cents detune')
        L([W(0x24, fl | 0x20000), W(0x88, 0x300000), W(0x84, 0x100), W(0xB4, tick * 4)], 'volume ramp running')
        L([W(0x24, fl | 0x20000), W(0x88, 0x300000), W(0x84, 0x100), W(0xB4, tick)], 'volume ramp ends')
        L([W(0x24, fl | 0x20000), W(0x88, 0x10), W(0x84, 0x100000), W(0xB4, tick * 64)], 'volume ramp clamps at 0')
        L([B(0x2F, 0xFF)], 'no volume curve')
        L([B(0x2F, 0x10)], 'volume curve entry 0x10')
        L([B(0x4C, 1)], 'music master fader (group 0x16)')
        L([B(0x4C, 0)], 'sfx master fader (group 0x15)')
        L(['b:8004F2F8:1', B(0x4A, 0)], 'mono mode, channel 0')
        L(['b:8004F2F8:1', B(0x4A, 0xFF)], 'mono mode, no channel')
        L(['b:8004F2F8:0', B(0x4A, 0), W(0x38, 0x800000)], 'stereo, channel 0, pan centre 0x800000 (no channel pan)')
        L(['b:8004F2F8:0', B(0x4A, 0), W(0x38, 0x10)], 'stereo, channel 0, pan clamps low')
        L(['b:8004F2F8:0', B(0x4A, 0), W(0x38, 0x7F0000), B(0x99, 0x7F), B(0x9A, 0x7F)], 'stereo, channel 0, pan high, aux send clamps')
    # group faders 0x8004F300 + 0x28 * g: +0 value, +4 target, +8 rate, +0xC time, +0x15 action
    for g, act, why in ((3, 0, 'no action'), (4, 1, 'action 1 func_80018D40'), (5, 2, 'action 2 func_80018C2C'),
                        (6, 3, 'action 3 func_800190AC')):
        a = 0x8004F300 + 0x28 * g
        L(['w:%08X:7F0000' % (a + 4), 'w:%08X:100' % (a + 8), 'w:%08X:%X' % (a + 0xC, tick), 'b:%08X:%X' % (a + 0x15, act)],
          'group fader %d ends this tick, %s' % (g, why))
    a = 0x8004F300 + 0x28 * 7
    L(['w:%08X:10' % (a + 4), 'w:%08X:100000' % (a + 8), 'w:%08X:%X' % (a + 0xC, tick * 64)], 'group fader 7 ramp clamps at 0')
    L(['w:%08X:400000' % (a + 4), 'w:%08X:100' % (a + 8), 'w:%08X:%X' % (a + 0xC, tick * 8)], 'group fader 7 ramp running')


def cache_line(d):
    """base of the first resident sample-cache line (list head 0x80038358, node +8)"""
    n, k = _u32(d, 0x80038358), 0
    while n and k < 50:
        b = _u32(d, n + 8)
        if 0x80000000 <= b < 0x807F0000:
            return b
        n, k = _u32(d, n + 4), k + 1
    return 0x801B0000


def gsm_island_cases(D, d, lines, seeds):
    """the GSM 06.10 decoder's assembly islands, called directly with designed arguments"""
    import random
    ST, IN, OUT = 0x80700000, 0x80700400, 0x80700800
    H = lambda a, v: 'h:%08X:%X' % (a, v & 0xFFFF)
    W = lambda a, v: 'w:%08X:%X' % (a, v & 0xFFFFFFFF)
    line = cache_line(d)
    for sd in seeds:
        r = random.Random(7000 + sd)
        # RPE decoding (xmaxc, Mc, xMc, erp): every xmaxc class incl. the table path (<= 7)
        for xmaxc in ((-2, 0, 3, 7, 8, 15, 16, 40, 63, 64) if sd == seeds[0] else (r.randrange(64), r.randrange(-8, 8))):
            mc = r.randrange(4)
            xm = [r.randrange(8) for _ in range(13)] if sd else [7 * (i & 1) for i in range(13)]
            ops = [H(IN + 2 * i, v) for i, v in enumerate(xm)] + [W(OUT + 4 * i, 0x5A5A5A5A) for i in range(21)]
            lines.append('direct func_800277D0 %s 0x%X 0x%X 0x%08X 0x%08X patch=%s  # RPE: xmaxc %d, Mc %d (seed %d)' % (
                D, xmaxc & 0xFFFFFFFF, mc, IN, OUT, ','.join(ops), xmaxc, mc, sd))
        # long-term synthesis (state, Nc, bc, erp): state = a real cache line (drp history),
        # nrp at +0x166 set; Nc inside / outside 40..120; bc 0..3 and 4 (reads past the table)
        for nc, bc, nrp in ((40, 0, 80), (120, 3, 50), (39, 1, 60), (121, 2, 41), (0, 4, 100),
                            (r.randrange(40, 121), r.randrange(4), 0x7FFF), (80, 1, 20)):
            ops = [H(line + 0x166, nrp)] + [W(IN + 4 * i, r.getrandbits(32)) for i in range(20)]
            lines.append('direct func_800278C4 %s 0x%08X 0x%X 0x%X 0x%08X patch=%s  # LTP: Nc %d, bc %d, nrp %d (seed %d)' % (
                D, line, nc, bc, IN, ','.join(ops), nc, bc, nrp, sd))
        # short-term synthesis (state, wt, sr): v[] / msr / LARpp slots / j designed, wt = a real
        # cache line (160 dense s16)
        for j in (0, 1):
            for big in (False, True):
                lar = [r.randrange(-0x8000, 0x8000) if big else r.randrange(-12000, 12000) for _ in range(16)]
                v = [r.getrandbits(32) if big else r.randrange(-3000, 3000) for _ in range(8)]
                ops = [W(ST + 0x140 + 4 * i, x) for i, x in enumerate(v)] + [
                    H(ST + 0x164, r.randrange(-0x8000, 0x8000)), H(ST + 0x188, j)] + [
                    H(ST + 0x168 + 2 * i, x) for i, x in enumerate(lar)]
                lines.append('direct func_80027B44 %s 0x%08X 0x%08X 0x%08X patch=%s  # short-term synthesis: slot j=%d, %s (seed %d)' % (
                    D, ST, line + 0x40 * (sd % 8), OUT, ','.join(ops), j,
                    'full-range LARpp and 32-bit v[] (wrap, saturation)' if big else 'coded-range LARpp', sd))


def seek_cases(D, d, lines):
    """func_80018B3C(value): sequencer tempo-map seek (context *0x8004BE80: +0xF68 list start,
    +0xF6C cursor, +0xF70 low, +0xF74 high; list = {u32 time, u32 value}..., time 0xFFFFFFFF ends)"""
    c = _u32(d, 0x8004BE80)
    if not (0x80000000 <= c < 0x80800000):
        return
    T = 0x80700C00
    lst = [(0, 0x100), (0x40, 0x200), (0x80, 0x300), (0x400, 0x50), (0xFFFFFFFF, 0)]
    ops = ['w:%08X:%X' % (c + 0xF68, T)] + sum([['w:%08X:%X' % (T + 8 * i, t), 'w:%08X:%X' % (T + 8 * i + 4, v)]
                                                for i, (t, v) in enumerate(lst)], [])
    lines.append('direct func_80018B3C %s 0x50  # no tempo map (+0xF68 = 0 in the dump): nothing' % D)
    for val, why in ((0, 'seek to 0: first entry only'), (0x50, 'seek between entries'), (0x100000, 'seek past the end marker')):
        lines.append('direct func_80018B3C %s 0x%X patch=%s  # tempo map: %s' % (D, val, ','.join(ops), why))


def frame_capture_cases(D, d, lines, hits=4):
    """REAL contexts for every function the native audio run executes (native_reach.txt): a
    capture under the frame callback func_80013DEC run as ROM code on this dump, with only the
    frame-safe queue state applied before the parent runs (pre=, see FRAME_SAFE)"""
    import os
    here = os.path.dirname(os.path.abspath(__file__))
    safe = [FRAME_SAFE]
    cq = _u32(d, 0x8002C388)
    if 0x80000000 <= cq < 0x80800000:
        safe.append('w:%08X:8002C3D0' % cq)
    for l in open(os.path.join(here, 'native_reach.txt')):
        t = l.split()
        if not t or t[0].startswith('#') or t[0] == 'func_80013DEC':
            continue
        lines.append('capture %s %s 80013DEC %d pre=%s  # parent func_80013DEC (frame callback), native-reach' % (
            t[0], D, hits, ','.join(safe)))


THREAD_DMA, THREAD_AUDIO = 0x80035260, 0x800350B0   # OSThreads 0x800A5D34 creates (ids 3 / 9)
THREAD_TAIL = 0x8002C3D0                           # __osThreadTail (priority -1)


def unlink_thread_ops(d, threads):
    """patch ops that take each thread off the queue it sits on (thread +8 -> the OSThread** head:
    the run queue 0x8002C3D8 or a message queue's mtqueue/fullqueue) and off __osActiveQueue
    (0x8002C3DC, linked through +0xC): the dump as if the threads had never been created, which
    is the state the ROM's first call meets at power-on. Without it osCreateThread re-initialises a
    thread still linked into a live list and the next __osEnqueueThread walks into NULL (the REF
    faults of the first-call cases on every dump but race_t1, docs/063 sec. 11)."""
    mem, ops = {}, []
    rw = lambda a: mem.get(a, _u32(d, a))

    def ww(a, v):
        mem[a] = v
        ops.append('w:%08X:%X' % (a, v))
    for t in threads:
        q = rw(t + 8)
        if 0x80000000 <= q < 0x80800000:
            prev, n, g = q, rw(q), 0
            while 0x80000000 <= n < 0x80800000 and n != THREAD_TAIL and g < 64:
                if n == t:
                    ww(prev, rw(t))
                    break
                prev, n, g = n, rw(n), g + 1
        prev, n, g = 0x8002C3DC, rw(0x8002C3DC), 0
        while 0x80000000 <= n < 0x80800000 and g < 64:
            if n == t:
                ww(prev, rw(t + 0xC))
                break
            prev, n, g = n + 0xC, rw(n + 0xC), g + 1
    return ops


def voices_idle_ops(d):
    """every voice's active byte (*0x80038294 + 0x68 i, i < *0x8004FA18) = 0: the engine is silent,
    so func_800202C4's poll (the re-init path's wait for the audio thread) succeeds at once"""
    base, n = _u32(d, 0x80038294), d[0x8004FA18 & 0x7FFFFF]
    if not (0x80000000 <= base < 0x80800000):
        return None
    return ['b:%08X:0' % (base + 0x68 * i) for i in range(n)]


def boot_init_cases(D, d, lines):
    """func_800A5D34(a0, a1, a2): audio start-up (docs/063 sec. 7 / 11).
    Re-init path (0x8011EAA4 set) on the dump's REAL engine (0x8002C630 as the dump has it, 1 on
    every archived dump): func_80020274 (engine lock, stop, unlock), the func_800202C4 poll,
    func_800154A4 x 4 (pops of the resource stack 0x80038390, real count), engine re-start
    func_800108E0, the 4 func_8001536C pushes. Made runnable in mipsi: the engine lock is free and
    nobody waits on the queues the path posts to (FRAME_SAFE), and the voices are idle (else the poll
    waits for the audio thread for ever: a stopat at the 2nd poll covers the busy outcome instead);
    the run stops at func_80014140 (inside func_800108E0's restart: it sets 0x80038362 = nbuf and
    spins until the AI thread counts it down, which needs interrupts; the tail after it is the first
    call's, covered there).
    Variants: no resource on the stack (count 0: every pop a no-op), one entry.
    First call (0x8011EAA4 clear): the two audio threads unlinked from every live list (as at
    power-on), the running thread at priority 0x7F (osStartThread then enqueues instead of
    switching: no eret), 0x8002C630 = 0 as at power-on (the engine is started by this call), no gfx
    task in flight (0x8002EB70 = 0: tire_compound_set 0x800A5BB8 spins until the RDP-done
    interrupt clears it; 0 at power-on); and a
    prefix up to the first osStartThread on the dump's real priority."""
    run = _u32(d, 0x8002C3E0)
    idle = voices_idle_ops(d)
    unl = unlink_thread_ops(d, (THREAD_DMA, THREAD_AUDIO))
    cnt = struct.unpack_from('>h', d, 0x80038390 & 0x7FFFFF)[0]
    # a2 = 1: the boundary of 0x80151960 = (a2 < 1); a0 = 0x1A0 / 0xFF: byte args >= 0x80 (read back
    # from the spilled home slots as unsigned bytes)
    for a0, a1, a2 in ((1, 0, 0), (0x101, 3, 2), (0xFF, 1, 0xFFFFFFFF), (0x1A0, 0x85, 1)):
        sa2 = a2 - (1 << 32) if a2 >> 31 else a2
        if idle is not None:
            lines.append('direct func_800A5D34 %s 0x%X 0x%X 0x%X patch=b:8011EAA4:1,%s,%s stopat=80014140:1  # re-init on the real engine (pops %d) up to the AI-buffer wait, a2 %d' % (
                D, a0, a1, a2, FRAME_SAFE, ','.join(idle), cnt, sa2))
        if idle is not None:
            # the whole re-init: with no AI buffer (0x80038292 = 0) func_80014140 has nothing to wait
            # for, and with no DMA list in flight (u8 0x800382CC = 0) neither has func_80011848, so func_800108E0 (which gets the a0 / a1 / a2 bytes read back from the home
            # slots) and the tail (pushes, func_8002043C, func_80020494, func_800A4CB8) run too
            lines.append('direct func_800A5D34 %s 0x%X 0x%X 0x%X patch=b:8011EAA4:1,h:80038292:0,b:800382CC:0,%s,%s  # whole re-init on the real engine, no AI buffer, no DMA list in flight, a2 %d' % (
                D, a0, a1, a2, FRAME_SAFE, ','.join(idle), sa2))
        lines.append('direct func_800A5D34 %s 0x%X 0x%X 0x%X patch=b:8011EAA4:1,%s stopat=800202C4:2  # re-init, voices busy: up to the 2nd poll, a2 %d' % (
            D, a0, a1, a2, FRAME_SAFE, sa2))
        if 0x80000000 <= run < 0x80800000:
            lines.append('direct func_800A5D34 %s 0x%X 0x%X 0x%X patch=b:8011EAA4:0,b:8002C630:0,h:8002EB70:0,w:%08X:7F%s  # first call: threads, resources 6/7/8, engine start' % (
                D, a0, a1, a2, run + 4, ''.join(',' + o for o in unl)))
    if idle is not None:
        lines.append('direct func_800A5D34 %s 0x1 0x0 0x0 patch=b:8011EAA4:1,h:80038390:0,%s,%s stopat=80014140:1  # re-init, resource stack empty (pops are no-ops)' % (
            D, FRAME_SAFE, ','.join(idle)))
        if cnt > 1:
            lines.append('direct func_800A5D34 %s 0x1 0x0 0x0 patch=b:8011EAA4:1,h:80038390:1,%s,%s stopat=80014140:1  # re-init, one resource on the stack' % (
                D, FRAME_SAFE, ','.join(idle)))
    lines.append('direct func_800A5D34 %s 0x1 0x0 0x0 patch=b:8011EAA4:0,h:8002EB70:0%s stopat=80007080:1  # first call up to the first osStartThread (real priority)' % (
        D, ''.join(',' + o for o in unl)))


def audio_cases(dump, D, d, lines, rich):
    frame_cases(D, d, lines)
    unlock_cases(D, d, lines)
    cachewalk_cases(D, lines)
    synth_cases(D, d, lines, 2 if rich else 1)
    voiceupd_cases(D, d, lines, 2 if rich else 1)
    gsm_island_cases(D, d, lines, (0, 1) if rich else (2,))
    seek_cases(D, d, lines)
    boot_init_cases(D, d, lines)
