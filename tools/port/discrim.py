#!/usr/bin/env python3
"""discrim.py — discriminating contexts for weakly pinned functions (docs/059 sec. 4).

  discrim.py [--below 0.8] [--keep K] [--jobs J] [--oracle EXE] [--names a,b] [--subsys s,..]
      -> game/tests/oracle/test/cases_gate.txt           (gating; picked up by gather_cases.py)
         game/tests/oracle/test/cases_gate_findings.txt  (C != ROM on a perturbed state; GATED since
                                                        docs/059 sec. 8: classify with xfail=TAG + known_failures.txt)

For every function whose executed-line kill rate ($GCB/ported/mutation_gate.json)
is below --below, starting from its REAL contexts in $GCB/ported/cases_all.txt
(capture hits split into single-hit lines, direct and entry calls):
  1. record what the ROM code reads and writes and its arguments (oracle -R);
  2. candidates, each fed identically to the ROM (mipsi) and to the C port:
     poison  the words the ROM writes (+ the next word) are set to 0x5A5A5A5A
             first, so a store of a wrong value / to a wrong offset becomes
             visible even where the real state already held the stored value;
     read    one data word the ROM reads is changed (+-1, 0, sign, x2 / float
             x2, -x, 0, +1.0): another branch / another arithmetic result;
     arg     one argument (direct) / entry register (capture, entry) changed;
     Excluded: the game code image, reads below 0x80140000 that are identical
     in 8 reference dumps (code/rodata/constant tables), oracle scratch
     (caller stack), double-word FP loads, and states that touch KSEG1.
  3. a candidate is kept if the ROM runs it cleanly, the C port agrees, and the
     ROM's output (changed bytes + return, oracle -S) is new for that function
     (up to --keep, round-robin over kinds). C != ROM -> findings file.
Same idea as coverage/2/tools/pert.py, driven by the shared oracle for every
subsystem and targeted at mutation survivors.
"""
import concurrent.futures, gzip, json, os, random, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  (docs/133: where a porting-era path of ported/ lives in game/)
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')


def PP(rel):
    """game/ path of a porting-era path relative to ported/ (tools/refactor/layout_map.tsv)"""
    return layout.path(GCT, 'ported/' + rel)


P = os.path.join(GCT, 'tests/oracle')      # the wave-1 oracle suite (ported/ before docs/133)
RT = os.path.join(GCT, 'runtime')
TMP = os.environ.get('TMPDIR', '/tmp')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(TMP, 'game-build')).rstrip('/')
B = os.path.join(GCB, 'ported')
WD = os.path.join(B, 'discrim')
OUT = os.path.join(P, 'test/cases_gate.txt')
FIND = os.path.join(P, 'test/cases_gate_findings.txt')
OPTS = ['-a', os.path.join(P, 'test/ipa_maps.txt'), '-A', os.path.join(P, 'test/capture_maps.txt'), '-s', os.path.join(P, 'test/os_stubs.txt'),
        '-z', os.path.join(HERE, 'data/fninfo.tsv'), '-q']
REFDUMPS = ['game/frontend/fixtures/title.bin.gz', 'game/frontend/fixtures/mainmenu.bin.gz',
            'game/battle/fixtures/race_t1.bin.gz', 'game/battle/fixtures/battle_start.bin.gz',
            'game/tests/oracle/coverage/2/fixtures/su_r.bin.gz', 'game/tests/oracle/coverage/2/fixtures/t6_go.bin.gz',
            'game/tests/oracle/coverage/2/fixtures/at_100.bin.gz', 'game/battle/fixtures/battle_k3.bin.gz']
_inv = None
SIGX = {}   # (casefile, line, hit) -> (ROM-written compared bytes, branch outcomes 'k[tfb],..')


def load(path):
    d = gzip.open(path).read()[:0x800000]
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d)
        b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]
        d = bytes(b)
    return d


def invariant(addr, sz):
    global _inv
    if _inv is None:
        _inv = [load(os.path.join(ROOT, p)) for p in REFDUMPS if os.path.exists(os.path.join(ROOT, p))]
    p = addr & 0x7FFFFF
    v = _inv[0][p:p + sz]
    return all(d[p:p + sz] == v for d in _inv[1:])


def f2u(f):
    try:
        return struct.unpack('>I', struct.pack('>f', f))[0]
    except (OverflowError, struct.error):
        return 0x7F7FFFFF if f > 0 else 0xFF7FFFFF      # largest finite float


def u2f(u):
    return struct.unpack('>f', struct.pack('>I', u))[0]


def run(exe, cfile, name, extra=()):
    r = subprocess.run([exe, cfile, '-f', name, '-S'] + OPTS + list(extra), capture_output=True, text=True,
                       env=dict(os.environ, ROOT=ROOT), timeout=1800)
    sigs = {}
    for l in r.stdout.splitlines():
        if l.startswith('SIG '):
            t = l.split()
            sigs[(int(t[1]), int(t[2]))] = (t[3], t[4], int(t[5].split('=')[1]))
            ext = dict(x.split('=', 1) for x in t[6:] if '=' in x)
            SIGX[(cfile, int(t[1]), int(t[2]))] = (int(ext.get('chg', '0')), ext.get('br', '-'))
    return sigs


def bases(lines):
    """single-hit real contexts: capture lines split per hit (maxh 1, skip k)"""
    out = []
    for l in lines:
        t = l.split()
        if t[0] in ('loop',) or ' patch=' in l or ' regs=' in l:
            continue
        if t[0] in ('capture', 'capos'):
            try:
                n = int(t[4]); s0 = int(t[5]) if len(t) > 5 and t[5].isdigit() else 0
            except ValueError:
                continue
            rest = [x for x in t[5 + (1 if len(t) > 5 and t[5].isdigit() else 0):]]
            for k in range(min(n, 4)):
                out.append(' '.join(t[:4] + ['1', str(s0 + k)] + rest))
        else:
            out.append(l)
    return out


def templ(l):
    """back to the portable placeholders of the case files (gather_cases.py expands them)"""
    reps = [(os.path.join(GCB, 'ported/cov2/variants'), '${COV2VAR}'), (os.path.join(GCB, 'cov1/patched'), '${COV1_PATCHED}'),
            (os.environ.get('M64CTL', '/tmp/m64ctl'), '${M64CTL}'), (ROOT, '${ROOT}')]
    w2 = os.environ.get('W2CAP')
    if w2:
        reps.insert(0, (w2, '${W2CAP}'))
    for a, b in reps:
        l = l.replace(a + '/', b + '/')
    return l


def gen_cands(name, lines, exe, wd=None, npick=8, transplant=()):
    """real single-hit contexts of `name` (+ direct lines transplanted onto the
    dumps in `transplant`), their ROM read/write sets, and the perturbation
    candidates. Returns (pick, bsig, cands, nreal) or None (pick[nreal:] = transplants)."""
    wd = wd or os.path.join(WD, name)
    os.makedirs(wd, exist_ok=True)
    rnd = random.Random(name)
    bl = bases(lines)
    rnd.shuffle(bl)
    # diverse dumps first
    seen, pick = set(), []
    for l in bl:
        d = l.split()[2]
        if d not in seen:
            seen.add(d); pick.append(l)
    pick += [l for l in bl if l not in pick]
    pick = pick[:npick]
    nreal = len(pick)
    for d in transplant:                      # same direct call on another real dump
        for l in bl:
            t = l.split()
            if t[0] in ('direct', 'diros') and t[2] != d:
                pick.append(' '.join(t[:2] + [d] + t[3:]))
                break
    if not pick:
        return None
    bf = os.path.join(wd, 'base.txt')
    open(bf, 'w').write('\n'.join(pick) + '\n')
    rs = os.path.join(wd, 'base.rset')
    bsig = run(exe, bf, name, ['-R', rs])
    R, W, A = {}, {}, {}
    for l in open(rs):
        t = l.rstrip('\n').split('\t')
        key = (int(t[1]), int(t[2]))
        if t[0] == 'R':
            R.setdefault(key, []).append((int(t[3], 16), int(t[4]), int(t[5]), int(t[6], 16)))
        elif t[0] == 'W':
            W.setdefault(key, []).append(int(t[3], 16))
        elif t[0] == 'A':
            A.setdefault(key, []).append((int(t[3]), t[4], int(t[5], 16)))
    cands = []   # (kind, line)
    for i, l in enumerate(pick):
        key = (i + 1, 1)
        if key not in bsig or bsig[key][1] != 'PASS':
            continue
        mm = bsig[key][2]
        base_l = l
        t = l.split()
        mode = t[0]
        ws = sorted({a for a in W.get(key, []) if (a & 0x1FFFFFFF) < 0x800000})
        if ws:
            ops = ['w:%08X:5A5A5A5A' % a for a in ws[:48]]
            cands.append(('poison', base_l + ' patch=' + ','.join(ops), mm))
            nb = sorted({a + 4 for a in ws[:48]} - set(ws))
            if nb:
                cands.append(('poison', base_l + ' patch=' + ','.join(ops + ['w:%08X:A5A5A5A5' % a for a in nb[:48]]), mm))
            for a in ws[:6]:
                cands.append(('poison', base_l + ' patch=w:%08X:00000000' % a, mm))
                cands.append(('poison', base_l + ' patch=w:%08X:FFFFFFFF' % a, mm))
        reads = []
        for (a, sz, fp, v) in R.get(key, []):
            p = a & 0x1FFFFFFF
            if p >= 0x800000 or fp == 2 or (0x80000400 <= a < 0x80110000):
                continue
            if a < 0x80140000 and invariant(a, sz):
                continue
            reads.append((a, sz, fp, v))
        rnd.shuffle(reads)
        for (a, sz, fp, v) in reads[:24]:
            if fp == 1 or (sz == 4 and 0x3C000000 <= v < 0x48000000 or 0xBC000000 <= v < 0xC8000000):
                f = u2f(v)
                vals = [f2u(f * 2.0), f2u(-f), 0, f2u(f + 1.0), f2u(f * 0.5)]
                k = 'w'
            else:
                m = (1 << (8 * sz)) - 1
                vals = [(v + 1) & m, (v - 1) & m, 0, v ^ (1 << (8 * sz - 1)), (v << 1) & m, m]
                k = {1: 'b', 2: 'h', 4: 'w'}[sz]
            for nv in vals[:4]:
                if nv != v:
                    cands.append(('read', base_l + ' patch=%s:%08X:%X' % (k, a, nv), mm))
        args = A.get(key, [])
        if mode in ('direct', 'diros'):
            toks = t[3:]
            ai = [j for j, x in enumerate(toks) if '=' not in x]
            for j in ai[:6]:
                x = toks[j]
                try:
                    if x.startswith('f:'):
                        f = float(x[2:])
                        if abs(f) > 1e38 or f != f:
                            continue
                        alts = ['f:%r' % (f * 2), 'f:%r' % (-f), 'f:0.0', 'f:%r' % (f + 1)]
                    elif x.startswith(('d:', '*')):
                        continue
                    else:
                        v = int(x, 0); alts = [hex((v + 1) & 0xFFFFFFFF), hex((v - 1) & 0xFFFFFFFF), '0']
                except ValueError:
                    continue
                for alt in alts:
                    nt = list(toks); nt[j] = alt
                    cands.append(('arg', ' '.join(t[:3] + nt), mm))
        elif mode in ('capture', 'capos') and 'args=' not in l:
            for (idx, kind, v) in args[:4]:
                if kind == 'i' and idx < 4:
                    reg = 'a%d' % idx
                    for nv in ((v + 1) & 0xFFFFFFFF, (v - 1) & 0xFFFFFFFF, 0):
                        cands.append(('arg', base_l + ' regs=%s:%X' % (reg, nv), mm))
    return pick, bsig, cands, nreal


def one(job):
    name, lines, keep, exe, sig_txt = job
    wd = os.path.join(WD, name)
    g = gen_cands(name, lines, exe, wd)
    if g is None:
        return name, [], [], {'bases': 0}
    pick, bsig, cands, _ = g
    known = {v[0] for v in bsig.values()}
    # group by base line so the oracle's capture entry cache applies
    if not cands:
        return name, [], [], {'bases': len(pick), 'cands': 0}
    cf = os.path.join(wd, 'cands.txt')
    open(cf, 'w').write('\n'.join(c[1] for c in cands) + '\n')
    csig = run(exe, cf, name)
    keepl, finds, byk = [], [], {}
    for i, (kind, l, mm) in enumerate(cands):
        s = csig.get((i + 1, 1))
        if not s:
            continue                       # ROM faulted / no hit: no evidence
        h, v, m = s
        if m and not mm:
            continue                       # KSEG1 artifact
        if v == 'FAIL':
            finds.append(templ(l))
            continue
        if h in known:
            continue
        known.add(h)
        byk.setdefault(kind, []).append(l)
    order = ['poison', 'read', 'arg']
    while len(keepl) < keep and any(byk.get(k) for k in order):
        for k in order:
            if byk.get(k) and len(keepl) < keep:
                keepl.append(templ(byk[k].pop(0)) + '  # discrim %s' % k)
    return name, keepl, finds, {'bases': len(pick), 'cands': len(cands), 'kept': len(keepl), 'findings': len(finds)}


def main():
    a = sys.argv[1:]
    below = float(a[a.index('--below') + 1]) if '--below' in a else 0.8
    keep = int(a[a.index('--keep') + 1]) if '--keep' in a else 40
    jobs = int(a[a.index('--jobs') + 1]) if '--jobs' in a else min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4")))
    exe = a[a.index('--oracle') + 1] if '--oracle' in a else os.path.join(B, 'oracle')
    mut = json.load(open(os.path.join(B, 'mutation_gate.json')))
    man = json.load(open(PP('gen/manifest.json')))['functions']
    if '--names' in a:
        names = a[a.index('--names') + 1].split(',')
    else:
        names = [n for n, r in mut.items() if r.get('mutants') and r['killed'] / r['mutants'] < below]
    if '--subsys' in a:
        want = a[a.index('--subsys') + 1].split(',')
        names = [n for n in names if man.get(n, {}).get('subsystem') in want]
    per = {}
    for l in open(os.path.join(B, 'cases_all.txt')):
        if l.startswith('#'):
            continue
        t = l.split()
        if len(t) > 2 and t[1] in names and '# discrim' not in l:
            per.setdefault(t[1], []).append(l.rstrip('\n'))
    old = {}
    if os.path.exists(OUT):
        for l in open(OUT):
            if l.startswith('#') or not l.strip():
                continue
            old.setdefault(l.split()[1], []).append(l.rstrip('\n'))
    oldf = {}
    if os.path.exists(FIND):
        for l in open(FIND):
            if not l.startswith('#') and l.strip():
                oldf.setdefault(l.split()[1], []).append(l.rstrip('\n'))
    # gating real contexts never include our own previous discrim lines
    jl = [(n, per.get(n, []), keep, exe, None) for n in names if per.get(n)]
    stats = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for name, kl, fl, st in ex.map(one, jl):
            old[name] = kl
            # a regenerated finding keeps the xfail=TAG it was classified with
            # (known_failures.txt NAME@TAG); a new one is untagged and FAILS the
            # gate until it is fixed or classified (docs/059 sec. 8)
            tags = {re.sub(r' xfail=\S+', '', l): re.search(r' xfail=\S+', l).group(0)
                    for l in oldf.get(name, []) if ' xfail=' in l}
            oldf[name] = [l + tags[l] if l in tags else l for l in fl]
            stats[name] = st
            print('%-28s bases %d cands %d kept %d findings %d' % (name, st.get('bases', 0), st.get('cands', 0),
                                                                   st.get('kept', 0), st.get('findings', 0)), flush=True)
    with open(OUT, 'w') as o:
        o.write('# GENERATED by tools/port/discrim.py — discriminating contexts for weakly pinned functions (docs/059).\n'
                '# Each line is a REAL context (capture hit / direct / entry call on a real dump) with ONE perturbation,\n'
                '# fed identically to the ROM (mipsi) and the C port: poison = written words pre-set to 5A5A5A5A,\n'
                '# read = one data word the ROM reads changed, arg = one argument / entry register changed.\n'
                '# Kept only if the ROM runs cleanly, C agrees, and the ROM output is new for the function.\n')
        for n in sorted(old):
            for l in old[n]:
                o.write(l + '\n')
    with open(FIND, 'w') as o:
        o.write('# GENERATED by tools/port/discrim.py — perturbed real states where the C port != ROM (findings).\n'
                '# GATED (docs/059 sec. 8): each line fails unless it carries xfail=TAG and game/tests/oracle/known_failures.txt\n'
                '# lists NAME@TAG with the reason. Fix the port or classify; tags survive a re-run of discrim.py.\n')
        for n in sorted(oldf):
            for l in oldf[n]:
                o.write(l + '\n')
    json.dump(stats, open(os.path.join(B, 'discrim_stats.json'), 'w'), indent=1)
    print('wrote %s (%d lines), %s (%d findings)' % (OUT, sum(len(v) for v in old.values()), FIND,
                                                     sum(len(v) for v in oldf.values())))


if __name__ == '__main__':
    main()
