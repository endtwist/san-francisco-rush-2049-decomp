#!/usr/bin/env python3
"""Python reference model of MAP_LG minimap rasterizer 0x80109468 (doc 049) — used to
cross-check the C decomp and to export fixtures. Usage: minimap_model.py <deswapped full dump>"""
import struct, sys
def tdiv(a, b): q = abs(a) // abs(b); return q if (a >= 0) == (b >= 0) else -q
def half(v): return tdiv(v, 2)
def run(d, W, mirror):
    R=lambda a,n: d[(a&0x7fffff):(a&0x7fffff)+n]
    w=lambda a: struct.unpack('>I',R(a,4))[0]
    h=lambda a: struct.unpack('>h',R(a,2))[0]
    cnt=struct.unpack('>H',R(0x801407F0,2))[0]; pts=w(0x801407F4)
    minx,minz=h(0x801407D4),h(0x801407D8); maxx,maxz=h(0x801407B4),h(0x801407B8)
    dx=maxx-minx; dz=maxz-minz
    if dz < dx: s3c=W-8; s38=tdiv(dz*s3c, dx)
    else: s38=W-8; s3c=tdiv(dx*s38, dz)
    s34=half(W-s3c-8)+4; s30=half(W-s38-8)+4
    tex=bytearray(W*W//2)
    for i in range(cnt):
        px=h(pts+i*6); pz=h(pts+i*6+4)
        col=tdiv((px-minx)*s3c, dx)+s34; row=tdiv((pz-minz)*s38, dz)+s30
        for a2 in range(row-2,row+3):
            for a0 in range(col-2,col+3):
                if not (0<=a0<W and 0<=a2<W): continue
                base=half((W-a2-1)*W)
                v0=a0 if mirror else W-a0-1
                k=base+half(v0); b=tex[k]
                inner = (col-2<a0<col+2) and (row-2<a2<row+2)
                if inner:
                    tex[k] = (b&0xF0)|0x0E if v0&1 else (b&0x0F)|0xE0
                else:
                    if v0&1:
                        if (b&0xF)!=0xE: tex[k]=(b&0xF0)|0x0D
                    else:
                        if (b&0xF0)!=0xE0: tex[k]=(b&0x0F)|0xD0
    return bytes(tex)
if __name__=="__main__":
    d=open(sys.argv[1],'rb').read()
    w=lambda a: struct.unpack('>I',d[(a&0x7fffff):(a&0x7fffff)+4])[0]
    W=w(0x801161C4); mirror=d[0x140A04]
    tex=w(0x80383B58+0x18)
    mine=run(d,W,mirror); emu=d[tex&0x7fffff:(tex&0x7fffff)+W*W//2]
    diff=sum(1 for a,b in zip(mine,emu) if a!=b)
    print("W",W,"mirror",mirror,"bytes differing:",diff,"of",len(emu))
