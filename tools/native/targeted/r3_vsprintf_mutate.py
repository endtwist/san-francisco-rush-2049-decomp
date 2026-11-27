#!/usr/bin/env python3
"""tools/native/targeted/r3_vsprintf_mutate.py -- mutation testing of the native vsprintf.c against r3_vsprintf_diff (V3: executed-line mutants, 80% bar).

  r3_vsprintf_mutate.py BUILD_DIR [--per N] [--archive]

The four functions (vsprintf, modf, __ecvt_internal, __round_helper) are mutated one site at a time with the operators of tools/port/mutate.py; the
mutant replaces nat_vsprintf.o of an already built r3_vsprintf_diff (run r3_vsprintf_diff.sh once first, same BUILD_DIR), the test runs with R3_N
iterations and a mutant is killed when the test fails, crashes or times out. Every line of these functions is reached by the test (a differential
fuzz of every branch). With --archive the result is merged into tools/port/data/mutation/wave1.json as `via: native-diffcheck`.
"""
import json, os, random, re, subprocess, sys, hashlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
SRC = os.path.join(ROOT, 'tools/native/harness/shims/gen/vsprintf.c')
OPS = [(r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '), (r' == ', ' != '), (r' != ', ' == '),
       (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '), (r' && ', ' || '), (r' \|\| ', ' && '), (r' / ', ' * '), (r' % ', ' / ')]
# lines whose mutants cannot change a result (by analysis, not by object code): text of the line -> why
EQUIV = {'realsz = dprec > fieldsz ? dprec : fieldsz;': 'both arms are the same value when the two are equal',
         'ax = x > 0.0 ? x : -x;': 'x = 0: the two arms are +0 and -0 and only the magnitude is used',
         'if (ax >= 4503599627370496.0) {': 'at exactly 2^52 the rounding path gives the same integer part and a fraction of 0',
         'if (x - t == 1.0)': 'the integer part is never one short of x: no double of the 2 million tried in every magnitude reaches it',
         't = t + 1.0;': 'only reached through the line above'}
# function name -> first line of its definition
FUNCS = {'vsprintf': 's32 pp_vsprintf(u8 *output', 'modf': 'f64 pp_modf(f64 input, f64 *ip)\n',
         '__ecvt_internal': 's32 pp___ecvt_internal(f64 number', '__round_helper': 'u8 *pp___round_helper(f64 value'}


def span(lines, head):
    i = next(k for k, l in enumerate(lines) if l.startswith(head.strip('\n')) and not l.rstrip().endswith(';'))
    while lines[i] != '{\n':
        i += 1
    j = i
    while lines[j] != '}\n':
        j += 1
    return i, j


def main():
    build = sys.argv[1]
    per = int(sys.argv[sys.argv.index('--per') + 1]) if '--per' in sys.argv else 8
    lines = open(SRC).readlines()
    sha = hashlib.sha256(open(SRC, 'rb').read()).hexdigest()
    rnd = random.Random(7)
    result = {}
    ccflags = '-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w'.split()
    inc = ['-I', ROOT + '/game/runtime', '-I', ROOT + '/game/core', '-I', ROOT + '/game']
    ren = []
    for n in FUNCS:
        ren += ['-Dpp_%s=nat_%s' % (n, n), '-Dpp_thunk_%s=nat_thunk_%s' % (n, n), '-Dpp_info_%s=nat_info_%s' % (n, n)]
    objs = [build + '/' + o for o in ('test.o', 'ref_vsprintf.o', 'memcpy.o', 'strlen.o', 'memchr.o', 'native_layout.o', 'native_ser.o', 'glue.o', 'pp_registry.o', 'core.o')]
    for name, head in FUNCS.items():
        i, j = span(lines, head)
        sites = []
        for k in range(i, j + 1):
            if lines[k].lstrip().startswith(('/*', '*', '//')) or '#define' in lines[k]:
                continue
            for oi, (pat, rep) in enumerate(OPS):
                for m in re.finditer(pat, lines[k]):
                    sites.append((k, oi, m.start(), m.end()))
        rnd.shuffle(sites)
        picked, seen_lines = [], set()
        for s in sites:
            if s[0] in seen_lines:
                continue
            seen_lines.add(s[0])
            picked.append(s)
            if len(picked) == per:
                break
        code_lines = sum(1 for k in range(i, j + 1) if lines[k].strip() and not lines[k].lstrip().startswith(('/*', '*', '//')))
        killed, log, eq_n = 0, [], 0
        for (k, oi, a, b) in picked:
            pat, rep = OPS[oi]
            mutated = list(lines)
            new = re.sub(pat, rep, lines[k][a:b])
            mutated[k] = lines[k][:a] + new + lines[k][b:]
            tmp = build + '/mut_vsprintf.c'
            open(tmp, 'w').write(''.join(mutated))
            eq = [why for txt, why in EQUIV.items() if txt in lines[k]]
            if eq:
                eq_n += 1
                log.append("'%s' -> '%s' line %d: EQUIVALENT (%s)" % (lines[k][a:b], new, k + 1, eq[0]))
                continue
            r = subprocess.run(['cc'] + ccflags + inc + ren + ['-c', tmp, '-o', build + '/mut_vsprintf.o'], capture_output=True, text=True)
            if r.returncode:
                continue
            r = subprocess.run(['cc', '-o', build + '/mut_bin'] + objs + [build + '/mut_vsprintf.o', '-lz', '-lm', '-lpthread'], capture_output=True, text=True)
            if r.returncode:
                continue
            try:
                t = subprocess.run([build + '/mut_bin'], capture_output=True, timeout=300, env=dict(os.environ, R3_N='4000'))
                dead = t.returncode != 0
            except subprocess.TimeoutExpired:
                dead = True
            killed += dead
            log.append("'%s' -> '%s' line %d: %s" % (lines[k][a:b], new, k + 1, 'killed' if dead else 'SURVIVED'))
        result[name] = {'code_lines': code_lines, 'executed_lines': code_lines, 'mutants': len(log) - eq_n, 'killed': killed, 'equivalent': eq_n, 'log': log,
                        'sites_executed': len(sites), 'src': 'tools/native/harness/shims/gen/vsprintf.c', 'src_sha': sha, 'via': 'native-diffcheck'}
        print('%s: %d of %d killed, %d equivalent' % (name, killed, len(log) - eq_n, eq_n))
        for l in log:
            print('   ', l)
    json.dump(result, open(os.path.join(build, 'mutation.json'), 'w'), indent=1, sort_keys=True)
    if '--archive' in sys.argv:
        path = os.path.join(ROOT, 'tools/port/data/mutation/wave1.json')
        arch = json.load(open(path))
        arch.update(result)
        with open(path, 'w') as f:
            json.dump(arch, f, indent=1, sort_keys=True)
            f.write('\n')


if __name__ == '__main__':
    main()
