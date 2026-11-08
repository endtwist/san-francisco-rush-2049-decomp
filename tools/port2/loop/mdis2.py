#!/usr/bin/env python3
"""tools/port2/loop/mdis2.py NAME|ADDR — capstone disassembly of a game function
(words from SFRush2049-decomp/asm/us/blob/*.s, read-only), with lui+addiu/
load/store pairs folded into absolute addresses and jal targets named."""
import glob, json, os, re, sys
import capstone
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
ft = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
byaddr = {v['addr']: k for k, v in ft.items()}
arg = sys.argv[1]
name = byaddr.get(int(arg, 16), arg) if re.fullmatch(r'(0x)?[0-9A-Fa-f]{8}', arg) else arg
addr = ft[name]['addr'] if name in ft else int(name[5:], 16)
words = []
for f in sorted(glob.glob(os.path.join(ROOT, 'SFRush2049-decomp/asm/us/blob/blob_*.s'))):
    on = False
    for line in open(f):
        if line.startswith(name + ':'):
            on = True
            continue
        if on:
            m = re.match(r'\s*\.word 0x([0-9A-Fa-f]+)', line)
            if m:
                words.append(int(m.group(1), 16))
            elif line.startswith('.section') or re.match(r'^\w+:', line):
                if words:
                    break
    if words:
        break
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
code = b''.join(w.to_bytes(4, 'big') for w in words)
hi = {}
for i in md.disasm(code, addr):
    note = ''
    ops = i.op_str
    m = re.match(r'\$(\w+), (0x[0-9a-f]+|\d+)$', ops)
    if i.mnemonic == 'lui' and m:
        hi[m.group(1)] = int(m.group(2), 0) << 16
    else:
        m2 = re.match(r'[\$\w]+, (-?(?:0x[0-9a-f]+|\d+))\(\$(\w+)\)$', ops)
        m3 = re.match(r'\$\w+, \$(\w+), (-?(?:0x[0-9a-f]+|\d+))$', ops)
        if m2 and m2.group(2) in hi:
            note = '  ; &0x%08X' % ((hi[m2.group(2)] + int(m2.group(1), 0)) & 0xFFFFFFFF)
        elif m3 and i.mnemonic in ('addiu', 'ori') and m3.group(1) in hi:
            v = hi[m3.group(1)] + int(m3.group(2), 0) if i.mnemonic == 'addiu' else hi[m3.group(1)] | int(m3.group(2), 0)
            note = '  ; =0x%08X' % (v & 0xFFFFFFFF)
            if i.mnemonic == 'ori' and hi[m3.group(1)] & 0xFFFF == 0:
                try:
                    import struct
                    note += ' (f %g)' % struct.unpack('>f', (v & 0xFFFFFFFF).to_bytes(4, 'big'))[0]
                except Exception:
                    pass
    if i.mnemonic == 'lui' and m:
        v = int(m.group(2), 0) << 16
        import struct
        note = '  ; f=%g' % struct.unpack('>f', v.to_bytes(4, 'big'))[0]
    if i.mnemonic in ('jal', 'j'):
        t = int(ops, 0)
        note = '  ; %s' % byaddr.get(t, 'func_%08X' % t)
    print('%08X: %-8s %s%s' % (i.address, i.mnemonic, ops, note))
