#!/usr/bin/env python3
"""gen2hand.py GEN.c ADDR SIZE — first draft of a physai hand port (docs/067).

Takes the mechanically ported body of a function (gamecore/ported/gen or
gamecore/wave2/*/gen: byte-matched decomp C translated to the pp_rt mirror
accessors) and the ROM disassembly of the same function (romdis.py), and
prints a draft where every floating-point literal that the ROM loads from
.rodata is replaced by a read of that .rodata word from the RDRAM mirror
(RO_F32(addr) / RO_F64(addr)); literals the ROM builds from instruction
immediates (lui/mtc1, e.g. 3.0f = 0x40400000) stay literals, as code.
Literals matching neither are marked /*CHECK-LITERAL*/ for manual review.

The draft is then edited by hand (names, structure, comments) and must pass
oracle_physai against the ROM; this tool only removes the risk of copying a
ROM-derived constant into gamecore (docs/056 sec. 9)."""
import os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))


def rom_consts(addr, size):
    out = subprocess.run([sys.executable, os.path.join(HERE, 'romdis.py'), addr, str(size)],
                         capture_output=True, text=True, check=True).stdout
    ro, imm = [], set()
    for l in out.splitlines():
        m = re.search(r'; \[([0-9A-F]{8})\] = (\S+)( \(f64\))?', l)
        if m and m.group(2) != "'data(bss)'":
            ro.append((int(m.group(1), 16), float(m.group(2)), 'd' if m.group(3) else 'f'))
        m = re.search(r'; f32 imm (\S+)', l)
        if m:
            imm.add(float(m.group(1)))
    return ro, imm


def f32r(v):
    return struct.unpack('>f', struct.pack('>f', v))[0]


def main():
    gen, addr, size = sys.argv[1], sys.argv[2], int(sys.argv[3], 0)
    ro, imm = rom_consts(addr, size)
    src = open(gen).read()
    lit = re.compile(r'(-?)(0x[0-9a-f]\.[0-9a-f]+p[+-]\d+)(f?)')
    used = {}

    def rep(m):
        neg, body, suf = m.group(1), m.group(2), m.group(3)
        v = float.fromhex(body)
        sv = -v if neg else v
        if sv == 0.0:
            return m.group(0)
        if sv in imm or f32r(sv) in imm:
            return m.group(0)
        for want in (sv, v):
            for a, rv, k in ro:
                if rv == want or (k == 'f' and rv == f32r(want)):
                    used[a] = (rv, k)
                    acc = 'RO_F64' if k == 'd' else 'RO_F32'
                    s = '%s(0x%08Xu)' % (acc, a)
                    return s if want == sv else '(-%s)' % s
        return m.group(0) + '/*CHECK-LITERAL*/'

    out = lit.sub(rep, src)
    print(out)
    sys.stderr.write('rodata used: %s\n' % ', '.join('%08X=%r%s' % (a, v, k) for a, (v, k) in sorted(used.items())))
    sys.stderr.write('immediates: %s\n' % sorted(imm))
    unused = [(a, v) for a, v, k in ro if a not in used]
    if unused:
        sys.stderr.write('rodata loads NOT matched to a literal (check by hand): %s\n' %
                         ', '.join('%08X=%r' % x for x in unused))
    if 'CHECK-LITERAL' in out:
        sys.stderr.write('UNMATCHED LITERALS present\n')


if __name__ == '__main__':
    main()
