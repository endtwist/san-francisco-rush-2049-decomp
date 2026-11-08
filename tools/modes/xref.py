#!/usr/bin/env python3
"""Find callers (jal) of given target addresses in a de-swapped RDRAM image.
usage: xref.py <rdram_true.bin> <target> [target...]"""
import sys, struct, json
ram=open(sys.argv[1],'rb').read()
syms={}
d=json.load(open('/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'))
funcs=[]
for s in d:
    if s['name'] in ('boot','main'):
        for f in s['functions']: funcs.append((f['vram'],f['size'],f['name']))
funcs.sort()
import bisect
starts=[f[0] for f in funcs]
def owner(a):
    i=bisect.bisect_right(starts,a)-1
    if i>=0 and a<funcs[i][0]+funcs[i][1]: return funcs[i][2]
    return '?'
targets=[int(t,0) for t in sys.argv[2:]]
lo,hi=0x80000400,0x8010FD80
for a in range(lo,hi,4):
    w=struct.unpack('>I',ram[a-0x80000000:a-0x80000000+4])[0]
    if w>>26==3:
        t=0x80000000|((w&0x3ffffff)<<2)
        if t in targets: print(hex(t),'<-',hex(a),owner(a))
