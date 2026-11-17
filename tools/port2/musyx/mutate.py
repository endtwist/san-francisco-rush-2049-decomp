#!/usr/bin/env python3
"""tools/port2/musyx/mutate.py — teeth of the musyx oracle, restricted to EXECUTED lines.

For each named function (default: every PASS function in selection.json / the last
test report): 1. build a one-function oracle with clang source coverage on the
function's file, run its cases, read the executed line set of the pp_<name> body
(llvm-cov); 2. enumerate mutation sites (operators below) on executed lines only,
take up to --per of them (deterministic shuffle), and for each mutant rebuild the
one-function oracle and rerun the cases; killed = the oracle no longer PASSes
(any differential differs, or the C faults/hangs). kill rate = killed / mutants.
Writes game/tests/oracle_musyx/mutation.json.
usage: mutate.py [--per N] [-j J] [NAME ...]
"""
import concurrent.futures, json, os, random, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import w2

OPS = [
    (r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '),
    (r' == ', ' != '), (r' != ', ' == '),
    (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '), (r' & ', ' | '), (r' \| ', ' & '),
    (r' << ', ' >> '), (r' >> ', ' << '), (r' \^ ', ' & '),
    (r'(0x1\.[0-9a-f]+p[+-]\d+f)', r'(\1 * 1.0001f)'),
    (r'\b(0x[0-9A-Fa-f]+)u\b', lambda m: '0x%Xu' % (int(m.group(1), 16) + 1)),
    (r'(?<![\w.])(\d+)(?![\w.x])', lambda m: str(int(m.group(1)) + 1)),
    (r'pp_ld_s16\(', 'pp_ld_u16('), (r'pp_ld_u16\(', 'pp_ld_s16('),
    (r'pp_ld_u8\(', 'pp_ld_s8('), (r'pp_ld_s8\(', 'pp_ld_u8('),
    (r'pp_st_(u|s)32\(', r'(void)(pp_st_\g<1>32('),   # handled below: drop a store
]
ENV = dict(os.environ, ROOT=w2.ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'))


def srcfile(name):
    for p in (os.path.join(w2.OUT, 'overrides', name + '.c'), os.path.join(w2.OUT, 'gen', name + '.c')):
        if os.path.exists(p):
            return p


def body_range(src, name):
    i = src.find('\n', src.find(' pp_%s(' % name, src.find('pp_%s(' % name) if 'mechanically' not in src else src.find('mechanically')))
    m = re.search(r'^[\w ]+\bpp_%s\([^;{]*\)\s*\{' % re.escape(name), src, re.M)
    a = m.start() if m else 0
    b = src.find('\nPPRet pp_thunk_%s' % name)
    return a, b


def run_cases(exe, name, tag):
    rep = os.path.join(w2.BUILD, 'mut', '%s_%s.tsv' % (name, tag))
    try:
        r = subprocess.run([exe, w2.all_cases(), '-a', os.path.join(w2.OUT, 'ipa_maps.txt'),
                            '-f', name, '-q', '-r', rep], capture_output=True, text=True, env=ENV, timeout=90)
    except subprocess.TimeoutExpired:
        return 'TIMEOUT'
    row = w2.read_report(rep).get(name, {})
    return row.get('verdict', 'UNTESTED')


def executed_lines(name, src_path):
    d = os.path.join(w2.BUILD, 'mut')
    exe = os.path.join(d, name + '.cov')
    flags = ['-fprofile-instr-generate', '-fcoverage-mapping']
    o, e = w2.obj(src_path, w2.PP_CFLAGS, flags)
    if not o:
        return None
    _, errs = w2.build({name: src_path}, exe, extra_flags={name: flags})
    prof = os.path.join(d, name + '.profraw')
    env = dict(ENV, LLVM_PROFILE_FILE=prof)
    subprocess.run([exe, w2.all_cases(), '-a', os.path.join(w2.OUT, 'ipa_maps.txt'), '-f', name, '-q'],
                   capture_output=True, text=True, env=env, timeout=600)
    pd = os.path.join(d, name + '.profdata')
    subprocess.run(['xcrun', 'llvm-profdata', 'merge', '-sparse', prof, '-o', pd], check=True)
    out = subprocess.run(['xcrun', 'llvm-cov', 'show', exe, '-instr-profile', pd, src_path, '-show-line-counts'],
                         capture_output=True, text=True).stdout
    ex = set()
    for l in out.splitlines():
        m = re.match(r'\s*(\d+)\|\s*([0-9.]+[kMG]?)\|', l)
        if m and m.group(2) not in ('0',):
            ex.add(int(m.group(1)))
    return ex


def one(name, per):
    sp = srcfile(name)
    src = open(sp).read()
    ex = executed_lines(name, sp)
    a, b = body_range(src, name)
    res = dict(file=os.path.relpath(sp, w2.ROOT), mutants=0, killed=0, executed_lines=len(ex or ()), log=[])
    if not ex:
        res['note'] = 'no executed lines (coverage build failed or no case reached it)'
        return name, res
    # spans never mutated: comments, string literals, and the pp_call arity argument
    skip = [(m.start(), m.end()) for m in re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:[^"\\]|\\.)*"', src, re.S)]
    skip += [(m.start(1), m.end(1)) for m in re.finditer(r'pp_call_\w\([^,]+, "[a-z]*", "[^"]*", (\d+)', src)]
    def skipped(pos):
        return any(x <= pos < y for x, y in skip)
    sites = []
    for k, (pat, rep) in enumerate(OPS):
        for m in re.finditer(pat, src[a:b]):
            pos = a + m.start()
            line = src[:pos].count('\n') + 1
            if line in ex and not skipped(pos):
                sites.append((k, pos, a + m.end(), line))
    random.Random(name).shuffle(sites)
    d = os.path.join(w2.BUILD, 'mut')
    for n, (k, s, e, line) in enumerate(sites[:per]):
        pat, rep = OPS[k]
        frag = src[s:e]
        if k == len(OPS) - 1:      # drop a 32-bit store: pp_st_X32(a, v) -> (void)(v)  (keep side effects of v)
            j = src.find(';', s)
            call = src[s:j]
            mm = re.match(r'pp_st_[us]32\((.*)\)$', call, re.S)
            if not mm:
                continue
            depth, cut = 0, None
            for ci, ch in enumerate(mm.group(1)):
                depth += ch in '(['
                depth -= ch in ')]'
                if ch == ',' and depth == 0:
                    cut = ci
                    break
            if cut is None:
                continue
            new = '(void)(%s)' % mm.group(1)[cut + 1:]
            mut = src[:s] + new + src[j:]
            desc = 'drop store line %d' % line
        else:
            new = re.sub(pat, rep, frag, count=1)
            mut = src[:s] + new + src[e:]
            desc = '%r -> %r line %d' % (frag, new, line)
        mc = os.path.join(d, '%s_m%d.c' % (name, n))
        open(mc, 'w').write(mut)
        o, err = w2.obj(mc, w2.PP_CFLAGS)
        if not o:
            continue
        exe, errs = w2.build({name: mc}, os.path.join(d, '%s_m%d.oracle' % (name, n)), jobs=1)
        if errs:
            continue
        v = run_cases(exe, name, 'm%d' % n)
        killed = v != 'PASS'
        res['mutants'] += 1
        res['killed'] += killed
        res['log'].append('%s: %s (%s)' % (desc, 'killed' if killed else 'SURVIVED', v))
    return name, res


def main():
    a = sys.argv[1:]
    per = int(a[a.index('--per') + 1]) if '--per' in a else 6
    nj = int(a[a.index('-j') + 1]) if '-j' in a else max(1, (os.cpu_count() or 4) // 2)
    a = [x for i, x in enumerate(a) if not x.startswith('-') and (i == 0 or a[i - 1] not in ('--per', '-j'))]
    os.makedirs(os.path.join(w2.BUILD, 'mut'), exist_ok=True)
    if not a:
        rp = w2.read_report(os.path.join(w2.BUILD, 'test', 'report.tsv'))
        a = [n for n, r in rp.items() if r['verdict'] == 'PASS']
    mp = os.path.join(w2.OUT, 'mutation.json')
    out = json.load(open(mp)) if os.path.exists(mp) else {}
    with concurrent.futures.ThreadPoolExecutor(nj) as ex:
        for name, res in ex.map(lambda n: one(n, per), a):
            out[name] = res
            print('%-28s %d/%d mutants killed (executed lines %d)' % (name, res['killed'], res['mutants'], res['executed_lines']), flush=True)
    json.dump(out, open(mp, 'w'), indent=1, sort_keys=True)


if __name__ == '__main__':
    main()
