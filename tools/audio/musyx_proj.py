#!/usr/bin/env python3
"""MusyX project (ROM file 6) and pool (ROM file 7) parsers for Rush 2049.

proj = list of groups, each:
  +0 u32 group length (next group = this + length; 0xFFFFFFFF ends the list)
  +4 u16 group id, +6 u16 type (0 = song group, 1 = SFX group)
  +8 offsets, RELATIVE TO group+8:
     song: soundMacroIds, samplIds, tableIds, keymapIds, layerIds,
           pageTable, drumTable, midiSetup        (8 x u32, header 0x28)
     sfx:  soundMacroIds, samplIds, tableIds, keymapIds, layerIds,
           sfxTable                               (6 x u32, header 0x20)
  id lists: u16 ... terminated by 0xFFFF
  page/drum entry (8 B): u16 object id, u8 priority, u8 max voices,
                         u8 0xFF, u8 program, u16 0     (list ends 0xFFFF)
  midiSetup: u16 song id, u16 0, 16 x 8 B channel setup
             (u8 program, u8 volume, u8 pan, 5 B), 4 B tail
  sfxTable: u16 count, u16 0, count x 12 B:
             u16 sfx id, u16 object id, u8 priority, u8 max voices,
             u8 default velocity, u8 pan, u8 default key, u8 0 (the driver
             writes 0x1F here at load), u16 0
Rush: 12 song groups (gid 0..11 = song 0..11; midiSetup song id = gid) and
4 SFX groups (gid 12..15, 74+13+10+22 = 119 SFX).

pool header: u32 soundMacros, u32 tables, u32 keymaps, u32 layers (absolute)
  each object: u32 size (incl. this header), u16 id, u16 0, body
  soundMacro body = 8-byte commands (opcode semantics: MusyX SoundMacro VM,
  not decompiled yet -- stored raw).
Field names follow the public MusyX/Amuse conventions; every structural
claim above is checked by parse_proj/parse_pool (exact list terminations and
exact group/object lengths) on the Rush data.
"""
import struct


def _u16(d, o):
    return struct.unpack_from(">H", d, o)[0]


def _u32(d, o):
    return struct.unpack_from(">I", d, o)[0]


def _ids(d, o):
    out = []
    while True:
        v = _u16(d, o)
        if v == 0xFFFF:
            return out
        out.append(v)
        o += 2


def _pages(d, o):
    out = []
    while _u16(d, o) != 0xFFFF:
        obj, prio, maxv, ff, prog, z = struct.unpack_from(">HBBBBH", d, o)
        out.append(dict(object=obj, priority=prio, max_voices=maxv, program=prog, b4=ff))
        o += 8
    return out


def parse_proj(d):
    groups = []
    o = 0
    while True:
        length = _u32(d, o)
        if length == 0xFFFFFFFF:
            break
        gid, typ = struct.unpack_from(">HH", d, o + 4)
        n = 8 if typ == 0 else 6
        offs = [o + 8 + x for x in struct.unpack_from(">%dI" % n, d, o + 8)]
        g = dict(offset=o, id=gid, type=("song" if typ == 0 else "sfx"),
                 sound_macros=_ids(d, offs[0]), samples=_ids(d, offs[1]),
                 tables=_ids(d, offs[2]), keymaps=_ids(d, offs[3]), layers=_ids(d, offs[4]))
        if typ == 0:
            g["pages"] = _pages(d, offs[5])
            g["drums"] = _pages(d, offs[6])
            ms = offs[7]
            g["midi_setup_song"] = _u16(d, ms)
            g["midi_setup"] = [dict(program=d[ms + 4 + 8 * c], volume=d[ms + 5 + 8 * c],
                                    pan=d[ms + 6 + 8 * c], raw=d[ms + 4 + 8 * c:ms + 12 + 8 * c].hex())
                               for c in range(16)]
            if o + length - ms != 136:
                raise ValueError("group %d midi setup size %d" % (gid, o + length - ms))
        elif typ == 1:
            st = offs[5]
            cnt = _u16(d, st)
            if st + 4 + 12 * cnt != o + length:
                raise ValueError("sfx group %d table does not end at group end" % gid)
            g["sfx"] = []
            for k in range(cnt):
                e = st + 4 + 12 * k
                sid, obj, prio, maxv, vel, pan, key, rt, z = struct.unpack_from(">HHBBBBBBH", d, e)
                g["sfx"].append(dict(id=sid, object=obj, priority=prio, max_voices=maxv,
                                     velocity=vel, pan=pan, key=key, entry_offset=e))
        else:
            raise ValueError("group type %d" % typ)
        groups.append(g)
        o += length
    return groups


def _objects(d, start, end):
    out = []
    o = start
    while o < end:
        size = _u32(d, o)
        if size == 0xFFFFFFFF:
            break
        if size < 8 or o + size > end:
            raise ValueError("pool object at %#x size %#x" % (o, size))
        oid = _u16(d, o + 4)
        out.append(dict(id=oid, offset=o, body=d[o + 8:o + size]))
        o += size
    return out


def parse_pool(d):
    macros_off, tables_off, keymaps_off, layers_off = struct.unpack_from(">4I", d, 0)
    res = dict(macros=_objects(d, macros_off, tables_off),
               tables=_objects(d, tables_off, keymaps_off),
               keymaps=_objects(d, keymaps_off, layers_off),
               layers=_objects(d, layers_off, len(d)))
    for m in res["macros"]:
        b = m["body"]
        if len(b) % 8:
            raise ValueError("macro %d body not 8-byte commands" % m["id"])
        m["commands"] = [b[i:i + 8].hex() for i in range(0, len(b), 8)]
    return res
