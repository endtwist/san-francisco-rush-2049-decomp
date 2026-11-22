#!/usr/bin/env python3
"""romdis.py ADDR SIZE — disassemble ROM code from the physics code image
(fixtures/code_race2.bin.gz = de-swapped RDRAM 0x80000000..0x80140000) with
capstone, annotating every lui/lwc1/ldc1 pair that loads a constant from
.rodata (address + value) and every lui-only float immediate (mtc1 of a
lui'd register).  references/car-physics.md: tells a hand port which constants it must read
from the RDRAM mirror (rodata) and which are code immediates."""
import gzip, os, struct, sys
import capstone
HERE = os.path.dirname(os.path.abspath(__file__))
mem = gzip.open(os.path.join(HERE, '../fixtures/code_race2.bin.gz')).read()
def w32(a):
    o = a & 0x1FFFFFFF
    if o + 4 > len(mem): return None
    return struct.unpack('>I', mem[o:o+4])[0]
def f32(a):
    w = w32(a)
    return 'data(bss)' if w is None else struct.unpack('>f', struct.pack('>I', w))[0]
def f64(a):
    o = a & 0x1FFFFFFF
    return 'data(bss)' if o + 8 > len(mem) else struct.unpack('>d', mem[o:o+8])[0]
a0 = int(sys.argv[1], 16); n = int(sys.argv[2], 0)
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 | capstone.CS_MODE_BIG_ENDIAN)
lui = {}
code = mem[(a0 & 0x1FFFFFFF):(a0 & 0x1FFFFFFF) + n]
for ins in md.disasm(code, a0):
    note = ''
    ops = ins.op_str.replace('$', '').split(', ')
    if ins.mnemonic == 'lui':
        lui[ops[0]] = int(ops[1], 0) & 0xFFFF
        v = lui[ops[0]] << 16
        note = '  ; hi=%08X (as f32 %g)' % (v, struct.unpack('>f', struct.pack('>I', v))[0])
    elif ins.mnemonic in ('lwc1', 'ldc1', 'lw', 'lh', 'lhu', 'lb', 'lbu', 'sw', 'sh', 'sb', 'swc1', 'sdc1', 'addiu'):
        if ins.mnemonic == 'addiu':
            base, imm = ops[1], ops[2]
        else:
            imm, base = ops[1].split('(')[0], ops[1].split('(')[1].rstrip(')')
        if base in lui:
            iv = 0 if not imm else (int(imm, 0) if not imm.startswith('-') else -int(imm[1:], 0))
            addr = ((lui[base] << 16) + iv) & 0xFFFFFFFF
            if ins.mnemonic == 'lwc1': note = '  ; [%08X] = %r' % (addr, f32(addr))
            elif ins.mnemonic == 'ldc1': note = '  ; [%08X] = %r (f64)' % (addr, f64(addr))
            else: note = '  ; &%08X' % addr
    elif ins.mnemonic == 'mtc1' and ops[0] in lui:
        v = lui[ops[0]] << 16
        note = '  ; f32 imm %r' % struct.unpack('>f', struct.pack('>I', v))[0]
    if ins.mnemonic in ('jal',):
        note = ''
    print('%08X: %-8s %s%s' % (ins.address, ins.mnemonic, ins.op_str, note))
