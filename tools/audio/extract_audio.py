#!/usr/bin/env python3
"""Extract Rush 2049 audio from the ROM into assets/audio/.

Outputs (all decoded from ROM bytes only):
  musyx/proj.bin pool.bin sdir.bin   decompressed MusyX group files 6/7/8
  musyx/songNN.bin                   decompressed MusyX songs (ROM files 10..21)
  samples/sNNN.wav                   195 samples, 16-bit mono PCM, loop in 'smpl'
  samples.json                       sdir metadata + sha1 of each PCM stream
  files.json                         ROM file table (offset/type/size) for audio files

usage: extract_audio.py [--rom ROM] [--out DIR]
"""
import argparse
import hashlib
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rush_rom  # noqa: E402
import musyx  # noqa: E402
import musyx_song  # noqa: E402
import musyx_proj  # noqa: E402

PROJ, POOL, SDIR, SAMP = 6, 7, 8, 9
SONGS = list(range(10, 22))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rom", default=rush_rom.DEFAULT_ROM)
    here = os.path.dirname(os.path.abspath(__file__))
    ap.add_argument("--out", default=os.path.normpath(os.path.join(here, "../../assets/audio")))
    a = ap.parse_args()
    write(rush_rom.RushROM(a.rom), a.out)


def write(r, out, quiet=False):
    """Writes the audio of the rush_rom.RushROM r into OUT."""
    os.makedirs(os.path.join(out, "musyx"), exist_ok=True)
    os.makedirs(os.path.join(out, "samples"), exist_ok=True)

    files = []
    for i in [PROJ, POOL, SDIR, SAMP] + SONGS:
        s, e = r.file_span(i)
        files.append(dict(file=i, rom_start=s, rom_end=e, type=r.file_types[i],
                          size=r.file_sizes[i]))
    with open(os.path.join(out, "files.json"), "w") as f:
        json.dump(files, f, indent=1)

    proj = r.load_file(PROJ)
    pool = r.load_file(POOL)
    sdir = r.load_file(SDIR)
    samp = r.load_file(SAMP)
    for name, blob in (("proj", proj), ("pool", pool), ("sdir", sdir)):
        with open(os.path.join(out, "musyx", name + ".bin"), "wb") as f:
            f.write(blob)

    groups = musyx_proj.parse_proj(proj)
    pool_p = musyx_proj.parse_pool(pool)
    for kind in ("macros", "tables", "keymaps", "layers"):
        for ob in pool_p[kind]:
            ob["body"] = ob["body"].hex()
    with open(os.path.join(out, "musyx", "proj.json"), "w") as f:
        json.dump(groups, f, indent=1)
    with open(os.path.join(out, "musyx", "pool.json"), "w") as f:
        json.dump(pool_p, f, indent=1)
    # SFX id -> sound macro -> samples the macro starts (opcode 0x10, id in
    # bits 8..23 of the first BE word: every macro has exactly one, and the
    # 201 macros start exactly the 195 sdir samples)
    starts = {}
    for m in pool_p["macros"]:
        starts[m["id"]] = [(int(c[:8], 16) >> 8) & 0xFFFF for c in m["commands"]
                           if int(c[:8], 16) & 0xFF == 0x10]
    sfx = []
    for g in groups:
        for e in g.get("sfx", []):
            sfx.append(dict(group=g["id"], sfx=e["id"], macro=e["object"],
                            key=e["key"], velocity=e["velocity"], pan=e["pan"],
                            priority=e["priority"], samples=starts.get(e["object"], [])))
    with open(os.path.join(out, "sfx.json"), "w") as f:
        json.dump(sfx, f, indent=1)

    entries = musyx.parse_sdir(sdir)
    meta = []
    for ent in entries:
        pcm = musyx.decode_sample(samp, ent)
        raw = struct.pack("<%dh" % len(pcm), *pcm)
        path = os.path.join(out, "samples", "s%03d.wav" % ent["id"])
        musyx.write_wav(path, pcm, ent["rate"], (ent["loop_start"], ent["loop_length"]))
        m = {k: v for k, v in ent.items() if k != "reserved"}
        m["rom_codebook"] = r.file_span(SAMP)[0] + ent["offset"]
        m["pcm_sha1"] = hashlib.sha1(raw).hexdigest()
        meta.append(m)
    with open(os.path.join(out, "samples.json"), "w") as f:
        json.dump(meta, f, indent=1)

    songs = []
    for i in SONGS:
        blob = r.load_file(i)
        name = "song%02d" % (i - SONGS[0])
        with open(os.path.join(out, "musyx", name + ".bin"), "wb") as f:
            f.write(blob)
        try:
            parsed = musyx_song.parse_song(blob)
            with open(os.path.join(out, "musyx", name + ".json"), "w") as f:
                json.dump(parsed, f, indent=0)
            songs.append(dict(file=i, name=name, ok=True,
                              tracks=len(parsed["tracks"]),
                              events=sum(len(t["events"]) for t in parsed["tracks"])))
        except Exception as ex:  # parse failure is recorded, never hidden
            songs.append(dict(file=i, name=name, ok=False, error=str(ex)))
    with open(os.path.join(out, "songs.json"), "w") as f:
        json.dump(songs, f, indent=1)
    if not quiet:
        print("samples: %d, songs: %d (%d parsed)" % (
            len(meta), len(songs), sum(1 for s in songs if s["ok"])))
    return sum(len([f for f in fs if f != "README.md"]) for _, _, fs in os.walk(out))


if __name__ == "__main__":
    main()
