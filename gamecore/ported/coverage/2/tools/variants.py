#!/usr/bin/env python3
"""variants.py — materialize PERTURBED REAL STATES for coverage group 2.

coverage/2/variants.txt, one per line:
    NAME BASEDUMP OP... [# why]
BASEDUMP uses ${ROOT}/${M64CTL}/${COV2VAR} placeholders (a real 8 MB RDRAM
capture, or another variant). OPs (addresses are KSEG0 virtual, big-endian):
    w ADDR VAL      store u32          h ADDR VAL   store u16
    b ADDR VAL      store u8           f ADDR FLT   store f32
    fill ADDR LEN BYTE                 copy DST SRC LEN
The perturbed image is written to $GC_BUILD_DIR/ported/cov2/variants/NAME.bin.
The oracle then feeds the SAME image to the ROM code (mipsi) and to the C port,
so a perturbation can only widen the inputs, never bias the verdict.
  variants.py            -> materialize all (skips up-to-date ones)
"""
import gzip, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../..'))
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gamecore-build')), 'ported')
VARDIR = os.path.join(B, 'cov2', 'variants')
M64 = os.environ.get('M64CTL', '/tmp/m64ctl')
RAM = 0x800000


def expand(p):
    return p.replace('${ROOT}', ROOT).replace('${M64CTL}', M64).replace('${COV2VAR}', VARDIR)


def load(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    if len(d) != RAM:
        raise SystemExit('not an 8 MB dump: ' + p)
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d)
        b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]
        d = bytes(b)
    return bytearray(d)


def parse():
    out = []
    f = os.path.join(COV, 'variants.txt')
    if not os.path.exists(f):
        return out
    for l in open(f):
        l = l.split('#', 1)[0].split()
        if len(l) >= 2:
            out.append((l[0], l[1], l[2:]))
    return out


def apply(d, ops):
    i = 0
    P = lambda a: int(a, 16) & 0x7FFFFF
    while i < len(ops):
        o = ops[i]
        if o == 'w': d[P(ops[i+1]):P(ops[i+1])+4] = struct.pack('>I', int(ops[i+2], 16) & 0xFFFFFFFF); i += 3
        elif o == 'h': d[P(ops[i+1]):P(ops[i+1])+2] = struct.pack('>H', int(ops[i+2], 16) & 0xFFFF); i += 3
        elif o == 'b': d[P(ops[i+1])] = int(ops[i+2], 16) & 0xFF; i += 3
        elif o == 'f': d[P(ops[i+1]):P(ops[i+1])+4] = struct.pack('>f', float(ops[i+2])); i += 3
        elif o == 'fill':
            a, n = P(ops[i+1]), int(ops[i+2], 16); d[a:a+n] = bytes([int(ops[i+3], 16)]) * n; i += 4
        elif o == 'copy':
            a, s, n = P(ops[i+1]), P(ops[i+2]), int(ops[i+3], 16); d[a:a+n] = d[s:s+n]; i += 4
        else:
            raise SystemExit('bad op %r' % o)


def materialize():
    os.makedirs(VARDIR, exist_ok=True)
    spec = parse()
    names = []
    for name, base, ops in spec:
        dst = os.path.join(VARDIR, name + '.bin')
        tag = os.path.join(VARDIR, name + '.spec')
        sig = base + ' ' + ' '.join(ops)
        bp = expand(base)
        if os.path.exists(dst) and os.path.exists(tag) and open(tag).read() == sig and \
                os.path.getmtime(dst) >= os.path.getmtime(bp):
            names.append(name); continue
        d = load(bp)
        apply(d, ops)
        open(dst, 'wb').write(bytes(d))
        open(tag, 'w').write(sig)
        names.append(name)
    return [os.path.join(VARDIR, n + '.bin') for n in names]


if __name__ == '__main__':
    v = materialize()
    print('%d variants in %s' % (len(v), VARDIR))
