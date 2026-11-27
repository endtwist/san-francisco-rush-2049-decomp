#!/usr/bin/env python3
"""tools/native/musyx_census.py [DUMPS] -- census of the MusyX data this game can hand the sound engine (coverage lane 2b).

Static part (one session reference image: the sound resources 6..8 are resident from audio_init on and never change):
  the four groups audio_init pushes (game/audio/audio_init.c: sndPushGroup(groups = word 0x80152464, id = u16 at 0x8011F0A0+2 .. +0x0E,
  ..., pool = word 0x801526D8)); per group (game/audio/musyx/sndPushGroup.c: ResourceGroup {next_offset u32, identifier u16, type u16,
  offsets[6] u32 relative to group + 8}) the 0xFFFF-ended id lists of macros (0), curves (2), keymaps (3), layers (4), and for a type-1 group
  the FX table (5: count u16, pad u16, then count presets of 12 bytes: Preset {id u16, high u16 (the sound id synthStartSound gets, bits 14/15
  keymap / layer: synthStartSound.c), low u8 [4], middle u8 [5], default_first [6], default_second [7], flags [8], parameter [9]}).
  The pool (ResourceOffsets.offsets[t] relative to the pool): 0 macros, 1 curves, 2 keymaps, 3 layers -- the chains snd_pool_find walks
  ({next_offset u32, id u16, ...}, ended by 0xFFFFFFFF).
  The SoundMacro commands of the pool (ops: word0 & 0x7F, macHandle.c).
Dynamic part (every frame image of every session, DUMPS/<session>/f_*.rdram.gz): the program words of the 8 sequence contexts
  (SequenceContext.programs, +3968, 16 u32: the sound id a note of the channel starts, seq_track_events_handle.c:94-104) and the sound ids
  the voices run (VoiceState of synth_voice_table).
Output: one line per item; `keymaps` / `layers` / `curves` counts and every sound id with bit 14 or 15 set.
"""
import collections
import glob
import gzip
import os
import struct
import sys

DUMPS = sys.argv[1] if len(sys.argv) > 1 else '/private/tmp/native-run-model/dumps'
POOL, GROUP_IDS, SONG_GROUPS = 0x801526D8, 0x8011F0A0, 0x8011F070
CTXS, CTX_STRIDE, PROGRAMS = 0x80043EB8, 0xFF8, 3968


def be32(img, a):
    a &= 0x1FFFFFFF
    return struct.unpack('>I', img[a:a + 4])[0]


def be16(img, a):
    a &= 0x1FFFFFFF
    return struct.unpack('>H', img[a:a + 2])[0]


def ids(img, p):
    out = []
    while be16(img, p) != 0xFFFF and len(out) < 4096:
        out.append(be16(img, p))
        p += 2
    return out


def chain(img, p):
    out = []
    while be32(img, p) != 0xFFFFFFFF and len(out) < 8192:
        out.append((be16(img, p + 4), p))
        p += be32(img, p)
    return out


def static(img):
    groups = be32(img, 0x80152464)
    pool = be32(img, POOL)
    print('groups 0x%08X pool 0x%08X' % (groups, pool))
    want = [be16(img, GROUP_IDS + 4 * k + 2) for k in range(4)]
    songs = [be16(img, SONG_GROUPS + 4 * k + 2) for k in range(12)]
    print('pushed group ids: audio_init %s, music_start (song k: u16 at 0x8011F070 + 4k + 2) %s' % (want, songs))
    g = groups
    ex = collections.Counter()
    tot = collections.Counter()
    while be32(img, g) != 0xFFFFFFFF:
        gid, gtype = be16(img, g + 4), be16(img, g + 6)
        offs = [be32(img, g + 8 + 4 * k) for k in range(8)]
        if True:
            lst = {n: ids(img, offs[k] + g + 8) for k, n in ((0, 'macros'), (2, 'curves'), (3, 'keymaps'), (4, 'layers'))}
            for n, v in lst.items():
                tot[n] += len(v)
            print('group %d type %d%s: %s' % (gid, gtype, ' (pushed)' if gid in want or gid in songs else '',
                                             ', '.join('%s %d' % (n, len(v)) for n, v in lst.items())))
            for n in ('curves', 'keymaps', 'layers'):
                if lst[n]:
                    print('   %s ids %s' % (n, lst[n]))
            if gtype == 0:
                # a song group (seqPlaySong.c): the two banks (group + 8 + offsets[5] / [6]) of 8-byte records {sound id u16, .., key [5]}
                # ended by key 0xFF (seq_program_map_build.c); every program a note of the song starts is one of their ids (seqStartPlay.c,
                # seq_program_change.c)
                hi = collections.Counter()
                for k in (5, 6):
                    r = g + 8 + offs[k]
                    n = 0
                    while img[(r + 5) & 0x1FFFFFFF] != 0xFF and n < 256:
                        h = be16(img, r)
                        hi[h >> 14] += 1
                        if h & 0xC000:
                            ex['song bank id with keymap/layer bits'] += 1
                            print('   bank record -> sound id 0x%04X (keymap/layer)' % h)
                        r += 8
                        n += 1
                tot['song bank records'] += sum(hi.values())
                print('   song banks: %d records, sound id kind (bits 15..14) %s' % (sum(hi.values()), dict(hi)))
            if gtype == 1:
                t = offs[5] + g + 8
                cnt = be16(img, t)
                hi = collections.Counter()
                for i in range(cnt):
                    pr = t + 4 + 12 * i
                    h = be16(img, pr + 2)
                    hi[h >> 14] += 1
                    if h & 0xC000:
                        ex['fx high with keymap/layer bits'] += 1
                        print('   FX %d -> sound id 0x%04X (keymap/layer)' % (be16(img, pr), h))
                tot['fx presets'] += cnt
                print('   FX presets %d: sound id kind (bits 15..14) %s' % (cnt, dict(hi)))
        g += be32(img, g)
    print('all groups: %s; ids with keymap / layer bits: %d' % (dict(tot), sum(ex.values())))
    for k, n in ((0, 'macros'), (1, 'curves'), (2, 'keymaps'), (3, 'layers')):
        c = chain(img, pool + be32(img, pool + 4 * k))
        print('pool table %d (%s): %d entries%s' % (k, n, len(c), (' ids %s' % [i for i, _ in c][:40]) if k else ''))
    mac = chain(img, pool + be32(img, pool))
    ops = collections.Counter()
    for mid, p in mac:
        size = be32(img, p)
        for c in range(p + 8, p + size, 8):
            ops[be32(img, c) & 0x7F] += 1
    print('macro ops: %s' % ' '.join('%02X:%d' % kv for kv in sorted(ops.items())))


def dynamic():
    progs = collections.Counter()
    n = 0
    for f in sorted(glob.glob(os.path.join(DUMPS, '*', 'f_*.rdram.gz'))):
        img = gzip.open(f).read()
        n += 1
        for c in range(8):
            for ch in range(16):
                w = be32(img, CTXS + c * CTX_STRIDE + PROGRAMS + 4 * ch)
                if w != 0xFFFFFFFF:
                    progs[(w >> 16) >> 14] += 1
                    if (w >> 16) & 0xC000:
                        progs[('keymap/layer id', w >> 16)] += 1
    print('frame images %d: sequence program ids by kind (bits 15..14 of the id): %s' % (n, dict(progs)))


def main():
    for f in sorted(glob.glob(os.path.join(DUMPS, '*', 'f_*.rdram.gz'))):
        img = gzip.open(f).read()
        if 0x80000000 <= be32(img, POOL) < 0x80800000 and be32(img, 0x80152464):
            print('image', f)
            static(img)
            break
    dynamic()


if __name__ == '__main__':
    main()
