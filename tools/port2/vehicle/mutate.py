#!/usr/bin/env python3
"""tools/port2/vehicle/mutate.py — teeth of the wave-2 vehicle oracle, on the
lines the oracle inputs actually execute.

Per function NAME (default: every PASSing function of the final build):
  1. coverage: rebuild NAME's host C with clang source-based coverage, link the
     oracle, run NAME's cases (gamecore/wave2/vehicle/test/cases.txt), and take
     the lines of pp_NAME (and its static helpers) with execution count > 0;
  2. mutants: small source mutations (comparison/arithmetic/logic operator
     swaps, constant +-1 / float scale, load signedness/width swaps, dropped
     stores) at sites on EXECUTED lines only, up to --per N (default 12),
     deterministic sample; each mutant relinks the oracle and re-runs NAME's
     cases; KILLED iff the oracle verdict is not PASS.
  executed-line kill rate = killed / mutants (all on executed lines).
Writes $GC_BUILD_DIR/wave2-vehicle/mutation.json (merged per function) and
prints one line per function. Build the final oracle first (test.sh).
  mutate.py [--per N] [-j N] [NAME ...]
"""
import concurrent.futures, json, os, random, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
W2 = os.path.join(ROOT, 'gamecore/wave2/vehicle')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gamecore-build'))
B = os.path.join(GCB, 'wave2-vehicle')
FIN = os.path.join(B, 'final')
CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I', os.path.join(ROOT, 'gamecore/ported/rt'), '-I', os.path.join(ROOT, 'gamecore/core'),
          '-I', os.path.join(ROOT, 'gamecore')]
COV = ['-fprofile-instr-generate', '-fcoverage-mapping']
PROFDATA = subprocess.run(['xcrun', '--find', 'llvm-profdata'], capture_output=True, text=True).stdout.strip()
LLVMCOV = subprocess.run(['xcrun', '--find', 'llvm-cov'], capture_output=True, text=True).stdout.strip()

OPS = [
    (r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '),
    (r' == ', ' != '), (r' != ', ' == '),
    (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '), (r' / ', ' * '),
    (r' & ', ' | '), (r' \| ', ' & '), (r' \^ ', ' & '), (r' << ', ' >> '), (r' >> ', ' << '),
    (r' && ', ' || '), (r' \|\| ', ' && '),
    (r'(?<![\w.])(\d+)(?![\w.x])', lambda m: str(int(m.group(1)) + 1)),
    (r'(0x1\.[0-9a-f]+p[+-]\d+f?)', r'(\1 * 1.0001f)'),
    (r'(\d+\.\d+(?:e[+-]?\d+)?f)', r'(\1 * 1.0001f)'),
    (r'pp_ld_s16\(', 'pp_ld_u16('), (r'pp_ld_u16\(', 'pp_ld_s16('),
    (r'pp_ld_u8\(', 'pp_ld_s8('), (r'pp_ld_s8\(', 'pp_ld_u8('),
    (r'pp_st_(u32|s32|f32|u16|s16|u8|s8)\(', r'(void)sizeof pp_st_\1('),
]


def impl_file(name):
    o = os.path.join(W2, 'overrides', name + '.c')
    return o if os.path.exists(o) else os.path.join(W2, 'gen', name + '.c')


def objs():
    srcs = subprocess.run(['make', '-s', '-C', W2, 'BUILD=' + FIN, 'list'], capture_output=True, text=True).stdout.split()
    port = {s: os.path.join(FIN, 'obj', s[:-2] + '.o') for s in srcs}
    rt = sorted(os.path.join(FIN, 'rt', f) for f in os.listdir(os.path.join(FIN, 'rt')) if f.endswith('.o') and f != 'oracle.o')
    return port, rt


def run_oracle(exe, name, work, env_extra=None):
    rep = exe + '.rep.tsv'
    env = dict(os.environ, ROOT=ROOT, **(env_extra or {}))
    try:
        r = subprocess.run([exe, os.path.join(W2, 'test/cases.txt'), '-s', os.path.join(W2, 'test/os_stubs.txt'),
                            '-a', os.path.join(W2, 'test/ipa_maps.txt'), '-f', name, '-q', '-r', rep],
                           capture_output=True, text=True, env=env, timeout=1800)
    except subprocess.TimeoutExpired:
        return 'TIMEOUT', 0, 0
    if r.returncode not in (0, 1):
        return 'CRASH(rc=%d)' % r.returncode, 0, 0
    v, p, t = 'NONE', 0, 0
    if os.path.exists(rep):
        for l in open(rep).read().splitlines()[1:]:
            f = l.split('\t')
            if f[0] == name:
                v, p, t = f[3], int(f[4]), int(f[5])
        os.remove(rep)
    return v, p, t


def body_range(src, name):
    """[start, end) char range of pp_NAME's body + static helpers (everything
    between the prototypes block and the thunk)."""
    i = src.find('\n', src.find('/* %s @' % name)) if '/* %s @' % name in src else src.find(' pp_%s(' % name)
    first_def = min([m.start() for m in re.finditer(r'^(static )?[a-z][\w ]* pp_\w+\([^;]*\)\n\{', src, re.M)] or [i])
    j = src.find('\nPPRet pp_thunk_%s' % name)
    return first_def, j


def coverage(name, port, rt, work):
    src = impl_file(name)
    rel = os.path.relpath(src, W2)
    mine = port[rel]
    covo = os.path.join(work, 'cov.o')
    subprocess.check_call(['cc'] + CFLAGS + COV + ['-c', src, '-o', covo])
    exe = os.path.join(work, 'oracle_cov')
    subprocess.check_call(['cc'] + COV + ['-o', exe] + [o for o in port.values() if o != mine] + [covo] + rt + ['-lz', '-lm'])
    prof = os.path.join(work, 'cov.profraw')
    v, p, t = run_oracle(exe, name, work, {'LLVM_PROFILE_FILE': prof})
    pd = os.path.join(work, 'cov.profdata')
    subprocess.check_call([PROFDATA, 'merge', '-sparse', prof, '-o', pd])
    out = subprocess.run([LLVMCOV, 'show', exe, '-instr-profile=' + pd, src, '-show-line-counts'],
                         capture_output=True, text=True).stdout
    hit = set()
    for l in out.splitlines():
        m = re.match(r'\s*(\d+)\|\s*([0-9.]+[kMG]?)\|', l)
        if m:
            c = m.group(2)
            val = float(c[:-1]) * {'k': 1e3, 'M': 1e6, 'G': 1e9}[c[-1]] if c[-1] in 'kMG' else float(c)
            if val > 0:
                hit.add(int(m.group(1)))
    return src, hit, (v, p, t)


def mutate_one(job):
    name, k, mut, port, rt, work, src = job
    rel = os.path.relpath(src, W2)
    mine = port[rel]
    mc, mo, exe = (os.path.join(work, 'm%d%s' % (k, x)) for x in ('.c', '.o', '.oracle'))
    open(mc, 'w').write(mut)
    if subprocess.run(['cc'] + CFLAGS + ['-c', mc, '-o', mo], capture_output=True).returncode:
        return k, 'NOCOMPILE'
    if subprocess.run(['cc', '-o', exe] + [o for o in port.values() if o != mine] + [mo] + rt + ['-lz', '-lm'],
                      capture_output=True).returncode:
        return k, 'NOLINK'
    v, p, t = run_oracle(exe, name, work)
    for f in (mc, mo, exe):
        os.remove(f)
    return k, ('SURVIVED' if v == 'PASS' else 'killed(%s %d/%d)' % (v, p, t))


def main():
    args = sys.argv[1:]
    per, jobs = 12, max(1, (os.cpu_count() or 4) - 2)
    if '--per' in args:
        i = args.index('--per'); per = int(args[i + 1]); del args[i:i + 2]
    if '-j' in args:
        i = args.index('-j'); jobs = int(args[i + 1]); del args[i:i + 2]
    port, rt = objs()
    names = args
    if not names:
        rep = os.path.join(FIN, 'report.tsv')
        names = [l.split('\t')[0] for l in open(rep).read().splitlines()[1:] if l.split('\t')[3] == 'PASS']
    outp = os.path.join(B, 'mutation.json')
    res_all = json.load(open(outp)) if os.path.exists(outp) else {}
    for name in names:
        work = os.path.join(B, 'mut', name)
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        src, hit, base = coverage(name, port, rt, work)
        text = open(src).read()
        a, b = body_range(text, name)
        # spans never mutated: pp_call address/signature/label/count prefix,
        # PP_FRAME sizes, string literals, descriptor lines
        banned = [(m.start(), m.end()) for m in re.finditer(
            r'pp_call_[vifdl]\(0x[0-9A-Fa-f]+u, "[^"]*", "[^"]*", \d+|PP_FRAME\([^)]*\)|"[^"\n]*"', text)]
        sites = []
        for k, (pat, rep) in enumerate(OPS):
            for m in re.finditer(pat, text[a:b]):
                s0, e0 = a + m.start(), a + m.end()
                line = text[:s0].count('\n') + 1
                if line not in hit or any(x < e0 and s0 < y for x, y in banned):
                    continue
                sites.append((k, s0, e0, line))
        random.Random(name).shuffle(sites)
        jobsl, logs = [], {}
        seen = set()
        for k, s, e, line in sites:
            if len(jobsl) >= per:
                break
            pat, rep = OPS[k]
            orig = text[s:e]
            new = re.sub(pat, rep, orig, count=1)
            if new == orig or (s, k) in seen:
                continue
            seen.add((s, k))
            idx = len(jobsl)
            logs[idx] = (line, orig.strip(), new.strip())
            jobsl.append((name, idx, text[:s] + new + text[e:], port, rt, work, src))
        out = {}
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            for k, verdict in ex.map(mutate_one, jobsl):
                out[k] = verdict
        valid = [k for k in out if out[k] not in ('NOCOMPILE', 'NOLINK')]
        killed = [k for k in valid if out[k].startswith('killed')]
        exec_lines = sorted(l for l in hit)
        res_all[name] = {
            'file': os.path.relpath(src, ROOT), 'baseline': '%s %d/%d' % base,
            'executed_lines': len(exec_lines), 'mutants': len(valid), 'killed': len(killed),
            'kill_rate': round(len(killed) / len(valid), 3) if valid else None,
            'log': ['line %d: %r -> %r : %s' % (logs[k][0], logs[k][1], logs[k][2], out[k]) for k in sorted(out)],
        }
        print('%-26s baseline %-12s exec-lines %-4d mutants %2d killed %2d  (%s)' % (
            name, '%s %d/%d' % base, len(exec_lines), len(valid), len(killed),
            ('%.0f%%' % (100.0 * len(killed) / len(valid))) if valid else 'n/a'))
        json.dump(res_all, open(outp, 'w'), indent=1, sort_keys=True)
        shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    main()
