#!/usr/bin/env python3
"""Regenerate gamecore/audio/fixtures/ (small ground-truth files).

Inputs (reference only, never shipped as assets):
  ROM                                     (rush_rom.DEFAULT_ROM)
  /tmp/m64ctl/rdram_menu.bin              de-swapped 8 MB RDRAM, menu
  /tmp/m64-audio/oracle                   mupen64plus-rsp-hle MusyX v1 ADPCM
                                          decode built standalone (see
                                          docs/046-audio.md, "reference decoder")
  /tmp/m64-audio/emu/capA.raw, capB.raw   AI DAC captures (tools/audio/emu)

Outputs (gamecore/audio/fixtures/):
  pool.lz proj.lz sdir.lz                 ROM bytes of files 7/6/8
  pool_rdram.bin proj_rdram.bin sdir_rdram.bin
                                          the same files as resident in RDRAM
  s260_body.bin                           ROM bytes of sample 260 (codebook+blocks)
  s260_ref.s16                            reference decoder PCM (s16 LE)
  adpcm_ref_crc.txt                       "id num_samples crc32" per sample (reference decoder)
  emu_blip_diffL.s16                      capB-capA (left), the menu-cursor SFX alone
  song_counts.txt                         "song tracks events notes" (tools/audio/musyx_song.py)
  rsp_task.bin                            race dump: OSTask (0x40 @0x80155248), SFD x2 (0x1420
                                          @0x801A9260), codebook cache (0x6000 @0x801AE2A0)
  rsp_cat0.bin                            per active voice: u32 ptr1, u16 size1, bytes at ptr1
"""
import array
import os
import struct
import subprocess
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rush_rom  # noqa: E402
import musyx  # noqa: E402
import musyx_song  # noqa: E402

FIX = os.path.normpath(os.path.join(HERE, "../../gamecore/audio/fixtures"))
RDRAM = "/tmp/m64ctl/rdram_menu.bin"
ORACLE = "/tmp/m64-audio/oracle"
CAP = "/tmp/m64-audio/emu"
# RDRAM addresses of the resident MusyX group (heap blocks + 0x20 header),
# found by matching decompressed ROM files 6/7/8 against the menu dump.
RESIDENT = {"proj": (6, 0x801A0760), "pool": (7, 0x801A2260), "sdir": (8, 0x801A5380)}


def w(name, data):
    with open(os.path.join(FIX, name), "wb") as f:
        f.write(data)


def main():
    os.makedirs(FIX, exist_ok=True)
    r = rush_rom.RushROM()
    ram = open(RDRAM, "rb").read()
    for name, (fi, addr) in RESIDENT.items():
        s, e = r.file_span(fi)
        w(name + ".lz", r.rom[s:e])
        size = r.file_sizes[fi]
        w(name + "_rdram.bin", ram[addr & 0x7FFFFF:(addr & 0x7FFFFF) + size])

    samp = r.load_file(9)
    open("/tmp/m64-audio/samp.bin", "wb").write(samp)
    ents = {e["id"]: e for e in musyx.parse_sdir(r.load_file(8))}
    lines = []
    for sid in sorted(ents):
        e = ents[sid]
        subprocess.run([ORACLE, "/tmp/m64-audio/samp.bin", str(e["offset"]),
                        str(e["num_samples"]), "/tmp/m64-audio/o.raw"], check=True)
        ref = open("/tmp/m64-audio/o.raw", "rb").read()
        lines.append("%d %d %08x" % (sid, e["num_samples"], zlib.crc32(ref) & 0xFFFFFFFF))
        if sid == 260:
            nb = (e["num_samples"] + 63) // 64
            w("s260_body.bin", samp[e["offset"]:e["offset"] + 0x100 + nb * 40])
            w("s260_ref.s16", ref)
    with open(os.path.join(FIX, "adpcm_ref_crc.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")

    a = array.array("h", open(os.path.join(CAP, "capA.raw"), "rb").read())
    b = array.array("h", open(os.path.join(CAP, "capB.raw"), "rb").read())
    n = min(len(a), len(b)) // 2 * 2
    first = next(i for i in range(n) if a[i] != b[i])
    f0 = first - first % 2
    # the burst ends at the first run of >=2000 identical frames
    end, same = f0, 0
    for i in range(f0, n, 2):
        if a[i] == b[i] and a[i + 1] == b[i + 1]:
            same += 1
            if same >= 2000:
                break
        else:
            same = 0
            end = i + 2
    diff = array.array("h", [max(-32768, min(32767, b[i] - a[i])) for i in range(f0, end, 2)])
    w("emu_blip_diffL.s16", diff.tobytes())
    print("blip burst at AI frame %d, %d frames" % (f0 // 2, len(diff)))

    lines = []
    for k in range(12):
        p = musyx_song.parse_song(r.load_file(10 + k))
        evs = [e for t in p["tracks"] for e in t["events"]]
        lines.append("%d %d %d %d" % (k, len(p["tracks"]), len(evs),
                                      sum(1 for e in evs if e["type"] == "note")))
    with open(os.path.join(FIX, "song_counts.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    race = open("/tmp/m64ctl/rdram_race2_true.bin", "rb").read()
    R = lambda a, n: race[a & 0x7FFFFF:(a & 0x7FFFFF) + n]
    w("rsp_task.bin", R(0x80155248, 0x40) + R(0x801A9260, 0x1420) + R(0x801AE2A0, 0x6000))
    cat = b""
    for k in range(2):
        for v in range(32):
            vp = 0x801A9260 + k * 0xA10 + 0x10 + v * 0x50
            ptr1, = struct.unpack(">I", R(vp + 0x24, 4))
            size1, = struct.unpack(">H", R(vp + 0x2C, 2))
            if size1:
                cat += struct.pack(">IH", ptr1, size1) + R(ptr1, size1)
    w("rsp_cat0.bin", cat)
    print("fixtures written to", FIX)


if __name__ == "__main__":
    main()
