#!/usr/bin/env python3
"""MusyX song parser (ROM files 10..21 of Rush 2049).

Layout (big endian; offsets relative to song start), as observed in all 12
Rush 2049 songs and checked structurally by parse_song():

header (0x18):
  +0x00 u32 track index offset (64 x u32, 0 = unused track)
  +0x04 u32 region index offset (u32 offsets to region event data)
  +0x08 u32 channel map offset (64 x u8: track -> MIDI channel, 0xFF unused)
  +0x0C u32 tempo table offset (0 = none)
  +0x10 u32 initial tempo (raw)
  +0x14 u32 (0 in all songs)
track (12-byte entries until region index < 0):
  u32 start tick, u8 0xFF, u8 0xFF, u16 0, s16 region index, s16 loop-to
  region index -2 terminates the track list (start tick = track end).
region data:
  u32 0x00000008, u32 pitch-wheel stream offset, u32 mod-wheel stream offset
  then the event stream:
    u16 delta ticks (0xFFFF,0x0000 = +65535, then the next u16 continues)
    command:
      0xFFFF                     end of region
      b0&0x80 && b1&0x80 (2 B)   control change: value=b0&0x7F, ctrl=b1&0x7F
      b0&0x80            (2 B)   program change: program=b0&0x7F
      else               (4 B)   note: key=b0&0x7F, velocity=b1&0x7F,
                                 u16 length in ticks
    u16 delta, command, ... until 0xFFFF.
The wheel streams are stored raw (decoding them needs the synth, which is not
decompiled yet -- see references/audio-musyx.md open items).
"""
import struct


def _u16(d, o):
    return struct.unpack_from(">H", d, o)[0]


def _u32(d, o):
    return struct.unpack_from(">I", d, o)[0]


def _delta(d, o):
    total = 0
    while True:
        v = _u16(d, o)
        o += 2
        if v == 0xFFFF:
            # long delta: 0xFFFF,0x0000 adds 65535 and the delta continues
            if _u16(d, o) != 0:
                raise ValueError("long delta escape not followed by 0 at %#x" % o)
            total += 0xFFFF
            o += 2
            continue
        return total + v, o


def parse_events(d, o, end_limit):
    events = []
    tick, o = _delta(d, o)
    while True:
        if o + 2 > end_limit:
            raise ValueError("event stream overran region at %#x" % o)
        b0, b1 = d[o], d[o + 1]
        if b0 == 0xFF and b1 == 0xFF:
            return events, o + 2
        if b0 & 0x80 and b1 & 0x80:
            events.append(dict(t=tick, type="cc", ctrl=b1 & 0x7F, value=b0 & 0x7F))
            o += 2
        elif b0 & 0x80:
            events.append(dict(t=tick, type="prog", program=b0 & 0x7F))
            o += 2
        else:
            events.append(dict(t=tick, type="note", key=b0 & 0x7F, vel=b1 & 0x7F,
                               length=_u16(d, o + 2)))
            o += 4
        dt, o = _delta(d, o)
        tick += dt


def parse_song(d):
    trk_off, reg_off, chan_off, tempo_off, tempo, unk = struct.unpack_from(">6I", d, 0)
    if trk_off != 0x18:
        raise ValueError("unexpected track index offset %#x" % trk_off)
    chanmap = list(d[chan_off:chan_off + 64])
    track_offs = struct.unpack_from(">64I", d, trk_off)
    # region index runs from reg_off up to the first region's data
    first_region = _u32(d, reg_off)
    nreg = (first_region - reg_off) // 4
    reg_table = list(struct.unpack_from(">%dI" % nreg, d, reg_off))
    boundaries = sorted(set(reg_table + [chan_off]))

    regions = []
    for ri, ro in enumerate(reg_table):
        hdr, pitch_off, mod_off = struct.unpack_from(">3I", d, ro)
        if hdr != 8:
            raise ValueError("region %d header %#x" % (ri, hdr))
        nxt = min(b for b in boundaries if b > ro)
        stream_end_limit = min(x for x in (pitch_off, mod_off, nxt) if x > ro)
        events, end = parse_events(d, ro + 12, stream_end_limit)
        # structural check: the 0xFFFF terminator lands exactly at the next
        # data block (wheel stream or next region), modulo 4-byte alignment
        if not (0 <= stream_end_limit - end < 4):
            raise ValueError("region %d ends at %#x, next data at %#x" % (ri, end, stream_end_limit))
        wheels = {}
        for name, wo in (("pitch", pitch_off), ("mod", mod_off)):
            if wo:
                wend = min(b for b in boundaries + [pitch_off, mod_off] if b > wo)
                wheels[name] = d[wo:wend].hex()
        regions.append(dict(index=ri, offset=ro, events=events, wheels=wheels))

    tracks = []
    for ti, to in enumerate(track_offs):
        if not to:
            continue
        segs = []
        o = to
        while True:
            start, f0, f1, f2, rgn, loop = struct.unpack_from(">IBBHhh", d, o)
            segs.append(dict(start_tick=start, region=rgn, loop_to=loop, flags=[f0, f1, f2]))
            o += 12
            if rgn < 0:
                break
        evs = []
        for s in segs:
            if s["region"] >= 0:
                for e in regions[s["region"]]["events"]:
                    e2 = dict(e)
                    e2["t"] += s["start_tick"]
                    evs.append(e2)
        tracks.append(dict(track=ti, midi_channel=chanmap[ti], segments=segs, events=evs))
    return dict(tempo_raw=tempo, tempo_table_offset=tempo_off, header_unk=unk,
                tracks=tracks, regions=[{k: v for k, v in r.items() if k != "events"}
                                        for r in regions])
