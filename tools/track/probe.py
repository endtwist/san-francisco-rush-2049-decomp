import struct,sys
R=open(sys.argv[1] if len(sys.argv)>1 else '/tmp/m64ctl/rdram_race2_true.bin','rb').read()
def u32(a): return struct.unpack('>I',R[a-0x80000000:a-0x80000000+4])[0]
def u16(a): return struct.unpack('>H',R[a-0x80000000:a-0x80000000+2])[0]
def s16(a): return struct.unpack('>h',R[a-0x80000000:a-0x80000000+2])[0]
def f32(a): return struct.unpack('>f',R[a-0x80000000:a-0x80000000+4])[0]
for n,a in (('gridroot',0x80124EEC),('surf',0x80152460),('polys',0x801497F8),('vidx',0x80152568),('verts',0x8015201C)):
  print(n,hex(u32(a)))
car=0x8014A250
print('gridcache',[hex(u32(car+0x3A0+4*i)) for i in range(4)])
print('lastpoly',[u16(car+0x5A0+2*i) for i in range(4)])
P=u32(0x801497F8); V=u32(0x8015201C); VI=u32(0x80152568)
def vert(i):
  a=V+8*i; w=u16(a+6)
  return ((s16(a)*32+((w>>10)&31))/32,(s16(a+2)*32+((w>>5)&31))/32,(s16(a+4)*32+(w&31))/32)
for wi in range(4):
  pi=u16(car+0x5A0+2*wi); pa=P+24*pi
  words=[u16(pa+2*k) for k in range(12)]
  print('poly',pi,' '.join(f'{x:04x}' for x in words))
  n=words[1]&0xf; off=words[11]
  b=VI+off; raw=R[b-0x80000000:b-0x80000000+12].hex()
  print('  vidx raw',raw,'mat',[round(s16(pa+4+2*k)/4096*1.0* (2**-12)*4096*4096/4096,4) for k in range(9)])
print('pos car0', [f32(car+0x22C+4*k) for k in range(3)])
for i in (0x1c74,0x206,0x1c72,0x1f8,0x1c75,0x1c70): print(hex(i), vert(i))
print('mat 0x8011418C', [f32(0x8011418C+4*k) for k in range(12)])
print('tol', f32(0x80123F70),f32(0x80123F74),f32(0x80123F78),f32(0x80123F7C),f32(0x80123BFC))
import collections
nP=0
# count polys: scan until flags weird; use surf ptr as rough end
cnt=collections.Counter()
for i in range(0, 12000):
  a=P+24*i
  if a>=u32(0x8015201C): break
  fl=u16(a); cnt[(fl&0x3000)>>12]+=1; nP=i
print('polys',nP, cnt, 'segcount', u16(u32(0x801526F0)), 'segs', hex(u32(0x80152034)))
