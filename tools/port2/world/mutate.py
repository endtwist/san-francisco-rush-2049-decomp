#!/usr/bin/env python3
"""mutate.py — oracle teeth for the wave-2 world ports, on EXECUTED lines.

For each NAME (its port: game/tests/oracle_world/overrides/NAME.c, else gen/NAME.c):
  1. coverage: build a one-function oracle with the port compiled with clang
     source-based coverage, run NAME's cases, keep the body lines with count > 0;
  2. mutants: the operator set of tools/port/mutate.py (relational/arith flips,
     float-constant nudge, field-offset +4, s16/u8 load signedness) plus a few for
     hand ports (int constant +1, pp_st_ store dropped), applied one at a time
     ONLY at sites on executed lines (up to --per, deterministic shuffle);
  3. each mutant is linked into a fresh oracle and NAME's cases rerun; a mutant is
     killed iff the oracle reports any FAIL. Equivalent mutants (identical object
     code after compilation) are not counted.
Writes tools/port2/world/data/mutation.json and prints `NAME killed/mutants`.
usage: mutate.py [--per N] NAME...
"""
import hashlib, json, os, random, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen  # noqa: E402

OPS = [
    (r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '),
    (r' == ', ' != '), (r' != ', ' == '),
    (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '),
    (r'(0x1\.[0-9a-f]+p[+-]\d+f)', r'(\1 * 1.0001f)'),
    (r'(\d+\.\d+f)', r'(\1 * 1.0001f)'),
    (r' \+ (\d+)( /\*[^*]*\*/)?\)', lambda m: ' + %d%s)' % (int(m.group(1)) + 4, m.group(2) or '')),
    (r'pp_ld_s16\(', 'pp_ld_u16('), (r'pp_ld_u8\(', 'pp_ld_s8('), (r'pp_ld_s8\(', 'pp_ld_u8('),
    (r'(?<![\w.])(0x[0-9A-Fa-f]{1,4}|\d{1,4})(?![\w.])(?!u\b)', lambda m: str(int(m.group(1), 0) + 1)),
    (r'\bpp_st_(u8|u16|u32|f32)\(', r'(void)sizeof pp_st_\1('),
]
XCRUN = ['xcrun']


def port_file(n):
    o = os.path.join(gen.OUT, 'overrides', n + '.c')
    return o if os.path.exists(o) else os.path.join(gen.OUT, 'gen', n + '.c')


def body_span(src, n):
    i = src.find(' pp_%s(' % n, src.find('#include "pp_rt.h"'))
    i = src.find('{', src.find(')', i))           # definition (skip a prototype)
    while src[src.rfind('\n', 0, i) + 1:i].strip().endswith(';'):
        i = src.find('{', i + 1)
    j = src.find('\nPPRet pp_thunk_%s' % n)
    return i, j


def run_cases(exe, n, extra_env=None):
    env = dict(os.environ, ROOT=gen.ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'), **(extra_env or {}))
    r = subprocess.run([exe, os.path.join(gen.OUT, 'test', 'cases.txt'), '-f', n, '-q',
                        '-a', os.path.join(gen.OUT, 'test', 'ipa_maps.txt')], capture_output=True, text=True, env=env)
    return r.stdout


def link(objs, exe, cov=False):
    cmd = ['cc', '-o', exe] + objs + ['-lz', '-lm'] + (['-fprofile-instr-generate'] if cov else [])
    subprocess.run(cmd, check=True, capture_output=True)


def base_objs(n, c):
    gen.build_oracle('mut_' + n, [(n, gen.batch_addr(n), c)])
    bd = os.path.join(gen.BUILD, 'o_mut_' + n)
    rtobj = [os.path.join(gen.BUILD, 'rt', os.path.basename(s)[:-2] + '.o') for s in gen.RT_SRCS]
    return bd, [os.path.join(bd, 'registry.o')] + rtobj


def executed_lines(n, c, bd, rest):
    obj = os.path.join(bd, n + '.cov.o')
    subprocess.run(['cc'] + gen.CFLAGS + ['-fprofile-instr-generate', '-fcoverage-mapping', '-c', c, '-o', obj], check=True)
    exe = os.path.join(bd, 'oracle.cov')
    link([obj] + rest, exe, cov=True)
    raw = os.path.join(bd, 'cov.profraw')
    prof = os.path.join(bd, 'cov.profdata')
    if os.path.exists(raw):
        os.remove(raw)
    run_cases(exe, n, {'LLVM_PROFILE_FILE': raw})
    subprocess.run(XCRUN + ['llvm-profdata', 'merge', '-o', prof, raw], check=True)
    js = subprocess.run(XCRUN + ['llvm-cov', 'export', exe, '-instr-profile=' + prof, '-format=text', '--skip-functions',
                                 c], capture_output=True, text=True, check=True).stdout
    data = json.loads(js)['data'][0]['files']
    lines = {}
    for f in data:
        if os.path.realpath(f['filename']) != os.path.realpath(c):
            continue
        # segments: [line, col, count, hasCount, isRegionEntry, isGapRegion]
        segs = f['segments']
        for k, s in enumerate(segs):
            ln, col, cnt, has, entry, gap = s[:6]
            if not has or gap:
                continue
            end = segs[k + 1][0] if k + 1 < len(segs) else ln
            for L in range(ln, end + 1):
                lines[L] = max(lines.get(L, 0), cnt) if cnt else lines.get(L, 0)
    return {L for L, v in lines.items() if v > 0}


def mutate_one(n, per):
    c = port_file(n)
    src = open(c).read()
    bd, rest = base_objs(n, c)
    exe_lines = executed_lines(n, c, bd, rest)
    i, j = body_span(src, n)
    sites = []
    for k, (pat, _) in enumerate(OPS):
        for m in re.finditer(pat, src[i:j]):
            a, b = i + m.start(), i + m.end()
            ln = src[:a].count('\n') + 1
            if ln in exe_lines and '/*' not in src[src.rfind('\n', 0, a):a]:
                sites.append((k, a, b, ln))
    body_lines = {src[:i].count('\n') + 1 + x for x in range(src[i:j].count('\n') + 1)}
    random.Random(n).shuffle(sites)
    res = {'file': os.path.relpath(c, gen.ROOT), 'executed_lines': len(exe_lines & body_lines),
           'body_lines': len(body_lines), 'sites_on_executed': len(sites), 'mutants': 0, 'killed': 0,
           'equivalent': 0, 'log': []}
    orig_obj = os.path.join(bd, n + '.o')
    orig_hash = hashlib.sha256(subprocess.run(['otool', '-tv', orig_obj], capture_output=True).stdout.split(b'\n', 1)[-1]).hexdigest()
    for k, a, b, ln in sites:
        if res['mutants'] >= per:
            break
        pat, rep = OPS[k]
        new = re.sub(pat, rep, src[a:b], count=1)
        mut = src[:a] + new + src[b:]
        mc, mo, exe = (os.path.join(bd, 'mut' + x) for x in ('.c', '.o', '.oracle'))
        open(mc, 'w').write(mut)
        if subprocess.run(['cc'] + gen.CFLAGS + ['-c', mc, '-o', mo], capture_output=True).returncode:
            continue
        h = hashlib.sha256(subprocess.run(['otool', '-tv', mo], capture_output=True).stdout.split(b'\n', 1)[-1]).hexdigest()
        if h == orig_hash:
            res['equivalent'] += 1
            continue
        link([mo] + rest, exe)
        out = run_cases(exe, n)
        killed = 'FAIL ported oracle' in out
        res['mutants'] += 1
        res['killed'] += killed
        res['log'].append('line %d: %r -> %r: %s' % (ln, src[a:b], new, 'killed' if killed else 'SURVIVED'))
    return res


def main():
    args = sys.argv[1:]
    per = 20
    if '--per' in args:
        k = args.index('--per'); per = int(args[k + 1]); del args[k:k + 2]
    p = os.path.join(gen.DATA, 'mutation.json')
    allr = json.load(open(p)) if os.path.exists(p) else {}
    for n in args:
        r = mutate_one(n, per)
        allr[n] = r
        print('%-24s %d/%d killed (executed body lines %d/%d, %d sites on executed lines, %d equivalent)' % (
            n, r['killed'], r['mutants'], r['executed_lines'], r['body_lines'], r['sites_on_executed'], r['equivalent']))
        json.dump(allr, open(p, 'w'), indent=1, sort_keys=True)


if __name__ == '__main__':
    main()
