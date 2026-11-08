#!/usr/bin/env python3
"""Disassemble resident game code from the race RDRAM dump (read-only).

The main segment is stored compressed in the ROM and inflated at boot, so the
code is read from /tmp/m64ctl/rdram_race2_true.bin (8 MB, ALREADY de-swapped,
big-endian; "_true" = de-swapped).  Annotates lui/addiu|lw|sw pairs with the
resolved absolute address.
usage: dis.py START [END|+LEN]
"""
import sys, struct
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN

RAM = "/tmp/m64ctl/rdram_race2_true.bin"
_cache = []


def ram():
    if not _cache:
        _cache.append(open(RAM, 'rb').read())
    return _cache[0]


def words(start, end, data=None):
    data = data or ram()
    o = start & 0x1FFFFFFF
    return data[o:o + (end - start)]


def dis(start, end, out=sys.stdout):
    md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 + CS_MODE_BIG_ENDIAN)
    code = words(start, end)
    hi = {}
    for ins in md.disasm(code, start):
        note = ''
        ops = ins.op_str.replace('$', '').split(', ')
        if ins.mnemonic == 'lui':
            hi[ops[0]] = int(ops[1], 0) << 16
        elif ins.mnemonic in ('addiu', 'ori') and len(ops) == 3 and ops[1] in hi:
            v = int(ops[2], 0)
            a = (hi[ops[1]] + v) & 0xFFFFFFFF
            note = '  ; =0x%08X' % a
        elif '(' in ins.op_str and ins.mnemonic[0] in 'lsl' and ins.mnemonic not in ('sll', 'srl', 'sra', 'sllv', 'srlv', 'slt', 'slti', 'sltu', 'sltiu'):
            try:
                offs, base = ops[-1].split('(')
                base = base.rstrip(')')
                if base in hi:
                    v = int(offs, 0)
                    a = (hi[base] + v) & 0xFFFFFFFF
                    note = '  ; [0x%08X]' % a
            except ValueError:
                pass
        if ins.mnemonic in ('jal', 'j') :
            pass
        w = struct.unpack('>I', ins.bytes)[0]
        print('0x%08X: %08x  %-8s %s%s' % (ins.address, w, ins.mnemonic, ins.op_str, note), file=out)


if __name__ == '__main__':
    s = int(sys.argv[1], 16)
    e = sys.argv[2] if len(sys.argv) > 2 else '+0x100'
    e = s + int(e[1:], 16) if e.startswith('+') else int(e, 16)
    dis(s, e)
