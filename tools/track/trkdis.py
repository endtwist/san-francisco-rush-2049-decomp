#!/usr/bin/env python3
"""Track-area MIPS disassembler (capstone) over the race-resident RDRAM image.
Usage: trkdis.py START END   (virtual addrs). Annotates lui/addiu/lw address pairs
and jal targets with names from SFRush2049-decomp/data/rom_symbols.json.
Source image: /tmp/m64ctl/rdram_race2_true.bin (already de-swapped; verified
byte-identical to gamecode.bin @ base 0x80086A4C for 0x8009DC50)."""
import sys, json, struct
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN
IMG = "/tmp/m64ctl/rdram_race2_true.bin"
SYMS = "/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json"
def names():
    d = {}
    try:
        for s in json.load(open(SYMS)):
            if s['name'] in ('main', 'boot', 'boot_tail'):
                for f in s['functions']: d[f['vram']] = f['name']
    except Exception: pass
    return d
def main():
    a, b = int(sys.argv[1], 0), int(sys.argv[2], 0)
    data = open(IMG, 'rb').read()
    nm = names()
    md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_BIG_ENDIAN)
    hi = {}
    for i in md.disasm(data[a - 0x80000000:b - 0x80000000], a):
        note = ''
        ops = i.op_str.replace('$', '')
        parts = [p.strip() for p in ops.split(',')]
        if i.mnemonic == 'lui':
            hi[parts[0]] = int(parts[1], 0) << 16
        elif i.mnemonic in ('addiu', 'ori') and len(parts) == 3 and parts[1] in hi:
            imm = int(parts[2], 0)
            v = (hi[parts[1]] + (imm if i.mnemonic == 'addiu' else imm)) & 0xffffffff
            note = f'  ; =0x{v:08X}'
        elif len(parts) == 2 and '(' in parts[1]:
            off, base = parts[1].split('(')
            base = base.rstrip(')')
            if base in hi:
                v = (hi[base] + int(off or "0", 0)) & 0xffffffff
                note = f'  ; [0x{v:08X}]'
                if i.mnemonic in ('lwc1', 'lw') and 0x80000000 <= v < 0x80800000:
                    w = data[v - 0x80000000:v - 0x80000000 + 4]
                    note += f' (={struct.unpack(">f", w)[0]:.6g} / 0x{w.hex()})'
        if i.mnemonic in ('jal', 'j') and parts[0].startswith('0x'):
            t = int(parts[0], 16)
            note = f'  ; -> {nm.get(t, "?")}'
        print(f'{i.address:08X}: {i.mnemonic:8s} {ops}{note}')
main()
