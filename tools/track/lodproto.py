import struct,sys,math
fn=sys.argv[1]
R=open(fn,'rb').read(); R=b''.join(R[i:i+4][::-1] for i in range(0,len(R),4))
u32=lambda a: struct.unpack('>I',R[(a&0x7fffff):(a&0x7fffff)+4])[0]
u16=lambda a: struct.unpack('>H',R[(a&0x7fffff):(a&0x7fffff)+2])[0]
s16=lambda a: struct.unpack('>h',R[(a&0x7fffff):(a&0x7fffff)+2])[0]
f32=lambda a: struct.unpack('>f',R[(a&0x7fffff):(a&0x7fffff)+4])[0]
def dl_targets(start):
  seen=set(); out={}
  stack=[start]
  while stack:
    a=stack.pop()
    while True:
      if a in seen: break
      seen.add(a)
      w0=u32(a); w1=u32(a+4); op=w0>>24
      if op==0xDE:
        if 0x80058000<=w1<0x80080000 or 0x80060000<=w1<0x80080000:
          if (w0>>16)&0xff==1: a=w1; continue
          stack.append(w1)
        else: out[w1]=out.get(w1,0)+1
        if (w0>>16)&0xff==1: break
      if op==0xDF: break
      a+=8
      if len(seen)>200000: break
  return out
bufs=[0x80062390,0x80073D50]
sets=[dl_targets(b) for b in bufs]
cam=[f32(0x80150B70+0x24+4*k) for k in range(3)]
pred={}; info=[]
for i in range(403):
  n=0x8012E700+0x44*i
  fl=u32(n); v0=u16(n+0x14); tab=u32(0x801161F4+(v0>>10)*8)
  if tab==0: continue
  a0=tab+(v0&0x3ff)*0x58
  nl=s16(a0+0x16); s1=nl-1
  if nl<=0: continue
  obj=u32(n+8); scale=f32(n+0xC)
  rel=[f32(obj+0x24+4*k)-cam[k] for k in range(3)]
  d=math.sqrt(rel[0]**2+rel[1]**2+rel[2]**2)
  cutoff=f32(a0+s1*16+0x1C)
  culled = cutoff!=0 and cutoff*scale<d
  if fl&4:
    k=min(fl&3,nl-1)
  else:
    k=s1
    while k>0 and d < f32(a0+0xC+16*k)*scale: k-=1
  dl=u32(a0+0x20+16*k)
  levels=[u32(a0+0x20+16*j) for j in range(nl)]
  pred[i]=(culled,dl,levels,d,fl)
for bi,S in enumerate(sets):
  ok=bad=cul_ok=cul_bad=miss=0
  for i,(culled,dl,levels,d,fl) in pred.items():
    present=[l for l in levels if l in S]
    if culled:
      if present: cul_bad+=1
      else: cul_ok+=1
    else:
      if dl in S and all(l==dl or l not in S for l in levels): ok+=1
      elif present: bad+=1; 
      else: miss+=1
  print(f'buf {bi}: drawn-level match {ok}, wrong-level {bad}, predicted-visible-but-absent {miss}, culled-and-absent {cul_ok}, culled-but-present {cul_bad}; DE targets {len(S)}')
def mtx(a):
  ints=[s16(a+2*k) for k in range(16)]; fr=[u16(a+32+2*k) for k in range(16)]
  return [ints[k]+fr[k]/65536 for k in range(16)]
# sequential attribution for buffer 0
def walk_pairs(start):
  pairs=[]; cur=None; stack=[]
  a=start; steps=0
  while steps<300000:
    steps+=1
    w0=u32(a); w1=u32(a+4); op=w0>>24
    if op==0xDA: cur=w1
    if op==0xDE:
      dyn=0x80058000<=w1<0x80080000
      if dyn:
        if (w0>>16)&0xff==1: a=w1; continue
        stack.append(a+8); a=w1; continue
      pairs.append((cur,w1))
      if (w0>>16)&0xff==1:
        if not stack: break
        a=stack.pop(); continue
    if op==0xDF:
      if not stack: break
      a=stack.pop(); continue
    a+=8
  return pairs
P=walk_pairs(bufs[0])
print(len(P))
for m,t in [p for p in P if p[0]][:14]:
  M=mtx(m); print(hex(m),hex(t),[round(x,2) for x in M[12:15]], [round(x,3) for x in M[0:3]])
import collections
nodes=[]
for i in range(403):
  n=0x8012E700+0x44*i; o=u32(n+8)
  if 0x80000000<=o<0x80800000: nodes.append((i,[f32(o+0x24+4*k) for k in range(3)]))
votes=collections.Counter()
PP=[p for p in P if p[0]]
for m,t in PP:
  M=mtx(m); T=M[12:15]
  for i,pos in nodes:
    eye=tuple(round(pos[k]-T[k]/16,0) for k in range(3))
    votes[eye]+=1
print(votes.most_common(5), 'cam', cam)
def attribute(PP):
  drawn=collections.defaultdict(set)
  for m,t in PP:
    T=mtx(m)[12:15]
    for i,pos in nodes:
      if all(abs((pos[k]-cam[k])*16-T[k])<2.0 for k in range(3)): drawn[i].add(t)
  return drawn
for bi,b in enumerate(bufs):
  PP=[p for p in walk_pairs(b) if p[0]]
  drawn=attribute(PP)
  st=collections.Counter(); bad=[]
  for i,(culled,dl,levels,d,fl) in pred.items():
    got=drawn.get(i,set()) & set(levels)
    if culled: st['culled&absent' if not got else 'culled&DRAWN']+=1
    elif not got: st['visible-pred&absent']+=1
    elif got=={dl}: st['LOD match']+=1
    else: st['LOD MISMATCH']+=1; bad.append((i,d,[hex(x) for x in got],hex(dl),[hex(x) for x in levels]))
  print('buf',bi,dict(st)); [print('  ',x) for x in bad[:5]]
PP=[p for p in walk_pairs(bufs[0]) if p[0]]
drawn=attribute(PP)
cls=collections.Counter()
for i,(culled,dl,levels,d,fl) in pred.items():
  got=drawn.get(i,set()) & set(levels)
  if not culled and not got:
    cls[('bit31' if fl&0x80000000 else '-', 'vp0hid' if fl&0x100 else '-', 'f80' if fl&0x80 else '-')]+=1
  if got:
    cls[('DRAWN', 'bit31' if fl&0x80000000 else '-', 'vp0hid' if fl&0x100 else '-')]+=1
print(cls)
