import sys, capstone, romimg
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
ov = sys.argv[1]; before = int(sys.argv[2]); sites = [int(x, 16) for x in sys.argv[3:]]
img = romimg.Image(overlay=None if ov == '-' else ov)
for s in sites:
    a = s - 4 * before
    code = img.read(a, 4 * (before + 2))
    print('---- %08X' % s)
    for i in md.disasm(code, a):
        print('  %08X: %s %s' % (i.address, i.mnemonic, i.op_str))
