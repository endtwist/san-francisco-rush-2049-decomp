#!/usr/bin/env python3
"""mutate_exec.py COV.json OUT.json CASEFILE... [--per N] [--jobs J] [--only a,b]
Mutation pass restricted to EXECUTED lines (tools/port/mutate.py operators + a few
more). For each GROUP function: candidate sites = operator matches on lines of
pp_<name>() that the oracle cases execute (COV.json from covreport.py over the
same CASEFILEs); up to N sites (deterministic sample). Each mutant: compile the
mutated generated file, relink the stock oracle with it in place of the real
object, run the function's case lines; killed iff the oracle reports a FAIL.
Kill rate = killed / mutants (all on executed lines). Survivors on executed lines
mean the inputs do not pin that behaviour (or the mutant is equivalent)."""
import concurrent.futures, json, os, random, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))
ROOT = os.path.abspath(os.path.join(P, '../..'))
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gcb-cov1'))
B = os.path.join(GCB, 'ported'); C = os.path.join(GCB, 'cov1')
GROUP = os.environ.get('GROUP', 'unknown')
CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I', os.path.join(P, 'rt'), '-I', os.path.join(ROOT, 'game/core'), '-I', os.path.join(ROOT, 'game')]
OPS = [
    (r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '),
    (r' == ', ' != '), (r' != ', ' == '), (r' && ', ' || '), (r' \|\| ', ' && '),
    (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '), (r' & ', ' | '), (r' \| ', ' & '),
    (r' << ', ' >> '), (r' >> ', ' << '),
    (r'(0x1\.[0-9a-f]+p[+-]\d+f)', r'(\1 * 1.0001f)'),
    (r' \+ (\d+)( /\*[^*]*\*/)?\)', lambda m: ' + %d%s)' % (int(m.group(1)) + 4, m.group(2) or '')),
    (r'pp_ld_s16\(', 'pp_ld_u16('), (r'pp_ld_u16\(', 'pp_ld_s16('), (r'pp_ld_u8\(', 'pp_ld_s8('),
    (r'pp_ld_s8\(', 'pp_ld_u8('), (r'\(s32\)\((\d+)\)', lambda m: '(s32)(%d)' % (int(m.group(1)) + 1)),
]

def main():
    a = sys.argv[1:]
    def opt(k, d):
        if k in a: i = a.index(k); v = a[i + 1]; del a[i:i + 2]; return v
        return d
    per = int(opt('--per', '12')); jobs = int(opt('--jobs', str(os.cpu_count() or 8)))
    only = opt('--only', '')
    covf, outf, casefiles = a[0], a[1], a[2:]
    cov = json.load(open(covf))
    man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
    names = sorted(n for n, r in man.items() if r.get('subsystem') == GROUP and r.get('compiles'))
    if only: names = [n for n in names if n in only.split(',')]
    srcs = subprocess.run(['make', '-s', '-C', P, 'list'], capture_output=True, text=True).stdout.split()
    port = [os.path.join(B, 'obj', s[:-2] + '.o') for s in srcs]
    rest = [os.path.join(B, 'obj', s) for s in ('rt/pp_fallback_rom.o', 'rt/mipsi.o', 'rt/oracle.o', 'hand/hand_adapters.o')] + \
           [os.path.join(B, 'host', s) for s in ('race/race.o', 'core/core.o', 'core/test/rdram_mirror.o', 'core/os_shim.o')]
    lines = {}
    for cf in casefiles:
        for l in open(cf):
            w = l.split()
            if len(w) > 2 and w[0] in ('capture', 'direct'): lines.setdefault(w[1], []).append(l.rstrip('\n'))
    work = tempfile.mkdtemp(prefix='mut', dir=C)
    env = dict(os.environ, ROOT=ROOT)

    def one(n):
        rec = man[n]
        rel = rec['override_file'] if rec.get('override') else rec['file']
        src = open(os.path.join(P, rel)).read()
        i = src.find(' pp_%s(' % n, src.find('@ 0x%08X: mechanically' % int(rec['addr'], 16)))
        j = src.find('\nPPRet pp_thunk_%s' % n)
        ex = set(cov.get(n, {}).get('exec_lines', []))
        res = {'exec_lines': len(ex), 'lines': cov.get(n, {}).get('lines', 0), 'sites_exec': 0, 'mutants': 0,
               'killed': 0, 'survived': [], 'note': ''}
        if i < 0 or j < 0: res['note'] = 'function body not found'; return n, res
        sites = []
        for k, (pat, _) in enumerate(OPS):
            for m in re.finditer(pat, src[i:j]):
                a0 = i + m.start(); ln = src[:a0].count('\n') + 1
                if ln in ex: sites.append((k, a0, i + m.end(), ln))
        res['sites_exec'] = len(sites)
        if not lines.get(n): res['note'] = 'no case lines'; return n, res
        if not sites: res['note'] = 'no mutable operator on executed lines'; return n, res
        random.Random(n).shuffle(sites)
        cf = os.path.join(work, n + '.cases'); open(cf, 'w').write('\n'.join(lines[n]) + '\n')
        mine = os.path.join(B, 'obj', rel[:-2] + '.o')
        objs = [o for o in port if o != mine]
        for k, a0, b0, ln in sites[:per]:
            pat, rep = OPS[k]
            mut = src[:a0] + re.sub(pat, rep, src[a0:b0], count=1) + src[b0:]
            mc, mo, exe = (os.path.join(work, n + x) for x in ('.c', '.o', '.oracle'))
            open(mc, 'w').write(mut)
            if subprocess.run(['cc'] + CFLAGS + ['-c', mc, '-o', mo], capture_output=True).returncode: continue
            lk = subprocess.run(['cc', '-o', exe] + objs + [mo] + rest + ['-lz', '-lm'], capture_output=True, text=True)
            if lk.returncode: res['note'] = 'link failed: ' + lk.stderr[:200]; break
            try:
                r = subprocess.run([exe, cf, '-a', os.path.join(P, 'test/ipa_maps.txt'), '-f', n, '-q'],
                                   capture_output=True, text=True, env=env, timeout=600)
                killed = 'FAIL ported oracle' in r.stdout or r.returncode < 0
            except subprocess.TimeoutExpired:
                killed = True   # mutant hangs where the original terminates: detected
            res['mutants'] += 1; res['killed'] += killed
            if not killed:
                res['survived'].append('line %d: %r -> %r' % (ln, src[a0:b0], re.sub(pat, rep, src[a0:b0], count=1)))
        for x in ('.c', '.o', '.oracle'):
            try: os.remove(os.path.join(work, n + x))
            except OSError: pass
        return n, res

    out = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for n, res in ex.map(one, names):
            out[n] = res
            print('%-28s exec %3d/%-3d lines  %2d/%-2d mutants killed %s' % (n, res['exec_lines'], res['lines'],
                  res['killed'], res['mutants'], res['note']), flush=True)
    json.dump(out, open(outf, 'w'), indent=1)
    M = sum(r['mutants'] for r in out.values()); K = sum(r['killed'] for r in out.values())
    print('total: %d/%d mutants killed (%.1f%%) over %d functions with mutants' % (K, M, 100.0 * K / max(M, 1),
          sum(1 for r in out.values() if r['mutants'])))

if __name__ == '__main__':
    main()
