#!/usr/bin/env python3
"""Build gamecore/input fixtures from an m64hi run (per-frame RDRAM windows, de-swapped).
Format HIFX (all big-endian): 'HIFX' u32 nseg {u32 addr,u32 len}*nseg u32 nframes
  {u32 frame, bytes[sum len]}*nframes
Usage: mk_input_fixture.py <rundir> <out.bin> [fullDump] [consts_out.bin]"""
import sys, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hi_windows import load_run, deswap
SEGS = [(0x8002EB60,0x10),(0x80111940,0x40),(0x8013FEC0,0x40),(0x801403C0,0x10),(0x80140620,0x20),
        (0x80143A00,0x10),(0x80149440,0x10),(0x80149780,0x10),(0x80149AF0,0x2A0),(0x8014A100,0x150),
        (0x8014A850,0x200),(0x80156940,0x400),(0x80152910,0x10),(0x80152B70,0x4),(0x801170F0,0x10),
        (0x801174B0,0x10),(0x80140A00,0x10),(0x8013F1D0,0x10),(0x8013F2F0,0x10),(0x80151AD0,0x10)]
CONSTS = [(0x8011FAD4,0x4C),(0x80123F94,4),(0x8002AFB4,4),(0x80124498,0x18)]
def write(path, segs, frames):
    with open(path,"wb") as o:
        o.write(b"HIFX"+struct.pack(">I",len(segs)))
        for a,l in segs: o.write(struct.pack(">II",a,l))
        o.write(struct.pack(">I",len(frames)))
        for f,get in frames:
            o.write(struct.pack(">I",f))
            for a,l in segs: o.write(get(a,l))
if __name__ == "__main__":
    fr = load_run(sys.argv[1])
    write(sys.argv[2], SEGS, [(f,fr[f].bytes) for f in sorted(fr)])
    print("frames", len(fr), "->", sys.argv[2], os.path.getsize(sys.argv[2]))
    if len(sys.argv) > 4:
        raw = open(sys.argv[3],"rb").read(); d = raw if raw[0x400:0x404]==bytes.fromhex("3c088003") else deswap(raw)
        write(sys.argv[4], CONSTS, [(0, lambda a,l: d[a&0x7FFFFF:(a&0x7FFFFF)+l])])
        print("consts ->", sys.argv[4])
