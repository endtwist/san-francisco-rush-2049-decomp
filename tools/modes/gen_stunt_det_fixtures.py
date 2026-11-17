#!/usr/bin/env python3
"""Differential fixtures for the WHEELIE (0x800C2004) and ENDO (0x800C220C) detectors,
running the ROM machine code in mipsemu (which itself is cross-checked against a live
emulator capture, references/stunt-mode-and-ghosts.md). usage: gen_stunt_det_fixtures.py <rdram_true.bin> <out.bin> [n] [seed]"""
import sys, random, struct, os
sys.path.insert(0, os.path.dirname(__file__))
from mipsemu import Mem, CPU, f2b
img=open(sys.argv[1],'rb').read(); out=sys.argv[2]
n=int(sys.argv[3]) if len(sys.argv)>3 else 1200; rnd=random.Random(int(sys.argv[4]) if len(sys.argv)>4 else 7)
REC=0x80152038; DET=0x801569B8; CLOCK=0x801543CC; CAR=0x8014A250
base=Mem(img)
V=[0.0,0.5,0.74,0.75,0.7500001,0.76,0.99,1.0,0.9999999,1.01,2.4,2.5,2.5000002,2.6,5.0,-1.0]
cases=[]
for k in range(n):
    fn=k&1; p=rnd.randint(0,3)
    gmode=rnd.choice([0,1,2,2,3,4,-1]); f728=rnd.choice([0,0,1,2,2,-1,5]); f730=rnd.choice([0,0,1,2,2,-1,5])
    car=[rnd.choice(V) if rnd.random()<0.8 else rnd.uniform(-1,4) for _ in range(4)]
    clock=rnd.uniform(1,300)
    det=bytearray(rnd.getrandbits(8) for _ in range(0x7C))
    flags=struct.unpack('>I',det[:4])[0]
    flags=(flags&~6)|(rnd.choice([0,2,4,6]))
    det[0:4]=struct.pack('>I',flags)
    exact=rnd.random()<0.15
    if exact: clock=10.0   # exact binary boundaries: elapsed 0.25 / 0.5 / 0.75 / 1.0 exactly
    for off in (0x44,0x4C):
        el=rnd.choice([0.25,0.5,0.75,1.0,0.0]) if exact else rnd.choice([0.0,0.1,0.25,0.26,0.4,0.55,1.0,rnd.uniform(0,3)])
        det[off:off+4]=struct.pack('>I',f2b(clock-el))
    rec=bytearray(0x78); rec[0x18:0x1C]=struct.pack('>i',rnd.randint(0,3)); rec[0x1C:0x20]=struct.pack('>i',rnd.choice([7,8,0,11]))
    rec[0x68:0x6C]=struct.pack('>i',1); rec[0x20+14:0x20+16]=struct.pack('>h',rnd.randint(0,2))
    m=Mem(base.b)
    m.write(REC+p*0x78,bytes(rec)); m.write(DET+p*0x7C,bytes(det)); m.w32(CLOCK,f2b(clock))
    m.w32(0x80157238,gmode); m.w32(0x8015F728,f728); m.w32(0x8015F730,f730)
    for i,v in enumerate(car): m.w32(CAR+p*0x808+0x5EC+4*i,f2b(v))
    c=CPU(m); c.r[29]=0x807FF000; c.r[17]=p
    c.call(0x800C2004 if fn==0 else 0x800C220C)
    cases.append(struct.pack('>IIiiiI',fn,p,gmode,f728,f730,f2b(clock))+b''.join(struct.pack('>I',f2b(v)) for v in car)
                 +bytes(rec)+bytes(det)+m.read(REC+p*0x78,0x78)+m.read(DET+p*0x7C,0x7C))
open(out,'wb').write(b'STDT'+struct.pack('>I',len(cases))+b''.join(cases)); print('wrote',len(cases),'->',out)
