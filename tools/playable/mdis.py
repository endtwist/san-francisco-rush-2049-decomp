#!/usr/bin/env python3
"""dis.py ADDR [NWORDS|fn] [--dump PATH] — MIPS disassembly of game code for the
boot lane (docs/072). Reads code bytes from a de-swapped 8 MB RDRAM dump
(default: gamecore/battle/fixtures/race_t1.bin.gz; front-end overlay code needs a
menu dump, e.g. dumps/m64ctl/rdram_menu.bin after de-swap detection). Function
names: SFRush2049-decomp/data/rom_symbols.json (facts only) + the production
dispatch table (gamecore/ported, `dispatch.tsv` in $GC_BUILD_DIR/ported).
Analysis tool only; never part of the game."""
import gzip, json, os, sys
import capstone

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')   # the tree: gamecore (reference, default) | game | a path (tools/refactor/tree.sh, docs/129)
GCN = os.path.basename(os.path.normpath(GCT))


def load_dump(path):
    d = gzip.open(path).read() if path.endswith('.gz') else open(path, 'rb').read()
    # de-swap detection: boot entry 0x80000400 starts `lui t0,0x8003` (0x3C088003)
    w = d[0x400:0x404]
    if w == bytes.fromhex('3C088003')[::-1] or (int.from_bytes(w, 'little') >> 26) == 0x0F and (int.from_bytes(w, 'big') >> 26) != 0x0F:
        b = bytearray(d)
        for i in range(0, len(b) - 3, 4):
            b[i:i + 4] = b[i:i + 4][::-1]
        d = bytes(b)
    return d


def names():
    n = {}
    try:
        for s in json.load(open(os.path.join(ROOT, 'SFRush2049-decomp/data/rom_symbols.json'))):
            for f in s['functions']:
                n.setdefault(f['vram'], (f['name'], f['size']))
    except Exception:
        pass
    bd = os.environ.get('GC_BUILD_DIR', '/tmp/boot-build6')
    for p in (os.path.join(bd, 'ported/dispatch.tsv'), '/tmp/merge-build6/ported/dispatch.tsv'):
        if os.path.exists(p):
            for line in open(p):
                f = line.rstrip('\n').split('\t')
                if f[0].startswith('0x'):
                    a = int(f[0], 16)
                    sz = n.get(a, (None, 0))[1]
                    n[a] = (f[1] + '[' + f[4] + ']', sz)
            break
    return n


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    dump = os.path.join(GCT, 'battle/fixtures/race_t1.bin.gz')
    for i, a in enumerate(sys.argv):
        if a == '--dump':
            dump = sys.argv[i + 1]
            args.remove(dump)
    d = load_dump(dump)
    nm = names()
    a = int(args[0], 16)
    if len(args) > 1 and args[1] != 'fn':
        n = int(args[1], 0)
    else:
        n = nm.get(a, ('', 0x100))[1] // 4 or 64
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS64 | capstone.CS_MODE_BIG_ENDIAN)
    p = a & 0x1FFFFFFF
    code = d[p:p + 4 * n]
    for ins in md.disasm(code, a):
        extra = ''
        if ins.mnemonic in ('jal', 'j'):
            t = int(ins.op_str, 16)
            extra = '   ; ' + nm.get(t, ('?', 0))[0]
        print('%08X: %s %-8s %s%s' % (ins.address, ins.bytes.hex(), ins.mnemonic, ins.op_str, extra))
    if a in nm:
        print('; %s size 0x%X' % nm[a], file=sys.stderr)


if __name__ == '__main__':
    main()
