#!/usr/bin/env python3
"""Differential fixtures for the pak-cache leaf functions, produced by running the ROM
machine code (mipsemu) out of a de-swapped RDRAM dump.
usage: gen_pak_fixtures.py <rdram_true.bin> <out.bin> [seed]
Output "PAKF": u32 n_enc, enc cases; u32 n_mark, mark cases; u32 n_next, next cases (see test_modes.c)."""
import sys, random, struct, os
sys.path.insert(0, os.path.dirname(__file__))
from mipsemu import Mem, CPU
img=open(sys.argv[1],'rb').read(); out=sys.argv[2]
rnd=random.Random(int(sys.argv[3]) if len(sys.argv)>3 else 64)
SP=0x807FF000; SRC=0x807F0000; DST=0x807F0100
H=0x807F0200; OBJ=0x807F0210; PP=0x807F0280; BUF=0x807E0000; OUTS=0x807F0300
tbl=[struct.unpack('>H',img[0x11EAEC+2*i:0x11EAEE+2*i])[0] for i in range(256)]
valid8=[c for c in tbl if 0<c<256]
base=Mem(img)
def run(fn,regs,setup):
    m=Mem(base.b); setup(m); c=CPU(m); c.r[29]=SP
    for k,v in regs.items(): c.r[k]=v&0xffffffff
    v=c.call(fn); return m,c,v
enc=[]
for k in range(400):
    if rnd.random()<0.25:   # 16-bit string: 0xFF prefix, pairs, terminated by 00 00
        L=rnd.randint(0,10); pairs=[rnd.choice(tbl) if rnd.random()<0.8 else rnd.getrandbits(16) for _ in range(L)]
        pairs=[p for p in pairs if p!=0]
        s=b'\xff'+b''.join(struct.pack('>H',p) for p in pairs)+b'\0\0'
    else:
        L=rnd.randint(0,24)
        s=bytes(rnd.choice(valid8) if rnd.random()<0.85 else rnd.randint(1,255) for _ in range(L))+b'\0'
    s=s[:63]+b'\0' if len(s)>63 else s
    src=(s+bytes(64))[:64]; n=rnd.choice([rnd.randint(0,20),16,4,rnd.randint(0,300)])
    enc.append((src,n))
# re-run deterministically with zeroed-but-patterned dst so expected output is self-contained
encb=[]
for src,n in enc:
    pat=bytes((i*37+11)&0xff for i in range(256))
    m,c,v=run(0x800A150C,{4:DST,5:SRC,6:n},lambda m:(m.write(SRC,src),m.write(DST,pat)))
    encb.append(struct.pack('>i',n)+src+m.read(DST,256))
mark=[]
for k in range(500):
    size=rnd.choice([0x900,0x810,rnd.randint(1,0x1000)]); nb=(size+255)//256
    bm=bytes(rnd.getrandbits(8) for _ in range(0x100))
    addr=BUF+rnd.randint(0,size+64)-rnd.choice([0,0,0,8]); ln=rnd.choice([1,2,4,32,rnd.randint(1,300),rnd.randint(0,size)])
    st=rnd.choice([0,1,rnd.randint(-5,5)])
    def setup(m):
        m.w32(H,OBJ); m.w32(OBJ+0x48,PP); m.w32(PP,BUF); m.w32(OBJ+0x40,size); m.write(BUF+size,bm)
    m,c,v=run(0x800A1DD4,{4:H,5:addr,6:ln,11:st},setup)
    mark.append(struct.pack('>IiIi',size,addr-BUF,ln,st)+bm+m.read(BUF+size,0x100))
nxt=[]
for k in range(500):
    size=rnd.choice([0x900,0x810,rnd.randint(32,0x1000)]); port=rnd.randint(0,3); fil=rnd.randint(0,15)
    nbytes=rnd.choice([0,1,2,9,(size+255)//256,rnd.randint(0,40)])
    mode=rnd.random()
    if mode<0.3: bm=bytes(rnd.getrandbits(8) for _ in range(48))
    elif mode<0.6: bm=bytes(rnd.choice([0,0,0,0xff,0x0f,0xf0,1,0x80]) for _ in range(48))
    else:
        bm=bytearray(48); s=rnd.randint(0,300); e=s+rnd.randint(0,40)
        for b in range(s,min(e,384)): bm[b>>3]|=1<<(b&7)
        bm=bytes(bm)
    nullbuf=rnd.random()<0.05
    slot=0x80144030+port*0x304+fil*0x28
    def setup(m):
        m.w32(H,OBJ); m.w32(OBJ+0x48,0 if nullbuf else PP); m.w32(PP,BUF); m.w32(OBJ+0x40,size)
        m.w8(OBJ+0x10,port); m.w8(OBJ+0x11,fil); m.w16(slot+0x88,nbytes); m.write(BUF+size,bm)
        m.write(OUTS,bytes([0xAA])*12)
    m,c,v=run(0x800A1C6C,{4:H,5:OUTS,9:OUTS+4,10:OUTS+8},setup)
    nxt.append(struct.pack('>IIIII',size,port,fil,nbytes,1 if nullbuf else 0)+bm+struct.pack('>i',v if v<0x80000000 else v-0x100000000)+m.read(OUTS,12))
errs=[]
for e in range(-2,20):
    m,c,v=run(0x800A1E94,{4:e},lambda m:None); errs.append(struct.pack('>ii',e,v))
data=b'PAKF'+struct.pack('>I',len(encb))+b''.join(encb)+struct.pack('>I',len(mark))+b''.join(mark)+struct.pack('>I',len(nxt))+b''.join(nxt)+struct.pack('>I',len(errs))+b''.join(errs)
open(out,'wb').write(data); print('enc',len(encb),'mark',len(mark),'next',len(nxt),'err',len(errs),'->',out,len(data),'bytes')
