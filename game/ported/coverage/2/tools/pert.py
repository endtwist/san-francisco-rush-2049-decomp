#!/usr/bin/env python3
"""pert.py — perturbed-real-state oracle cases for coverage group 2.

For each function: take its existing REAL contexts (capture hits / direct
calls in $B/cov2/cases_all.txt), record what the ROM code reads in each
(oracle2 -R), and generate candidates that change 1-3 of those values (or a
direct call's arguments) — the same patched state is given to the ROM code
(mipsi) and to the C port by oracle2 (patch=..., applied at the real call's
entry for captures). Candidates the ROM runs cleanly whose ROM output
(changed bytes + return, oracle2 -S) differs from every base context and from
every already-kept candidate are kept, up to --keep per function, in
cases_pert.txt (the file is rewritten per function; other functions' lines
are kept). Any candidate where the C port disagrees with the ROM is a finding: written
to cases_pert_findings.txt (not to cases_pert.txt), listed in reports.

Excluded from perturbation: reads in the game code image (0x80086A50-0x8010FD7C)
and reads below 0x80140000 whose value is identical in every reference dump
(code/rodata/constant tables), and double-word FP loads.

  pert.py [--n N] [--keep K] [--jobs J] NAME... | --names-file F
"""
import concurrent.futures, gzip, json, os, random, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../..'))
P = os.path.join(ROOT, 'gamecore/ported')
TMP = os.environ.get('TMPDIR', '/tmp')
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(TMP, 'gamecore-build')), 'ported')
VAR = os.path.join(B, 'cov2', 'variants')
O2 = os.path.join(B, 'cov2', 'oracle2', 'oracle2')
WD = os.path.join(B, 'cov2', 'pert')
OUT = os.path.join(COV, 'cases_pert.txt')
FIND = os.path.join(COV, 'cases_pert_findings.txt')
REFDUMPS = ['gamecore/frontend/fixtures/title.bin.gz', 'gamecore/frontend/fixtures/mainmenu.bin.gz',
            'gamecore/battle/fixtures/race_t1.bin.gz', 'gamecore/battle/fixtures/battle_start.bin.gz',
            'gamecore/ported/coverage/2/fixtures/su_r.bin.gz', 'gamecore/ported/coverage/2/fixtures/t6_go.bin.gz',
            'gamecore/ported/coverage/2/fixtures/st_m64-modes_st_player1.bin.gz',
            'gamecore/ported/coverage/2/fixtures/at_100.bin.gz']


def load(path):
    d = gzip.open(path).read()[:0x800000]
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        d = b''.join(d[i:i + 4][::-1] for i in range(0, len(d), 4))
    return d


_inv = None


def invariant(addr, sz):
    global _inv
    if _inv is None:
        _inv = [load(os.path.join(ROOT, p)) for p in REFDUMPS if os.path.exists(os.path.join(ROOT, p))]
    p = addr & 0x7FFFFF
    v = _inv[0][p:p + sz]
    return all(d[p:p + sz] == v for d in _inv[1:])


def f2u(f):
    return struct.unpack('>I', struct.pack('>f', f))[0]


def u2f(u):
    return struct.unpack('>f', struct.pack('>I', u & 0xFFFFFFFF))[0]


def int_vals(v, sz, rnd):
    m = (1 << (8 * sz)) - 1
    if sz == 4 and 0x80000000 <= v < 0x80840000:      # RDRAM or oracle-stack pointer
        return [0, (v + 4) & m, (v - 4) & m]
    out = [0, 1, (v + 1) & m, (v - 1) & m, v ^ 1, m, (v << 1) & m, v >> 1, 2, 3, 4, 1 << (8 * sz - 1),
           (1 << (8 * sz - 1)) - 1, rnd.randrange(0, m + 1), rnd.randrange(0, 64)]
    # never a KSEG1 word: mipsi treats it as MMIO (reads 0, writes dropped) while the C
    # mirror does not, so such a "pointer" is an oracle artifact, not a game state
    return [x for x in dict.fromkeys(out) if x != v and not (sz == 4 and 0xA0000000 <= x < 0xC0000000)]


def fp_vals(u, rnd):
    f = u2f(u)
    if f != f or abs(f) > 1e30:
        f = 0.0
    out = [0.0, -f, f * 0.5, f * 2, f + 1, f - 1, f * 1.01, f * 0.99, 1.0, 0.5, 1e4, -1e4, f + 100, f - 100,
           rnd.uniform(-2 * abs(f) - 1, 2 * abs(f) + 1)]
    return [x for x in dict.fromkeys(f2u(x) for x in out) if x != u]


def split_line(line):
    body, _, cm = line.partition('#')
    return body.split(), cm.strip()


def run_o2(cfile, name, extra=()):
    r = subprocess.run([O2, cfile, '-a', os.path.join(P, 'test/ipa_maps.txt'), '-f', name, '-q', '-S', '-K'] + list(extra),
                       capture_output=True, text=True, env=dict(os.environ, ROOT=ROOT), timeout=3600)
    sig = {}
    for l in r.stdout.splitlines():
        if l.startswith('SIG '):
            q = l.split()
            mm = int(q[5].split('=')[1]) if len(q) > 5 else 0
            sig[(int(q[1]), int(q[2]))] = (q[3], q[4], mm)
    return sig


def parse_reads(rs):
    """reads.tsv -> ({(line, hit): [(addr, size, fp, value)]} minus excluded addresses,
                     {(line, hit): [(arg index, kind, bits)]})"""
    reads, args, writes = {}, {}, {}
    if not os.path.exists(rs):
        return reads, args, writes
    for l in open(rs):
        q = l.rstrip('\n').split('\t')
        if q[0] == 'A':
            args.setdefault((int(q[1]), int(q[2])), []).append((int(q[3]), q[4], int(q[5], 16)))
            continue
        if q[0] == 'W':
            writes.setdefault((int(q[1]), int(q[2])), []).append(int(q[3], 16))
            continue
        _, ln, hit, a, sz, fp, v = q
        a, sz, fp, v = int(a, 16), int(sz), int(fp), int(v, 16)
        if 0x80086A50 <= a < 0x8010FD7C or fp == 2:
            continue
        if a < 0x80140000 and invariant(a, sz):
            continue
        reads.setdefault((int(ln), int(hit)), []).append((a, sz, fp, v))
    return reads, args, writes


def poison_targets(ws, al):
    """written words worth poisoning: RDRAM, or oracle-stack words within 256 B of a
    pointer argument (caller-frame outputs); plus their +-4/+-8 neighbours"""
    ptrs = [v for (_, k, v) in al if k == 'i' and 0x80800000 <= v < 0x80840000]
    keep = [a for a in ws if a < 0x80800000 or any(p <= a < p + 256 for p in ptrs)]
    keep = [a for a in keep if not (0x80086A50 <= a < 0x8010FD7C)]
    out = list(dict.fromkeys(keep))
    for a in keep:
        for d in (-8, -4, 4, 8):
            if a + d not in out and not (0x80086A50 <= a + d < 0x8010FD7C):
                out.append(a + d)
    return out


_sig = {}


def port_sig(name):
    """the port's argument kinds ("iff"...) from its PPPortInfo"""
    if name not in _sig:
        man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
        src = open(os.path.join(P, man[name]['file'])).read()
        m = re.search(r'pp_info_%s = \{ "[^"]*", 0x[0-9A-Fa-f]+u, "([a-z]*)"' % re.escape(name), src)
        _sig[name] = m.group(1) if m else ''
    return _sig[name]


_proto = {}


def param_types(name):
    """C parameter types of the port ("u8", "s16", "u32", "f32", ...)"""
    if name not in _proto:
        man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
        src = open(os.path.join(P, man[name]['file'])).read()
        m = re.search(r'^[a-z0-9_ ]+ pp_%s\(([^)]*)\);' % re.escape(name), src, re.M)
        ps = m.group(1).split(',') if m and m.group(1).strip() not in ('', 'void') else []
        _proto[name] = [x.strip().split()[0] for x in ps]
    return _proto[name]


def fit(v, typ):
    """an integer argument as the o32 caller passes it for C type typ (narrow types are
    zero/sign-extended: the ROM callee relies on clean upper bits)"""
    bits = {'u8': 8, 's8': 8, 'u16': 16, 's16': 16}.get(typ)
    if not bits:
        return v & 0xFFFFFFFF
    v &= (1 << bits) - 1
    if typ[0] == 's' and v >> (bits - 1):
        v |= 0xFFFFFFFF ^ ((1 << bits) - 1)
    return v


def arg_regs(sig, toks):
    """register holding each C argument at the target's entry (args= map or o32); None = stack"""
    am = next((t[5:] for t in toks if t.startswith('args=')), None)
    if am:
        out = []
        for t in am.split(','):
            out.append(t if re.fullmatch(r'(a[0-3]|s[0-7]|t[0-9]|v[01]|f\d+)', t) else None)
        return out
    out, slot, nf, fp_ok = [], 0, 0, True
    for k in sig:
        if k in 'dl':
            slot = (slot + 1) & ~1
        if k in 'fd' and fp_ok and nf < 2:
            out.append('f%d' % (12 + 2 * nf) if k == 'f' else None)
            nf += 1; slot += 2 if k == 'd' else 1
            continue
        fp_ok = False
        out.append('a%d' % slot if slot < 4 and k in 'if' else None)
        slot += 2 if k in 'dl' else 1
    return out


def mk_op(rd, rnd, rl=()):
    a, sz, fp, v = rd
    # copy: the value of ANOTHER word the ROM read, of the same kind (equalities such as
    # two cars at the same position, an index equal to a count), sometimes +-1 ulp/unit
    same = [r for r in rl if r[2] == fp and r[1] == sz and r[3] != v]
    if same and rnd.random() < 0.3:
        w = (rnd.choice(same)[3] + rnd.choice([0, 0, 0, 1, -1])) & 0xFFFFFFFF
        if sz == 4 and not fp and 0xA0000000 <= w < 0xC0000000:
            return None
        return '%s:%08X:%X' % ({1: 'b', 2: 'h', 4: 'w'}[sz], a, w & ((1 << (8 * sz)) - 1))
    if fp:
        vs = fp_vals(v, rnd)
        return 'w:%08X:%08X' % (a, rnd.choice(vs)) if vs else None
    vs = int_vals(v, sz, rnd)
    return '%s:%08X:%X' % ({1: 'b', 2: 'h', 4: 'w'}[sz], a, rnd.choice(vs)) if vs else None


def isolate(toks, hit):
    """capture line -> the same capture restricted to its hit-th target entry"""
    t = list(toks)
    if t[0] != 'capture':
        return t
    osk = int(t[5]) if len(t) > 5 and re.fullmatch(r'\d+', t[5]) else 0
    rest = [x for x in t[5:] if not re.fullmatch(r'\d+', x)]
    return t[:4] + ['1', str(osk + hit - 1)] + rest


def one(name, base, n, keep, rounds=3):
    """frontier search: round 1 perturbs what the base contexts read (memory, and
    the real arguments: direct-call arguments or a capture's entry registers);
    later rounds extend candidates whose ROM run read NEW addresses (a
    perturbation opened a path) by perturbing those new reads."""
    rnd = random.Random('pert:' + name)
    sig = port_sig(name)
    ptypes = param_types(name)
    wd = os.path.join(WD, name)
    os.makedirs(wd, exist_ok=True)
    bf = os.path.join(wd, 'base.txt')
    open(bf, 'w').write('\n'.join(base) + '\n')
    rs = os.path.join(wd, 'reads0.tsv')
    bsig = run_o2(bf, name, ['-R', rs])
    breads, bargs, bwrites = parse_reads(rs)
    ctxs = sorted(bsig)
    if not ctxs:
        return name, [], {'base_ctx': 0}
    known = set(r[0] for v in breads.values() for r in v)
    seen = set(x[0] for x in bsig.values())
    base_mmio = any(x[2] for x in bsig.values())
    rnd.shuffle(ctxs)
    # frontier: (tokens (hit isolated, no patch/regs), patch ops, reg ops, comment, reads, args, poison words)
    frontier = []
    for (ln, hit) in ctxs[:10]:
        toks, cm = split_line(base[ln - 1])
        frontier.append((isolate(toks, hit), [], [], 'ctx %d/%d%s' % (ln, hit, (' (' + cm + ')') if cm else ''),
                         breads.get((ln, hit), []), bargs.get((ln, hit), []),
                         poison_targets(bwrites.get((ln, hit), []), bargs.get((ln, hit), []))))
    kept, fails, tot, valid, nbnd, npois = [], [], 0, 0, 0, 0

    def emit(t, ops, regs):
        dd = {}
        for o in ops:
            dd.pop(o.split(':')[1], None); dd[o.split(':')[1]] = o
        ops = list(dd.values())
        rr = {}
        for o in regs:
            rr[o.split(':')[0]] = o
        regs = list(rr.values())
        t = [x for x in t if not x.startswith('patch=') and not x.startswith('regs=')]
        return ' '.join(t + (['regs=' + ','.join(regs)] if regs else []) + (['patch=' + ','.join(ops)] if ops else [])), ops, regs

    for rd in range(rounds):
        if not frontier:
            break
        cands, meta = [], []
        per = max(2, (n if rd == 0 else n // 2) // len(frontier))
        for toks, ops0, regs0, cm, rl, al, pw in frontier:
            if rd == 0 and pw:      # poison what the call writes (+ neighbours): wrong store offsets/values show
                for pat in ('5A5A5A5A', '3F8CCCCD'):
                    sel = pw[:24] if pat == '5A5A5A5A' else pw[-24:]
                    line, ops, regs = emit(list(toks), list(ops0) + ['w:%08X:%s' % (a, pat) for a in sel], list(regs0))
                    cands.append(line); meta.append((list(toks), ops, regs, 'poison r1 of ' + cm))
            regmap = arg_regs(sig, toks) if toks[0] == 'capture' else []
            rl_args = [(i, k, v) for (i, k, v) in al if i < len(regmap) and regmap[i]] if toks[0] == 'capture' else []
            for _ in range(per):
                t = list(toks)
                ops, regs = list(ops0), list(regs0)
                r = rnd.random()
                if rd == 0 and t[0] == 'direct' and len(t) > 3 and (not rl or r < 0.3):
                    k = rnd.randrange(3, len(t))
                    a = t[k]
                    if a.startswith('*') or a.startswith('d:') or '=' in a:
                        continue
                    if a.startswith('f:'):
                        f = float(a[2:])
                        t[k] = 'f:%r' % rnd.choice([0.0, -f, f * 2, f * 0.5, f + 1, f - 1, f * 1.01, 1.0, 1e4, -1e4])
                    else:
                        pt = ptypes[k - 3] if k - 3 < len(ptypes) else 'u32'
                        t[k] = hex(fit(rnd.choice(int_vals(int(a, 0) & 0xFFFFFFFF, 4, rnd) or [0]), pt))
                    desc = 'arg%d' % (k - 3)
                elif rd == 0 and rl_args and (not rl or r < 0.3):
                    i, kind, v = rnd.choice(rl_args)
                    vs = fp_vals(v, rnd) if kind == 'f' else int_vals(v, 4, rnd)
                    if not vs:
                        continue
                    nv = rnd.choice(vs)
                    if kind != 'f':
                        nv = fit(nv, ptypes[i] if i < len(ptypes) else 'u32')
                    regs.append('%s:%X' % (regmap[i], nv))
                    desc = 'reg-arg%d' % i
                else:
                    if not rl:
                        continue
                    for _ in range(rnd.choice([1, 1, 1, 1, 2, 2, 3])):
                        op = mk_op(rnd.choice(rl), rnd, rl)
                        if op:
                            ops.append(op)
                    if len(ops) == len(ops0):
                        continue
                    desc = 'pert'
                line, ops, regs = emit(t, ops, regs)
                cands.append(line); meta.append((t, ops, regs, '%s r%d of %s' % (desc, rd + 1, cm)))
        if rd == 0:     # boundary values: a direct argument := a value the ROM read (or +-1 / +-1 ulp)
            for toks, ops0, regs0, cm, rl, al, pw in frontier:
                if toks[0] != 'direct' or len(toks) <= 3:
                    continue
                for _ in range(max(2, per // 3)):
                    t = list(toks)
                    k = rnd.randrange(3, len(t))
                    a = t[k]
                    if a.startswith('*') or a.startswith('d:') or '=' in a:
                        continue
                    if a.startswith('f:'):
                        fr = [u2f(r[3]) for r in rl if r[2] == 1 and r[3] and abs(u2f(r[3])) < 1e30]
                        if not fr:
                            continue
                        f = rnd.choice(fr)
                        t[k] = 'f:%r' % rnd.choice([f, f, u2f(f2u(f) + 1), u2f(f2u(f) - 1)])
                    else:
                        ir = [r[3] for r in rl if r[2] == 0 and not (0x80000000 <= r[3] < 0x80800000)]
                        if not ir:
                            continue
                        pt = ptypes[k - 3] if k - 3 < len(ptypes) else 'u32'
                        t[k] = hex(fit(rnd.choice(ir) + rnd.choice([0, 0, 1, -1]), pt))
                    cands.append(' '.join(t)); meta.append((t, [], [], 'bnd r1 of ' + cm))
        uniq = {}
        for c, m in zip(cands, meta):
            uniq.setdefault(c, m)
        cands = list(uniq)
        meta = [uniq[c] for c in cands]
        if not cands:
            break
        cf = os.path.join(wd, 'cands%d.txt' % (rd + 1))
        open(cf, 'w').write('\n'.join(cands) + '\n')
        rsf = os.path.join(wd, 'reads%d.tsv' % (rd + 1))
        csig = run_o2(cf, name, ['-R', rsf])
        creads, cargs, _ = parse_reads(rsf)
        tot += len(cands); valid += len(csig)
        nxt = []
        buckets = {}
        for i, c in enumerate(cands):
            sg = csig.get((i + 1, 1))
            if not sg:
                continue                  # ROM faulted on this state: no evidence, dropped
            h, v, mm = sg
            if mm and not base_mmio:
                continue                  # ROM touched MMIO through a perturbed pointer: artifact, dropped
            t, ops, regs, cm = meta[i]
            full = c + '  # ' + cm
            if v == 'FAIL':
                fails.append(full)            # a finding: written to cases_pert_findings.txt
            else:
                # bucket = (kind, what was changed, context): round-robin selection below
                kind = cm.split(' ')[0]
                what = regs[-1].split(':')[0] if kind == 'reg-arg' or kind.startswith('reg') else \
                    (ops[-1].split(':')[1] if ops and kind == 'pert' else '')
                buckets.setdefault((kind, what, cm.split(' of ', 1)[-1]), []).append((h, full, cm))
            new = [r for r in creads.get((i + 1, 1), []) if r[0] not in known]
            if new and len(nxt) < 12:
                known.update(r[0] for r in new)
                nxt.append((t, ops, regs, cm, new, cargs.get((i + 1, 1), []), []))
        order = sorted(buckets, key=lambda k: (k[0] != 'poison', k[0] != 'bnd', rnd.random()))
        while order:
            for bk in list(order):
                if not buckets[bk]:
                    order.remove(bk); continue
                h, full, cm = buckets[bk].pop(0)
                if cm.startswith('poison'):
                    if npois < 4 and h not in seen:
                        npois += 1; seen.add(h); kept.append(full)
                elif h not in seen and len(kept) < keep + npois + nbnd:
                    seen.add(h); kept.append(full)
                elif cm.startswith('bnd') and nbnd < 4 and full not in kept:
                    nbnd += 1; kept.append(full)   # boundary value: kept even if not novel
        frontier = nxt
    return name, kept, {'base_ctx': len(bsig), 'cands': tot, 'valid': valid, 'kept': len(kept), 'fails': fails}


def portable(l):
    return l.replace(VAR, '${COV2VAR}').replace(ROOT, '${ROOT}')


def main():
    a = sys.argv[1:]
    n, keep, jobs = 120, 16, max(1, (os.cpu_count() or 4) - 2)
    for opt in ('--n', '--keep', '--jobs'):
        if opt in a:
            i = a.index(opt); v = int(a[i + 1]); del a[i:i + 2]
            n, keep, jobs = (v, keep, jobs) if opt == '--n' else (n, v, jobs) if opt == '--keep' else (n, keep, v)
    if '--names-file' in a:
        i = a.index('--names-file'); a = a[:i] + open(a[i + 1]).read().split() + a[i + 2:]
    names = [x for x in a if x != '--resume']
    kf = os.path.join(COV, 'known_failures2.txt')
    known = set(l.split()[0] for l in open(kf) if l.strip() and not l.startswith('#'))
    names = [x for x in names if x not in known]   # their base contexts already FAIL
    allc = [l.rstrip('\n') for l in open(os.path.join(B, 'cov2', 'cases_all.txt'))
            if l.strip() and not l.startswith('#') and not any(k in l for k in (' patch=', ' regs=', ' stopat=', ' inject='))]
    byname = {}
    for l in allc:
        byname.setdefault(l.split()[1], []).append(l)
    old = {}
    if os.path.exists(OUT):
        for l in open(OUT):
            if l.strip() and not l.startswith('#'):
                old.setdefault(l.split()[1], []).append(l.rstrip('\n'))
    stats = json.load(open(os.path.join(COV, 'reports', 'pert_stats.json'))) \
        if os.path.exists(os.path.join(COV, 'reports', 'pert_stats.json')) else {}
    hdr = ('# GENERATED by gamecore/ported/coverage/2/tools/pert.py — perturbed REAL states (coverage group 2).\n'
           '# Run ONLY by oracle2 (tools/oracle2: stock oracle + patch=). Each line is a real context\n'
           '# (capture hit isolated by MAXHITS 1 / SKIP, or a direct call) with 1-3 values the ROM code\n'
           '# reads changed (patch=, identical for ROM and C) or one real argument changed; kept only if\n'
           '# the ROM runs cleanly and its output differs from every base context and kept candidate\n'
           '# (plus up to 4 boundary-value direct calls: an argument equal to a value the ROM read).\n')

    def write():
        with open(FIND, 'w') as fo:
            fo.write('# GENERATED by tools/pert.py — perturbed real states where the C port DISAGREES with the ROM\n'
                     '# (findings; run by run.sh informationally, never gating; see reports/summary.md).\n')
            for nm in sorted(stats):
                for l in stats[nm].get('fails', []):
                    fo.write(l + '\n')
        with open(OUT + '.tmp', 'w') as fo:
            fo.write(hdr)
            for nm in sorted(old):
                for l in old[nm]:
                    fo.write(l + '\n')
        os.replace(OUT + '.tmp', OUT)
        json.dump(stats, open(os.path.join(COV, 'reports', 'pert_stats.json'), 'w'), indent=1, sort_keys=True)
    if '--resume' in sys.argv:
        names = [nm for nm in names if nm not in stats]
    with concurrent.futures.ProcessPoolExecutor(jobs) as ex:
        futs = [ex.submit(one, nm, byname[nm], n, keep) for nm in names if nm in byname]
        for f in concurrent.futures.as_completed(futs):
            nm, kept, st = f.result()
            old[nm] = [portable(k) for k in kept]
            st['fails'] = [portable(x) for x in st.get('fails', [])]
            stats[nm] = st
            print('%-28s base %s cands %s valid %s kept %s fails %d' % (nm, st.get('base_ctx'), st.get('cands'),
                  st.get('valid'), st.get('kept'), len(st['fails'])), flush=True)
            write()


if __name__ == '__main__':
    main()
