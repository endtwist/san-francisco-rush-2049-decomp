#!/usr/bin/env python3
"""mutate2.py — mutation pass for coverage group 2, restricted to EXECUTED lines.

Same operators and relink scheme as tools/port/mutate.py (read-only reuse),
but: (1) a mutation site is used only if the line-coverage run
(linecov.py -> $B/cov2/linecov.json) shows the oracle cases execute that line
of the function's own body, so a survivor means "executed but not pinned"
(weak inputs), never "not reached"; (2) cases = the merged coverage-group-2
case file ($B/cov2/cases_all.txt from run_oracle2.py); (3) up to --per sites
per function, spread over distinct executed lines; (4) functions run in
parallel (one relinked oracle per worker).

  mutate2.py [--per N] [--jobs N] NAME... | --groups   -> $B/cov2/mutation2.json
"""
import concurrent.futures, json, os, random, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../../..'))
P = os.path.join(ROOT, 'game/tests/oracle')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  (docs/133)


def _ported(rel):
    """game/ path of a manifest path (relative to the porting-era ported/)"""
    return layout.path(os.path.join(ROOT, 'game'), 'ported/' + rel)
TMP = os.environ.get('TMPDIR', '/tmp')
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(TMP, 'game-build')), 'ported')
GROUPS = ["audio", "game_loop", "race", "render", "modes", "ai", "memory_res", "math", "multiplayer", "boot_sched"]
CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I', os.path.join(ROOT, 'game/runtime'), '-I', os.path.join(ROOT, 'game/core'), '-I', os.path.join(ROOT, 'game')]
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
from mutate import OPS  # noqa: E402  (same operator set as the stock tool)


def objs():
    """object set of oracle2 (tools/oracle2/build.sh): stock port objects with
    registry2 (+ held-back ports) in place of gen/registry.o, mipsi2 + oracle2."""
    srcs = subprocess.run(['make', '-s', '-C', os.path.join(ROOT, 'game/runtime'), 'list'], capture_output=True, text=True).stdout.split()
    O2 = os.path.join(B, 'cov2', 'oracle2')
    port = [os.path.join(B, 'obj', s[:-2] + '.o') for s in srcs if s != 'gen/registry.c']
    port += [os.path.join(O2, os.path.basename(f.strip())[:-2] + '.o')
             for f in open(os.path.join(O2, 'extra_srcs.txt')) if f.strip()]
    val = [os.path.join(B, 'obj', s) for s in ('rt/pp_fallback_rom.o', 'hand/hand_adapters.o')]
    val += [os.path.join(O2, s) for s in ('registry2.o', 'mipsi2.o', 'oracle2.o')]
    host = [os.path.join(B, 'host', s) for s in ('race/race.o', 'core/core.o', 'core/os_shim.o')]
    return port, val + host


def one(name, man, lc, port, rest, per, cases):
    rec = man[name]
    rel = rec['override_file'] if rec.get('override') else rec['file']
    src = open(_ported(rel)).read()
    i = src.find(' pp_%s(' % name, src.find('mechanically ported'))
    j = src.find('\nPPRet pp_thunk_%s' % name)
    exe_lines = set(lc.get(name, {}).get('executed', []))
    sites = []
    for k, (pat, _) in enumerate(OPS):
        for m in re.finditer(pat, src[i:j]):
            a = i + m.start()
            ln = src[:a].count('\n') + 1
            sites.append((ln, k, a, i + m.end()))
    allsites = len(sites)
    ex = [s for s in sites if s[0] in exe_lines]
    rnd = random.Random(name)
    rnd.shuffle(ex)
    # spread: first one site per distinct line, then the rest
    seen, pick = set(), []
    for s in ex:
        if s[0] not in seen:
            seen.add(s[0]); pick.append(s)
    pick += [s for s in ex if s not in pick]
    pick = pick[:per]
    res = {'sites_total': allsites, 'sites_executed': len(ex), 'mutants': 0, 'killed': 0, 'log': []}
    mine = os.path.join(B, 'obj', rel[:-2] + '.o')
    if rec.get('held_back'):
        mine = os.path.join(B, 'cov2', 'oracle2', os.path.basename(rel)[:-2] + '.o')
    wd = os.path.join(B, 'cov2', 'mut', name)
    os.makedirs(wd, exist_ok=True)
    env = dict(os.environ, ROOT=ROOT)
    for ln, k, a, b in pick:
        pat, rep = OPS[k]
        new = re.sub(pat, rep, src[a:b], count=1)
        mut = src[:a] + new + src[b:]
        mc, mo, exe = (os.path.join(wd, 'm' + x) for x in ('.c', '.o', '.oracle'))
        open(mc, 'w').write(mut)
        if subprocess.run(['cc'] + CFLAGS + ['-c', mc, '-o', mo], capture_output=True).returncode:
            res['log'].append('%r -> %r line %d: does not compile' % (src[a:b], new, ln)); continue
        ln_ = subprocess.run(['cc', '-o', exe] + [o for o in port if o != mine] + [mo] + rest + ['-lz', '-lm'],
                             capture_output=True, text=True)
        if ln_.returncode:
            res['log'].append('link failed: ' + ln_.stderr[:200]); continue
        try:
            r = subprocess.run([exe, cases, '-a', os.path.join(P, 'test/ipa_maps.txt'), '-f', name, '-q', '-K', '-X'],
                               capture_output=True, text=True, env=env, timeout=300)
            out = r.stdout
        except subprocess.TimeoutExpired:
            out = 'FAIL ported oracle (timeout: mutant loops)'
        killed = 'FAIL ported oracle' in out
        res['mutants'] += 1
        res['killed'] += killed
        res['log'].append('%r -> %r line %d: %s' % (src[a:b], new, ln, 'killed' if killed else 'SURVIVED'))
    return name, res


def main():
    sys.exit('mutate2.py is RETIRED (docs/059 sec. 10): it relinked the old oracle2 objects '
             '(registry2/mipsi2/oracle2.o), which no longer exist. Use tools/port/mutgate.py '
             '(game/tests/oracle/test.sh --mutation), which covers every gating case file incl. coverage/2.')
    a = sys.argv[1:]
    per, jobs = 8, os.cpu_count() or 4
    if '--per' in a:
        i = a.index('--per'); per = int(a[i + 1]); del a[i:i + 2]
    if '--jobs' in a:
        i = a.index('--jobs'); jobs = int(a[i + 1]); del a[i:i + 2]
    cases_opt = outf_opt = None
    if '--cases' in a:
        i = a.index('--cases'); cases_opt = a[i + 1]; del a[i:i + 2]
    if '--out' in a:
        i = a.index('--out'); outf_opt = a[i + 1]; del a[i:i + 2]
    man = json.load(open(os.path.join(P, 'manifest.json')))['functions']
    names = [n for n, r in man.items() if r.get('subsystem') in GROUPS and r.get('compiles')] if '--groups' in a else a
    names = [n for n in names if n not in ('--groups', '--fresh')]
    lc = json.load(open(os.path.join(B, 'cov2', 'linecov.json')))
    port, rest = objs()
    cases = cases_opt or os.path.join(B, 'cov2', 'cases_all.txt')
    # snapshot: run_oracle2.py rewrites cases_all.txt; a long mutation run must not see it change
    snap = os.path.join(B, 'cov2', 'cases_mut_%d.txt' % os.getpid())
    cl = open(cases).read().splitlines()
    # direct lines first (cheap): with -X a killed mutant stops at its first FAIL
    open(snap, 'w').write('\n'.join(sorted(cl, key=lambda l: not l.startswith('direct'))) + '\n'); cases = snap
    outf = outf_opt or os.path.join(B, 'cov2', 'mutation2.json')
    out = json.load(open(outf)) if os.path.exists(outf) and '--fresh' not in a else {}
    names = [n for n in names if n != '--fresh']
    # baseline must PASS (a function that already FAILs would "kill" every mutant)
    rep = {}
    for f in ('report_cov_o2.tsv', 'report_plain_o2.tsv', 'report_cov.tsv', 'report_plain.tsv'):
        fp = os.path.join(B, 'cov2', f)
        if os.path.exists(fp):
            for l in open(fp).read().splitlines()[1:]:
                q = l.split('\t'); rep.setdefault(q[0], q[3])
    skipped = [n for n in names if rep.get(n) != 'PASS' or not lc.get(n, {}).get('exec_lines')]
    names = [n for n in names if n not in skipped]
    print('mutating %d functions (%d skipped: baseline not PASS or no executed line)' % (len(names), len(skipped)), flush=True)
    with concurrent.futures.ProcessPoolExecutor(jobs) as ex:
        futs = [ex.submit(one, n, man, lc, port, rest, per, cases) for n in names]
        for f in concurrent.futures.as_completed(futs):
            n, res = f.result()
            out[n] = res
            print('%-30s %d/%d killed (executed sites %d of %d)' % (n, res['killed'], res['mutants'],
                                                                  res['sites_executed'], res['sites_total']), flush=True)
            json.dump(out, open(outf, 'w'), indent=1)


if __name__ == '__main__':
    main()
