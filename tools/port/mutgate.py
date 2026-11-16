#!/usr/bin/env python3
"""mutgate.py — executed-line mutation pass over every VALIDATED wave-1 function
(docs/059 sec. 4; run by `gamecore/ported/test.sh --mutation`).

  mutgate.py [--per N] [--jobs J] [--names a,b,..] [--no-cov] [--subsys s,..]
      -> $GC_BUILD_DIR/ported/mutation_gate.json  (merged into the existing file)

1. Line coverage of the C ports under the FULL gating case set: an instrumented
   oracle ($GCB/ported-cov, clang -fprofile-instr-generate) runs
   $GCB/ported/cases_all.txt (written by test.sh) sharded; llvm-cov gives every
   executed line of each function's own body (pp_NAME up to its thunk).
2. Mutants: tools/port/mutate.py's operators, ONLY at sites on executed lines,
   up to --per per function spread over distinct lines (deterministic order).
   A mutant whose object file is byte-identical to the original is EQUIVALENT
   (the compiler folded the change) and is not counted.
3. Each mutant: recompile that one file, relink a private oracle per worker, run
   the function's own case lines (all gating sources) with -X; killed = the
   oracle reports a FAIL (or crashes / exceeds the time limit: 'timeout').
Kill rate = killed / (non-equivalent mutants on executed lines). A survivor
means the inputs execute the line but do not pin it (weak contexts), not that
the port is wrong.
"""
import concurrent.futures, hashlib, json, os, re, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')   # the tree: gamecore (reference, default) | game | a path (tools/refactor/tree.sh, docs/129)
GCN = os.path.basename(os.path.normpath(GCT))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout (docs/133)
P = layout.path(GCT, 'ported')
PRT = layout.path(GCT, 'ported/rt')
MK = os.path.dirname(layout.path(GCT, 'ported/Makefile'))   # the port-library Makefile's directory
MB = P if not layout.is_new(GCT) else GCT                     # what its `list` / obj/ paths are relative to


def mrel(rel):
    """a manifest path (relative to the porting-era ported/) as the Makefile names it (obj/<mrel>.o)"""
    return rel if not layout.is_new(GCT) else os.path.relpath(layout.path(GCT, 'ported/' + rel), GCT)
TMP = os.environ.get('TMPDIR', '/tmp')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(TMP, GCN + '-build')).rstrip('/')
B = os.path.join(GCB, 'ported')
BC = os.path.join(GCB, 'ported-cov')
INC = ['-I', PRT, '-I', os.path.join(GCT, 'core'), '-I', GCT]
CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w'] + INC
sys.path.insert(0, HERE)
from mutate import OPS  # noqa: E402
ORACLE_OPTS = ['-k', os.path.join(P, 'known_failures.txt'),   # xfail=TAG lines (docs/059 sec. 8)
               '-a', os.path.join(P, 'test/ipa_maps.txt'), '-A', os.path.join(P, 'test/capture_maps.txt'), '-s', os.path.join(P, 'test/os_stubs.txt'),
               '-z', os.path.join(HERE, 'data/fninfo.tsv'), '-q']
TIMEOUT = int(os.environ.get('MUT_TIMEOUT', '300'))


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def srcs():
    return sh(['make', '-s', '-C', MK, 'list']).stdout.split()


def body(src, name):
    i = src.find(' pp_%s(' % name, src.find('mechanically ported'))
    j = src.find('\nPPRet pp_thunk_%s' % name)
    return i, j


def coverage(names, jobs):
    """executed lines per function body under the full gating case set"""
    flags = '-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -fprofile-instr-generate -fcoverage-mapping ' + ' '.join(INC)
    r = sh(['make', '-s', '-C', MK, '-j%d' % jobs, 'BUILD=' + BC, 'CC=cc -fprofile-instr-generate', 'PP_CFLAGS=' + flags, 'oracle'])
    if r.returncode:
        sys.exit('instrumented build failed:\n' + r.stderr[-2000:])
    prof = os.path.join(BC, 'prof')
    os.makedirs(prof, exist_ok=True)
    for f in os.listdir(prof):
        os.unlink(os.path.join(prof, f))
    cases = os.path.join(B, 'cases_all.txt')
    shards = sorted(f for f in os.listdir(B) if f.startswith('shard_fns.'))
    procs = []
    for k, sf in enumerate(shards):
        F = open(os.path.join(B, sf)).read().strip()
        if not F:
            continue
        env = dict(os.environ, ROOT=ROOT, LLVM_PROFILE_FILE=os.path.join(prof, 's%d.profraw' % k))
        procs.append(subprocess.Popen([os.path.join(BC, 'oracle'), cases, '-f', F] + ORACLE_OPTS,
                                      stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env))
    for p in procs:
        p.wait()
    pd = os.path.join(BC, 'cov.profdata')
    sh(['xcrun', 'llvm-profdata', 'merge', '-o', pd] + [os.path.join(prof, f) for f in os.listdir(prof)])
    man = json.load(open(layout.path(GCT, 'ported/gen/manifest.json')))['functions']
    files = sorted({os.path.join(MB, mrel(man[n]['override_file'] if man[n].get('override') else man[n]['file'])) for n in names})
    out = sh(['xcrun', 'llvm-cov', 'export', '-format=lcov', '-instr-profile', pd, os.path.join(BC, 'oracle')] + files).stdout
    lc, cur = {}, None
    for l in out.splitlines():
        if l.startswith('SF:'):
            cur = os.path.realpath(l[3:]); lc[cur] = {}
        elif l.startswith('DA:') and cur:
            a, c = l[3:].split(',')[:2]
            lc[cur][int(a)] = int(c)
    res = {}
    for n in names:
        rel = mrel(man[n]['override_file'] if man[n].get('override') else man[n]['file'])
        f = os.path.join(MB, rel)
        src = open(f).read()
        i, j = body(src, n)
        a, b = src[:i].count('\n') + 1, src[:j].count('\n') + 1
        cf = lc.get(os.path.realpath(f), {})
        code = {ln: c for ln, c in cf.items() if a <= ln < b}
        res[n] = {'executed': sorted(ln for ln, c in code.items() if c > 0), 'code_lines': len(code)}
    json.dump(res, open(os.path.join(B, 'linecov_gate.json'), 'w'))
    return res


def one(job):
    name, rel, exe_lines, per, port, rest, wid = job
    src = open(os.path.join(MB, rel)).read()
    i, j = body(src, name)
    sites = []
    for k, (pat, _) in enumerate(OPS):
        for m in re.finditer(pat, src[i:j]):
            a = i + m.start()
            sites.append((src[:a].count('\n') + 1, k, a, i + m.end()))
    sites.sort(key=lambda s: (s[0], s[2], s[1]))
    ex = [s for s in sites if s[0] in exe_lines]
    # deterministic spread: round-robin over distinct executed lines
    bylines = {}
    for s in ex:
        bylines.setdefault(s[0], []).append(s)
    order = sorted(bylines, key=lambda ln: hashlib.md5(('%s:%d' % (name, ln)).encode()).hexdigest())
    pick = []
    while len(pick) < per and any(bylines[ln] for ln in order):
        for ln in order:
            if bylines[ln] and len(pick) < per:
                pick.append(bylines[ln].pop(0))
    res = {'sites_total': len(sites), 'sites_executed': len(ex), 'mutants': 0, 'killed': 0, 'equivalent': 0, 'log': []}
    wd = os.path.join(B, 'mutgate', 'w%d' % wid)
    os.makedirs(wd, exist_ok=True)
    base = os.path.basename(rel)
    orig_o = os.path.join(wd, 'orig_' + base[:-2] + '.o')
    mine = os.path.join(B, 'obj', rel[:-2] + '.o')
    # same file name for orig and mutant compiles: byte-compare detects equivalence
    oc = os.path.join(wd, 'o', base)
    os.makedirs(os.path.dirname(oc), exist_ok=True)
    open(oc, 'w').write(src)
    sh(['cc'] + CFLAGS + ['-I', os.path.join(MB, os.path.dirname(rel)), '-c', oc, '-o', orig_o])
    orig = open(orig_o, 'rb').read() if os.path.exists(orig_o) else b''
    cases = os.path.join(B, 'mutgate', 'cases', name + '.txt')
    env = dict(os.environ, ROOT=ROOT)
    for ln, k, a, b in pick:
        pat, rep = OPS[k]
        new = re.sub(pat, rep, src[a:b], count=1)
        mc = os.path.join(wd, 'm', base)
        os.makedirs(os.path.dirname(mc), exist_ok=True)
        open(mc, 'w').write(src[:a] + new + src[b:])
        mo, exe = os.path.join(wd, 'm.o'), os.path.join(wd, 'oracle')
        if sh(['cc'] + CFLAGS + ['-I', os.path.join(MB, os.path.dirname(rel)), '-c', mc, '-o', mo]).returncode:
            continue
        what = '%r -> %r line %d' % (src[a:b], new, ln)
        if open(mo, 'rb').read() == orig:
            res['equivalent'] += 1
            res['log'].append(what + ': EQUIVALENT (identical object)')
            continue
        lk = sh(['cc', '-o', exe] + [o for o in port if o != mine] + [mo] + rest + ['-lz', '-lm'])
        if lk.returncode:
            res['log'].append(what + ': LINK ERROR ' + lk.stderr[:200])
            continue
        try:
            r = subprocess.run([exe, cases, '-f', name, '-X'] + ORACLE_OPTS, capture_output=True, text=True, env=env, timeout=TIMEOUT)
            killed = r.returncode != 0
            why = 'killed' if 'FAIL ported oracle' in r.stdout else ('killed (crash rc=%d)' % r.returncode if killed else 'SURVIVED')
        except subprocess.TimeoutExpired:
            killed, why = True, 'killed (timeout)'
        res['mutants'] += 1
        res['killed'] += killed
        res['log'].append('%s: %s' % (what, why))
    return name, res


def main():
    a = sys.argv[1:]
    per = int(a[a.index('--per') + 1]) if '--per' in a else 8
    jobs = int(a[a.index('--jobs') + 1]) if '--jobs' in a else min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4")))
    rep = {}
    for l in open(os.path.join(B, 'report.tsv')).readlines()[1:]:
        t = l.rstrip('\n').split('\t')
        rep[t[0]] = t
    man = json.load(open(layout.path(GCT, 'ported/gen/manifest.json')))['functions']
    names = sorted(n for n, t in rep.items() if t[3] in ('PASS', 'XPASS') and t[14] == 'VALIDATED' and n in man)
    if '--names' in a:
        want = a[a.index('--names') + 1].split(',')
        names = [n for n in names if n in want]
    if '--subsys' in a:
        want = a[a.index('--subsys') + 1].split(',')
        names = [n for n in names if man[n].get('subsystem') in want]
    t0 = time.time()
    lcp = os.path.join(B, 'linecov_gate.json')
    if '--no-cov' in a and os.path.exists(lcp):
        lc = json.load(open(lcp))
        missing = [n for n in names if n not in lc]
        if missing:
            lc.update(coverage(missing, jobs))
    else:
        lc = coverage(names, jobs)
    print('line coverage: %d functions (%.0fs)' % (len(lc), time.time() - t0))
    # per-function case files (every gating line of that function)
    os.makedirs(os.path.join(B, 'mutgate', 'cases'), exist_ok=True)
    per_fn = {}
    for l in open(os.path.join(B, 'cases_all.txt')):
        t = l.split()
        if len(t) > 2 and t[1] in rep:
            per_fn.setdefault(t[1], []).append(l)
    for n in names:
        open(os.path.join(B, 'mutgate', 'cases', n + '.txt'), 'w').writelines(per_fn.get(n, []))
    port = [os.path.join(B, 'obj', s[:-2] + '.o') for s in srcs()]
    # every other oracle link input (validation objects, auto-discovered hand
    # adapters + their hand-port sources, shims), straight from the Makefile
    link = sh(['make', '-s', '-C', MK, 'BUILD=' + B, 'list-oracle-link']).stdout.split()
    rest = [o for o in link if o not in set(port)]
    outp = os.path.join(B, 'mutation_gate.json')
    out = json.load(open(outp)) if os.path.exists(outp) else {}
    # heavy functions first
    names.sort(key=lambda n: -len(per_fn.get(n, [])))
    jl = []
    for k, n in enumerate(names):
        rel = mrel(man[n]['override_file'] if man[n].get('override') else man[n]['file'])
        jl.append((n, rel, set(lc.get(n, {}).get('executed', [])), per, port, rest, k % jobs))
    # one worker id per thread: run in waves of `jobs` with distinct worker dirs
    done = 0
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        slots = list(range(jobs))
        futs = {}
        it = iter(jl)
        def submit():
            try:
                j = next(it)
            except StopIteration:
                return False
            w = slots.pop()
            futs[ex.submit(one, j[:-1] + (w,))] = w
            return True
        for _ in range(jobs):
            if not submit():
                break
        while futs:
            f = next(concurrent.futures.as_completed(list(futs)))
            w = futs.pop(f)
            slots.append(w)
            n, res = f.result()
            res['executed_lines'] = len(lc.get(n, {}).get('executed', []))
            res['code_lines'] = lc.get(n, {}).get('code_lines', 0)
            out[n] = res
            done += 1
            if done % 25 == 0:
                json.dump(out, open(outp, 'w'), indent=0)
                print('  %d/%d functions (%.0fs)' % (done, len(jl), time.time() - t0), flush=True)
            submit()
    json.dump(out, open(outp, 'w'), indent=0)
    m = sum(out[n]['mutants'] for n in names if n in out)
    k = sum(out[n]['killed'] for n in names if n in out)
    print('mutation: %d functions, %d/%d mutants killed (%.0f%%) on executed lines -> %s (%.0fs)'
          % (len(names), k, m, 100.0 * k / max(m, 1), outp, time.time() - t0))
    # durable copy (docs/073 sec. 9): report.py counts V3 from the archive when a
    # build dir has no mutation run of its own
    subprocess.run([sys.executable, os.path.join(HERE, 'mutarchive.py'), '--part', 'wave1=' + outp])


if __name__ == '__main__':
    main()
