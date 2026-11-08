#!/usr/bin/env python3
"""Minimal R4300 (32-bit subset) interpreter for differential-testing leaf game functions
against their decompiled C. Runs the ORIGINAL ROM code out of a de-swapped RDRAM image.
- integer ALU, loads/stores, branches (incl. likely), j/jal/jr/jalr, mult/div
- COP1 single precision (lwc1/swc1/mtc1/mfc1/add/sub/mul/div/c.eq/lt/le/bc1*), cvt/trunc
- external calls can be hooked (python callable) by address
Registers are kept as 32-bit values (the game code here is 32-bit only)."""
import struct
M32=0xffffffff
def s32(x): x&=M32; return x-0x100000000 if x&0x80000000 else x
def f2b(f): return struct.unpack('>I',struct.pack('>f',f))[0]
def b2f(b): return struct.unpack('>f',struct.pack('>I',b&M32))[0]
class Mem:
    def __init__(s,img): s.b=bytearray(img)
    def o(s,a):
        a&=0x1fffffff
        return a
    def r8(s,a): return s.b[s.o(a)]
    def r16(s,a): o=s.o(a); return (s.b[o]<<8)|s.b[o+1]
    def r32(s,a): o=s.o(a); return int.from_bytes(s.b[o:o+4],'big')
    def w8(s,a,v): s.b[s.o(a)]=v&0xff
    def w16(s,a,v): o=s.o(a); s.b[o:o+2]=(v&0xffff).to_bytes(2,'big')
    def w32(s,a,v): o=s.o(a); s.b[o:o+4]=(v&M32).to_bytes(4,'big')
    def read(s,a,n): o=s.o(a); return bytes(s.b[o:o+n])
    def write(s,a,d): o=s.o(a); s.b[o:o+len(d)]=d
class Unsupported(Exception): pass
class CPU:
    def __init__(s,mem):
        s.m=mem; s.r=[0]*32; s.f=[0]*32; s.fcsr=0; s.hi=s.lo=0; s.cc=False; s.hooks={}; s.steps=0; s.trace=None
    def call(s,pc,ret=0x7ffffff0,maxsteps=2000000):
        s.r[31]=ret; s.pc=pc&M32; s.npc=(pc+4)&M32
        while s.pc!=ret:
            s.step()
            s.steps+=1
            if s.steps>maxsteps: raise RuntimeError('step limit')
        return s.r[2]
    def setr(s,i,v):
        if i: s.r[i]=v&M32
    def fs(s,i): return b2f(s.f[i])
    def setf(s,i,v): s.f[i]=f2b(v)
    def branch(s,cond,tgt,likely=False):
        if cond: s.npc_after=tgt
        elif likely: s.skip=True
    def step(s):
        pc=s.pc
        if pc in s.hooks:
            s.hooks[pc](s); s.pc=s.r[31]; s.npc=(s.pc+4)&M32; return
        w=s.m.r32(pc)
        if s.trace: s.trace(pc,w)
        s.npc_after=None; s.skip=False
        s.exec(w,pc)
        if s.skip:  # likely branch not taken: annul delay slot
            s.pc=(s.npc+4)&M32; s.npc=(s.pc+4)&M32; return
        if s.npc_after is not None:
            tgt=s.npc_after
            # execute delay slot
            ds=s.npc; dw=s.m.r32(ds)
            if s.trace: s.trace(ds,dw)
            s.npc_after=None; s.exec(dw,ds)
            if s.npc_after is not None: raise Unsupported('branch in delay slot')
            s.pc=tgt; s.npc=(tgt+4)&M32
        else:
            s.pc=s.npc; s.npc=(s.npc+4)&M32
    def exec(s,w,pc):
        r=s.r; op=w>>26; rs=(w>>21)&31; rt=(w>>16)&31; rd=(w>>11)&31; sa=(w>>6)&31; fn=w&63
        imm=w&0xffff; simm=imm-0x10000 if imm&0x8000 else imm
        btgt=(pc+4+(simm<<2))&M32
        ea=(r[rs]+simm)&M32
        if op==0:
            if fn==0: s.setr(rd,r[rt]<<sa)
            elif fn==2: s.setr(rd,r[rt]>>sa)
            elif fn==3: s.setr(rd,s32(r[rt])>>sa)
            elif fn==4: s.setr(rd,r[rt]<<(r[rs]&31))
            elif fn==6: s.setr(rd,r[rt]>>(r[rs]&31))
            elif fn==7: s.setr(rd,s32(r[rt])>>(r[rs]&31))
            elif fn==8: s.npc_after=r[rs]
            elif fn==9: t=r[rs]; s.setr(rd,pc+8); s.npc_after=t
            elif fn==16: s.setr(rd,s.hi)
            elif fn==18: s.setr(rd,s.lo)
            elif fn==24: p=s32(r[rs])*s32(r[rt]); s.lo=p&M32; s.hi=(p>>32)&M32
            elif fn==25: p=r[rs]*r[rt]; s.lo=p&M32; s.hi=(p>>32)&M32
            elif fn==26:
                a,b=s32(r[rs]),s32(r[rt])
                if b: q=abs(a)//abs(b); q=-q if (a<0)!=(b<0) else q; s.lo=q&M32; s.hi=(a-q*b)&M32
            elif fn==27:
                if r[rt]: s.lo=(r[rs]//r[rt])&M32; s.hi=(r[rs]%r[rt])&M32
            elif fn in(32,33): s.setr(rd,r[rs]+r[rt])
            elif fn in(34,35): s.setr(rd,r[rs]-r[rt])
            elif fn==36: s.setr(rd,r[rs]&r[rt])
            elif fn==37: s.setr(rd,r[rs]|r[rt])
            elif fn==38: s.setr(rd,r[rs]^r[rt])
            elif fn==39: s.setr(rd,~(r[rs]|r[rt]))
            elif fn==42: s.setr(rd,1 if s32(r[rs])<s32(r[rt]) else 0)
            elif fn==43: s.setr(rd,1 if r[rs]<r[rt] else 0)
            elif fn==13: raise RuntimeError('break at %08x'%pc)
            else: raise Unsupported('special fn %d @%08x'%(fn,pc))
        elif op==1:
            v=s32(r[rs])
            if rt==0: s.branch(v<0,btgt)
            elif rt==1: s.branch(v>=0,btgt)
            elif rt==2: s.branch(v<0,btgt,True)
            elif rt==3: s.branch(v>=0,btgt,True)
            else: raise Unsupported('regimm %d'%rt)
        elif op==2: s.npc_after=(pc&0xf0000000)|((w&0x3ffffff)<<2)
        elif op==3: s.setr(31,pc+8); s.npc_after=(pc&0xf0000000)|((w&0x3ffffff)<<2)
        elif op==4: s.branch(r[rs]==r[rt],btgt)
        elif op==5: s.branch(r[rs]!=r[rt],btgt)
        elif op==6: s.branch(s32(r[rs])<=0,btgt)
        elif op==7: s.branch(s32(r[rs])>0,btgt)
        elif op==20: s.branch(r[rs]==r[rt],btgt,True)
        elif op==21: s.branch(r[rs]!=r[rt],btgt,True)
        elif op==22: s.branch(s32(r[rs])<=0,btgt,True)
        elif op==23: s.branch(s32(r[rs])>0,btgt,True)
        elif op in(8,9): s.setr(rt,r[rs]+simm)
        elif op==10: s.setr(rt,1 if s32(r[rs])<simm else 0)
        elif op==11: s.setr(rt,1 if r[rs]<(simm&M32) else 0)
        elif op==12: s.setr(rt,r[rs]&imm)
        elif op==13: s.setr(rt,r[rs]|imm)
        elif op==14: s.setr(rt,r[rs]^imm)
        elif op==15: s.setr(rt,imm<<16)
        elif op==32: v=s.m.r8(ea); s.setr(rt,v-0x100 if v&0x80 else v)
        elif op==33: v=s.m.r16(ea); s.setr(rt,v-0x10000 if v&0x8000 else v)
        elif op==35: s.setr(rt,s.m.r32(ea))
        elif op==36: s.setr(rt,s.m.r8(ea))
        elif op==37: s.setr(rt,s.m.r16(ea))
        elif op==40: s.m.w8(ea,r[rt])
        elif op==41: s.m.w16(ea,r[rt])
        elif op==43: s.m.w32(ea,r[rt])
        elif op==49: s.f[rt]=s.m.r32(ea)
        elif op==57: s.m.w32(ea,s.f[rt])
        elif op==47: pass  # cache
        elif op==17: s.cop1(w,pc,rs,rt,rd,sa,fn,btgt)
        else: raise Unsupported('op %d @%08x w=%08x'%(op,pc,w))
    def cop1(s,w,pc,fmt,ft,fs,fd,fn,btgt):
        if fmt==0: s.setr(ft,s.f[fs])            # mfc1
        elif fmt==2: s.setr(ft,s.fcsr if fs==31 else 0)  # cfc1
        elif fmt==6:
            if fs==31: s.fcsr=s.r[ft]&0x0183ffff     # ctc1
        elif fmt==4: s.f[fs]=s.r[ft]             # mtc1
        elif fmt==8:
            nd=(ft>>1)&1; tf=ft&1
            s.branch(s.cc==bool(tf),btgt,bool(nd))
        elif fmt==16:  # .s
            a=s.fs(fs); b=s.fs(ft)
            if fn==0: s.setf(fd,a+b)
            elif fn==1: s.setf(fd,a-b)
            elif fn==2: s.setf(fd,a*b)
            elif fn==3: s.setf(fd,a/b)
            elif fn==4: s.setf(fd,a**0.5)
            elif fn==5: s.setf(fd,abs(a))
            elif fn==6: s.f[fd]=s.f[fs]
            elif fn==7: s.setf(fd,-a)
            elif fn==13: s.f[fd]=int(a)&M32       # trunc.w.s (toward zero)
            elif fn==36:                                # cvt.w.s honouring FCSR.RM
                import math
                rm=s.fcsr&3
                if a!=a or a>=2147483648.0 or a<-2147483648.0:
                    s.fcsr|=0x40|0x10000; s.f[fd]=0x7fffffff
                else:
                    v={0:round(a),1:math.trunc(a),2:math.ceil(a),3:math.floor(a)}[rm]
                    if v!=a: s.fcsr|=0x04|0x1000      # inexact (flag+cause)
                    if v>2147483647 or v<-2147483648: s.fcsr|=0x40|0x10000; s.f[fd]=0x7fffffff
                    else: s.f[fd]=int(v)&M32
            elif fn==50: s.cc=(a==b)
            elif fn==60: s.cc=(a<b)
            elif fn==62: s.cc=(a<=b)
            else: raise Unsupported('cop1.s fn %d @%08x'%(fn,pc))
        elif fmt==20:  # .w
            if fn==32: s.setf(fd,float(s32(s.f[fs])))
            else: raise Unsupported('cop1.w fn %d'%fn)
        else: raise Unsupported('cop1 fmt %d @%08x'%(fmt,pc))
