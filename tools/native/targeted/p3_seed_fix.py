#!/usr/bin/env python3
"""tools/native/targeted/p3_seed_fix.py --fn NAME --in OLD.dcc --out SEED.dcc -- the targeted seeds of lane A2-P3 with the values no writer of the game stores
brought into the range the game stores.

The old seeds (u5_cases.py, b1_cases.py: random voice records and command words) hold values outside the ranges the game's writers produce: a voice's MIDI
channel / set pair outside the 160 controller rows, a macro id whose group (id >> 6) lies past the 512 groups, a controller number past the 134 controllers
of a row, a macro pointer that is no RDRAM address, a sequence slot past the 8 contexts, a fader group past the 32 synth channels, osViClock left at 0. This
tool keeps every other argument and entry word of each seed and moves only those values into range (deterministically, from the old value); the result is
handed to seed_cases.py --regen, which has the reference record each seed with its callees running for real and the game's lock / queue / free-list state
taken from the session images (--base-images). The ranges and the writers that give them:

  voice channel / set (VoiceState +0x4A / +0x4B): set 0..7 (a sequence slot: seqHandle.c:30, seqStartPlay.c:40-45) with channel 0..15 (the songs' channel
      map, 0..15 in all 12 songs) or set 255 with channel = the voice's own index (macStart.c:49-51 -> macHandle.c:121-122); channel 255 (synthInit.c:32) is an idle
      voice, which runs no macro command: macHandle.c:121 sets the channel before the first one
  voice identifier (+0x60): 0xFFFFFFFF or (macro << 16) | (key << 8) | index with index the voice's own slot (macStart.c:73); next / parent identifiers
      (+0x10 / +0x14): 0xFFFFFFFF or a voice identifier (low byte 0..31)
  macro pointers (+0x00 .. +0x0C, +0x1C, +0x20): NULL or an RDRAM address (the macro data: dataGetMacro results, macStart.c:61-62)
  macro ids of a command (word0 >> 16): group (id >> 6) below 512 (macro_ranges[512], the groups dataInsertMacro fills)
  controller numbers of a variable command (isController != 0): 0..133 (the 134 controllers of a row of midi_ctrl_channels)
  osViClock (0x8002C368): the value osInitialize stored, from the session images
  seq.current_index (0x8004BE7B): 0..7; SequenceContext.channelFC4 / channels528[]: slot + 23 (seqStartPlay.c:53-55)
"""
import argparse
import collections
import glob
import gzip
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402

VT, VSTRIDE, CMD = 0x8004BEB8 & 0x1FFFFFFF, 416, 0x80250000 & 0x1FFFFFFF
SEQ, CTXS, CTX_STRIDE = 0x8004BE78 & 0x1FFFFFFF, 0x80043EB8 & 0x1FFFFFFF, 4088
DUMPS = '/private/tmp/native-run-model/dumps'


class Rec:
    """byte access to the entry words of a seed record (big-endian words, as the game reads them)"""
    def __init__(self, r):
        self.r = r
        self.w = {p: [p, e, x] for p, e, x in r['w']}

    def has(self, a):
        return (a & ~3) in self.w

    def get(self, a, n=1):
        v = 0
        for i in range(n):
            b = a + i
            w = self.w.get(b & ~3)
            byte = (w[1] >> (24 - 8 * (b & 3))) & 0xFF if w else 0
            v = (v << 8) | byte
        return v

    def put(self, a, v, n=1):
        for i in range(n):
            b = a + i
            byte = (v >> (8 * (n - 1 - i))) & 0xFF
            w = self.w.setdefault(b & ~3, [b & ~3, 0, 0])
            sh = 24 - 8 * (b & 3)
            w[1] = (w[1] & ~(0xFF << sh)) | (byte << sh)
            w[2] = w[1]

    def done(self):
        self.r['w'] = [self.w[p] for p in sorted(self.w)]
        return self.r


def image_word(a):
    c = collections.Counter()
    for f in sorted(glob.glob(DUMPS + '/*/f_*.rdram.gz'))[::8]:
        img = gzip.open(f).read()
        c[struct.unpack('>I', img[a:a + 4])[0]] += 1
    return c.most_common(1)[0][0]


def fix_voice(R, i):
    v = VT + i * VSTRIDE
    if any(R.has(v + o) for o in (0x48, 0x60)):
        ch, st = R.get(v + 0x4A), R.get(v + 0x4B)
        if st == 255:              # an external voice: its own row (a running voice never has channel 255: macHandle.c:121 sets it first)
            ch = i
        else:
            st %= 8
            ch %= 16
        R.put(v + 0x4A, ch); R.put(v + 0x4B, st)
    if R.has(v + 0x60):
        ident = R.get(v + 0x60, 4)
        if ident != 0xFFFFFFFF:
            R.put(v + 0x60, (ident & 0xFFFFFF00) | i, 4)
    for o in (0x10, 0x14):
        if R.has(v + o):
            x = R.get(v + o, 4)
            if x != 0xFFFFFFFF:
                R.put(v + o, (x & 0xFFFFFF00) | ((x & 0xFF) % 32), 4)
    for o in (0x00, 0x04, 0x08, 0x0C, 0x1C, 0x20):
        if R.has(v + o):
            x = R.get(v + o, 4)
            if (x and not (0x80000000 <= x < 0x80800000)) or (o == 0x00 and x == 0):     # a running voice has its macro (macStart.c:61)
                R.put(v + o, 0x80000000 | CMD, 4)


def fix_cmd_macro(R):
    if R.has(CMD):
        R.put(CMD, R.get(CMD, 2) & 0x7FFF, 2)


def fix_ctrl_pair(R, flag_byte, idx_byte):
    """a (isController, index) pair of the command at CMD, byte offsets in the 8 command bytes (big-endian: word0 bits 31..24 = byte 0)"""
    if R.get(CMD + flag_byte) and R.get(CMD + idx_byte) >= 134:
        R.put(CMD + idx_byte, R.get(CMD + idx_byte) % 134)


# command fields as bytes of the 8 at CMD: word0 >> 24 = byte 0, >> 16 = byte 1, >> 8 = byte 2; word1 >> 24 = byte 4, >> 16 = 5, >> 8 = 6, & 255 = 7
CTRL_PAIRS = {'synth_mcmd_if_compare': [(2, 1), (0, 7)], 'synth_mcmd_var_calc': [(0, 7), (6, 5), (2, 1)], 'synth_mcmd_set_var': [(2, 1)]}
MCMD = ('synth_mcmd_split_key', 'synth_mcmd_split_vel', 'synth_mcmd_split_mod', 'synth_mcmd_split_rnd', 'synth_mcmd_goto', 'synth_mcmd_trap_event',
        'synth_mcmd_loop', 'synth_mcmd_play_macro', 'synth_mcmd_last_note', 'synth_mcmd_set_pitch', 'synth_mcmd_portamento', 'synth_mcmd_if_compare',
        'synth_mcmd_var_calc', 'synth_mcmd_set_var')


def fix(fn, r, state):
    R = Rec(r)
    if fn == 'hw_ai_set_frequency':
        R.put(0x8002C368 & 0x1FFFFFFF, state.setdefault('clock', image_word(0x8002C368 & 0x1FFFFFFF)), 4)
    elif fn == 'synth_mcmd_set_flag_bit18':
        # the state argument is a voice record (macHandle passes &synth_voice_table[i]); a seed that names another address gets voice 31,
        # with the flags word (VoiceState +0x24) the seed gave at its address
        p = r['args'][0][1] & 0x1FFFFFFF
        if not (VT <= p < VT + 32 * VSTRIDE and (p - VT) % VSTRIDE == 0):
            nv = VT + 31 * VSTRIDE
            if R.has(p + 0x24):
                R.put(nv + 0x24, R.get(p + 0x24, 4), 4)
                del R.w[(p + 0x24) & ~3]
            r['args'] = [(r['args'][0][0], 0x80000000 | nv)] + list(r['args'][1:])
    elif fn in MCMD:
        for i in range(32):
            fix_voice(R, i)
        fix_cmd_macro(R)
        for f, ix in CTRL_PAIRS.get(fn, []):
            fix_ctrl_pair(R, f, ix)
    elif fn == 'inpSetMidiCtrl14':
        c, ch, st = [b & 0xFFFFFFFF for k, b in r['args'][:3]]
        c8, ch8, st8 = c & 0xFF, ch & 0xFF, st & 0xFF
        if st8 != 255:
            st8 %= 8; ch8 %= 16
        else:
            ch8 %= 32
        if c8 >= 134:
            c8 %= 134
        args = list(r['args'])
        args[0] = (args[0][0], (c & ~0xFF) | c8); args[1] = (args[1][0], ch8); args[2] = (args[2][0], st8)
        r['args'] = args
    elif fn in ('seq_channel_ctrl130_set', 'seq_channel_volume_set'):
        if R.has(SEQ):
            R.put(SEQ + 3, R.get(SEQ + 3) % 8)
        args = list(r['args'])
        args[1] = (args[1][0], (args[1][1] & 0xFF) % 16)
        r['args'] = args
    elif fn in ('seqVolume', 'sndSeqVolume'):
        if R.has(SEQ):
            R.put(SEQ + 3, R.get(SEQ + 3) % 8)
        for k in range(8):
            c = CTXS + k * CTX_STRIDE
            if R.has(c + 0xFC4):
                R.put(c + 0xFC4, 23 + k)
            for j in range(64):
                if R.has(c + 0x528 + j):
                    R.put(c + 0x528 + j, 23 + k)
    else:
        sys.exit('p3_seed_fix: no fix for %s' % fn)
    return R.done()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fn', required=True)
    ap.add_argument('--in', dest='inp', required=True)
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    state = {}
    recs = [fix(a.fn, r, state) for r in D.read(a.inp)]
    D.write(a.out, recs)
    print('p3_seed_fix: %s: %d seeds -> %s' % (a.fn, len(recs), a.out))


if __name__ == '__main__':
    main()
