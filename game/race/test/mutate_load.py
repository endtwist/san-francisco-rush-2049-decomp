#!/usr/bin/env python3
"""mutate_load.py CASES --funcs F1[,F2] --target NAME [--max N] [--jobs J]

Mutation check of the race-load hand ports (game/race/race_load.c, references/race-rules.md)
against oracle_load: the operators and site rules of mutate_hand.py (references/car-physics.md; lines marked
/* frame */ get no mutants), restricted to the bodies of the named C functions (and the
static helpers they own, listed with them); every mutant is compiled into a private
oracle_load and run over CASES with -f NAME -x; killed = the oracle FAILs (or crashes / times
out); a mutant with object code identical to the original is EQUIVALENT (not counted).
REVIEWED-EQUIVALENT (listed, not counted): an argument-count mutant of a pp_call (count = the
signature length -> + 1): one undefined extra word goes to an argument register / outgoing stack
slot the ROM callee (arity = its signature) never reads.
Exit 0 when >= 80 % of the counted mutants are killed. Env: GC_BUILD_DIR (scratch), DUMPS."""
import argparse, concurrent.futures as cf, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mutate_hand as mh   # noqa: E402  (operators, site rules, function ranges)

GC = mh.GC
SRC = os.path.join(GC, 'race', 'race_load.c')


def others():
    rt = GC + '/runtime/'
    return [HERE + '/oracle_load.c', rt + 'pp_registry.c', rt + 'pp_fallback_rom.c', rt + 'mipsi.c',
            GC + '/core/core.c', GC + '/core/test/rdram_mirror.c', GC + '/core/os_shim.c']


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cases'); ap.add_argument('--funcs', required=True); ap.add_argument('--target', required=True)
    ap.add_argument('--max', type=int, default=400); ap.add_argument('--jobs', type=int, default=min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4"))))
    ap.add_argument('--ipa', default=os.path.join(GC, 'ported', 'test', 'ipa_maps.txt'))
    ap.add_argument('--src', default=SRC, help='the hand-port file (default race/race_load.c; race/load_frame.c)')
    a = ap.parse_args()
    src = a.src
    other = [f for f in (os.path.join(GC, 'race', 'race_load.c'), os.path.join(GC, 'race', 'load_frame.c')) if os.path.abspath(f) != os.path.abspath(src)]
    scratch = os.path.join(os.environ.get('GC_BUILD_DIR', '/tmp/load10-build'), 'mutload')
    lines = open(src).read().split('\n')
    _, (h0, _, _) = mh.build('\n'.join(lines), src, 'orig_' + a.target, scratch)
    rs = mh.ranges(lines, a.funcs.split(','))
    ms = [m for m in mh.mutants(lines) if any(s0 <= m[0] < e0 for s0, e0 in rs)][: a.max]

    CALL = re.compile(r'pp_call_\w\(0x[0-9A-Fa-f]+u, "(\w*)", "\w+", (\d+)')

    def nargs_mutant(old, new):
        a, b = CALL.findall(old), CALL.findall(new)
        return len(a) == len(b) and any(x[0] == y[0] and int(x[1]) == len(x[0]) and int(y[1]) == len(x[0]) + 1
                                        for x, y in zip(a, b)) and CALL.sub('', old) == CALL.sub('', new)

    def one(k):
        i, nl, what = ms[k]
        if nargs_mutant(lines[i], nl):
            return k, 'reviewed-equivalent'
        t = list(lines); t[i] = nl
        o, info = mh.build('\n'.join(t), src, 'm%s_%d' % (a.target, k), scratch)
        if o is None:
            return k, 'uncompilable'
        h, exe, c = info
        if h == h0:
            return k, 'equivalent'
        r = subprocess.run(['cc', '-O2', '-o', exe, o] + mh.CFLAGS[1:] + mh.incs() + others() + other + ['-lz', '-lm'], capture_output=True)
        if r.returncode:
            return k, 'uncompilable'
        try:
            r = subprocess.run([exe, a.cases, '-x', '-f', a.target, '-i', a.ipa], capture_output=True, timeout=900)
            return k, 'killed' if r.returncode else 'survived'
        except subprocess.TimeoutExpired:
            return k, 'killed'

    res = {}
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for k, v in ex.map(one, range(len(ms))):
            res[k] = v
            if v in ('survived', 'reviewed-equivalent'):
                print('%s line %d: %s   | %s' % ('SURVIVED' if v == 'survived' else 'REVIEWED-EQ', ms[k][0] + 1, ms[k][2], lines[ms[k][0]].strip()))
    killed = sum(v == 'killed' for v in res.values())
    surv = sum(v == 'survived' for v in res.values())
    eq = sum(v == 'equivalent' for v in res.values())
    unc = sum(v == 'uncompilable' for v in res.values())
    rev = sum(v == 'reviewed-equivalent' for v in res.values())
    tot = killed + surv
    print('MUTATION %s (%s): %d/%d killed = %.1f%% (%d equivalent, %d reviewed-equivalent, %d uncompilable, not counted)' %
          (a.target, a.funcs, killed, tot, 100.0 * killed / tot if tot else 100.0, eq, rev, unc))
    return 0 if tot and killed / tot >= 0.8 else 1


if __name__ == '__main__':
    sys.exit(main())
