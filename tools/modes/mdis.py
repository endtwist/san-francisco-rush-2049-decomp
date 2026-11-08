#!/usr/bin/env python3
"""Disassemble a range of a de-swapped RDRAM image with symbol + lui/addiu pointer annotation.
usage: dis.py <rdram_true.bin> <start> <end>"""
import sys, json, struct, bisect
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN
ram=open(sys.argv[1],'rb').read()
d=json.load(open('/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'))
names={}
for s in d:
    if s['name'] in ('boot','main'):
        for f in s['functions']: names[f['vram']]=f['name']
def rd(a,n): o=a-0x80000000; return ram[o:o+n]
def cstr(a):
    try:
        b=rd(a,64); z=b.index(0); s=b[:z]
        if len(s)>=2 and all(32<=c<127 for c in s): return s.decode()
    except Exception: pass
    return None
st,en=int(sys.argv[2],0),int(sys.argv[3],0)
md=Cs(CS_ARCH_MIPS, CS_MODE_MIPS64|CS_MODE_BIG_ENDIAN)
lui={}
for i in md.disasm(rd(st,en-st),st):
    note=''
    if i.address in names: print(f'\n{names[i.address]}:')
    ops=i.op_str.replace('$','')
    if i.mnemonic in('jal','j') :
        t=int(i.op_str,16); note=' -> '+names.get(t,hex(t))
    elif i.mnemonic=='lui':
        r,v=ops.split(', '); lui[r]=int(v,0)<<16
    elif i.mnemonic in('addiu','lw','sw','lh','lhu','sh','lb','lbu','sb','lwc1','swc1','ldc1','sdc1','daddiu'):
        p=ops.split(', ')
        try:
            if i.mnemonic in('addiu','daddiu'):
                rs=p[1]; imm=int(p[2],0)
            else:
                imm,rs=p[1].split('('); rs=rs[:-1]; imm=int(imm,0)
            if rs in lui:
                a=(lui[rs]+imm)&0xffffffff; note=f' ; &{a:08X}'
                s=cstr(a) if 0x80000000<=a<0x80800000 else None
                if s: note+=f' "{s}"'
        except Exception: pass
    print(f'{i.address:08X}: {i.mnemonic:8s} {ops}{note}')
