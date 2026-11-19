#!/usr/bin/env python3
"""tools/native/targeted/b2_cases.py CASES_DIR [FUNCTION ...] -- targeted cases of round 1, batch B2 (game/audio/musyx) for the
branches and boundaries the 22 sessions and the perturbation never reach.

  sndSin (0x8001E7BC)           the phases on both sides of every quarter boundary (1023/1024/1025, 2047/2048/2049,
                                3071/3072/3073, 4095/4096) and the high bits that are masked off, over a table of distinct values

Reads one recording of each function from CASES_DIR/*/<addr>.dcc for the record header and writes CASES_DIR/targeted/<addr>.dcc.
The expectations (return value, exit words) are computed here from the unconverted port's source by hand;
`diffcheck --cases CASES_DIR --ref-tree REFTREE --tree REFTREE FUNCTION` without --state runs them against the unconverted
port, which has to pass every one before the native code is checked or mutated against them.
"""
import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402


def template(cases, addr):
    for f in sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % addr))):
        r = D.read(f)
        if r:
            return r[0]
    sys.exit('b2_cases: no recording of 0x%08X under %s' % (addr, cases))


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def with_ret(c, ri):
    c['ret'] = (ri & 0xFFFFFFFF, 0, 0, 0)
    return c


def snd_sin(cases):
    t = template(cases, 0x8001E7BC)
    base = 0x2CC54                                   # physical address of the 1024-entry s16 table
    tab = [s16(((i * 40503 + 12345) & 0x7FFF) - (0x4000 if i & 1 else 0)) for i in range(1024)]
    out = []
    seq = 1000
    for phase in (0, 1, 1022, 1023, 1024, 1025, 2046, 2047, 2048, 2049, 3070, 3071, 3072, 3073, 4094, 4095, 4096, 4097, 0x8400, 0xFFFF):
        p = phase & 4095
        if p < 1024:
            idx, neg = p, False
        elif p < 2048:
            idx, neg = 1023 - (p & 1023), False
        elif p < 3072:
            idx, neg = p & 1023, True
        else:
            idx, neg = 1023 - (p & 1023), True
        v = tab[idx]
        r = s16(-v) if neg else v
        words = {}
        w = (base + 2 * idx) & ~3
        for a in (w,):
            k = (a - base) // 2
            e = ((tab[k] & 0xFFFF) << 16) | (tab[k + 1] & 0xFFFF)
            words[a] = (e, e)
        out.append(with_ret(D.case(t, [phase], words, [], seq), r))
        seq += 1
    return out


FUNCS = {'sndSin': (0x8001E7BC, snd_sin)}
import b2_uncalled_cases as U  # noqa: E402
for _addr, (_name, _cases) in U.all_cases().items():
    FUNCS[_name] = (_addr, (lambda c, _x=_cases: _x))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    cases = sys.argv[1]
    want = sys.argv[2:] or list(FUNCS)
    for name in want:
        addr, fn = FUNCS[name]
        cs = fn(cases)
        d = os.path.join(cases, 'targeted')
        os.makedirs(d, exist_ok=True)
        D.write(os.path.join(d, '%08X.dcc' % addr), cs)
        print('%-24s 0x%08X %d targeted cases' % (name, addr, len(cs)))


if __name__ == '__main__':
    main()
