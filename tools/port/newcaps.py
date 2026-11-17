#!/usr/bin/env python3
"""newcaps.py — real capture contexts from the NEW states (docs/059 sec. 14) for the
wave-1 functions that lack evidence: VACUOUS (the ROM wrote nothing on every
captured context) and V1-only (< 80 % ROM branch outcomes, or contexts from < 2 dumps).

  newcaps.py [--names a,b] [--reach F1,F2] [--per-dump N] [--hits H] [--keep K] [--jobs J]
      -> game/tests/oracle/test/cases_gate_newcaps.txt   (gating; gather_cases.py globs cases_gate*)

New states (all archived in the repo, oracle starting states only):
  dumps/ported/boot/*.bin.gz     the BOOTED decompiled game (tools/port/bootcap.sh: title,
                                 menus, attract, players screen; tools/playable scripts)
  dumps/physai/walls/*.bin       emulator: battle 1/4, obstacle 1, stunt 1, track 2 (physai lane)
  dumps/physai/race/*.bin        emulator: attract race (physai lane)
  dumps/render/live/*.bin.gz     emulator: live track-2 race (render lane)
  dumps/boot/*.bin.gz            (if any)
Method (same as tools/port/discover.py, restricted to the new states and the targets):
  1. survey (game/runtime/survey.c): which ROM functions each function reaches when
     run in mipsi from the dump -> capture parents for every target;
  2. per target, up to --per-dump parents per new dump (cheapest first), `capture` lines
     with the IPA argument map of tools/port/data/argmaps.txt;
  3. every candidate runs identically through the ROM (mipsi) and the C port (oracle -S);
     the function's existing gating lines ($GCB/ported/cases_all.txt) run too, for the
     baseline branch outcomes / dumps / written bytes;
  4. a candidate is KEPT only if the ROM runs cleanly, the port agrees, and it adds
     evidence: VACUOUS -> the ROM writes > 0 compared bytes; V1 -> a ROM branch outcome no
     earlier line took, or the first agreeing context on a new dump (contexts < 2);
     greedy, up to --keep per function.
C != ROM on a candidate is printed as FINDING and NOT written (diagnose it).
"""
import concurrent.futures, glob, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import discover as DV  # noqa: E402
import discrim  # noqa: E402
from discrim import ROOT, P, B, SIGX  # noqa: E402

OUT = os.path.join(P, 'test/cases_gate_newcaps.txt')
NEW = ['dumps/ported/boot/*.bin.gz', 'dumps/physai/walls/*.bin', 'dumps/physai/race/*.bin',
       'dumps/render/live/*.bin.gz', 'dumps/boot/*.bin.gz']


def opt(k, d):
    a = sys.argv
    return a[a.index(k) + 1] if k in a else d


def targets(report):
    out = {}
    lines = open(report).read().splitlines()
    hdr = lines[0].split('\t')
    for line in lines[1:]:
        r = dict(zip(hdr, line.split('\t')))
        if r['verdict'] not in ('PASS', 'XPASS', 'VACUOUS'):
            continue
        bt, bo, ctx = int(r['br_total'] or 0), int(r['br_outcomes'] or 0), int(r['contexts'] or 0)
        brc = 1.0 if bt == 0 else bo / (2.0 * bt)
        if r['evidence'] == 'VACUOUS':
            out[r['name']] = 'vacuous'
        elif r['evidence'] == 'VALIDATED' and (brc < 0.8 or ctx < 2):
            out[r['name']] = 'v1'
    return out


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


def judge(job):
    name, kind, base, cands, exe, wd = job
    os.makedirs(wd, exist_ok=True)
    have, dumps, wrote = set(), set(), False
    if base:
        bf = os.path.join(wd, 'base.txt')
        open(bf, 'w').write('\n'.join(base) + '\n')
        try:
            bsig = discrim.run(exe, bf, name)
        except subprocess.TimeoutExpired:
            print('TIMEOUT %s: baseline not run (oracle > 1800 s)' % name)
            return name, kind, [], []
        for (ln, h), (sig, verdict, _m) in bsig.items():
            if verdict == 'PASS':
                chg, br = SIGX.get((bf, ln, h), (0, '-'))
                have |= outcomes(br)
                dumps.add(base[ln - 1].split()[2])
                wrote |= chg > 0
    cf = os.path.join(wd, 'cands.txt')
    open(cf, 'w').write('\n'.join(cands) + '\n')
    try:
        sigs = discrim.run(exe, cf, name)
    except subprocess.TimeoutExpired:
        print('TIMEOUT %s: candidates not judged (oracle > 1800 s)' % name)
        return name, kind, [], []
    keep, finds, keepn = [], [], int(opt('--keep', '6'))
    per = {}
    for (ln, h), v in sigs.items():
        per.setdefault(ln, []).append((h, v))
    for ln in sorted(per):
        line = cands[ln - 1]
        if any(v[1] == 'FAIL' for h, v in per[ln]):
            finds.append(line)
            continue
        if not all(v[1] == 'PASS' for h, v in per[ln]):
            continue
        got, chg = set(), 0
        for h, v in per[ln]:
            c, br = SIGX.get((cf, ln, h), (0, '-'))
            got |= outcomes(br)
            chg += c
        d = line.split()[2]
        why = None
        if kind == 'vacuous' and chg > 0 and (not wrote or got - have):
            why = 'ROM writes %d compared bytes%s' % (chg, ', %d new branch outcomes' % len(got - have) if got - have else '')
        elif kind == 'v1' and got - have:
            why = '%d new ROM branch outcomes' % len(got - have)
        elif kind == 'v1' and len(dumps) < 2 and d not in dumps:
            why = 'agreeing context on a new dump'
        if why and len(keep) < keepn:
            keep.append(line.split('#')[0].rstrip() + '  # newcaps: ' + why + ' (' + line.split('#', 1)[1].strip() + ')')
            have |= got
            dumps.add(d)
            wrote |= chg > 0
    return name, kind, keep, finds


def main():
    global OUT
    jobs = int(opt('--jobs', str(min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4"))))))
    per_dump, hits = int(opt('--per-dump', '3')), int(opt('--hits', '4'))
    EVB, allc = B, os.path.join(B, 'cases_all.txt')
    if '--batch' in sys.argv:
        # wave 2: the batch's shared-driver evidence run (tools/port/w2_evidence.sh): its oracle,
        # options, cases and report; output game/tests/oracle_<batch>/test/cases_gate_newcaps.txt,
        # which the batch's test.sh passes to its evidence step
        bt = opt('--batch', '')
        ev = glob.glob(os.path.join(discrim.GCB, 'wave2-%s' % bt, '*', 'evidence', 'report.tsv'))
        if not ev:
            sys.exit('no evidence run for wave2/%s: run game/tests/oracle_%s/test.sh' % (bt, bt))
        EVB = os.path.dirname(ev[0])
        allc = os.path.join(EVB, 'cases_all.txt')
        OUT = os.path.join(ROOT, 'game', 'tests', 'oracle_' + bt, 'test/cases_gate_newcaps.txt')
        discrim.OPTS = [x for x in open(os.path.join(EVB, 'opts.txt')).read().split('\n') if x] + \
            ['-z', os.path.join(HERE, 'data/fninfo.tsv'), '-q']
        for kv in open(os.path.join(EVB, 'env.txt')):
            k, _, v = kv.strip().partition('=')
            if v:
                os.environ[k] = v
    exe = opt('--oracle', os.path.join(EVB, 'oracle'))
    tg = targets(os.path.join(EVB, 'report.tsv'))
    if '--names' in sys.argv:
        want = set(opt('--names', '').split(','))
        tg = {n: k for n, k in tg.items() if n in want}
    if '--reach' in sys.argv:
        r = set()
        for f in opt('--reach', '').split(','):
            r |= {l.split()[1] for l in open(f) if not l.startswith('#') and l.strip()}
        tg = {n: k for n, k in tg.items() if n in r}
    print('targets: %d (%d vacuous, %d v1)' % (len(tg), sum(k == 'vacuous' for k in tg.values()),
                                               sum(k == 'v1' for k in tg.values())))
    table = DV.registry_table(json.load(open(os.path.join(HERE, 'data', 'functable.json'))))
    rep = open(os.path.join(EVB, 'report.tsv')).read().splitlines()
    rh = rep[0].split('\t')
    for l in rep[1:]:                      # the report's own names/addresses win (wave-2 inventory names)
        r = dict(zip(rh, l.split('\t')))
        if r.get('addr'):
            table[r['name']] = dict(table.get(r['name'], {}), addr=int(r['addr'], 16))
    by_addr = {}
    for k, v in table.items():
        by_addr.setdefault(v['addr'], k)
    for k in tg:
        by_addr[table[k]['addr']] = k
    wd = os.path.join(EVB, 'newcaps')
    os.makedirs(wd, exist_ok=True)
    addrs = os.path.join(wd, 'addrs.txt')
    open(addrs, 'w').write('\n'.join('%08X' % v['addr'] for v in table.values()) + '\n')
    r = subprocess.run(['make', '-s', '-C', P, 'survey', 'GC_BUILD_DIR=' + os.path.dirname(B)], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr)
    dumps = sorted(p for g in NEW for p in glob.glob(os.path.join(ROOT, g)))

    def surv(p):
        return p, subprocess.run([os.path.join(B, 'survey'), p, addrs, '3000000'], capture_output=True, text=True).stdout
    reach = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for p, out in ex.map(surv, dumps):
            for line in out.splitlines():
                parent, ok, ic, hl = (line.split('\t') + [''] * 4)[:4]
                if ok != '1' or not hl:
                    continue
                for e in hl.split(','):
                    a, n = e.split(':')
                    t = by_addr.get(int(a, 16))
                    if t in tg:
                        reach.setdefault(t, []).append((p, by_addr.get(int(parent, 16), 'func_%08X' % int(parent, 16)),
                                                        int(parent, 16), int(n), int(ic)))
    print('survey: %d new dumps, %d/%d targets reached' % (len(dumps), len(reach), len(tg)))
    argmaps, parent_maps = DV.load_argmaps(table)
    def key(l):
        return ' '.join(l.split('#')[0].replace('${ROOT}', ROOT).split())
    mine = set()            # this tool's own earlier lines are re-judged, not baseline
    if os.path.exists(OUT):
        mine = {key(l) for l in open(OUT) if l.startswith('capture ')}
    base_by = {}
    for l in open(allc):
        t = l.split()
        if len(t) > 2 and not l.startswith('#') and t[1] in reach and key(l) not in mine and '# newcaps:' not in l:
            base_by.setdefault(t[1], []).append(l.rstrip('\n'))
    own_map = {}          # the IPA map the function's existing capture lines use (wave-2 batches)
    if '--batch' in sys.argv and '-a' in discrim.OPTS:   # else the batch's IPA register map (-a file)
        ipa = {}
        for l in open(discrim.OPTS[discrim.OPTS.index('-a') + 1]):
            t = l.split()
            if len(t) >= 2 and not l.startswith('#'):
                try:
                    ipa[int(t[0], 16)] = t[1]
                except ValueError:
                    pass
        for n in tg:
            a = table[n]['addr']
            if a in ipa:
                own_map[n] = 'args=' + ipa[a]
    for n, ls in base_by.items():
        ms = [x for l in ls if l.startswith('capture ') for x in l.split('#')[0].split() if x.startswith('args=')]
        if ms:
            own_map[n] = max(set(ms), key=ms.count)
    jl = []
    for n, ctx in sorted(reach.items()):
        per, cands = {}, []
        for p, pname, paddr, nh, ic in sorted(ctx, key=lambda x: (x[4], x[1])):
            lst = per.setdefault(p, [])
            if len(lst) >= per_dump or pname in lst or pname == n:
                continue
            lst.append(pname)
            am = DV.map_for(argmaps, parent_maps, n, paddr) or own_map.get(n, '')
            cands.append('capture %s %s %08X %d %s # parent %s' % (n, DV.placeholder(p), paddr, hits, am, pname))
        if cands:
            base = discrim.bases(base_by.get(n, []))
            jl.append((n, tg[n], base, cands, exe, os.path.join(wd, n)))
    kept, finds = {}, {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for n, kind, keep, fd in ex.map(judge, jl):
            if keep:
                kept[n] = (kind, keep)
            if fd:
                finds[n] = fd
                for l in fd:
                    print('FINDING %s: %s' % (n, l))
    old = {}
    if os.path.exists(OUT):
        for l in open(OUT):
            if l.startswith('capture '):
                old.setdefault(l.split()[1], []).append(l.rstrip('\n'))
    # functions not re-judged in this run (filtered out, or no longer a target because the
    # earlier lines lifted them) keep their earlier lines; re-judged ones get the new verdict
    done = {j[0] for j in jl}
    for n, ls in old.items():
        if n not in done:
            kept[n] = ('kept', ls)
    hdr = ['# GENERATED by tools/port/newcaps.py — real capture contexts from the new states (docs/059 sec. 14),',
           '# gating. Each line: a capture on an archived NEW state (booted game dumps/ported/boot, emulator',
           '# dumps/physai, dumps/render/live) that the ROM runs cleanly, the C port agrees on, and that adds',
           '# evidence the function lacked (ROM-written bytes for VACUOUS; new ROM branch outcomes / a 2nd dump for V1).']
    body = []
    for n in sorted(kept, key=lambda x: table.get(x, {}).get('addr', 0)):
        body += kept[n][1]
    open(OUT, 'w').write('\n'.join(hdr + body) + '\n')
    print('newcaps: %d functions got %d lines (%s); %d functions with FINDINGS (not written)' % (
        len(kept), len(body), OUT, len(finds)))


if __name__ == '__main__':
    main()
