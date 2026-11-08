#!/usr/bin/env python3
"""mdis.py ADDR [N] — tiny MIPS decoder (loads/stores/ALU register fields)
over the race_t1 dump, enough to read IPA register parameters by eye."""
import gzip, os, sys
R = 'zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split()
OPS = {0x20: 'lb', 0x21: 'lh', 0x23: 'lw', 0x24: 'lbu', 0x25: 'lhu', 0x28: 'sb', 0x29: 'sh', 0x2B: 'sw',
       0x31: 'lwc1', 0x39: 'swc1', 0x35: 'ldc1', 0x3D: 'sdc1', 0x09: 'addiu', 0x0F: 'lui', 0x0D: 'ori',
       0x04: 'beq', 0x05: 'bne', 0x03: 'jal', 0x02: 'j', 0x0A: 'slti', 0x0B: 'sltiu', 0x0C: 'andi'}
SP = {0x21: 'addu', 0x23: 'subu', 0x25: 'or', 0x24: 'and', 0x08: 'jr', 0x09: 'jalr', 0x00: 'sll', 0x2A: 'slt',
      0x2B: 'sltu', 0x02: 'srl', 0x03: 'sra', 0x18: 'mult', 0x12: 'mflo'}
d = gzip.open(os.path.join(os.path.dirname(__file__), '../../../../gamecore/battle/fixtures/race_t1.bin.gz')).read()
a = int(sys.argv[1], 16)
for i in range(int(sys.argv[2]) if len(sys.argv) > 2 else 16):
    pc = a + 4 * i
    w = int.from_bytes(d[(pc & 0x1FFFFFFF):(pc & 0x1FFFFFFF) + 4], 'big')
    op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    imm = w & 0xFFFF
    simm = imm - 0x10000 if imm & 0x8000 else imm
    if op == 0:
        s = '%s %s, %s, %s' % (SP.get(w & 63, 'sp%02x' % (w & 63)), R[rd], R[rs], R[rt])
    elif op == 0x11:
        fmt = rs
        s = 'cop1 fmt=%d ft=f%d fs=f%d fd=f%d fn=%02x' % (fmt, rt, rd, (w >> 6) & 31, w & 63)
        if fmt == 4: s = 'mtc1 %s, f%d' % (R[rt], rd)
        if fmt == 0: s = 'mfc1 %s, f%d' % (R[rt], rd)
    elif op in (0x31, 0x39, 0x35, 0x3D):
        s = '%s f%d, %d(%s)' % (OPS[op], rt, simm, R[rs])
    elif op in (2, 3):
        s = '%s 0x%08X' % (OPS[op], 0x80000000 | ((w & 0x3FFFFFF) << 2))
    else:
        s = '%s %s, %s, %d' % (OPS.get(op, 'op%02x' % op), R[rt], R[rs], simm)
    print('%08X: %08X  %s' % (pc, w, s))
