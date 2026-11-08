#!/usr/bin/env python3
"""Regenerate gamecore/audio/fixtures/seq_snapshots.bin: the game's own MusyX
sequencer per-track state, read from RDRAM dumps of the running game
(real CPU code in mupen64plus; the RSP plugin is irrelevant to this state).

Per-track sequencer slots (found by scanning RDRAM for pointers into the
resident song file; layout observed, not decompiled):
  slot k @ 0x80044450 + k*0x28 (32 slots)
    +0x00 u32  region-local tick of the last consumed event
    +0x04 u32  read pointer into the song (sits on the next u16 delta)
    +0x08 u32  wheel-stream pointer (pitch/mod; not used here)
    +0x1C u32  chanMap[track] << 24 | ... | track index (low byte)
  The song file itself is found byte-identical in RDRAM (its address is
  stored in the fixture; current_song @0x80110240 must agree).

Fixture format (big endian):
  u32 magic 'SEQS', u32 count, then per snapshot:
  char name[16], u32 song, u32 song_base_vaddr, 32*0x28 bytes of slots.
Snapshots with identical slot bytes (or no active slot) are dropped.

usage: make_seq_fixture.py   (reads the dumps matched by DUMP_GLOBS)
"""
import array
import glob
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rush_rom  # noqa: E402

FIX = os.path.normpath(os.path.join(HERE, "../../gamecore/audio/fixtures"))
SLOTS, NSLOT, SLOTSZ = 0x80044450, 32, 0x28
# Every 8 MB dump found here; word order (raw mupen vs de-swapped) is
# auto-detected: the orientation in which a song file is resident and
# current_song (0x80110240) names that same song.
DUMP_GLOBS = ["/tmp/m64ctl/*.bin", "/tmp/m64-modes/*.bin", "/tmp/*.bin",
              "/tmp/m64-audio/emu/*.rdram"]


def orientations(p):
    d = open(p, "rb").read()
    if len(d) != 8 << 20:
        return
    yield d
    a = array.array("I", d)
    a.byteswap()
    yield a.tobytes()


def main():
    r = rush_rom.RushROM()
    songs = [r.load_file(10 + n) for n in range(12)]
    out, seen = [], set()
    paths = sorted(set(sum((glob.glob(g) for g in DUMP_GLOBS), [])))
    for p in paths:
        for d in orientations(p):
            cur = struct.unpack_from(">I", d, 0x110240)[0]
            if cur >= 12 or d.find(songs[cur][:0x200]) < 0:
                continue
            at = d.find(songs[cur])
            if at < 0:
                print("skip (song %d not byte-identical)" % cur, p)
                break
            slots = d[SLOTS & 0x7FFFFF:(SLOTS & 0x7FFFFF) + NSLOT * SLOTSZ]
            if slots in seen or not any(slots[k * SLOTSZ + 4:k * SLOTSZ + 8] != b"\0\0\0\0"
                                        for k in range(NSLOT)):
                break
            seen.add(slots)
            name = os.path.basename(p).rsplit(".", 1)[0][:15].encode()
            out.append(struct.pack(">16sII", name, cur, 0x80000000 + at) + slots)
            print("snapshot", p, "song", cur, "base %#x" % (0x80000000 + at))
            break
    blob = struct.pack(">4sI", b"SEQS", len(out)) + b"".join(out)
    with open(os.path.join(FIX, "seq_snapshots.bin"), "wb") as f:
        f.write(blob)
    print("wrote %d snapshots, %d bytes" % (len(out), len(blob)))


if __name__ == "__main__":
    main()
