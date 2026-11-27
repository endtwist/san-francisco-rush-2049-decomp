#!/usr/bin/env python3
"""mutate3.py — mutation pass restricted to EXECUTED lines (coverage/3).

Same mutation operators as tools/port/mutate.py (imported, not copied), but:
  * mutation sites are drawn only from lines the oracle cases EXECUTE for that
    function (cov.py output), across the whole ported code of the function
    (pp_NAME + its embedded same-file callee copies), one site per line first;
  * the cases are every line of the given case files for that function
    (standard cases.txt + coverage/3's files), run with tools/oracle3;
  * killed = the mutant fails a differential the unmutated port passes (or
    faults); known failures are compared against their own baseline.
So "kill rate on executed lines" measures whether the cases PIN the
behaviour of code they run (a survivor = a value/branch the inputs never
distinguish), not reachability.

  mutate3.py COV.json OUT.json CASEFILE [CASEFILE...] [--per N] [-f a,b] [-j JOBS] [--extended]
  --extended adds EXTRA_OPS (mask constants, call arguments, absolute
  addresses, &&/||) for functions the standard operators have no site in.
"""
import concurrent.futures, json, os, random, re, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evalcases
sys.path.insert(0, os.path.join(evalcases.ROOT, 'tools/port'))
from mutate import OPS, CFLAGS        # tools/port/mutate.py (read-only reuse)

EXTRA_OPS = [   # --extended: for code the standard operators cannot touch (masks, call args, addresses)
    (r' & (\d+)\)', lambda m: ' & %d)' % ((int(m.group(1)) << 1) or 1)),
    (r'pp_ai\(\(u32\)\((\d+)u?\)\)', lambda m: 'pp_ai((u32)(%d))' % (int(m.group(1)) + 1)),
    (r'== (\d+)\)', lambda m: '== %d)' % (int(m.group(1)) + 1)),
    (r'0x(8[0-9A-Fa-f]{7})u', lambda m: '0x%08Xu' % (int(m.group(1), 16) + 4)),
    (r' && ', ' || '), (r' \|\| ', ' && '),
    (r'\(\(u32\)\((\d+)u\)\)', lambda m: '((u32)(%du))' % (int(m.group(1)) + 1)),
]
B = evalcases.B
TIMEOUT = int(os.environ.get("MUT3_TIMEOUT", "60"))   # a mutant that hangs (the ROM terminates) counts as killed
P = evalcases.P


def objs():
    srcs = subprocess.run(['make', '-s', '-C', P, 'list'], capture_output=True, text=True).stdout.split()
    port = [os.path.join(B, 'obj', s[:-2] + '.o') for s in srcs]
    rest = [os.path.join(B, 'obj', s) for s in ('oracle3.o', 'rt/pp_fallback_rom.o', 'rt/mipsi.o', 'hand/hand_adapters.o')]
    rest += [os.path.join(B, 'host', s) for s in ('race/race.o', 'core/core.o', 'core/test/rdram_mirror.o', 'core/os_shim.o')]
    return port, rest


def run_cases(exe, cf, name):
    env = dict(os.environ, ROOT=evalcases.ROOT)
    try:
        out = subprocess.run([exe, cf, '-a', os.path.join(P, 'test/ipa_maps.txt'), '-A', os.path.join(P, 'coverage/3/capture_maps.txt'), '-f', name, '-v', '-S'],
                             capture_output=True, text=True, env=env, timeout=TIMEOUT).stdout
    except subprocess.TimeoutExpired:
        return None
    return (len(re.findall(r'^  PASS ', out, re.M)), len(re.findall(r'^  FAIL ', out, re.M)))


def main():
    a = sys.argv[1:]
    per, jobs, only = 12, os.cpu_count() or 4, None
    global OPS
    if '--extended' in a:
        a.remove('--extended'); OPS = list(OPS) + EXTRA_OPS
    if '--per' in a:
        i = a.index('--per'); per = int(a[i + 1]); del a[i:i + 2]
    if '-j' in a:
        i = a.index('-j'); jobs = int(a[i + 1]); del a[i:i + 2]
    if '-f' in a:
        i = a.index('-f'); only = set(a[i + 1].split(',')); del a[i:i + 2]
    cov = json.load(open(a[0])); outp = a[1]; casefiles = a[2:]
    lines = []
    for c in casefiles:
        lines += [l.rstrip('\n') for l in open(c) if l.strip() and not l.startswith('#')]
    port, rest = objs()
    work = tempfile.mkdtemp(prefix='mut3_', dir='/tmp/m64-cov3')
    results = json.load(open(outp)) if os.path.exists(outp) else {}

    def one_function(name):
        rec = cov[name]
        if not rec['executed']:
            return name, {'mutants': 0, 'killed': 0, 'executed_lines': 0, 'log': [], 'note': 'no executed line'}
        mine_cases = [l for l in lines if len(l.split()) > 1 and l.split()[1] == name]
        d = os.path.join(work, name); os.makedirs(d, exist_ok=True)
        cf = os.path.join(d, 'cases.txt'); open(cf, 'w').write('\n'.join(mine_cases) + '\n')
        base = run_cases(os.path.join(B, 'oracle3'), cf, name)
        path, lo, hi = evalcases.code_range(name)
        src = open(path).read()
        ls = src.split('\n')
        exe_set = set(rec['executed'])
        offs = [0]
        for l in ls:
            offs.append(offs[-1] + len(l) + 1)
        sites = []
        for ln in sorted(exe_set):
            if not (lo <= ln <= hi):
                continue
            text = ls[ln - 1]
            if 'PPPortInfo' in text or text.strip().startswith('/*'):
                continue
            for k, (pat, _) in enumerate(OPS):
                for m in re.finditer(pat, text):
                    sites.append((ln, k, offs[ln - 1] + m.start(), offs[ln - 1] + m.end()))
        rnd = random.Random(name)
        rnd.shuffle(sites)
        # one site per line first, then the rest
        seen, first, later = set(), [], []
        for s in sites:
            (first if s[0] not in seen else later).append(s); seen.add(s[0])
        pick = (first + later)[:per]
        res = {'mutants': 0, 'killed': 0, 'executed_lines': len(exe_set), 'coverable': rec['coverable'],
               'sites_available': len(sites), 'baseline': base, 'cases': len(mine_cases), 'log': []}
        obj = os.path.join(B, 'obj', os.path.relpath(path, P)[:-2] + '.o')
        for i, (ln, k, s0, s1) in enumerate(pick):
            pat, rep = OPS[k]
            mut = src[:s0] + re.sub(pat, rep, src[s0:s1], count=1) + src[s1:]
            mc, mo, exe = (os.path.join(d, 'm%d%s' % (i, x)) for x in ('.c', '.o', ''))
            open(mc, 'w').write(mut)
            if subprocess.run(['cc'] + CFLAGS + ['-c', mc, '-o', mo], capture_output=True).returncode:
                continue
            ln_r = subprocess.run(['cc', '-o', exe] + [o for o in port if o != obj] + [mo] + rest + ['-lz', '-lm'],
                                  capture_output=True, text=True)
            if ln_r.returncode:
                res['log'].append('link error: ' + ln_r.stderr[:200]); continue
            r = run_cases(exe, cf, name)
            killed = r is None or (base is not None and (r[1] > base[1] or r[0] < base[0]))
            res['mutants'] += 1; res['killed'] += killed
            res['log'].append('line %d: %r -> %r: %s' % (ln, src[s0:s1], re.sub(pat, rep, src[s0:s1], count=1),
                                                       'killed' if killed else 'SURVIVED'))
            for f in (mc, mo, exe):
                try:
                    os.remove(f)
                except OSError:
                    pass
        return name, res
    names = [n for n in cov if (only is None or n in only)]
    names = [n for n in names if n not in results]
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        futs = [ex.submit(one_function, n) for n in names]
        for fu in concurrent.futures.as_completed(futs):
            name, res = fu.result()
            results[name] = res
            print('%-30s exec %4d/%-4d mutants %2d killed %2d' % (name, res.get('executed_lines', 0), res.get('coverable', 0),
                                                              res['mutants'], res['killed']), flush=True)
            json.dump(results, open(outp, 'w'), indent=0)


if __name__ == '__main__':
    main()
