#!/usr/bin/env python3
"""Scan code region of de-swapped RDRAM for instructions with given 16-bit immediates.
usage: immscan.py ram lo hi imm [imm...]"""
import sys,struct,json,bisect
ram=open(sys.argv[1],'rb').read()
lo,hi=int(sys.argv[2],0),int(sys.argv[3],0)
imms=set(int(x,0) for x in sys.argv[4:])
d=json.load(open('/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'))
funcs=sorted((f['vram'],f['size'],f['name']) for s in d if s['name'] in('boot','main') for f in s['functions'])
st=[f[0] for f in funcs]
def own(a):
    i=bisect.bisect_right(st,a)-1
    return funcs[i][2] if i>=0 and a<funcs[i][0]+funcs[i][1] else '?'
for a in range(lo,hi,4):
    o=a-0x80000000; wd=struct.unpack('>I',ram[o:o+4])[0]
    op=wd>>26
    if op in (8,9,10,11,12,13,14,15,0x20,0x21,0x23,0x24,0x25,0x28,0x29,0x2b,0x31,0x39) and (wd&0xffff) in imms:
        print(hex(a),hex(wd),hex(op),hex(wd&0xffff),own(a))
