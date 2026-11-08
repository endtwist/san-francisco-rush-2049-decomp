#!/usr/bin/env python3
"""Decode the Track-1 animated-object runtime records (0x48 bytes each,
heap chunk @ 0x80383DE0, linked from PTHD+0x20) from a frame sequence
recorded by /tmp/m64-objects/run_rec.sh (regions: 383de0 620, 3456d0 3f0)."""
import sys, glob, struct
sys.path.insert(0, __file__.rsplit('/',1)[0])
from rdram import deswap

CHUNK, CLEN = 0x80383DE0, 0x620
PTHD, PLEN = 0x803456D0, 0x3F0

def load_frame(path):
    b = deswap(open(path,'rb').read())
    return b[:CLEN], b[CLEN:CLEN+PLEN]

def f32(b,o): return struct.unpack('>f', b[o:o+4])[0]
def u32(b,o): return struct.unpack('>I', b[o:o+4])[0]

def records(chunk, pthd):
    out = []
    o = 0x20
    while o + 0x48 <= CLEN:
        p = u32(chunk, o)
        if not (PTHD <= p < PTHD+PLEN): break
        name = pthd[p-PTHD:p-PTHD+16].split(b'\0')[0].decode()
        out.append(dict(addr=CHUNK+o, pthd=p, name=name, t=f32(chunk,o+4),
                        w08=u32(chunk,o+8), flags=u32(chunk,o+0xC),
                        f10=f32(chunk,o+0x10), f14=f32(chunk,o+0x14),
                        pos=[f32(chunk,o+0x18+4*k) for k in range(3)],
                        mat=[f32(chunk,o+0x24+4*k) for k in range(9)]))
        o += 0x48
    return out

if __name__ == '__main__':
    files = sorted(glob.glob(sys.argv[1] + '/f_*.bin'))
    seq = [records(*load_frame(f)) for f in files]
    for i, r in enumerate(seq[0]):
        print('%08X %-10s pthd=%08X' % (r['addr'], r['name'], r['pthd']))
        for k in range(0, min(len(seq), int(sys.argv[2]) if len(sys.argv)>2 else 8)):
            q = seq[k][i]
            print('   f%-4d t=%9.4f fl=%08X f10=%8.3f f14=%8.3f pos=(%9.2f %8.2f %9.2f) m0=%.4f' % (
                k, q['t'], q['flags'], q['f10'], q['f14'], *q['pos'], q['mat'][0]))
