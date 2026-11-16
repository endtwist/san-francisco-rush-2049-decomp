#!/usr/bin/env python3
"""report.py — the project-wide evidence table (docs/056 sec. 3.1, docs/059).

  report.py [--short] [--md FILE] [--tsv FILE] [--w2-status]

Reads the per-function oracle reports of the last runs in $GC_BUILD_DIR
(default $TMPDIR/gamecore-build):
  wave 1   ported/report.tsv                     (gamecore/ported/test.sh)
  wave 2   wave2-<batch>/*/evidence/report.tsv   (gamecore/wave2/<batch>/test.sh,
                                                  tools/port/w2_evidence.sh)
  mutation ported/mutation_gate.json             (tools/port/mutgate.py, test.sh --mutation)
           wave2-<batch>/*/evidence/mutation_gate.json (tools/port/mutgate_w2.py)
           else the archive tools/port/data/mutation/<part>.json (tools/port/mutarchive.py,
           written by every mutation run; docs/073 sec. 9): an archived entry counts
           only while its port source still has the archived sha256, so the default
           scripts reproduce the same V3 count from any build dir
and prints ONE table with the true count. Levels (docs/056 3.1):
  V1  every differential identical AND the ROM wrote >0 compared bytes
      in some differential (or the function returns a value that varies across
      differentials and its ROM code has no non-stack store and no call)
  V2  V1 + ROM conditional-branch outcome coverage >= 80 % + contexts from >= 2 dumps
      -> the headline VALIDATED count is V2+ (docs/059 sec. 9); V1 alone is
         reported as 'V1 only' (one written byte is not enough)
  V3  V2 + executed-line mutant kill rate >= 80 % (>= 1 mutant)
EMPTY (verified, docs/056 sec. 9, 2026-11-11): ROM body exactly `jr ra; nop` (ROM bytes),
      empty C body, and no caller reads v0 / f0 after the call (tools/port/empty.py: scan of
      every call site). Its own class (no mutation sites, so never V3), counted with V3 as
      "done = V3 + EMPTY", and never counted as VACUOUS / UNTESTED.
      Batch 12 split (docs/085): EMPTY dead = no reference anywhere (docs/083 class a/b/e in
      tools/coverage/deadcode/classify.tsv; cross-checked against empty.py's call-site and
      address-taken scans) vs EMPTY referenced. done = V3 + EMPTY is unchanged.
Production dispatch (batch 12, docs/085): when $GCB/ported/dispatch.tsv (make regcheck) exists, each
      row gets `dispatch` = running (the registry_prod.c entry that runs) | shadowed:<hand>
      (a hand adapter at the same address runs instead: its level is NOT evidence for the code
      that runs; tools/coverage/reachmap.py credits only the running implementation) |
      not-in-production (merge.py kept it out). The level columns are unchanged (report only).
HWONLY (owner decision 2026-11-11, docs/056 sec. 9; batch 12 integration, docs/070): ROM branch outcomes listed in
      tools/port/data/hwonly.tsv (tools/port/hwonly.py: compiler trap-check outcomes PROVEN never to run (constant divisor,
      dominating guard or value range; data-dependent checks are not excluded), PI/SI/SP/AI DMA-busy / error status,
      and the arms reachable only through them) leave the branch-outcome denominator of the V2 bar:
      coverage = outcomes / (2 x branches - HWONLY outcomes the oracle left uncovered). Only outcomes the run's
      oracle -C list ($GCB/ported/branches_unexecuted.txt, wave2 evidence/branches_unexecuted.txt) names as
      uncovered are excluded; a tagged outcome the oracle covered stays in (counted as contradicted). Mutation:
      mutgate.py / mutgate_w2.py mutate executed C lines only, so a never-executed arm has no mutants already.
      The level stays V1/V2/V3; `hwonly` holds n and the tables show "V3 (n HWONLY excluded)".
VACUOUS (all differentials identical, no evidence), FAIL, KFAIL and UNTESTED are
never counted. --tsv writes one row per function (default $GCB/evidence.tsv);
--md writes the tables as Markdown; --w2-status rewrites the "Evidence
(docs/059)" section of every gamecore/wave2/<batch>/STATUS.md.
"""
import glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')   # the tree: gamecore (reference, default) | game | a path (tools/refactor/tree.sh, docs/129)
GCN = os.path.basename(os.path.normpath(GCT))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout (docs/133): ported/, wave2/<batch> -> tests/oracle, tests/oracle_<batch>
TMP = os.environ.get('TMPDIR', '/tmp')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(TMP, GCN + '-build')).rstrip('/')
CRITICAL = ['physics', 'race', 'ai', 'track', 'camera', 'input', 'battle']
BATCHES = ['loop', 'musyx', 'ui', 'vehicle', 'world']


def read_tsv(p):
    rows = []
    with open(p) as f:
        hdr = f.readline().rstrip('\n').split('\t')
        for l in f:
            t = l.rstrip('\n').split('\t')
            rows.append(dict(zip(hdr, t)))
    return rows


def registry_names(paths):
    names = []
    for p in paths:
        if os.path.exists(p):
            names += re.findall(r'^\s+&pp_info_(\w+),', open(p).read(), re.M)
    return list(dict.fromkeys(names))


def subsystems():
    sub = {}
    man = json.load(open(layout.path(GCT, 'ported/gen/manifest.json')))['functions']
    for n, r in man.items():
        sub[n] = r.get('subsystem', 'unknown')
    tri = json.load(open(os.path.join(ROOT, 'tools/port2/triage.json')))['functions']
    for r in (tri.values() if isinstance(tri, dict) else tri):
        sub.setdefault(r['name'], r.get('subsystem') or 'unknown')
    return sub


DONE = ('V3', 'EMPTY', 'NOMUT', 'NOOUT')     # docs/056 sec. 9


def level(r, mut):
    if r.get('verdict') not in ('PASS', 'XPASS'):
        return 'V0'
    bt = int(r.get('br_total') or 0)
    bo = int(r.get('br_outcomes') or 0)
    den = 2 * bt - int(r.get('hwonly') or 0)        # HWONLY outcomes leave the denominator (docs/056 sec. 9)
    brc = 1.0 if den <= 0 else bo / float(den)
    ctx = int(r.get('contexts') or 0)
    if brc < 0.8 or ctx < 2:
        return 'V1'
    m = mut.get(r['name'])
    if not m or not m.get('mutants') or m['killed'] / m['mutants'] < 0.8:
        return 'V2'
    return 'V3'


_SHA = {}


def _sha(path):
    if path not in _SHA:
        import hashlib
        _SHA[path] = hashlib.sha256(open(path, 'rb').read()).hexdigest() if os.path.exists(path) else ''
    return _SHA[path]


MUTSRC = {}   # part -> 'build dir' | 'archive' | 'none' (+ stale count)
HWSTAT = {'tagged': 0, 'no_cov': 0}


def level_text(r):
    """the level as the tables show it: "V3 (n HWONLY excluded)" when the rule removed outcomes"""
    return r['level'] + (' (%s HWONLY excluded)' % r['hwonly'] if r.get('hwonly') else '')


_EQM = os.path.join(HERE, 'data', 'mutation', 'equivalent_manual.tsv')


def _manual_equiv(d):
    """owner decision 2026-11-14 (docs/056 sec. 9): surviving mutants shown to change nothing observable
    (data/mutation/equivalent_manual.tsv, one row per logged mutant with its reason) count as equivalent"""
    if not os.path.exists(_EQM):
        return d
    rows = [l.rstrip('\n').split('\t') for l in open(_EQM) if l.startswith(('func_', 'audio_', 'sound_')) or
            (not l.startswith('#') and not l.startswith('function\t') and '\t' in l)]
    for r in rows:
        if len(r) < 2 or r[0] not in d:
            continue
        e = d[r[0]]
        log = e.get('log', [])
        key = r[1] + ': SURVIVED'
        if key in log and e.get('mutants', 0) > 0:
            log[log.index(key)] = r[1] + ': EQUIVALENT (manual: %s)' % (r[2][:80] if len(r) > 2 else '')
            e['mutants'] -= 1
            e['equivalent'] = e.get('equivalent', 0) + 1
    return d


def mutation(part, fresh):
    """the part's mutation evidence: a fresh build-dir result (this run's
    mutgate) wins; else the repo archive, entries whose source changed since
    they were measured dropped (docs/073 sec. 9)."""
    if fresh and os.path.exists(fresh):
        MUTSRC[part] = 'build dir %s' % fresh
        return _manual_equiv(json.load(open(fresh)))
    ap = os.path.join(HERE, 'data', 'mutation', part.replace('/', '-') + '.json')
    if not os.path.exists(ap):
        MUTSRC[part] = 'none'
        return {}
    arch = json.load(open(ap))
    out, stale = {}, 0
    for n, e in arch.items():
        src = os.path.join(ROOT, e.get('src', ''))
        if e.get('src') and _sha(src) == e.get('src_sha'):
            out[n] = e
        else:
            stale += 1
    MUTSRC[part] = 'archive %s (%d entries, %d stale: source changed since measured)' % (os.path.relpath(ap, ROOT), len(out), stale)
    return _manual_equiv(out)


def collect():
    sub = subsystems()
    mut = mutation('wave1', os.path.join(GCB, 'ported/mutation_gate.json'))
    parts = []
    w1 = os.path.join(GCB, 'ported/report.tsv')
    reg1 = registry_names([layout.path(GCT, 'ported/gen/registry.c')])
    parts.append(('wave1', w1, reg1))
    for b in BATCHES:
        cand = sorted(glob.glob(os.path.join(GCB, 'wave2-%s/*/evidence/report.tsv' % b)), key=os.path.getmtime)
        regs = registry_names(sorted({p for p in (layout.path(GCT, 'wave2/%s/%s' % (b, x)) for x in
                                                   ('registry.c', 'gen/registry.c', 'unvalidated/registry_all.c')) if p}))
        parts.append(('wave2/' + b, cand[-1] if cand else None, regs))
    rows = []
    import hwonly
    tags = hwonly.load()
    HWSTAT['tagged'] = sum(len(v) for v in tags.values())
    for part, path, reg in parts:
        pmut = mut
        if part != 'wave1':      # wave 2: tools/port/mutgate_w2.py, next to the evidence report
            mp2 = os.path.join(os.path.dirname(path), 'mutation_gate.json') if path else ''
            pmut = mutation(part, mp2)
        got = {}
        if path and os.path.exists(path):
            for r in read_tsv(path):
                got[r['name']] = r
        unc = hwonly.read_uncovered(os.path.join(os.path.dirname(path), 'branches_unexecuted.txt')) if path else {}
        for n in reg or list(got):
            r = dict(got.get(n, {'name': n, 'verdict': 'UNTESTED', 'evidence': 'NONE'}))
            r['part'] = part
            r['subsystem'] = sub.get(n, 'unknown')
            if r['verdict'] == 'UNTESTED' and not path:
                r['verdict'] = 'NOREPORT'
            m = pmut.get(n)
            r['hwonly'], r['hw_contra'] = '', ''
            if r.get('addr') and int(r['addr'], 16) in tags:
                u = unc.get(n)
                if u is None:
                    HWSTAT['no_cov'] += 1        # no uncovered list for this function: nothing excluded
                else:
                    ex, co = hwonly.excluded(tags, int(r['addr'], 16), u[1])
                    r['hwonly'], r['hw_contra'] = (str(ex) if ex else ''), (str(co) if co else '')
            r['level'] = level(r, pmut)
            r['level_hw'] = level(dict(r, hwonly=''), pmut)   # the level without the rule (report: what moved)
            bt = int(r.get('br_total') or 0)
            den = 2 * bt - int(r.get('hwonly') or 0)
            r['br_cov'] = '' if r['verdict'] in ('UNTESTED', 'NOREPORT') else ('%.0f' % (100.0 if den <= 0 else 100.0 * int(r.get('br_outcomes') or 0) / den))
            it = int(r.get('insn_total') or 0)
            r['insn_cov'] = '' if not it else '%.0f' % (100.0 * int(r.get('insn_exec') or 0) / it)
            r['kill'] = '' if not m or not m.get('mutants') else '%d/%d' % (m['killed'], m['mutants'])
            # batch 12 (docs/085): the mutation record behind the level (thin-evidence report)
            r['mutants'] = '' if not m else str(m.get('mutants', ''))
            r['mut_equiv'] = '' if not m else str(m.get('equivalent', ''))
            r['sites_exec'] = '' if not m else str(m.get('sites_executed', ''))
            r['sites_total'] = '' if not m else str(m.get('sites_total', ''))
            rows.append(r)
    # EMPTY (verified): docs/056 sec. 9; tools/port/empty.py (ROM bytes + C body + every call site)
    import empty
    for r in rows:
        r['empty'] = ''
    for n, (st, why) in empty.classify(rows).items():
        for r in rows:
            if r['name'] == n and st != '-':
                r['empty'] = st if st == 'EMPTY' else 'DISQUALIFIED: ' + why
                if st == 'EMPTY':
                    r['level'] = 'EMPTY'
    # NOMUT / NOOUT (docs/056 sec. 9, owner decisions 2026-11-13): done classes beside EMPTY, never V3.
    #   NOMUT: meets every V3 bar except the kill ratio, which is undefined because the mutation gate counted no
    #          killable mutant (no mutation site at all, or executed sites whose mutants all compile identically).
    #          A row whose sites exist but never executed (sites_exec 0) or with no mutation record is NOT NOMUT.
    #   NOOUT: tools/port/data/noout.tsv (disassembly proof per row) and the port's ROM comparison passes.
    noout = {int(l.split('\t')[0], 16) for l in open(os.path.join(ROOT, 'tools/port/data/noout.tsv'))
             if l.startswith('0x')}
    for r in rows:
        if r['level'] == 'V2' and r.get('mutants') == '0' and (
                r.get('sites_total') == '0' or (r.get('sites_exec') not in ('', '0') and r.get('mut_equiv') not in ('', '0'))):
            r['level'] = 'NOMUT'
        elif r.get('addr') and int(r['addr'], 16) in noout and r['verdict'] in ('PASS', 'XPASS', 'VACUOUS') \
                and int(r.get('diff_pass') or 0) == int(r.get('diff_total') or -1) > 0 and r['level'] not in ('V3', 'EMPTY'):
            # VACUOUS is the expected verdict here (the ROM writes nothing to compare); every context must still agree
            r['level'] = 'NOOUT'
    empty_reference(rows)
    production_dispatch(rows)
    return rows, mut, parts


DEADTSV = os.path.join(ROOT, 'tools/coverage/deadcode/classify.tsv')
DEAD_CLASSES = ('a', 'b', 'e')     # docs/083: no reference / only from dead code / library with no path


def dead_addrs():
    """{addr: class} of the docs/083 dead classes (tools/coverage/deadcode/classify.tsv)"""
    out = {}
    if os.path.exists(DEADTSV):
        for l in open(DEADTSV):
            t = l.rstrip('\n').split('\t')
            if len(t) > 5 and t[0].startswith('0x') and t[5] in DEAD_CLASSES:
                out.setdefault(int(t[0], 16), t[5])
    return out


def empty_reference(rows):
    """r['empty_ref'] for EMPTY rows: 'dead:<class>' (docs/083 class a/b/e: no reference anywhere) or
    'referenced'. Cross-check: empty.py's own scans (jal/j call sites, data words + lui pairs)."""
    import empty
    dead = dead_addrs()
    sites, _ = empty.call_sites()
    taken = empty.address_taken()
    for r in rows:
        r['empty_ref'] = ''
        if r['level'] != 'EMPTY' or not r.get('addr'):
            continue
        a = int(r['addr'], 16)
        scan_ref = bool(sites.get(a)) or a in taken
        if a in dead:
            r['empty_ref'] = 'dead:' + dead[a] + (' (empty.py scan: referenced!)' if scan_ref else '')
        else:
            r['empty_ref'] = 'referenced' + ('' if scan_ref else ' (empty.py scan: no jal/j/data/lui reference)')


def production_dispatch(rows):
    """r['dispatch'] from $GCB/ported/dispatch.tsv (gamecore/ported make regcheck: the production hand table +
    registry_prod.c with tier hand / registry / shadowed)."""
    p = os.path.join(GCB, 'ported/dispatch.tsv')
    for r in rows:
        r['dispatch'] = ''
    if not os.path.exists(p):
        return
    reg, hand = {}, {}
    for d in read_tsv(p):
        a = int(d['addr'], 16)
        if d['tier'] == 'hand':
            hand[a] = d['name']
        else:
            reg[a] = (d['name'], d['tier'])
    for r in rows:
        if not r.get('addr'):
            continue
        a = int(r['addr'], 16)
        g = reg.get(a)
        if g is None or g[0] != r['name']:
            r['dispatch'] = 'not-in-production' + (' (hand %s runs)' % hand[a] if a in hand else '')
        elif g[1] == 'shadowed':
            r['dispatch'] = 'shadowed:%s' % hand.get(a, '?')
        else:
            r['dispatch'] = 'running'


def counts(rs, name):
    c = lambda f: sum(1 for r in rs if f(r))
    return [name, len(rs), c(lambda r: r['level'] in ('V2', 'V3', 'NOMUT')), c(lambda r: r['level'] == 'V1'),
            c(lambda r: r['level'] == 'V2'), c(lambda r: r['level'] == 'V3'), c(lambda r: r['level'] == 'EMPTY'),
            c(lambda r: r['level'] in DONE),
            c(lambda r: r['verdict'] == 'VACUOUS' and r['level'] not in DONE),
            c(lambda r: r['verdict'] == 'FAIL'), c(lambda r: r['verdict'] == 'KFAIL'),
            c(lambda r: r['verdict'] in ('UNTESTED', 'NOREPORT') and r['level'] not in DONE)]


def table(rows, key):
    groups = {}
    for r in rows:
        groups.setdefault(key(r), []).append(r)
    out = [counts(groups[g], g) for g in sorted(groups, key=lambda g: (-len(groups[g]), g))]
    out.append(counts(rows, '**total**'))
    return out


# headline (docs/059 sec. 9): VALIDATED = V2 or better. One written byte (V1)
# is reported, never the headline; V1 / V2 / V3 are disjoint columns.
HDR = ['', 'ported', 'VALIDATED (V2+)', 'V1 only', 'V2', 'V3', 'EMPTY', 'done (V3+EMPTY+NOMUT+NOOUT)', 'VACUOUS', 'FAIL', 'KFAIL', 'UNTESTED']


def fmt_md(t, first):
    h = [first] + HDR[1:]
    s = '| ' + ' | '.join(h) + ' |\n|' + '---|' * len(h) + '\n'
    for r in t:
        s += '| ' + ' | '.join(str(x) for x in r) + ' |\n'
    return s


def fmt_txt(t, first):
    h = [first] + HDR[1:]
    w = [max(len(str(x)) for x in col) for col in zip(h, *t)]
    s = '  '.join(str(x).ljust(w[i]) for i, x in enumerate(h)) + '\n'
    for r in t:
        s += '  '.join(str(x).ljust(w[i]) for i, x in enumerate(r)) + '\n'
    return s


def killdist(rows, mut, crit_only):
    rs = [r for r in rows if r['part'] == 'wave1' and r['level'] in ('V1', 'V2', 'V3')
          and (not crit_only or r['subsystem'] in CRITICAL)]
    have = [mut[r['name']] for r in rs if r['name'] in mut and mut[r['name']].get('mutants')]
    nosite = sum(1 for r in rs if r['name'] in mut and not mut[r['name']].get('mutants'))
    if not have:
        return None
    b = [0] * 5   # 0-20,20-50,50-80,80-100,100
    k = m = 0
    for h in have:
        q = h['killed'] / h['mutants']; k += h['killed']; m += h['mutants']
        b[0 if q < 0.2 else 1 if q < 0.5 else 2 if q < 0.8 else 3 if q < 1 else 4] += 1
    return dict(functions=len(rs), measured=len(have), nosite=nosite, killed=k, mutants=m, buckets=b,
                ge80=b[3] + b[4], unmeasured=len(rs) - len(have) - nosite)


def main():
    a = sys.argv[1:]
    rows, mut, parts = collect()
    tp = table(rows, lambda r: r['part'])
    ts = table([r for r in rows], lambda r: r['subsystem'])
    tot = tp[-1]
    lines = []
    lines.append('PROJECT: %d ported functions (wave 1 + wave 2) | %d VALIDATED (V2+: >=80%% ROM branch outcomes, >=2 dumps) '
                 '| by level: V1 only %d, V2 %d, V3 %d | %d EMPTY (verified) | %d VACUOUS | %d FAIL | %d KFAIL | %d UNTESTED'
                 % (tot[1], tot[2], tot[3], tot[4], tot[5], tot[6], tot[8], tot[9], tot[10], tot[11]))
    nm = sum(1 for r in rows if r['level'] == 'NOMUT')
    no = sum(1 for r in rows if r['level'] == 'NOOUT')
    lines.append('done = V3 + EMPTY + NOMUT + NOOUT = %d + %d + %d + %d = %d (docs/056 sec. 9)' % (tot[5], tot[6], nm, no, tot[7]))
    hw = [r for r in rows if r.get('hwonly')]
    mv = [r for r in hw if r['level'] != r.get('level_hw') and r['level'] != 'EMPTY']
    lines.append('HWONLY (docs/056 sec. 9, tools/port/data/hwonly.tsv: %d tagged outcomes): %d functions with %d outcomes '
                 'excluded from the branch denominator; levels moved by the rule: %d (%s)%s%s'
                 % (HWSTAT['tagged'], len(hw), sum(int(r['hwonly']) for r in hw), len(mv),
                    ', '.join('%s %s->%s' % (r['name'], r['level_hw'], level_text(r)) for r in mv) or '-',
                    '; %d tagged outcomes contradicted (covered by the oracle: kept in)' % sum(int(r['hw_contra']) for r in rows if r.get('hw_contra')) if any(r.get('hw_contra') for r in rows) else '',
                    '; %d tagged functions without an uncovered-branch list in this build dir (nothing excluded)' % HWSTAT['no_cov'] if HWSTAT['no_cov'] else ''))
    lines.append('V3 = %d (%d HWONLY excluded)' % (tot[5], sum(1 for r in rows if r['level'] == 'V3' and r.get('hwonly'))))
    emp = [r for r in rows if r['level'] == 'EMPTY']
    ed = [r for r in emp if r.get('empty_ref', '').startswith('dead')]
    xc = [r for r in emp if '(empty.py scan' in r.get('empty_ref', '')]
    lines.append('EMPTY split (docs/085): %d dead (no reference anywhere: docs/083 class a/b/e) + %d referenced = %d%s'
                 % (len(ed), len(emp) - len(ed), len(emp),
                    '; %d disagree with empty.py\'s own reference scan: %s' % (len(xc), ', '.join(r['name'] for r in xc)) if xc else ''))
    if any(r.get('dispatch') for r in rows):
        sh = [r for r in rows if r.get('dispatch', '').startswith('shadowed')]
        nip = [r for r in rows if r.get('dispatch', '').startswith('not-in-production')]
        lines.append('production dispatch (%s/ported/dispatch.tsv): %d rows shadowed by a hand adapter (V3 %d, V2 %d, V1 %d: '
                     'evidence of code that does not run), %d not in production (V3 %d); levels above unchanged (docs/085)'
                     % (GCB, len(sh), sum(r['level'] == 'V3' for r in sh), sum(r['level'] == 'V2' for r in sh),
                        sum(r['level'] == 'V1' for r in sh), len(nip), sum(r['level'] == 'V3' for r in nip)))
    else:
        lines.append('production dispatch: no %s/ported/dispatch.tsv (make -C gamecore/ported regcheck) - not checked' % GCB)
    dq = [r for r in rows if r.get('empty', '').startswith('DISQUALIFIED')]
    if dq:
        lines.append('jr-ra-nop bodies NOT EMPTY (%d): %s' % (len(dq), '; '.join('%s (%s)' % (r['name'], r['empty'][14:]) for r in dq)))
    missing = [p for p, path, _ in parts if not path or not os.path.exists(path)]
    if missing:
        lines.append('  (no report yet for: %s — run their test.sh with this GC_BUILD_DIR)' % ', '.join(missing))
    for p, _, _ in parts:
        lines.append('  mutation evidence %-13s %s' % (p + ':', MUTSRC.get(p, 'none')))
    print('\n'.join(lines))
    print(fmt_txt(tp, 'part'), end='')
    # VACUOUS split (docs/059 sec. 13): a ROM body with no non-stack store, no call
    # and a void return can never make the ROM write -- no context exists
    # that gives it evidence (151 of them are the 2-instruction `jr ra; nop`). The
    # rest are missing a context where the ROM writes: the worklist.
    vac = [r for r in rows if r['verdict'] == 'VACUOUS' and r['level'] != 'EMPTY']
    nop = [r for r in vac if str(r.get('stores', '')) == '0' and str(r.get('calls', '')) == '0'
           and 'void' in (r.get('note') or '')]
    if vac:
        print('VACUOUS breakdown (EMPTY excluded): %d ROM no-effect bodies (void, no store, no call; %d are 2 instructions) | %d need a context where the ROM writes (or a varying return)'
              % (len(nop), sum(1 for r in nop if str(r.get('insn_total')) == '2'), len(vac) - len(nop)))
    kd = killdist(rows, mut, False)
    kc = killdist(rows, mut, True)
    for lab, k in (('all VALIDATED wave-1', kd), ('gameplay-critical (%s)' % '/'.join(CRITICAL), kc)):
        if k:
            print('mutation %s: %d functions, %d measured, %d no mutable executed site, %d not run | killed %d/%d = %.0f%% | '
                  'per-function kill rate <20%%:%d 20-50%%:%d 50-80%%:%d 80-99%%:%d 100%%:%d | >=80%%: %d/%d'
                  % (lab, k['functions'], k['measured'], k['nosite'], k['unmeasured'], k['killed'], k['mutants'],
                     100.0 * k['killed'] / max(k['mutants'], 1), *k['buckets'], k['ge80'], k['measured']))
    if '--short' in a:
        return
    print(fmt_txt(ts, 'subsystem'), end='')
    tsv = a[a.index('--tsv') + 1] if '--tsv' in a else os.path.join(GCB, 'evidence.tsv')
    cols = ['part', 'name', 'addr', 'subsystem', 'verdict', 'evidence', 'level', 'diff_pass', 'diff_total', 'contexts',
            'ref_changed', 'write_diffs', 'ret_distinct', 'stores', 'calls', 'br_total', 'br_cov', 'insn_cov', 'kill', 'note', 'empty',
            'empty_ref', 'dispatch', 'mutants', 'mut_equiv', 'sites_exec', 'sites_total', 'hand_pass', 'hand_total',
            'hwonly', 'hw_contra', 'level_shown']
    with open(tsv, 'w') as f:
        f.write('\t'.join(cols) + '\n')
        for r in rows:
            r['level_shown'] = level_text(r)
            f.write('\t'.join(str(r.get(c, '')) for c in cols) + '\n')
    print('per-function evidence: %s' % tsv)
    if '--md' in a:
        md = a[a.index('--md') + 1]
        with open(md, 'w') as f:
            f.write('\n'.join(lines) + '\n\n' + fmt_md(tp, 'part') + '\n' + fmt_md(ts, 'subsystem'))
        print('markdown: %s' % md)
    if '--w2-status' in a:
        for b in BATCHES:
            if b == 'musyx':     # gamecore/wave2/musyx belongs to the musyx lane: its STATUS.md is theirs
                continue
            p = layout.path(GCT, 'wave2/%s/STATUS.md' % b)
            rs = [r for r in rows if r['part'] == 'wave2/' + b]
            if not os.path.exists(p) or not rs:
                continue
            s = open(p).read()
            s = re.sub(r'\n<!-- evidence:begin -->.*<!-- evidence:end -->\n', '\n', s, flags=re.S)
            t = table(rs, lambda r: r['subsystem'])
            sec = ['', '<!-- evidence:begin -->', '## Evidence (docs/059) — reclassification by the shared oracle', '',
                   'Written by `tools/port/report.py --w2-status` from `tools/port/w2_evidence.sh` (run by this batch\'s '
                   '`test.sh`). The verdict above is this batch\'s own oracle; this section is the gate\'s: the same ports and '
                   'cases through `gamecore/ported/rt/oracle.c` (caller frame replicated from the ROM disassembly, caller '
                   'stack compared). **VACUOUS** = every differential identical but the ROM wrote 0 compared bytes in all of '
                   'them (and no varying return from store/call-free code): no evidence, not counted as validated.', '',
                   fmt_md(t, 'subsystem')]
            vac = [r for r in rs if r['verdict'] == 'VACUOUS' and r['level'] != 'EMPTY']
            if vac:
                sec.append('VACUOUS (%d): ' % len(vac) + ', '.join('`%s` (%s)' % (r['name'], (r.get('note') or '').split('; ')[-1]) for r in vac))
                sec.append('')
            oth = [r for r in rs if r['verdict'] in ('FAIL', 'KFAIL')]
            if oth:
                sec.append('FAIL/KFAIL under the shared oracle: ' + ', '.join('`%s` %s' % (r['name'], r['verdict']) for r in oth))
                sec.append('')
            sec.append('<!-- evidence:end -->')
            open(p, 'w').write(s.rstrip('\n') + '\n' + '\n'.join(sec) + '\n')
            print('updated %s' % p)


if __name__ == '__main__':
    main()
