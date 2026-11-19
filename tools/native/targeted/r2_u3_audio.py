#!/usr/bin/env python3
"""tools/native/targeted/r2_u3_audio.py -- targeted cases (entry only; the reference records the result) for the audio units of round 2
(U3-pointers-audio) that no session calls.

  r2_u3_audio.py --cases DIR --ref-tree TREE [FUNCTION ...]

For each function the seeds below state the arguments, the words the call reads and the callee calls it makes (callees are answered
from the log: every one of them is a registry function of its own); seed_cases.py has the reference (the unconverted port) run each
seed, keeps the record it wrote as DIR/targeted/<ADDR>.dcc. Nothing in a seed is an expectation; no address here is ROM data (they are
the game's RAM addresses, as in the sources)."""
import argparse
import os
import struct
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import dcc_lib as D  # noqa: E402
import seed_cases as S  # noqa: E402

SP = 0x8081A000
SLOT = ((SP - 8) & ~7)          # the 8-byte frame slot of a function with PP_FRAME(8): (sp - 8) & ~7
RECV, SEND = 0x80007270, 0x800075E0
LOCK = 0x80142728
CMDQ = 0x801427A8
VOICES = 0x8004BEB8
NODE_TABLE_PTR, INDEX_MASK = 0x80110244, 0x80146104
POOL = 0x80142DD8


def fbits(f):
    return struct.unpack('>I', struct.pack('>f', f))[0]


def vs(i):
    return VOICES + 416 * i


def mq(n):
    return [D.kid(RECV, [LOCK, 0, 1], 0), ] if n else []


# ---- hw_ai_set_frequency(u32 *frequency): osAiSetFrequency answers with the rate the AI runs at
def hw_ai_set_frequency(D):
    out = []
    for req, got in ((22050, 22050), (32000, 31968), (11025, 11025), (0, 0), (44100, 43999)):
        out.append({'args': [0x80819F00], 'words': {0x80819F00: req},
                    'kids': [D.kid(0x8000BF00, [req], got)]})
    return out


# ---- hw_reinit(frequency slot, count, size, flags)
def hw_reinit(D):
    out = []
    for cnt, size, flags, mode in ((24, 8, 0, 0), (32, 16, 1, 1), (1, 1, 2, 2), (0, 0, 3, 5)):
        out.append({'args': [0x80819F00, cnt, size, flags], 'words': {0x80819F00: 22050},
                    'kids': [D.kid(0x80014550, [], 0), D.kid(0x80010D3C, [0x80819F00], 0),
                             D.kid(0x80014374, [flags], mode), D.kid(0x80014198, [0x80819F00, cnt, size, mode], 0)]})
    return out


# ---- snd_reinit(frequency, voices, setting1, setting2, count, flags)
def snd_reinit(D):
    out = []
    for freq, voices, s1, s2, cnt, flags, res, newf in ((22050, 24, 3, 4, 16, 0, 0, 22000), (32000, 40, 5, 6, 1, 1, 0, 32000),
                                                        (11025, 32, 0, 255, 0, 2, 0, 11000), (22050, 0, 1, 1, 8, 0, 1, 22050),
                                                        (22050, 33, 1, 1, 8, 0, -1 & 0xFFFFFFFF, 22050), (44100, 255, 9, 9, 2, 7, 0, 44100)):
        vc = voices if voices <= 32 else 32
        kids = [D.kid(0x80014434, [SLOT, vc, cnt, flags], res, [(SLOT, newf)])]
        if res == 0:
            kids.append(D.kid(0x800107E0, [newf], 0))
        out.append({'args': [freq, voices, s1, s2, cnt, flags], 'words': {}, 'kids': kids})
    return out


# ---- snd_cmd_music_fade_post(volume)
def snd_cmd_music_fade_post(D):
    out = []
    for vol in (0, 1, 127, 128, 255, -1 & 0xFFFFFFFF, 100):
        for k in (0, 5):
            m = POOL + 24 * k
            out.append({'args': [vol], 'words': {m + 4: 0x11223344, m + 20: 0},
                        'kids': [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(0x80091B00, [], m, [(m, 0xFFFF0001)]),
                                 D.kid(SEND, [LOCK, 0, 0], 0), D.kid(SEND, [CMDQ, m, 0], 0)]})
    return out


NODE = 0x80300000


def node_words(state, link, tag=7):
    return {NODE + 12: tag, NODE + 16: state, NODE + 60: link}


# ---- voice_playing_check(handle)
def voice_playing_check(D):
    out = []
    for h in (-1 & 0xFFFFFFFF, 7, 0x10007):
        out.append({'args': [h], 'words': {}, 'kids': [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(0x80091BA8, [h], 0),
                                                       D.kid(SEND, [LOCK, 0, 0], 0)]})
    for state, active in ((0, 0), (1, 0), (2, 0), (2, 1), (3, 0), (4, 0), (-1 & 0xFFFFFFFF, 0)):
        kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(0x80091BA8, [7], NODE)]
        if state == 2:
            kids.append(D.kid(0x800987E8, [0x55], active))
        kids.append(D.kid(SEND, [LOCK, 0, 0], 0))
        out.append({'args': [7], 'words': node_words(state, 0x55), 'kids': kids})
    return out


# ---- snd_volume_set(handle, opacity): the lookup and the command are inline (static copies in the unit)
def snd_volume_set(D):
    out = []
    table, mask = 0x80310000, 15
    for h in (-1 & 0xFFFFFFFF, 3, 0x10003, 19):
        for op in (-0.5, 0.0, 0.25, 1.0, 1.5):
            idx = h & mask if h != 0xFFFFFFFF else 0
            node = table + idx * 68
            for pos_x in (0.5, 0.25):
                words = {NODE_TABLE_PTR: table, INDEX_MASK: mask, node + 12: 3 if h in (3, 19) else 0x10003,
                         node + 36: fbits(pos_x), node + 24: 0x00010200}
                kids = [D.kid(RECV, [LOCK, 0, 1], 0)]
                clamped = 0.0 if op < 0 else (1.0 if op > 1 else op)
                found = h != 0xFFFFFFFF and words[node + 12] == (h & 0xFFFFFFFF)
                if found and clamped != pos_x:
                    kids.append(D.kid(SEND, [CMDQ, POOL, 0], 0))
                kids.append(D.kid(SEND, [LOCK, 0, 0], 0))
                out.append({'args': [h, ('f', fbits(op))], 'words': words, 'kids': kids})
    return out


# ---- menu_input_sound_leftright / updown(buttons)
def menu_leftright(D):
    return [{'args': [b], 'words': {}, 'kids': [D.kid(0x80092360, [41 if b & 4096 else 44, 0, 1, 0], 0)]}
            for b in (0, 4096, 4095, 0x1000, 0x2000, 4, 0x10000, -1 & 0xFFFFFFFF)]


def menu_updown(D):
    return [{'args': [b], 'words': {}, 'kids': [D.kid(0x80092360, [40 if b & 1024 else 39, 0, 1, 0], 0)]}
            for b in (0, 1024, 1023, 0x400, 0x800, 4, 0x10000, -1 & 0xFFFFFFFF)]


# ---- synth_mcmd_* (state = voice i, command = two words at a RAM address)
CMD = 0x80300100


def mcmd_stop(D):
    out = []
    for w0 in (0x00000000, 0x00000100, 0x00000300, 0x0000FF00, 0x00010000):
        for saved in (0, 0x80123456):
            s = vs(2)
            out.append({'args': [s, CMD], 'words': {CMD: w0, CMD + 4: 0x01020304, s + 8: saved, s + 12: 0x55667788, s: 0xAAAA0000, s + 4: 1},
                        'kids': ([D.kid(0x8001EB10, [s], 0), D.kid(0x8001F6EC, [s], 0)] if ((w0 >> 8) & 255) == 0 or saved == 0 else [])})
    return out


def mcmd_setup_lfo(D):
    out = []
    for index in (0, 1):
        for t in (0, 1, 100, 0xFFFF):
            for p0, p1 in ((0, 0), (5, 0), (0, 7), (3, 9)):
                s = vs(1)
                w0 = (t << 16) | (index << 8) | 0x16
                out.append({'args': [s, CMD], 'words': {CMD: w0, CMD + 4: 0, s + 364: p0, s + 376: p1, s + 360: 0x1111, s + 372: 0x2222},
                            'kids': [D.kid(0x8001E930, [SLOT], 0, [(SLOT, (t * 256) & 0xFFFFFFFF)])]})
    return out


def mcmd_portamento(D):
    out = []
    for sub in (0, 1, 2):
        for ms in (0, 1):
            for chan in (255, 3):
                for fl in (0, 2048, 4096):
                    s = vs(3)
                    w0 = (5 << 16) | (sub << 8) | 0x1B
                    w1 = (0x0123 << 16) | (ms << 8)
                    kids = [D.kid(0x8001E930, [SLOT], 0, [(SLOT, 0x012300)]) if ms else D.kid(0x8001E940, [SLOT, s], 0, [(SLOT, 0x4567)])]
                    if sub == 0 and chan != 255:
                        kids.append(D.kid(0x80020FDC, [chan, 9, 0], 0))
                    if sub == 1 and not (fl & 2048):
                        kids.append(D.kid(0x80019BE4, [s], 0))
                    out.append({'args': [s, CMD], 'words': {CMD: w0, CMD + 4: w1, s + 36: fl, s + 72: 0, s + 74 - 2: (chan << 8) | 9, s + 152: 0},
                                'kids': kids})
    return out


def seq_tempo(D):
    out = []
    ctx = 0x80043EB8
    data = 0x80320000
    for pairs, hi, half in (([(10, 120)], 50, 5), ([(60, 90), (0xFFFFFFFF, 0)], 50, 5), ([(10, 100), (20, 110), (500, 5)], 30, 0),
                            ([(0xFFFFFFFF, 0)], 0, 0)):
        words = {0x8004BE80: ctx, 0x8004BE78: 1, ctx + 0xF68: 1, ctx + 0xF6C: data, ctx + 0xF74: hi, ctx + 0x120: half, ctx + 0x124: 1}
        kids = []
        for i, (t, v) in enumerate(pairs):
            words[data + 8 * i] = t
            words[data + 8 * i + 4] = v
        i = 0
        while i < len(pairs) and pairs[i][0] != 0xFFFFFFFF and hi + half >= pairs[i][0]:
            kids.append(D.kid(0x80019A60, [pairs[i][1], 1], 0))
            i += 1
        out.append({'args': [], 'words': words, 'kids': kids})
    words = {0x8004BE80: ctx, 0x8004BE78: 0, ctx + 0xF68: 0, ctx + 0xF6C: data}
    out.append({'args': [], 'words': words, 'kids': []})
    return out


# ---- boundary seeds for units whose mutants the recorded cases do not kill
def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def synth_volume_curve(D):
    out = []
    T = 0x80330000
    table = bytes([min(255, i * 2) for i in range(128)])
    words = {}
    for i in range(0, 128, 4):
        words[T + i] = int.from_bytes(table[i:i + 4], 'big')
    for volume, curve, found in ((0x00123456, 0, 0), (0x00123456, 0x0102, 1), (0x007E8000, 3, 1), (0x007F0000, 3, 1), (0x00800000, 3, 1),
                                 (0x7FFF0000, 3, 1), (0x00000000, 3, 1), (0x00123456, 7, 0), (0x00FF8000, 0x10, 1)):
        kids = [] if curve == 0 else [D.kid(0x80016E68, [curve], T if found else 0)]
        out.append({'args': [volume, curve], 'words': dict(words), 'kids': kids})
    return out


def synth_volume_ramp_start(D):
    out = []
    s = vs(4)
    for w0, w1, vol30, start, ms2 in ((0x02050A10, 0x00640101, 100, 10, 7), (0x00000000, 0x00010000, 0, 0, 0), (0x01FF7F7F, 0x01000102, 127, 3, 1),
                                      (0x03000010, 0x00030103, 127, 0xFFFFFF00, 5), (0x00301000, 0x04000001, 50, 1000, 3)):
        ms = (w1 >> 8) & 1
        t = w1 >> 16
        converted = (t * 256) & 0xFFFFFFFF if ms else (t * 3) & 0xFFFFFFFF
        kids = [D.kid(0x8001E930, [s + 180], 0, [(s + 180, converted)]) if ms else D.kid(0x8001E940, [s + 180, s], 0, [(s + 180, converted)]),
                D.kid(0x8001E9A0, [converted], ms2)]
        target = (((w0 >> 8) & 255) * vol30 & 0xFFFFFFFF) >> 7
        target = (target + (((w0 >> 16) & 255) << 16)) & 0xFFFFFFFF
        if target > 8323072:
            target = 8323072
        curve = (((w0 >> 24) & 255) << 8) | (w1 & 255)
        kids.append(D.kid(0x8002321C, [target, curve], (target * 3 // 4) & 0xFFFFFFFF))
        out.append({'args': [s, CMD, start], 'words': {CMD: w0, CMD + 4: w1, s + 48: vol30, s + 36: 0}, 'kids': kids})
    return out


def voice_position_set(D):
    out = []
    table, mask = 0x80310000, 15
    CAM, VEC = 0x80340000, 0x80350000
    for a in (-0.0, 0.0, 1.0, 0.5, 1.5, -1.0, 0.99999994):
        for found in (1, 0):
            h = 3
            node = table + 3 * 68
            words = {NODE_TABLE_PTR: table, INDEX_MASK: mask, node + 12: 3 if found else 5, node + 64: CAM, CAM + 28: fbits(0.25), CAM + 36: fbits(0.5),
                     VEC: fbits(1.0), VEC + 4: fbits(2.0), VEC + 8: fbits(3.0)}
            out.append({'args': [h, VEC, 0, ('f', fbits(a)), ('f', fbits(0.75))], 'words': words,
                        'kids': [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(SEND, [LOCK, 0, 0], 0)]})
    return out


def snd_voice_rank_apply(D):
    out = []
    VR, N = 0x80360000, 0x80361000
    LIMIT, CLOCK, STOPC, STARTC = 0x80146200, 0x80152748, 0x80110250, 0x8011024C
    limit = 20
    for state in (0, 1, 2, 3):
        for looped in (0, 1):
            for pos_x in (0.0, 0.05, 0.1, 0.2):
                for dist in (14, 15, 16, 0):
                    for clock in (10.0, f32(10.0 + f32(0.2)), 10.5):
                        for mode in (0, 1):
                            if (dist, clock, mode) not in ((14, 10.0, 0), (15, 10.0, 1), (16, 10.5, 0), (0, 10.0, 1), (0, 10.5, 0), (14, 10.5, 1),
                                                           (0, f32(10.0 + f32(0.2)), 0), (14, f32(10.0 + f32(0.2)), 0)):
                                continue
                            far = dist >= limit * 0.75
                            if state == 1:
                                call = 0
                            elif far or (looped and state == 2 and f32(pos_x) <= 0.0 and f32(10.0 + f32(0.2)) < clock):
                                call = 1 if state == 2 else 0
                            elif state == 2:
                                call = 0
                            else:
                                call = 1 if (f32(pos_x) > f32(0.1) or (not looped and mode == 1)) else 0
                            m = POOL
                            words = {VR + 8: N, N + 16: state, N + 24: (looped & 255) << 16, N + 36: fbits(pos_x), N + 32: fbits(10.0), N + 20: mode, LIMIT: limit,
                                     CLOCK: fbits(clock), STOPC: 0, STARTC: 0}
                            kids = [D.kid(0x80091B00, [], m, [(m, 0xFFFF0001)])] if call else []
                            out.append({'args': [VR, dist], 'words': words, 'kids': kids})
    return out


# ---- impact_state_reset(slot): the five points of the slot, the scrape handle (freed through snd_free), the scrape state and the timestamps;
# the words around the slot's records (the next slot's first point, the neighbouring tables) are set so that a write past the slot shows
def impact_state_reset(D):
    out = []
    PTS, HND = 0x80140808, 0x80140AE0
    for slot in (0, 1, 2, 3):
        words = {HND + 4 * slot: 0x10020 + slot, 0x80140A08 + 2 * slot: 7, 0x80140B10 + 4 * slot: fbits(1.5), 0x80140BE0 + 4 * slot: fbits(2.5),
                 0x80142518 + 4 * slot: fbits(3.5)}
        for k in range(5):
            r = PTS + 120 * slot + 24 * k
            words.update({r: fbits(9.0), r + 16: fbits(8.0), r + 20: 5})
        for extra in (PTS + 120 * (slot + 1), PTS + 120 * slot - 24, PTS + 120 * slot + 120 + 20):
            words[extra] = 0x7777
            words[extra + 16] = 0x6666
        words[PTS + 120 * slot + 120 + 20] = 0x5555
        words[HND + 4 * slot + 4] = 0x44
        words[HND + 4 * slot - 4] = 0x33
        out.append({'args': [slot], 'words': words, 'kids': [D.kid(0x80091C04, [0x10020 + slot], 0)]})
    return out


# ---- hw_stream_loop_pad(buffer, samples): the buffer is a run of the language data block (mapped bytes), the dcache write back is the callee
def hw_stream_loop_pad(D):
    out = []
    BUF = 0x8019D500 + 0x100
    for samples in (0, 1, 2, 3, 4, 5, 8, 64):
        words = {}
        for k in range(0, 160, 4):
            words[BUF + k] = 0x11223344 + 0x01010101 * (k // 4)
        out.append({'args': [BUF, samples], 'words': words, 'kids': [D.kid(0x80007CA0, [BUF + samples * 2, 8], 0)]})
    return out


# ---- the context and the song data of the sequencer units (seq_modwheel_stream_handle, seq_pitchbend_stream_handle, ...)
SEQ, SEQCTX = 0x8004BE78, 0x80043EB8
SONG = 0x80320000


def put_bytes(words, addr, data):
    data = bytes(data) + b'\0' * (-len(data) % 4)
    for k in range(0, len(data), 4):
        words[addr + k] = int.from_bytes(data[k:k + 4], 'big')


def s15(v):
    v &= 0x7FFF
    return v - 0x8000 if v & 0x4000 else v


def wheel_seed(D, kind, tracks, whole, half, index=3):
    """kind 'mod' or 'pitch'; tracks: {track: (stream bytes, time, value, channel)}; one seed with the calls the stream handler makes"""
    ctx = SEQCTX
    ctrl = (1, 33) if kind == 'mod' else (128, 129)
    soff, toff, voff = (20, 32, 24) if kind == 'mod' else (16, 28, 24)
    words = {SEQ: index, SEQ + 8: ctx, ctx + 0x120: half}
    kids = []
    at = SONG
    for i in range(64):
        base = ctx + 1384 + 40 * i
        words[base + 4] = whole
        if i in tracks:
            stream, time, value, channel = tracks[i]
            put_bytes(words, at, stream)
            words[base + soff] = at
            words[base + toff] = time
            words[base + voff] = (value << 16) if kind == 'pitch' else value | 0x56780000
            words[base + 36] = channel << 24
            p, t, v, ci = 0, time, value, channel
            while True:
                first, second = stream[p], stream[p + 1]
                if first == 0x80 and second == 0:
                    break
                inc = ((first & 0x7F) << 8 | second) if first & 0x80 else first
                width = 2 if first & 0x80 else 1
                deadline = (t + inc) & 0xFFFFFFFF
                if (whole + half) & 0xFFFFFFFF < deadline:
                    break
                p += width
                t = deadline
                first, second = stream[p], stream[p + 1]
                if first & 0x80:
                    change = s15(first << 8 | second)
                    p += 2
                else:
                    change = (first & 0x7F) - 0x80 if first & 0x40 else first & 0x7F
                    if kind == 'mod':
                        change = first - 256 if first & 0x80 else first
                    p += 1
                v = (v + change) & 0xFFFF
                kids.append(D.kid(0x80020610, [ctrl[0], ci, index, v >> 7], 0))
                kids.append(D.kid(0x80020610, [ctrl[1], ci, index, v & 127], 0))
            at += (len(stream) + 8) & ~3
    return {'args': [], 'words': words, 'kids': kids}


def ev(delta, change, wide=False):
    """one stream event: the time delta (1 byte below 128, else 2) and the change (1 byte 0..127, or 2 bytes of a 15-bit value)"""
    out = [delta] if delta < 128 else [0x80 | (delta >> 8), delta & 255]
    if wide or not 0 <= change < 128:
        out += [0x80 | ((change >> 8) & 0x7F), change & 255]
    else:
        out += [change]
    return out


def wheel_cases(D, kind, addr_unused=None):
    out = []
    end = [0x80, 0x00]
    streams = [
        {0: (bytes(ev(3, 5) + ev(0x102, -3) + end), 100, 0x2000, 4)},
        {1: (bytes(ev(1, 100) + ev(2, 64, True) + ev(1, 127) + end), 10, 0x3FFF, 9), 5: (bytes(ev(0, 0) + end), 0, 0, 1)},
        {63: (bytes(ev(40, 1) + ev(40, 2) + end), 50, 0x0080, 15), 2: (bytes(end), 0, 7, 3), 7: (bytes(ev(200, 1) + ev(5, 5) + end), 9, 9, 2)},
        {0: (bytes(ev(0x7F, 0x7F) + ev(9, 9) + ev(0, -1) + ev(0x7FF, 0x3FFF, True) + end), 0, 0xFFFF, 11)},
    ]
    for wh, hf in ((120, 5), (100, 0), (60, 0), (110, 5), (0, 0), (1000, 0), (131, 0), (7, 1), (2300, 0)):
        for tr in streams:
            out.append(wheel_seed(D, kind, tr, wh, hf))
    # the deadline of the first event lies within the look-ahead window: now = whole + look-ahead decides (whole - look-ahead would not)
    for hf in (3, 5):
        for off in (-2, -1, 0, 1, 2):
            for stream in (bytes(ev(2, 6) + ev(1, 1) + end), bytes(ev(2, 6) + end)):
                out.append(wheel_seed(D, kind, {0: (stream, 100 + off + hf - 2, 0x1234, 6)}, 100, hf))
    return out


def seq_modwheel(D):
    return wheel_cases(D, 'mod')


def seq_pitchbend(D):
    return wheel_cases(D, 'pitch')


# ---- seq_pattern_list_handle: a song with two patterns and pattern lists of 12-byte events (time, program, controller, code, jump / transpose + velocity offset)
def be32(v):
    return list((v & 0xFFFFFFFF).to_bytes(4, 'big'))


def list_event(time, program, controller, code, v0, v1):
    return be32(time) + [program, controller, 0, 0, code >> 8, code & 255, v0 & 255, v1 & 255]


def pattern_cases(D):
    out = []
    ctx = SEQCTX
    SD = SONG
    base_words = {}
    header = [0] * 0x300
    header[4:8] = be32(0x40)
    header[8:12] = be32(0x80)
    header[20:24] = be32(50)
    header[0x40:0x48] = be32(0x100) + be32(0x140)
    header[0x80:0xC0] = [0x11 + k for k in range(64)]
    header[0x100:0x110] = [0, 0, 0, 0] + be32(0x200) + be32(0) + [0, 0, 0, 0]
    header[0x140:0x150] = [0, 0, 0, 0] + be32(0) + be32(0x240) + [0, 0, 0, 0]
    put_bytes(base_words, SD, header)
    for stop, lookahead, whole_step, frac_step, frac0 in ((0, 5, 1, 0x8000, 0xC000), (1, 0, 2, 0xFFFF, 0xFFFF), (0, 100, 0, 0, 0)):
        for variant in range(6):
            words = dict(base_words)
            words[SEQ] = 2
            words[SEQ + 8] = ctx
            words[ctx + 268] = SD
            words[ctx + 280] = frac_step
            words[ctx + 284] = whole_step
            words[ctx + 288] = lookahead
            words[ctx + 4036] = (stop << 16) | 7
            kids = []
            first_loop = True
            lists = {
                0: [list_event(10, 3, 255, 0, 5, 250), list_event(20, 255, 100, 1, 0xFE, 2), list_event(40, 255, 255, 0xFFFE, 0, 3), list_event(60, 255, 255, 0xFFFF, 0, 0)],
                1: [list_event(0, 255, 255, 0xFFFF, 0, 0)],
                3: [list_event(0, 9, 8, 0, 1, 1), list_event(0, 255, 255, 0xFFFE, 0, 2), list_event(1000, 255, 255, 0xFFFF, 0, 0)],
            }
            if variant % 2:
                lists.pop(1)
            if variant >= 4:
                lists = {63: lists[0]}
            at = SD + 0x400
            for i, evs in lists.items():
                raw = [b for e in evs for b in e]
                put_bytes(words, at, raw)
                rec = ctx + 296 + 16 * i
                words[rec] = at
                time0 = 0 if variant < 2 else (8 if variant < 4 else 30)
                cursor = at + (12 if variant == 3 else 0)
                words[rec + 4] = cursor
                words[rec + 8] = frac0
                words[rec + 12] = time0
                # the call log of the unit: simulate the list
                t, frac = time0, frac0
                p = (cursor - at) // 12
                ended = False
                while True:
                    ev = evs[p]
                    ev_time = int.from_bytes(bytes(ev[:4]), 'big')
                    if (t + lookahead) & 0xFFFFFFFF < ev_time:
                        break
                    code = ev[8] << 8 | ev[9]
                    if code == 0xFFFF:
                        ended = True
                        break
                    if code == 0xFFFE:
                        if stop:
                            ended = True
                            break
                        p = (ev[10] << 8 | ev[11])
                        t = 50
                        frac = 0
                        if first_loop:
                            first_loop = False
                            kids.append(D.kid(0x80018B3C, [50], 0))
                    else:
                        ch = 0x11 + i
                        if ev[4] != 255:
                            kids.append(D.kid(0x80017720, [ctx, ev[4], ch], 0))
                        if ev[5] != 255:
                            kids.append(D.kid(0x80017824, [ev[5], ch], 0))
                        p += 1
                at += 0x100
            # the calls come in track order, which is the order of the lists dict only when ascending
            out.append({'args': [], 'words': words, 'kids': kids})
    return out


def seq_pattern(D):
    return pattern_cases(D)


TABLE = {
    'seq_pattern_list_handle': (0x80018634, 'i', seq_pattern),
    'seq_modwheel_stream_handle': (0x80018448, 'v', seq_modwheel),
    'seq_pitchbend_stream_handle': (0x8001824C, 'v', seq_pitchbend),
    'hw_stream_loop_pad': (0x80014C60, 'v', hw_stream_loop_pad),
    'impact_state_reset': (0x800D5BB0, 'v', impact_state_reset),
    'hw_ai_set_frequency': (0x80010D3C, 'v', hw_ai_set_frequency),
    'hw_reinit': (0x80014434, 'i', hw_reinit),
    'snd_reinit': (0x800108E0, 'i', snd_reinit),
    'snd_cmd_music_fade_post': (0x800D6E00, 'v', snd_cmd_music_fade_post),
    'voice_playing_check': (0x800BF0A4, 'i', voice_playing_check),
    'snd_volume_set': (0x80091E5C, 'v', snd_volume_set),
    'menu_input_sound_leftright': (0x800B5F88, 'v', menu_leftright),
    'menu_input_sound_updown': (0x800B5F4C, 'v', menu_updown),
    'synth_mcmd_stop': (0x80021BF0, 'i', mcmd_stop),
    'synth_mcmd_setup_lfo': (0x80022C58, 'i', mcmd_setup_lfo),
    'synth_mcmd_portamento': (0x800239A4, 'i', mcmd_portamento),
    'seq_tempo_track_handle': (0x80018A30, 'v', seq_tempo),
    'synth_volume_curve': (0x8002321C, 'i', synth_volume_curve),
    'synth_volume_ramp_start': (0x800233B0, 'i', synth_volume_ramp_start),
    'voice_position_set': (0x800BF2B8, 'v', voice_position_set),
    'snd_voice_rank_apply': (0x800951E0, 'v', snd_voice_rank_apply),
}


def run(cases, ref_tree, fn):
    addr, ret, seeds = TABLE[fn]
    tpl = {'addr': addr, 'sym': fn.encode(), 'retk': S.RETK[ret], 'sp': SP}
    sd = seeds(D)
    tmp = tempfile.mkdtemp(prefix='seedcases')
    import shutil
    import subprocess
    try:
        os.makedirs(os.path.join(tmp, 'seed'))
        D.write(os.path.join(tmp, 'seed', '%08X.dcc' % addr), [S.make_seed(tpl, x, 1000 + i) for i, x in enumerate(sd)])
        env = dict(os.environ, DC_PERTURB_EXACT='1')
        cmd = [sys.executable, os.path.join(HERE, '..', 'dc.py'), '--tree', ref_tree, '--cases', tmp, '--ref-tree', ref_tree,
               '--build', os.path.join(tmp, 'build'), '--perturb', '1', '0x%08X' % addr]
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        out = os.path.join(tmp, 'perturbed', '%08X.dcc' % addr)
        if not os.path.exists(out) or os.path.getsize(out) == 0:
            print('%s: the reference produced no case\n%s' % (fn, (r.stdout + r.stderr)[-1200:]))
            return
        got = D.read(out)
        dest = os.path.join(cases, 'targeted')
        os.makedirs(dest, exist_ok=True)
        D.write(os.path.join(dest, '%08X.dcc' % addr), got)
        print('%s: %d of %d seeds recorded by the reference' % (fn, len(got), len(sd)))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--cases', required=True)
    ap.add_argument('--ref-tree', required=True)
    ap.add_argument('fns', nargs='*')
    a = ap.parse_args()
    for fn in a.fns or sorted(TABLE):
        run(a.cases, a.ref_tree, fn)


if __name__ == '__main__':
    main()
