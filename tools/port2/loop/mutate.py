#!/usr/bin/env python3
"""tools/port2/loop/mutate.py — oracle teeth for wave2/loop functions, counted
on EXECUTED lines only.

Per function (the file the build uses: overrides/NAME.c, else gen/NAME.c):
  1. coverage build: that one function compiled with
     -fprofile-instr-generate -fcoverage-mapping into a one-function oracle,
     run on its cases (gamecore/wave2/loop/test/cases.txt) -> the set of C
     lines of pp_NAME the real contexts executed (xcrun llvm-cov);
  2. every mutation site (operator flips, constant nudges, signedness of
     loads, offset +4 — same operator set as tools/port/mutate.py) that lies on
     an executed line, sampled deterministically up to --per N;
  3. each mutant relinked + rerun on the same cases; KILLED iff the oracle
     no longer reports PASS (FAIL, CAND fault, or timeout).
Kill rate = killed / mutants on executed lines. A survivor marks behaviour the
captured contexts do not pin, not a wrong port.

  mutate.py [--per 10] [--cases 12] [--timeout 300] NAME...
(--cases: at most that many of the function's case lines — perturbed-state
(poke=) cases first, then capture contexts, then direct cases spread over the dumps — for both the coverage run and
every mutant, so the kill rate and the executed-line set are measured on the
same inputs.)   -> gamecore/wave2/loop/mutation.json (merged)
"""
import json, os, random, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import gen as G   # noqa: E402

ROOT = G.ROOT
OUT = G.OUT
RT = os.path.join(ROOT, 'gamecore/ported/rt')
CF = ['-O1', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
      '-I', RT, '-I', os.path.join(ROOT, 'gamecore/core'), '-I', os.path.join(ROOT, 'gamecore')]
OPS = [
    (r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '),
    (r' == ', ' != '), (r' != ', ' == '), (r' && ', ' || '), (r' \|\| ', ' && '),
    (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '),
    (r'(0x1\.[0-9a-f]+p[+-]\d+f)', r'(\1 * 1.0001f)'),
    (r' \+ (\d+)( /\*[^*]*\*/)?\)', lambda m: ' + %d%s)' % (int(m.group(1)) + 4, m.group(2) or '')),
    (r'pp_ld_s16\(', 'pp_ld_u16('), (r'pp_ld_u8\(', 'pp_ld_s8('), (r'pp_ld_s8\(', 'pp_ld_u8('),
    (r'\((\d+)\)', lambda m: '(%d)' % (int(m.group(1)) + 1)),
]


def src_of(n):
    o = os.path.join(G.OVR, n + '.c')
    return o if os.path.exists(o) else os.path.join(G.GEN, n + '.c')


def build_base(b):
    """runtime objects shared by every mutant link (built once)"""
    objs = []
    os.makedirs(b, exist_ok=True)
    for s in ('pp_registry.c', 'pp_fallback_rom.c', 'mipsi.c'):
        objs.append((os.path.join(RT, s), os.path.join(b, s[:-2] + '.o')))
    objs.append((os.path.join(OUT, 'rt/w2_oracle.c'), os.path.join(b, 'w2_oracle.o')))
    objs.append((os.path.join(OUT, 'rt/w2_hand_stub.c'), os.path.join(b, 'w2_hand_stub.o')))
    for s in ('core.c', 'os_shim.c'):
        objs.append((os.path.join(ROOT, 'gamecore/core', s), os.path.join(b, s[:-2] + '.o')))
    for s, o in objs:
        if not os.path.exists(o) or os.path.getmtime(o) < os.path.getmtime(s):
            subprocess.run(['cc', '-O2'] + CF[1:] + ['-c', s, '-o', o], check=True)
    return [o for _, o in objs]


def registry(path, n):
    open(path, 'w').write('#include "pp_rt.h"\nextern const PPPortInfo pp_info_%s;\n'
                          'const PPPortInfo *const pp_registry[] = { &pp_info_%s, 0 };\n'
                          'const int pp_registry_count = 1;\n' % (n, n))


def run_oracle(exe, cases, timeout, env):
    try:
        r = subprocess.run([exe, cases, '-a', os.path.join(ROOT, 'gamecore/wave2/loop/test/ipa_maps.txt'),
                            '-s', os.path.join(ROOT, 'gamecore/wave2/loop/test/os_stubs.txt'), '-q'],
                           capture_output=True, text=True, env=env, timeout=timeout)
        return r.stdout
    except subprocess.TimeoutExpired:
        return 'TIMEOUT'


def main():
    args = sys.argv[1:]
    per, timeout, maxcases = 10, 300, 12
    if '--per' in args:
        i = args.index('--per'); per = int(args[i + 1]); del args[i:i + 2]
    if '--cases' in args:
        i = args.index('--cases'); maxcases = int(args[i + 1]); del args[i:i + 2]
    if '--timeout' in args:
        i = args.index('--timeout'); timeout = int(args[i + 1]); del args[i:i + 2]
    B = os.path.join(G.BUILD, 'mut')
    base = build_base(os.path.join(B, 'base'))
    resf = os.path.join(OUT, 'mutation.json')
    allres = json.load(open(resf)) if os.path.exists(resf) else {}
    env = dict(os.environ, ROOT=ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'))
    for n in args:
        d = os.path.join(B, n)
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        cases = os.path.join(d, 'cases.txt')
        mine = [l for l in open(os.path.join(OUT, 'test/cases.txt')) if re.match(r'(capture|direct) %s ' % re.escape(n), l)]
        # perturbed-state cases (poke=, the ones built to reach the deep paths) first,
        # then capture contexts, then plain directs spread over the dump list
        pk = [l for l in mine if ' poke=' in l]
        if len(pk) > maxcases:
            pk = pk[::max(1, len(pk) // maxcases)][:maxcases]
        cap = pk + [l for l in mine if l.startswith('capture') and ' poke=' not in l]
        dirs = [l for l in mine if l.startswith('direct') and ' poke=' not in l]
        if len(cap) + len(dirs) > maxcases:
            take = cap[:maxcases]
            rest = maxcases - len(take)
            if rest > 0 and dirs:
                step = max(1, len(dirs) // rest)
                take += dirs[::step][:rest]
            mine = take
        open(cases, 'w').write(''.join(mine))
        registry(os.path.join(d, 'registry.c'), n)
        regobj = os.path.join(d, 'registry.o')
        subprocess.run(['cc'] + CF + ['-c', os.path.join(d, 'registry.c'), '-o', regobj], check=True)
        srcp = src_of(n)
        src = open(srcp).read()
        work = os.path.join(d, n + '.c')
        open(work, 'w').write(src)
        # 1. coverage
        cov_o, cov_exe = os.path.join(d, 'cov.o'), os.path.join(d, 'cov_oracle')
        subprocess.run(['cc'] + CF + ['-fprofile-instr-generate', '-fcoverage-mapping', '-c', work, '-o', cov_o], check=True)
        subprocess.run(['cc', '-fprofile-instr-generate', '-o', cov_exe, cov_o, regobj] + base + ['-lz', '-lm'], check=True)
        raw = os.path.join(d, 'cov.profraw')
        out = run_oracle(cov_exe, cases, timeout * 3, dict(env, LLVM_PROFILE_FILE=raw))
        if 'PASS ported oracle' not in out:
            print('%-26s base run not PASS — skipped' % n)
            allres[n] = {'error': 'base run not PASS'}
            continue
        prof = os.path.join(d, 'cov.profdata')
        subprocess.run(['xcrun', 'llvm-profdata', 'merge', '-o', prof, raw], check=True)
        show = subprocess.run(['xcrun', 'llvm-cov', 'show', cov_exe, '-instr-profile', prof, work],
                              capture_output=True, text=True).stdout
        executed = set()
        for line in show.splitlines():
            m = re.match(r'\s*(\d+)\|\s*([\d.]+[kMG]?)\|', line)
            if m and m.group(2) not in ('0',):
                executed.add(int(m.group(1)))
        i = src.find(' pp_%s(' % n, src.find('mechanically ported'))
        if i < 0:
            i = src.find('\n%s pp_%s(' % (src.split('pp_%s(' % n)[0].split('\n')[-1].strip(), n))
        j = src.find('\nPPRet pp_thunk_%s' % n)
        body_lines = set(range(src[:i].count('\n') + 1, src[:j].count('\n') + 2))
        exec_body = executed & body_lines
        sites = []
        for k, (pat, _) in enumerate(OPS):
            for m in re.finditer(pat, src[i:j]):
                ln = src[:i + m.start()].count('\n') + 1
                if ln in exec_body:
                    sites.append((k, i + m.start(), i + m.end(), ln))
        random.Random(n).shuffle(sites)
        res = {'source': os.path.relpath(srcp, ROOT), 'cases': len(mine), 'body_lines': len(body_lines),
               'executed_lines': len(exec_body), 'sites_on_executed': len(sites), 'mutants': 0, 'killed': 0, 'log': []}
        for k, a, b, ln in sites[:per]:
            pat, rep = OPS[k]
            mut = src[:a] + re.sub(pat, rep, src[a:b], count=1) + src[b:]
            mc, mo, exe = (os.path.join(d, 'mut' + x) for x in ('.c', '.o', '_oracle'))
            open(mc, 'w').write(mut)
            if subprocess.run(['cc'] + CF + ['-c', mc, '-o', mo], capture_output=True).returncode:
                continue
            subprocess.run(['cc', '-o', exe, mo, regobj] + base + ['-lz', '-lm'], check=True)
            o = run_oracle(exe, cases, timeout, env)
            killed = 'PASS ported oracle' not in o
            res['mutants'] += 1
            res['killed'] += killed
            res['log'].append('line %d: %r -> %r: %s' % (ln, src[a:b], re.sub(pat, rep, src[a:b], count=1),
                                                         'killed' if killed else ('SURVIVED')))
        allres[n] = res
        sys.stdout.flush()
        print('%-26s %d/%d executed-line mutants killed (%d/%d body lines executed)' % (
            n, res['killed'], res['mutants'], res['executed_lines'], res['body_lines']))
        json.dump(allres, open(resf, 'w'), indent=1, sort_keys=True)


if __name__ == '__main__':
    main()
