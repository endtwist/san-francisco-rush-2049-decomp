#!/usr/bin/env python3
"""ipafit.py — identify IPA register-argument maps for -O3 group functions
that have none in tools/port/data/argmaps.txt (without them every real
context is a false FAIL and every direct case is INVALID/false FAIL).

Hypotheses: livein.py gives the registers the ROM function reads before
writing; every type-consistent assignment of the C parameters to those
registers (padded with the o32 registers) is a candidate map. Evidence: the
oracle on real inputs — `capture` contexts with args=MAP (CAND's parameters
read from the entry register file; REF keeps the full register file), or, for
functions no context reaches, `direct` cases with ipa=MAP (REF gets the
arguments in those registers) on harvested real argument vectors. A map is
accepted only if it passes every valid differential (>= 3) and every other
candidate map fails at least one; ties are reported as ambiguous.

  ipafit.py REACH.json ARGPOOLDIR OUT.json NAME [NAME ...]
"""
import itertools, json, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evalcases, livein
from choose import candidates
from fuzzdirect import FT, build_args, related
from survey_all import read_dump

O32I = ['a0', 'a1', 'a2', 'a3']


def maps_for(name, regs, sig):
    gpr = [r for r in regs if not (r[0] == 'f' and r[1:].isdigit())]
    fpr = [r for r in regs if r[0] == 'f' and r[1:].isdigit()]
    ni = sig.count('i'); nf = sig.count('f')
    if 'd' in sig or 'l' in sig or ni > 6 or nf > 4:
        return []
    gpool = gpr + [r for r in O32I if r not in gpr]
    fpool = fpr + [r for r in ('f12', 'f14') if r not in fpr]
    out = []
    for gi in itertools.permutations(gpool, ni):
        if len(gpr) <= ni and not set(gpr) <= set(gi):
            continue
        for fi in itertools.permutations(fpool, nf):
            if len(fpr) <= nf and not set(fpr) <= set(fi):
                continue
            g, f = iter(gi), iter(fi)
            out.append(','.join(next(f) if k == 'f' else next(g) for k in sig))
    return out[:48]


def main():
    a = sys.argv[1:]
    J = json.load(open(a[0])); dumps = J['dumps']; reach = J['reach']
    pooldir, outp, names = a[1], a[2], a[3:]
    d = read_dump(os.path.join(evalcases.ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz'))
    pool = {}
    for f in os.listdir(pooldir):
        h = f.split('.')[0]
        if h in dumps:
            for line in open(os.path.join(pooldir, f)):
                w = [int(x, 16) for x in line.split()]
                pool.setdefault(w[0], []).append((dumps[h], w[1:]))
    items, meta = [], {}
    for n in names:
        ad, sz = FT[n]['addr'], FT[n]['size']
        o = ad & 0x7FFFFF
        regs = livein.name_regs(livein.live_in(list(struct.unpack('>%dI' % (sz // 4), d[o:o + sz])), ad))
        addr, sig, ret = evalcases.sig(n)
        maps = maps_for(n, regs, sig)
        caps = [c.split(' #')[0] for c in candidates(n, reach, dumps, 10)]
        tests = []
        if caps:
            for m in maps:
                for c in caps:
                    tests.append((m, '%s args=%s # ipafit' % (c, m)))
        else:
            vecs = []
            for r in [n] + related(n):
                vecs += pool.get(FT[r]['addr'], [])[:6]
            for m in maps:
                for p, v in vecs[:14]:
                    # the vector's registers are a0..a3,f12,f14: feed them in o32 order as C args
                    args = build_args(sig, v)
                    if args:
                        tests.append((m, 'direct %s %s %s ipa=%s # ipafit' % (n, p, ' '.join(args), m)))
        meta[n] = {'livein': regs, 'sig': sig, 'maps': maps, 'mode': 'capture' if caps else 'direct'}
        items += [(n, t) for _, t in tests]
        meta[n]['tests'] = tests
    print('%d tests for %d functions' % (len(items), len(names)), flush=True)
    res = evalcases.evaluate(items)
    byc = {(r['name'], r['case']): r for r in res}
    out = {}
    for n in names:
        score = {}
        for m, t in meta[n]['tests']:
            r = byc[(n, t)]
            s = score.setdefault(m, [0, 0, 0, set()])
            s[0] += r['pass']; s[1] += r['fail']; s[2] += r['invalid']; s[3] |= set(r['lines'])
        good = [m for m, s in score.items() if s[1] == 0 and s[0] >= 3]
        verdict = 'fitted' if len(good) == 1 else ('ambiguous' if good else 'none')
        out[n] = {k: v for k, v in meta[n].items() if k != 'tests'}
        out[n].update({'verdict': verdict, 'accepted': good,
                       'score': {m: s[:3] + [len(s[3])] for m, s in score.items()}})
        print(n, meta[n]['livein'], meta[n]['sig'], verdict, good[:3])
    json.dump(out, open(outp, 'w'), indent=1)


if __name__ == '__main__':
    main()
