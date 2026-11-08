#!/usr/bin/env python3
"""Trace the MusyX RSP task in de-swapped RDRAM dumps back to ROM samples.

For each dump: read the OSTask at 0x80155248 (data_ptr = SFD list), and for
every active voice check that (1) its ADPCM codebook pointer holds the
codebook of an sdir sample from ROM file 9 and (2) its catsrc[0] bytes are a
slice of that same sample's ROM bytes. Prints the samples playing.
usage: trace_rsp_task.py DUMP [DUMP...]   (default: the /tmp/m64ctl dumps)
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rush_rom  # noqa: E402
import musyx  # noqa: E402

TASK = 0x80155248


def main(paths):
    r = rush_rom.RushROM()
    samp = r.load_file(9)
    ents = musyx.parse_sdir(r.load_file(8))
    books = {samp[e["offset"]:e["offset"] + 0x100]: e for e in ents}
    allok = True
    for f in paths:
        d = open(f, "rb").read()
        W = lambda a: struct.unpack_from(">I", d, a & 0x7FFFFF)[0]  # noqa: E731
        H = lambda a: struct.unpack_from(">H", d, a & 0x7FFFFF)[0]  # noqa: E731
        sfd, n = W(TASK + 0x30), W(TASK + 0x34)
        act = res = sl = 0
        playing = set()
        outs = set()
        for k in range(n):
            for v in range(32):
                p = sfd + k * 0xA10 + 0x10 + v * 0x50
                if W(p + 0x44):
                    outs.add(W(p + 0x44))
                sz = H(p + 0x2C)
                if not sz:
                    continue
                act += 1
                tb, c0 = W(p + 0x40), W(p + 0x24)
                e = books.get(d[tb & 0x7FFFFF:(tb & 0x7FFFFF) + 0x100])
                if not e:
                    continue
                res += 1
                playing.add(e["id"])
                body_end = e["offset"] + 0x200 + (e["num_samples"] + 63) // 64 * 40
                if samp.find(d[c0 & 0x7FFFFF:(c0 & 0x7FFFFF) + sz], e["offset"], body_end) >= 0:
                    sl += 1
        ok = act == res == sl
        allok &= ok
        print("%s: sfd %#x x%d, %d active voices, %d codebooks resolved, %d sample slices, out bufs %s -> %s"
              % (os.path.basename(f), sfd, n, act, res, sl, sorted(hex(o) for o in outs),
                 "OK" if ok else "MISMATCH"))
        print("   samples playing:", sorted(playing))
    return 0 if allok else 1


if __name__ == "__main__":
    dumps = sys.argv[1:] or ["/tmp/m64ctl/" + n for n in (
        "rdram_race2_true.bin", "rdram_menu.bin", "rdram_T4.bin", "rdram_carselect_ds.bin")]
    sys.exit(main(dumps))
