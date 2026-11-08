#!/usr/bin/env python3
"""fuzzdirect.py — `direct` oracle cases on REAL dumps for functions that no
real call context reaches, with argument vectors the ROM itself computed on
the same dump (argpool.c): the vectors seen at entry to the function's
callers, callees and same-TU siblings (a struct pointer a caller passes on, a
callee receives, or a sibling takes is the same kind of object), plus small
generic values. The ROM (REF) and the port (CAND) get the identical state and
arguments; a vector on which the ROM itself faults is INVALID (dropped).
Every candidate is evaluated alone with the coverage oracle and kept greedily
by new executed lines (FAILs always kept: they are findings).

  fuzzdirect.py REACH.json ARGPOOLDIR OUT.json --names a,b [--cands 60] [--keep 10]
"""
import json, math, os, random, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evalcases
from choose import greedy

HERE = os.path.dirname(os.path.abspath(__file__))
FT = json.load(open(os.path.join(evalcases.ROOT, 'tools/port/data/functable.json')))
BY_ADDR = {v['addr']: k for k, v in FT.items()}
CG = json.load(open(os.path.join(evalcases.ROOT, 'tools/plan/port_proto/callgraph.json')))


def opt(a, k, d):
    return a[a.index(k) + 1] if k in a else d


def fstr(bits):
    f = struct.unpack('>f', struct.pack('>I', bits))[0]
    if not math.isfinite(f) or (f != 0 and abs(f) < 1e-30):
        return None
    return 'f:%r' % f


def related(name):
    """callers, callees, same-TU siblings (nearest address first)."""
    man = evalcases.MAN
    me = FT[name]['addr']
    rel = []
    rel += [c for c in CG['callers'].get(name, []) if c in FT]
    rel += [c for c in CG['calls'].get(name, []) if c in FT]
    tu = man.get(name, {}).get('source_file')
    sib = [n for n, r in man.items() if r.get('source_file') == tu and n != name and n in FT]
    sib.sort(key=lambda n: abs(FT[n]['addr'] - me))
    rel += sib[:12]
    seen, out = set(), []
    for r in rel:
        if r not in seen:
            seen.add(r); out.append(r)
    return out


def build_args(sigs, vec):
    """map a harvested register vector (a0..a3, f12, f14) onto sig by o32 slots."""
    out, slot, nf, fp_ok = [], 0, 0, True
    for k in sigs:
        if k in 'dl':
            return None
        if k == 'f' and fp_ok and nf < 2:
            s = fstr(vec[4 + nf])
            if s is None:
                s = fstr(vec[slot]) if slot < 4 else None
            if s is None:
                return None
            out.append(s); nf += 1; slot += 1
            continue
        fp_ok = False
        w = vec[slot] if slot < 4 else 0
        if k == 'f':
            s = fstr(w)
            if s is None:
                return None
            out.append(s)
        else:
            out.append('0x%08X' % w)
        slot += 1
    return out


def generic(sigs, rnd):
    pools = []
    for base in ([0] * 4, [1] * 4, [2, 1, 0, 0], [3, 0, 1, 0]):
        v = list(base) + [0x3F800000, 0x3F000000]
        pools.append(v)
    return [build_args(sigs, v) for v in pools]


def main():
    a = sys.argv[1:]
    J = json.load(open(a[0])); dumps = J['dumps']
    pooldir, outp = a[1], a[2]
    names = opt(a, '--names', '').split(',')
    ncand, keep = int(opt(a, '--cands', 60)), int(opt(a, '--keep', 10))
    # load argpools: addr -> [(dumppath, vec)]
    pool = {}
    for f in os.listdir(pooldir):
        h = f.split('.')[0]
        if h not in dumps:
            continue
        for line in open(os.path.join(pooldir, f)):
            w = [int(x, 16) for x in line.split()]
            pool.setdefault(w[0], []).append((dumps[h], w[1:]))
    dl = sorted(set(p for lst in pool.values() for p, _ in lst))
    items = []
    for n in names:
        addr, sigs, ret = evalcases.sig(n)
        rnd = random.Random(n)
        cands = []
        for r in [n] + related(n):
            lst = pool.get(FT[r]['addr'], [])
            rnd.shuffle(lst)
            for p, v in lst[:12]:
                args = build_args(sigs, v)
                if args is not None:
                    cands.append('direct %s %s %s # args from %s' % (n, p, ' '.join(args), r))
        for p in rnd.sample(dl, min(6, len(dl))):
            for args in generic(sigs, rnd):
                if args is not None:
                    cands.append('direct %s %s %s # generic args' % (n, p, ' '.join(args)))
        seen, uniq = set(), []
        for c in cands:
            k = c.split('#')[0]
            if k not in seen:
                seen.add(k); uniq.append(c)
        # interleave sources so a capped list still mixes them
        rnd.shuffle(uniq)
        for c in uniq[:ncand]:
            items.append((n, c))
    print('%d candidate direct cases for %d functions' % (len(items), len(names)), flush=True)
    res = evalcases.evaluate(items)
    by = {}
    for r in res:
        by.setdefault(r['name'], []).append(r)
    out = {}
    for n in names:
        rs = by.get(n, [])
        ch, lines = greedy(rs, keep, 4)
        out[n] = {'cases': [r['case'] for r in ch], 'lines': sorted(lines), 'evaluated': len(rs),
                  'results': [{k: r[k] for k in ('case', 'pass', 'fail', 'invalid', 'first_fail')} | {'nlines': len(r['lines'])} for r in rs]}
    json.dump(out, open(outp, 'w'), indent=0)
    print('functions executed: %d/%d' % (sum(1 for v in out.values() if v['lines']), len(names)))


if __name__ == '__main__':
    main()
