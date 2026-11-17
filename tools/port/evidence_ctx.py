#!/usr/bin/env python3
"""evidence_ctx.py — evidence-directed contexts (docs/059 sec. 12): designed
variants of REAL contexts that give a wave-1 function the evidence it lacks.

  evidence_ctx.py [--mode vacuous|v2|both] [--names a,b] [--jobs J] [--keep K] [--oracle EXE]
      -> game/tests/oracle/test/cases_gate_evidence.txt   (gating; gather_cases.py globs cases_gate*)

Targets, from $GCB/ported/report.tsv (the last game/tests/oracle/test.sh run):
  vacuous  every VACUOUS function: all its differentials agree but the ROM wrote
           0 compared bytes in each (an early-out on the captured state);
  v2       every VALIDATED function below V2: < 80 % ROM branch outcomes, or
           contexts from < 2 dumps.
Candidates are discrim.py's (tools/port/discrim.py gen_cands): from each real
single-hit context, poison / read / arg perturbations, plus the function's
direct calls transplanted onto other real dumps (a second dump for V2). Each
runs identically through the ROM (mipsi) and the C port (oracle -S, which now
reports per differential the ROM-written compared bytes and the ROM branch
outcomes it took). A candidate is KEPT only if the ROM runs cleanly, the port
agrees, and it adds evidence:
  vacuous: the ROM writes > 0 compared bytes (the first such state per new
           output signature, up to K), preferring ones with new branch outcomes;
  v2:      it takes a ROM branch outcome no real context (nor an earlier kept
           line) took, greedily, or it is the first agreeing context on a new
           dump.
C != ROM on a candidate is printed (FINDING) and NOT written: diagnose it
(game/tests/oracle/test/cases_gate_findings.txt + known_failures.txt NAME@TAG).
"""
import concurrent.futures, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import discrim  # noqa: E402
from discrim import ROOT, P, B, gen_cands, run, templ, SIGX  # noqa: E402

OUT = os.path.join(P, 'test/cases_gate_evidence.txt')
TRANSPLANT = ['${ROOT}/' + d for d in discrim.REFDUMPS]


def expand(d):
    return d.replace('${ROOT}', ROOT)


def outcomes(br):
    s = set()
    if br and br != '-':
        for x in br.split(','):
            k, c = int(x[:-1], 16), x[-1]
            if c in 'tb':
                s.add((k, 't'))
            if c in 'fb':
                s.add((k, 'f'))
    return s


EVB = B          # the evidence build dir (wave 1: $GCB/ported; --batch: the batch's evidence/)


def one(job):
    name, lines, mode, keep, exe = job
    wd = os.path.join(EVB, 'evidence_ctx', name)
    os.makedirs(wd, exist_ok=True)
    tp = [expand(d) for d in TRANSPLANT if os.path.exists(expand(d))]
    g = gen_cands(name, lines, exe, wd, npick=8, transplant=tp[:4])
    if g is None:
        return name, [], [], {'bases': 0}
    pick, bsig, cands, nreal = g
    bf = os.path.join(wd, 'base.txt')
    have = set()
    dumps = set()
    for i, l in enumerate(pick):
        s = bsig.get((i + 1, 1))
        if s and s[1] == 'PASS' and i < nreal:
            have |= outcomes(SIGX.get((bf, i + 1, 1), (0, '-'))[1])
            dumps.add(l.split()[2])
    # transplanted bases are candidates too (a new dump)
    for i, l in enumerate(pick[nreal:]):
        cands.append(('dump', l, 0))
    if not cands:
        return name, [], [], {'bases': len(pick), 'cands': 0}
    cf = os.path.join(wd, 'cands.txt')
    open(cf, 'w').write('\n'.join(c[1] for c in cands) + '\n')
    csig = run(exe, cf, name)
    keepl, finds, sigs = [], [], {v[0] for v in bsig.values()}
    scored = []
    for i, (kind, l, mm) in enumerate(cands):
        s = csig.get((i + 1, 1))
        if not s:
            continue                          # ROM faulted / no hit: no evidence
        h, v, m = s
        if m and not mm:
            continue                          # KSEG1 artifact
        if v == 'FAIL':
            finds.append(templ(l))
            continue
        chg, br = SIGX.get((cf, i + 1, 1), (0, '-'))
        scored.append((kind, l, h, chg, outcomes(br)))
    if mode == 'vacuous':
        wr = [c for c in scored if c[3] > 0]
        wr.sort(key=lambda c: -len(c[4] - have))
        for kind, l, h, chg, oc in wr:
            if len(keepl) >= keep:
                break
            if h in sigs:
                continue
            sigs.add(h)
            have |= oc
            keepl.append(templ(l) + '  # evidence vacuous: %s, ROM writes %d B' % (kind, chg))
    else:
        while len(keepl) < keep:
            best = max(scored, key=lambda c: len(c[4] - have), default=None)
            if not best or not (best[4] - have):
                break
            scored.remove(best)
            kind, l, h, chg, oc = best
            keepl.append(templ(l) + '  # evidence v2: %s, +%d branch outcomes' % (kind, len(oc - have)))
            have |= oc
            dumps.add(l.split()[2])
        for kind, l, h, chg, oc in scored:
            d = l.split()[2]
            if len(dumps) >= 2 or len(keepl) >= keep:
                break
            if d not in dumps and (chg > 0 or kind == 'dump'):
                keepl.append(templ(l) + '  # evidence v2: second dump (%s)' % kind)
                dumps.add(d)
    return name, keepl, finds, {'bases': len(pick), 'cands': len(cands), 'kept': len(keepl), 'findings': len(finds)}


def main():
    a = sys.argv[1:]
    mode = a[a.index('--mode') + 1] if '--mode' in a else 'both'
    keep = int(a[a.index('--keep') + 1]) if '--keep' in a else 12
    jobs = int(a[a.index('--jobs') + 1]) if '--jobs' in a else min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4")))
    global EVB, OUT
    if '--batch' in a:
        # wave 2 (docs/059 sec. 13): the batch's shared-driver evidence run
        # (tools/port/w2_evidence.sh) -- its oracle, options, cases and report;
        # output game/tests/oracle_<batch>/test/cases_gate_evidence.txt, which
        # w2_evidence.sh adds to the batch's evidence case set.
        import glob
        bt = a[a.index('--batch') + 1]
        ev = glob.glob(os.path.join(discrim.GCB, 'wave2-%s' % bt, '*', 'evidence', 'report.tsv'))
        if not ev:
            sys.exit('no evidence run for wave2/%s under %s: run game/tests/oracle_%s/test.sh' % (bt, discrim.GCB, bt))
        EVB = os.path.dirname(ev[0])
        OUT = os.path.join(ROOT, 'game', 'tests', 'oracle_' + bt, 'test/cases_gate_evidence.txt')
        discrim.OPTS = [x for x in open(os.path.join(EVB, 'opts.txt')).read().split('\n') if x] + \
            ['-z', os.path.join(HERE, 'data/fninfo.tsv'), '-q']
        for kv in open(os.path.join(EVB, 'env.txt')):
            k, _, v = kv.strip().partition('=')
            if v:
                os.environ[k] = v
    exe = a[a.index('--oracle') + 1] if '--oracle' in a else os.path.join(EVB, 'oracle')
    rows = {}
    for l in open(os.path.join(EVB, 'report.tsv')).readlines()[1:]:
        t = l.rstrip('\n').split('\t')
        rows[t[0]] = t
    hdr = open(os.path.join(EVB, 'report.tsv')).readline().rstrip('\n').split('\t')
    col = {c: i for i, c in enumerate(hdr)}
    targets = {}
    for n, t in rows.items():
        if t[col['verdict']] == 'VACUOUS' and mode in ('vacuous', 'both'):
            targets[n] = 'vacuous'
        elif t[col['verdict']] in ('PASS', 'XPASS') and t[col['evidence']] == 'VALIDATED' and mode in ('v2', 'both'):
            bt, bo = int(t[col['br_total']] or 0), int(t[col['br_outcomes']] or 0)
            if (bt and bo / (2.0 * bt) < 0.8) or int(t[col['contexts']] or 0) < 2:
                targets[n] = 'v2'
    if '--names' in a:
        want = a[a.index('--names') + 1].split(',')
        targets = {n: m for n, m in targets.items() if n in want}
    per = {}
    for l in open(os.path.join(EVB, 'cases_all.txt')):
        if l.startswith('#'):
            continue
        t = l.split()
        if len(t) > 2 and t[1] in targets and '# discrim' not in l and '# evidence' not in l and 'xfail=' not in l:
            per.setdefault(t[1], []).append(l.rstrip('\n'))
    old = {}
    if os.path.exists(OUT):
        for l in open(OUT):
            if l.startswith('#') or not l.strip():
                continue
            old.setdefault(l.split()[1], []).append(l.rstrip('\n'))
    jl = [(n, per[n], targets[n], keep, exe) for n in sorted(targets) if per.get(n)]
    stats = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for name, kl, fl, st in ex.map(one, jl):
            if kl:
                old[name] = kl
            stats[name] = dict(st, mode=targets[name])
            for f in fl:
                print('FINDING %s' % f)
            print('%-28s %-7s bases %d cands %d kept %d findings %d' % (name, targets[name], st.get('bases', 0),
                  st.get('cands', 0), st.get('kept', 0), st.get('findings', 0)), flush=True)
    with open(OUT, 'w') as o:
        o.write('# GENERATED by tools/port/evidence_ctx.py — evidence-directed contexts (docs/059 sec. 12), gating.\n'
                '# Each line is a REAL context (or a direct call transplanted onto another real dump) with at most ONE\n'
                '# perturbation, fed identically to the ROM (mipsi) and the C port, kept only if the ROM runs cleanly,\n'
                '# the port agrees and the line adds evidence: ROM-written bytes for a VACUOUS function, or ROM branch\n'
                '# outcomes / a second dump for a function below V2. Re-run after the gate: python3 tools/port/evidence_ctx.py\n')
        for n in sorted(old):
            for l in old[n]:
                o.write(l + '\n')
    json.dump(stats, open(os.path.join(EVB, 'evidence_ctx_stats.json'), 'w'), indent=1)
    print('wrote %s (%d lines for %d functions)' % (OUT, sum(len(v) for v in old.values()), len(old)))


if __name__ == '__main__':
    main()
