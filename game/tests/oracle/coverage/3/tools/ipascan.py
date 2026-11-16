#!/usr/bin/env python3
"""ipascan.py ADDR SIZE — registers a ROM function reads before writing them (address
order, up to its first jal), i.e. its real parameter registers. Used to build args=/ipa=
maps for -O3 static callees with non-o32 conventions. Reads the race_t1 fixture."""
import gzip,sys,struct
R='zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split()
d=gzip.open('/Users/joshuagross/Source/rush-2149-rebuild/gamecore/battle/fixtures/race_t1.bin.gz').read()
def scan(a,n):
  n//=4
  wr=set([0,29,31]); first={}
  for i in range(n):
      pc=a+4*i; w=struct.unpack('>I',d[pc&0x7fffff:(pc&0x7fffff)+4])[0]
      op=w>>26; rs=(w>>21)&31; rt=(w>>16)&31; rd=(w>>11)&31; fn=w&63
      reads=[];writes=[]
      if op==0:
          if fn in (0,2,3): reads=[rt]; writes=[rd]
          elif fn in (4,6,7): reads=[rs,rt]; writes=[rd]
          elif fn==8: reads=[rs]
          elif fn==9: reads=[rs]; writes=[rd]
          elif fn in (0x10,0x12): writes=[rd]
          elif fn in (0x18,0x19,0x1a,0x1b): reads=[rs,rt]
          else: reads=[rs,rt]; writes=[rd]
      elif op in (2,3): writes=[31] if op==3 else []
      elif op in (4,5): reads=[rs,rt]
      elif op in (6,7,1): reads=[rs]
      elif op==0xF: writes=[rt]
      elif op in (8,9,0xA,0xB,0xC,0xD,0xE): reads=[rs]; writes=[rt]
      elif op in (0x20,0x21,0x23,0x24,0x25,0x22,0x26): reads=[rs]; writes=[rt]
      elif op in (0x28,0x29,0x2B,0x2A,0x2E): reads=[rs] if (rs==29 and op==0x2B and (16<=rt<=23 or rt==30)) else [rs,rt]   # callee-save spill is not a read
      elif op in (0x31,0x35,0x39,0x3D): reads=[rs]
      elif op==0x11:
          if rs==4: reads=[rt]
          elif rs==0: writes=[rt]
      elif op in (0x14,0x15): reads=[rs,rt]
      for r in reads:
          if r not in wr and r not in first: first[r]=pc
      for r in writes: wr.add(r)
      if op==3: break   # stop at first call (callee may clobber)
  return [R[k] for k,v in sorted(first.items(),key=lambda x:x[1])]

if __name__=='__main__':
    print(scan(int(sys.argv[1],16),int(sys.argv[2])))
