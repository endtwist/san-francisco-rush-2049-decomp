#!/usr/bin/env python3
"""Differential fixtures for ghost_frame (0x800E5D64): ROM machine code in mipsemu over a
de-swapped RDRAM dump from a live GHOST RACE. usage: gen_ghost_fixtures.py <rdram_true.bin> <out.bin> [n] [seed]
Case: u32 car, s8 mode, s8 disable, s8 norec, pad, u32 idx, u32 cap, u32 f34bits, u32 dtbits, s32 framecount,
      u8 car730_732[3], pad, f32 car720/728/72C bits, u8 streams_in[3*16]; then outputs: s32 ret, u32 dtout,
      u8 car[0x720..0x734) (0x14 bytes), u32 idx_out, streams_out[3*16]"""
import sys, random, struct, os
sys.path.insert(0, os.path.dirname(__file__))
from mipsemu import Mem, CPU, f2b
img=open(sys.argv[1],'rb').read(); out=sys.argv[2]
n=int(sys.argv[3]) if len(sys.argv)>3 else 1200; rnd=random.Random(int(sys.argv[4]) if len(sys.argv)>4 else 49)
SLOT=0x80152698; P=0x807F1000; T9=0x807F1040; T0=0x807F10C0; GR=0x807F1100; BUF=0x807F2000; DTOUT=0x807F1300
CAR=0x8014A250
base=Mem(img)
FV=[0.0,1.0,-1.0,0.5,-0.5,0.25,0.003937,-0.003937,1/15,0.999,0.0333,0.9667,7/15]
cases=[]
for k in range(n):
    car=rnd.randint(0,7); mode=rnd.choice([-1,-1,1,1,0,2,-3]); dis=rnd.choice([0]*9+[1]); norec=rnd.choice([0]*9+[1])
    cap=rnd.choice([16,16,8,3]); idx=rnd.choice([0,1,cap-1,cap,cap+1,rnd.randint(0,cap)])
    if mode>0: idx=min(idx,cap)   # playback never runs past cap (idx stops at cap)
    f34=rnd.choice([1/60,1/60,0.02,0.05]); dt=rnd.choice([1/60,1/60,0.02])
    fc=rnd.choice([rnd.randint(-50,50),rnd.randint(-10**6,10**6),-2**31,2**31-1])
    b730=[rnd.choice([0,1,2,3,4,5,-1,6]),rnd.choice([0,0,1,-1]),rnd.choice([0,0,1,-1])]
    fl=[rnd.choice(FV) if rnd.random()<0.6 else rnd.uniform(-1,1) for _ in range(3)]
    fl[1]=abs(fl[1]) if rnd.random()<0.9 else fl[1]; fl[2]=abs(fl[2]) if rnd.random()<0.9 else fl[2]
    streams=bytes(rnd.getrandbits(8) for _ in range(48))
    m=Mem(base.b)
    m.w8(0x80114738,dis)
    for c in range(8): m.w32(SLOT+4*c,0)
    nullslot=rnd.random()<0.05
    m.w32(SLOT+4*car,0 if nullslot else P); m.w32(P,T9); m.w32(T9+0x28,T0); m.w32(T0,GR)
    m.w8(GR+5,mode&0xff); m.w32(GR+0x34,f2b(f34)); m.w32(GR+0x4C,BUF); m.w32(GR+0x50,idx); m.w32(GR+0x54,cap)
    m.w32(0x8002AFB8,f2b(dt)); m.w32(0x80143FF4,fc); m.w8(0x80152907+car*0x3B8,norec)
    cb=CAR+car*0x808; m.write(cb+0x720,bytes(0x14))
    for i in range(3): m.w8(cb+0x730+i,b730[i]&0xff)
    m.w32(cb+0x720,f2b(fl[0])); m.w32(cb+0x728,f2b(fl[1])); m.w32(cb+0x72C,f2b(fl[2]))
    for s in range(3): m.write(BUF+s*cap,streams[s*16:s*16+cap])
    m.w32(DTOUT,0xDEADBEEF)
    c=CPU(m); c.r[29]=0x807FF000; c.r[4]=car; c.r[5]=DTOUT
    v=c.call(0x800E5D64)
    v=v-(1<<32) if v&0x80000000 else v
    sout=b''.join((m.read(BUF+s*cap,cap)+bytes(16))[:16] for s in range(3))
    sin=b''.join((streams[s*16:s*16+cap]+bytes(16))[:16] for s in range(3))
    cases.append(struct.pack('>IbbbBIIIIi',car,mode,dis,norec,1 if nullslot else 0,idx,cap,f2b(f34),f2b(dt),fc)
      +bytes(b&0xff for b in b730)+b'\0'+b''.join(struct.pack('>I',f2b(x)) for x in fl)+sin
      +struct.pack('>iI',v,m.r32(DTOUT))+m.read(cb+0x720,0x14)+struct.pack('>I',m.r32(GR+0x50))+sout)
open(out,'wb').write(b'GHST'+struct.pack('>I',len(cases))+b''.join(cases)); print('wrote',len(cases),'->',out)
