#!/usr/bin/env python3
"""Pack an emulator frame sequence (run_rec.sh output: f_<frame>.bin, raw
word-swapped region concatenations described by regions.txt) into the
OBJSEQ1 fixture format used by gamecore/objects/test_objects.c:

  u32 magic 'OBS1', u32 nregions, u32 nframes,
  nregions * (u32 phys, u32 len),
  nframes * (u32 frame_number, region bytes (big-endian, de-swapped)...)

Usage: [OBS_XOR=1] make_fixture.py <seq_dir> <out.bin> [first] [count]
       make_fixture.py --static <full_dump.bin> <out.bin> phys:len ...
"""
import sys, glob, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdram import deswap

def write(out, regs, frames, xor=False):
    # OBS2 = same layout, but every frame after the first is stored XORed
    # with the previous frame (compresses to almost nothing under gzip).
    if xor:
        prev = None; enc = []
        for num, data in frames:
            enc.append((num, data if prev is None else bytes(a ^ b for a, b in zip(data, prev))))
            prev = data
        frames = enc
    with open(out, 'wb') as f:
        f.write((b'OBS2' if xor else b'OBS1') + struct.pack('>II', len(regs), len(frames)))
        for s, l in regs: f.write(struct.pack('>II', s, l))
        for num, data in frames:
            f.write(struct.pack('>I', num)); f.write(data)

if sys.argv[1] == '--static':
    raw = open(sys.argv[2], 'rb').read()
    b = deswap(raw) if raw[0x400:0x404] != bytes.fromhex('3C088003') else raw
    regs = [tuple(int(x, 16) for x in a.split(':')) for a in sys.argv[4:]]
    data = b''.join(b[s:s+l] for s, l in regs)
    write(sys.argv[3], regs, [(0, data)])
    print('static regions', len(regs), 'bytes', len(data))
    sys.exit(0)

d = sys.argv[1]
regs = [tuple(int(x, 16) for x in l.split()) for l in open(d + '/regions.txt') if l.strip()]
files = sorted(glob.glob(d + '/f_*.bin'))
first = int(sys.argv[3]) if len(sys.argv) > 3 else 0
count = int(sys.argv[4]) if len(sys.argv) > 4 else len(files) - first
frames = []
for p in files[first:first+count]:
    num = int(os.path.basename(p)[2:-4])
    frames.append((num, deswap(open(p, 'rb').read())))
write(sys.argv[2], regs, frames, xor=os.environ.get('OBS_XOR') == '1')
print('frames', len(frames), 'regions', len(regs))
