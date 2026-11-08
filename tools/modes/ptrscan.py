#!/usr/bin/env python3
"""Find lui/addiu(or load/store) pairs forming an address in [lo_t,hi_t). Simple same-function window scan.
usage: ptrscan.py ram codelo codehi tlo thi"""
import sys,struct,json,bisect
ram=open(sys.argv[1],'rb').read()
lo,hi,tlo,thi=[int(x,0) for x in sys.argv[2:6]]
d=json.load(open('/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'))
funcs=sorted((f['vram'],f['size'],f['name']) for s in d if s['name'] in('boot','main') for f in s['functions'])
st=[f[0] for f in funcs]
def own(a):
    i=bisect.bisect_right(st,a)-1
    return funcs[i][2] if i>=0 and a<funcs[i][0]+funcs[i][1] else '?'
def W(a): o=a-0x80000000; return struct.unpack('>I',ram[o:o+4])[0]
luis={}
for a in range(lo,hi,4):
    w=W(a); op=w>>26
    if op==15: luis[(w>>16)&31]=(w&0xffff,a)
    elif op in (9,0x20,0x21,0x23,0x24,0x25,0x28,0x29,0x2b,0x31,0x39):
        rs=(w>>21)&31
        if rs in luis and a-luis[rs][1]<0x80:
            imm=w&0xffff; imm-= 0x10000 if imm&0x8000 else 0
            t=((luis[rs][0]<<16)+imm)&0xffffffff
            if tlo<=t<thi: print(hex(a),hex(t),own(a))
