#!/usr/bin/env python3
"""Generate stunt_award (0x800C1B60) differential fixtures by executing the ROM's
own machine code (from a de-swapped RDRAM dump of a live stunt race) in mipsemu.
usage: gen_stunt_fixtures.py <rdram_true.bin> <out.bin> [ncases] [seed]
Case record (big-endian): u32 player, s32 type, s32 stale, u32 clock_bits,
  rec_in[0x78], det_in[0x7C], rec_out[0x78], det_out[0x7C]"""
import sys, random, struct
sys.path.insert(0, __import__('os').path.dirname(__file__))
from mipsemu import Mem, CPU, f2b
img=open(sys.argv[1],'rb').read()
out=sys.argv[2]; n=int(sys.argv[3]) if len(sys.argv)>3 else 4000; rnd=random.Random(int(sys.argv[4]) if len(sys.argv)>4 else 2049)
REC=0x80152038; DET=0x801569B8; CLOCK=0x801543CC; FN=0x800C1B60; SP=0x807FF000
assert img[FN-0x80000000:FN-0x80000000+4]==bytes.fromhex('00097100'), 'RDRAM image does not hold 0x800C1B60'
base=Mem(img)
def rand_rec():
    b=bytearray(rnd.getrandbits(8) for _ in range(0x78)) if rnd.random()<0.15 else bytearray(0x78)
    def w16(o,v): b[o:o+2]=(v&0xffff).to_bytes(2,'big')
    def w32(o,v): b[o:o+4]=(v&0xffffffff).to_bytes(4,'big')
    w16(0,rnd.choice([0,1])); w16(2,rnd.choice([0]*9+[1,rnd.randint(-5,5)]))
    w32(8,rnd.choice([0,rnd.randint(0,5000),rnd.randint(-2**31,2**31-1)]))
    w32(0xC,rnd.choice([0,rnd.randint(0,300),rnd.randint(-2**31,2**31-1)]))
    w32(0x14,rnd.choice([0,rnd.randint(0,100000)]))
    w32(0x18,rnd.choice([0,0,1,2,rnd.randint(-3,12)]))
    w32(0x1C,rnd.choice([rnd.randint(0,11),-1,rnd.randint(-2,20)]))
    if rnd.random()<0.6:   # sparse, realistic: a few trick types only
        ks=rnd.sample(range(10),rnd.choice([0,1,1,1,2,2,3,4,5,6,7,8,9,10]))
        if rnd.random()<0.3 and 9 not in ks and ks: ks.append(9)
        cnt=[rnd.randint(1,4) if i in ks else 0 for i in range(10)]
    else:
        cnt=[rnd.choice([0,0,0,1,2,rnd.randint(-3,6)]) for i in range(10)]
    for i in range(10):
        w16(0x20+2*i,cnt[i])
        w16(0x48+2*i,rnd.choice([0,rnd.randint(0,200),rnd.randint(-40000,40000)]))
    w32(0x60,f2b(rnd.choice([0.0,0.0,0.5,1.0,1.0000001,2.9,3.0,3.0000002,10.0,-1.0,rnd.uniform(-1,5)])))
    w32(0x68,rnd.choice([1,1,2,rnd.randint(0,60),rnd.randint(-2**31,2**31-1)]))
    w32(0x70,rnd.randint(0,10))
    return bytes(b)
cases=[]
for k in range(n):
    p=rnd.randint(0,3)
    t=(11 if rnd.random()<0.5 else rnd.choice(list(range(10))+[10])) if k%20 else rnd.choice([10,12,rnd.randint(13,40)])
    stale=rnd.choice([0,7,rnd.randint(-100,100)])
    clock=f2b(rnd.uniform(0,600))
    rec=rand_rec(); det=bytes(rnd.getrandbits(8) for _ in range(0x7C))
    m=Mem(base.b); c=CPU(m)
    m.write(REC+p*0x78,rec); m.write(DET+p*0x7C,det); m.w32(CLOCK,clock)
    c.r[29]=SP; m.w32(SP-0x20+0x18,stale)
    c.r[4]=t&0xffffffff; c.r[9]=p
    c.call(FN)
    cases.append(struct.pack('>IiiI',p,t,stale,clock)+rec+det+m.read(REC+p*0x78,0x78)+m.read(DET+p*0x7C,0x7C))
open(out,'wb').write(b'STNT'+struct.pack('>I',len(cases))+b''.join(cases))
print('wrote',len(cases),'cases ->',out)
