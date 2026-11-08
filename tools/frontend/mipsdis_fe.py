#!/usr/bin/env python3
"""ovl1/main disassembler with %hi/%lo address resolution + call annotation.
Usage: dis.py <dump.bin> <start> <end>     (dump: any RDRAM dump; auto de-swap)
       dis.py <dump.bin> fn <addr>          (one function, bounds from rom_symbols.json)"""
import sys, json, os
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rdram
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN
SYMS = '/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'
def fnmap():
    d = json.load(open(SYMS)); m = {}
    for s in d:
        if s['name'] in ('main', 'ovl1', 'boot'):
            for f in s['functions']: m[f['vram']] = (f['name'], f['size'])
    return m
NAMES = {}
def name(a):
    return NAMES.get(a, '')
def disasm(r, start, end, fm=None):
    md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_BIG_ENDIAN); md.detail = False
    code = r.slice(start, end - start)
    hi = {}
    out = []
    for ins in md.disasm(code, start):
        op = ins.op_str; note = ''
        parts = [p.strip() for p in op.split(',')]
        if ins.mnemonic == 'lui':
            hi[parts[0]] = int(parts[1], 0) << 16
        elif ins.mnemonic in ('addiu', 'daddiu', 'ori') and len(parts) == 3 and parts[1] in hi:
            imm = int(parts[2], 0)
            if ins.mnemonic == 'ori': v = hi[parts[1]] | (imm & 0xffff)
            else: v = (hi[parts[1]] + ((imm & 0xffff) ^ 0x8000) - 0x8000) & 0xffffffff
            note = f'  ; ={v:#010x}'
            if parts[0] != parts[1]: hi.pop(parts[0], None)
            else: hi[parts[0]] = v; hi.pop(parts[0])
        elif '(' in op and len(parts) == 2:
            base = parts[1][parts[1].index('(')+1:-1]; offs = parts[1][:parts[1].index('(')]
            if base in hi:
                imm = int(offs, 0) if offs else 0
                v = (hi[base] + ((imm & 0xffff) ^ 0x8000) - 0x8000) & 0xffffffff
                note = f'  ; [{v:#010x}]'
            if ins.mnemonic.startswith('l') and parts[0] in hi and ins.mnemonic not in ('lwc1','ldc1'): hi.pop(parts[0])
        elif ins.mnemonic in ('jal', 'j'):
            t = int(op, 0); n = (fm or {}).get(t, ('',))[0]
            note = f'  ; -> {t:#010x} {n} {name(t)}'
        else:
            if parts and parts[0] in hi and ins.mnemonic not in ('sw','sh','sb','beq','bne','swc1','sdc1'): hi.pop(parts[0])
        if ins.mnemonic in ('jr',) and op == 'ra': pass
        out.append(f'{ins.address:08X}: {ins.bytes.hex()}  {ins.mnemonic:8s} {op}{note}')
    return out
if __name__ == '__main__':
    r = rdram.load(sys.argv[1]); fm = fnmap()
    if sys.argv[2] == 'fn':
        a = int(sys.argv[3], 16); n, sz = fm[a]
        print('\n'.join(disasm(r, a, a + sz, fm)))
    else:
        print('\n'.join(disasm(r, int(sys.argv[2], 16), int(sys.argv[3], 16), fm)))
