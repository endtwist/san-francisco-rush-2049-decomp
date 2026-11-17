#!/usr/bin/env python3
"""MusyX (Factor 5, N64 "v1") data formats as used by Rush 2049.

Identification (docs/046-audio.md):
* the audio RSP task is MusyX v1 (task type 2, ucode @0x8002A050, data =
  SFD list); the CPU side is the MusyX synth driven from audio_thread_main
  0x8008AA40 -> callback *0x8011EAA8 = snd_audio_frame.
* the resident sound group is ROM files 6 (proj), 7 (pool), 8 (sdir), and
  9 (samp, raw, streamed by the driver through 0x600-byte cache lines).
* files 10..21 are MusyX songs.

sdir entry (0x1C bytes, big endian), table terminated by id 0xFFFF:
  +0x00 u16 sample id          +0x02 u16 0 in ROM (driver: refcount)
  +0x04 u32 offset in samp     +0x08 u32 0 in ROM (driver: 0xB0000000|rom)
  +0x0C u8  base key (60)      +0x0D u8 pad
  +0x0E u16 sample rate (Hz)   +0x10 u32 (format<<24)|num_samples (fmt 3)
  +0x14 u32 loop start         +0x18 u32 loop length (0 = one-shot)
sample body in samp: 0x100-byte codebook (8 predictors x 16 s16) followed by
ADPCM blocks of 40 bytes = 2 frames x 32 samples:
  [hdrA:4][hdrB:4][nibA:16][nibB:16]
  hdr = two literal s16 samples; nib[0] = (predictor<<4)|rshift,
  nib[1..15] = 30 4-bit residuals (high nibble first).
The decode math is the RSP ucode's (cross-checked bit-exact against
mupen64plus-rsp-hle musyx.c adpcm_decode_frames, which the rush-2049-recomp
project compared against the game's own recompiled microcode).
"""
import struct

FMT_ADPCM = 3


def _s16(x):
    x &= 0xFFFF
    return x - 0x10000 if x & 0x8000 else x


def _clamp16(x):
    return -32768 if x < -32768 else (32767 if x > 32767 else x)


def parse_sdir(data):
    entries = []
    for o in range(0, len(data), 0x1C):
        if struct.unpack_from(">H", data, o)[0] == 0xFFFF:
            break
        sid, r0, off, r1, key, pad, rate, numf, ls, ll = struct.unpack_from(
            ">HHIIBBHIII", data, o)
        entries.append(dict(id=sid, offset=off, base_key=key, rate=rate,
                            format=numf >> 24, num_samples=numf & 0xFFFFFF,
                            loop_start=ls, loop_length=ll,
                            reserved=(r0, r1, pad)))
    return entries


def decode_frame(frame_hdr, nibbles, book_table):
    """Decode one 32-sample frame. frame_hdr: 4 bytes, nibbles: 16 bytes."""
    c2 = nibbles[0]
    book = book_table[(c2 & 0xF0):(c2 & 0xF0) + 16]
    rshift = c2 & 0x0F
    fr = [_s16((frame_hdr[0] << 8) | frame_hdr[1]),
          _s16((frame_hdr[2] << 8) | frame_hdr[3])]
    for i in range(1, 16):
        byte = nibbles[i]
        fr.append(_s16((byte & 0xF0) << 8) >> rshift)
        fr.append(_s16((byte & 0x0F) << 12) >> rshift)
    dst = [0] * 32
    dst[0], dst[1] = fr[0], fr[1]
    b1 = book[0:8]
    b2 = book[8:16]
    for start, count in ((2, 6), (8, 8), (16, 8), (24, 8)):
        l1 = dst[start - 2]
        l2 = dst[start - 1]
        src = fr[start:start + count]
        for i in range(count):
            acc = src[i] << 11
            acc += b1[i] * l1 + b2[i] * l2
            # rdot(i, book2, src): sum_k book2[k] * src[i-1-k]
            for k in range(i):
                acc += b2[k] * src[i - 1 - k]
            # 32-bit wrap like the int32 accumulator, then >>11 (arithmetic)
            acc &= 0xFFFFFFFF
            if acc & 0x80000000:
                acc -= 0x100000000
            dst[start + i] = _clamp16(acc >> 11)
    return dst


def decode_sample(samp, entry):
    """Return list of s16 PCM samples for one sdir entry."""
    if entry["format"] != FMT_ADPCM:
        raise ValueError("unsupported sample format %d" % entry["format"])
    base = entry["offset"]
    book_table = [_s16(x) for x in struct.unpack_from(">128H", samp, base)]
    n = entry["num_samples"]
    nblocks = (n + 63) // 64
    pcm = []
    p = base + 0x100
    for _ in range(nblocks):
        blk = samp[p:p + 40]
        pcm += decode_frame(blk[0:4], blk[8:24], book_table)
        pcm += decode_frame(blk[4:8], blk[24:40], book_table)
        p += 40
    return pcm[:n]


def write_wav(path, pcm, rate, loop=None):
    """16-bit mono WAV; loop=(start, length) adds a 'smpl' chunk."""
    data = struct.pack("<%dh" % len(pcm), *pcm)
    chunks = [b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16),
              b"data" + struct.pack("<I", len(data)) + data]
    if loop and loop[1]:
        start, length = loop
        smpl = struct.pack("<9I", 0, 0, int(1e9 / rate), 60, 0, 0, 0, 1, 0)
        smpl += struct.pack("<6I", 0, 0, start, start + length - 1, 0, 0)
        chunks.append(b"smpl" + struct.pack("<I", len(smpl)) + smpl)
    body = b"WAVE" + b"".join(chunks)
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", len(body)) + body)
