#!/usr/bin/env python3
"""mutgate_w2.py — executed-line mutation pass over the VALIDATED functions of a
wave-2 batch, through the SAME shared-driver evidence oracle that judged them
(; the wave-1 pass is tools/port/mutgate.py).

  mutgate_w2.py BATCH[,BATCH..] [--per N] [--jobs J] [--names a,b,..]
      -> <batch build>/evidence/mutation_gate.json   (read by tools/port/report.py)

Inputs: the batch's last `game/tests/oracle_<batch>/test.sh` run, i.e.
$GC_BUILD_DIR/wave2-<batch>/*/evidence/ with report.tsv, cases_all.txt and the
manifest tools/port/w2_evidence.sh writes (objs.txt: link objects; opts.txt:
oracle options; batch_dir.txt; env.txt: M64CTL / W2CAP).

Per VALIDATED function (verdict PASS, evidence VALIDATED):
1. its source (gen/ or overrides/ of the batch: the file defining
   pp_info_<name>) and exact compile command (`make -n -B` of the batch oracle);
2. executed lines: that one file recompiled with -fprofile-instr-generate
   -fcoverage-mapping, linked with the batch's other objects + the shared driver,
   run over the function's own case lines, llvm-cov -> executed lines of the
   body (pp_NAME up to pp_thunk_NAME);
3. tools/port/mutate.py operators at sites on executed lines, up to --per per
   function, round-robin over distinct lines (same selection as mutgate.py);
   an object byte-identical to the original is EQUIVALENT (not counted);
4. relink, run the function's case lines with -X: killed = FAIL, crash, timeout.
"""
import concurrent.futures, hashlib, json, os, re, shlex, subprocess, sys, time, glob

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')   # the tree: game (default) | a path to a scratch copy (tools/refactor/tree.sh)
GCN = os.path.basename(os.path.normpath(GCT))
TMP = os.environ.get('TMPDIR', '/tmp')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(TMP, GCN + '-build')).rstrip('/')
sys.path.insert(0, HERE)
from mutate import OPS  # noqa: E402
import fnbody  # noqa: E402
TIMEOUT = int(os.environ.get('MUT_TIMEOUT', '300'))


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def body(src, name):
    """[i, j) = the port's own code in SRC (mutation sites and executed lines are counted only there).
    Generated ports (origin 'g' in `pp_info_NAME`): from the definition of pp_NAME up to the thunk. Hand
    overrides (origin 'o'; e.g. world dust_cloud_effect, particles_update): the whole file from the end of the
    #include block up to the thunk, so their static helpers count too. (The generator's comment
    "mechanically ported" used to tell the two apart; the readability rewrite replaced it, so the origin letter
    of the port's own registry entry and the definition found by name (tools/port/fnbody.py) do.)"""
    j = src.find('\nPPRet pp_thunk_%s' % name)
    if j < 0:
        j = len(src)
    if fnbody.port_origin(src, name) == 'g':
        span = fnbody.body_span(src, name)
        if span and span[0] < j:
            return span[0], j
    i = 0
    for m in re.finditer(r'(?m)^[ \t]*#[ \t]*include\b.*$', src[:j]):
        i = m.end()
    return i, j


def compile_cmds(D, B):
    """source path -> (argv, object) from the batch oracle's make -n -B"""
    out = sh(['make', '-n', '-B', '-C', D, 'BUILD=' + B, 'oracle']).stdout
    res = {}
    for line in out.splitlines():
        if ' -c ' not in line or ' -o ' not in line:
            continue
        try:
            argv = shlex.split(line)
        except ValueError:
            continue
        if '-c' not in argv or '-o' not in argv:
            continue
        src = argv[argv.index('-c') + 1]
        obj = argv[argv.index('-o') + 1]
        if not os.path.isabs(src):
            src = os.path.join(D, src)
        res[os.path.realpath(src)] = (argv, obj)
    return res


def with_io(argv, src, obj, extra=()):
    a = list(argv)
    a[a.index('-c') + 1] = src
    a[a.index('-o') + 1] = obj
    return a[:1] + list(extra) + a[1:]


class Batch:
    def __init__(self, b):
        cand = sorted(glob.glob(os.path.join(GCB, 'wave2-%s/*/evidence/report.tsv' % b)), key=os.path.getmtime)
        if not cand:
            sys.exit('mutgate_w2: no evidence report for %s (run game/tests/oracle_%s/test.sh)' % (b, b))
        self.name = b
        self.E = os.path.dirname(cand[-1])
        self.B = os.path.dirname(self.E)
        for f in ('objs.txt', 'opts.txt', 'batch_dir.txt', 'env.txt'):
            if not os.path.exists(os.path.join(self.E, f)):
                sys.exit('mutgate_w2: %s/%s missing (re-run game/tests/oracle_%s/test.sh: w2_evidence.sh writes it)' % (self.E, f, b))
        self.D = open(os.path.join(self.E, 'batch_dir.txt')).read().strip()
        self.objs = open(os.path.join(self.E, 'objs.txt')).read().split()
        self.opts = [l for l in open(os.path.join(self.E, 'opts.txt')).read().split('\n') if l]
        self.env = dict(os.environ, ROOT=ROOT)
        for l in open(os.path.join(self.E, 'env.txt')):
            if '=' in l and l.strip().split('=', 1)[1]:
                k, v = l.strip().split('=', 1)
                self.env[k] = v
        self.known = os.path.join(self.E, 'known.txt')
        self.oracle_o = os.path.join(self.E, 'oracle.o')
        self.cmds = compile_cmds(self.D, self.B)
        self.rep = {}
        for l in open(os.path.join(self.E, 'report.tsv')).readlines()[1:]:
            t = l.rstrip('\n').split('\t')
            self.rep[t[0]] = t
        self.per_fn = {}
        for l in open(os.path.join(self.E, 'cases_all.txt')):
            t = l.split()
            if len(t) > 2 and not l.startswith('#'):
                self.per_fn.setdefault(t[1], []).append(l)
        self.srcmap = {}
        for src in self.cmds:
            if not src.startswith(os.path.realpath(GCT)):   # the ports live in the subsystem directories of the tree, not under the batch directory
                continue
            try:
                txt = open(src).read()
            except OSError:
                continue
            for m in re.finditer(r'const PPPortInfo pp_info_(\w+)\s*=', txt):
                self.srcmap.setdefault(m.group(1), src)
        # overrides win over gen (the batch links the override instead)
        for n, src in list(self.srcmap.items()):
            ov = [s for s in self.cmds if '/overrides/' in s and os.path.basename(s) == n + '.c']
            if ov:
                self.srcmap[n] = ov[0]

    def oracle_args(self, cases, name):
        return [cases, '-f', name, '-k', self.known, '-z', os.path.join(HERE, 'data/fninfo.tsv'), '-q'] + self.opts


def executed_lines(bt, name, src, wd):
    argv, obj = bt.cmds[src]
    io = os.path.join(wd, 'cov.o')
    if sh(with_io(argv, src, io, ['-fprofile-instr-generate', '-fcoverage-mapping'])).returncode:
        return None
    exe = os.path.join(wd, 'cov_oracle')
    objs = [o for o in bt.objs if os.path.realpath(o) != os.path.realpath(obj)]
    if sh(['cc', '-fprofile-instr-generate', '-o', exe] + objs + [io, bt.oracle_o, '-lz', '-lm']).returncode:
        return None
    raw = os.path.join(wd, 'cov.profraw')
    if os.path.exists(raw):
        os.unlink(raw)
    cases = os.path.join(wd, 'cases.txt')
    env = dict(bt.env, LLVM_PROFILE_FILE=raw)
    try:
        subprocess.run([exe] + bt.oracle_args(cases, name), capture_output=True, env=env, timeout=TIMEOUT * 4)
    except subprocess.TimeoutExpired:
        return None
    pd = os.path.join(wd, 'cov.profdata')
    sh(['xcrun', 'llvm-profdata', 'merge', '-o', pd, raw])
    out = sh(['xcrun', 'llvm-cov', 'export', '-format=lcov', '-instr-profile', pd, exe, src]).stdout
    txt = open(src).read()
    i, j = body(txt, name)
    a, b = txt[:i].count('\n') + 1, txt[:j].count('\n') + 1
    ex, code, cur = set(), 0, None
    for l in out.splitlines():
        if l.startswith('SF:'):
            cur = os.path.realpath(l[3:])
        elif l.startswith('DA:') and cur == os.path.realpath(src):
            ln, c = (int(x) for x in l[3:].split(',')[:2])
            if a <= ln < b:
                code += 1
                if c > 0:
                    ex.add(ln)
    return ex, code


def one(job):
    bt, name, per, wid = job
    src = bt.srcmap.get(name)
    res = {'sites_total': 0, 'sites_executed': 0, 'mutants': 0, 'killed': 0, 'equivalent': 0, 'log': [], 'source': src}
    if not src or src not in bt.cmds:
        res['log'].append('no source/compile command found')
        return name, res
    wd = os.path.join(bt.E, 'mutgate', 'w%d' % wid)
    os.makedirs(wd, exist_ok=True)
    open(os.path.join(wd, 'cases.txt'), 'w').writelines(bt.per_fn.get(name, []))
    el = executed_lines(bt, name, src, wd)
    if el is None:
        res['log'].append('coverage build/run failed')
        return name, res
    exe_lines, res['code_lines'] = el
    res['executed_lines'] = len(exe_lines)
    txt = open(src).read()
    i, j = body(txt, name)
    sites = []
    for k, (pat, _) in enumerate(OPS):
        for m in re.finditer(pat, txt[i:j]):
            a = i + m.start()
            sites.append((txt[:a].count('\n') + 1, k, a, i + m.end()))
    sites.sort(key=lambda s: (s[0], s[2], s[1]))
    ex = [s for s in sites if s[0] in exe_lines]
    res['sites_total'], res['sites_executed'] = len(sites), len(ex)
    bylines = {}
    for s in ex:
        bylines.setdefault(s[0], []).append(s)
    order = sorted(bylines, key=lambda ln: hashlib.md5(('%s:%d' % (name, ln)).encode()).hexdigest())
    pick = []
    while len(pick) < per and any(bylines[ln] for ln in order):
        for ln in order:
            if bylines[ln] and len(pick) < per:
                pick.append(bylines[ln].pop(0))
    argv, obj = bt.cmds[src]
    base = os.path.basename(src)
    inc = ['-I', os.path.dirname(src)]
    oc = os.path.join(wd, 'o', base)
    os.makedirs(os.path.dirname(oc), exist_ok=True)
    open(oc, 'w').write(txt)
    orig_o = os.path.join(wd, 'orig.o')
    sh(with_io(argv, oc, orig_o, inc))
    orig = open(orig_o, 'rb').read() if os.path.exists(orig_o) else b''
    objs = [o for o in bt.objs if os.path.realpath(o) != os.path.realpath(obj)]
    cases = os.path.join(wd, 'cases.txt')
    for ln, k, a, b in pick:
        pat, rep = OPS[k]
        new = re.sub(pat, rep, txt[a:b], count=1)
        mc = os.path.join(wd, 'm', base)
        os.makedirs(os.path.dirname(mc), exist_ok=True)
        open(mc, 'w').write(txt[:a] + new + txt[b:])
        mo, exe = os.path.join(wd, 'm.o'), os.path.join(wd, 'oracle')
        if sh(with_io(argv, mc, mo, inc)).returncode:
            continue
        what = '%r -> %r line %d' % (txt[a:b], new, ln)
        if open(mo, 'rb').read() == orig:
            res['equivalent'] += 1
            res['log'].append(what + ': EQUIVALENT (identical object)')
            continue
        lk = sh(['cc', '-o', exe] + objs + [mo, bt.oracle_o, '-lz', '-lm'])
        if lk.returncode:
            res['log'].append(what + ': LINK ERROR ' + lk.stderr[:200])
            continue
        try:
            r = subprocess.run([exe] + bt.oracle_args(cases, name) + ['-X'], capture_output=True, text=True,
                               env=bt.env, timeout=TIMEOUT)
            killed = r.returncode != 0
            why = 'killed' if 'FAIL' in r.stdout and killed else ('killed (crash rc=%d)' % r.returncode if killed else 'SURVIVED')
        except subprocess.TimeoutExpired:
            killed, why = True, 'killed (timeout)'
        res['mutants'] += 1
        res['killed'] += killed
        res['log'].append('%s: %s' % (what, why))
    return name, res


def main():
    a = sys.argv[1:]
    if not a or a[0].startswith('-'):
        sys.exit(__doc__)
    per = int(a[a.index('--per') + 1]) if '--per' in a else 8
    jobs = int(a[a.index('--jobs') + 1]) if '--jobs' in a else min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4")))
    want = a[a.index('--names') + 1].split(',') if '--names' in a else None
    for b in a[0].split(','):
        t0 = time.time()
        bt = Batch(b)
        names = sorted(n for n, t in bt.rep.items() if t[3] in ('PASS', 'XPASS') and t[14] == 'VALIDATED')
        if want:
            names = [n for n in names if n in want]
        outp = os.path.join(bt.E, 'mutation_gate.json')
        out = json.load(open(outp)) if os.path.exists(outp) else {}
        import queue
        slots = queue.Queue()
        for w in range(jobs):
            slots.put(w)

        def run(n):
            w = slots.get()          # a worker dir is used by one job at a time
            try:
                return one((bt, n, per, w))
            finally:
                slots.put(w)
        out_new = {}
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            for n, res in ex.map(run, sorted(names, key=lambda n: -len(bt.per_fn.get(n, [])))):
                out_new[n] = res
        out.update(out_new)
        json.dump(out, open(outp, 'w'), indent=0)
        m = sum(out[n]['mutants'] for n in names if n in out)
        k = sum(out[n]['killed'] for n in names if n in out)
        print('mutation wave2/%s: %d functions, %d/%d mutants killed (%.0f%%) on executed lines -> %s (%.0fs)'
              % (b, len(names), k, m, 100.0 * k / max(m, 1), outp, time.time() - t0))
        # durable copy, read by report.py when a build dir has none
        subprocess.run([sys.executable, os.path.join(HERE, 'mutarchive.py'), '--part', 'wave2-%s=%s' % (b, outp)])


if __name__ == '__main__':
    main()
