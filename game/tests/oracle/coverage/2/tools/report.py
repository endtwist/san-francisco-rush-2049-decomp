#!/usr/bin/env python3
"""report.py — per-group coverage reports for coverage group 2.

Inputs ($GC_BUILD_DIR/ported/cov2):
  report_plain_o2.tsv  final verdicts: oracle2 -K over ALL case files
  report_plain.tsv     stock oracle over cases_capture + cases_direct
  linecov_base.json    executed body lines, stock oracle, capture + direct only (the
                       starting point of this pass)            [optional]
  linecov.json         executed body lines, oracle2 -K, all case files
  mutation_base.json   executed-line mutants on the starting case set [optional]
  mutation2.json       executed-line mutants on all case files (final)
coverage/2: cases_*.txt, notes.json, known_failures2.txt, reports/pert_stats.json;
stock game/tests/oracle/test/contexts.json (stock contexts, the "before" column).
Outputs: reports/<group>.md, reports/summary.md, reports/functions.tsv
"""
import json, os
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__)); COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../../..'))
P = os.path.join(ROOT, 'game/tests/oracle')
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build')), 'ported')
C2 = os.path.join(B, 'cov2')
GROUPS = ["audio", "game_loop", "race", "render", "modes", "ai", "memory_res", "math", "multiplayer", "boot_sched"]
NOTES = json.load(open(os.path.join(COV, 'notes.json'))) if os.path.exists(os.path.join(COV, 'notes.json')) else {}
FILES = [('cap', 'cases_capture.txt'), ('dir', 'cases_direct.txt'), ('struct', 'cases_struct.txt'),
         ('pert', 'cases_pert.txt'), ('hand', 'cases_pert_hand.txt'), ('find', 'cases_pert_findings.txt')]


def jl(name):
    p = os.path.join(C2, name)
    return json.load(open(p)) if os.path.exists(p) else {}


def tsv(name):
    p = os.path.join(C2, name)
    out = {}
    if os.path.exists(p):
        for l in open(p).read().splitlines()[1:]:
            q = l.split('\t'); out[q[0]] = q
    return out


def frac(a, b):
    return '%d/%d' % (a, b) if b else '-'


def pct(a, b):
    return '%.0f%%' % (100.0 * a / b) if b else '-'


def surv_kinds(log):
    """classify surviving mutants by operator"""
    c = Counter()
    for x in log:
        if 'SURVIVED' not in x:
            continue
        if "' < ' -> ' <= '" in x or "' >= ' -> ' > '" in x or "' > ' -> ' >= '" in x or "' <= ' -> ' < '" in x:
            c['boundary'] += 1
        elif "' == ' -> ' != '" in x or "' != ' -> ' == '" in x:
            c['equality'] += 1
        elif 'pp_ld_s' in x and 'pp_ld_u' in x:
            c['sign'] += 1
        elif '1.0001f' in x:
            c['fp-const'] += 1
        elif '/*' in x or "+ 0)' ->" in x or "+ 4)' ->" in x:
            c['offset'] += 1
        else:
            c['arith'] += 1
    return c


def main():
    man = json.load(open(os.path.join(P, 'manifest.json')))['functions']
    names = sorted((n for n, r in man.items() if r.get('subsystem') in GROUPS and r.get('compiles')),
                   key=lambda n: int(man[n]['addr'], 16))
    stock_ctx = json.load(open(os.path.join(P, 'test/contexts.json')))['contexts']
    fin, stk = tsv('report_plain_o2.tsv'), tsv('report_plain.tsv')
    lc0, lc = jl('linecov_base.json'), jl('linecov.json')
    mu0, mu = jl('mutation_base.json'), jl('mutation2.json')
    pst = json.load(open(os.path.join(COV, 'reports', 'pert_stats.json'))) \
        if os.path.exists(os.path.join(COV, 'reports', 'pert_stats.json')) else {}
    cnt = {k: Counter() for k, _ in FILES}
    for k, f in FILES:
        fp = os.path.join(COV, f)
        if os.path.exists(fp):
            for l in open(fp):
                if l.startswith(('capture ', 'direct ')):
                    cnt[k][l.split()[1]] += 1
    known = {l.split()[0]: l.split(None, 1)[1].strip() for l in open(os.path.join(COV, 'known_failures2.txt'))
             if l.strip() and not l.startswith('#')}
    rows, per = [], defaultdict(list)
    for n in names:
        r = fin.get(n)
        v = r[3] if r else ('HELD-BACK' if man[n].get('held_back') else 'NO-CASE')
        if v == 'FAIL' and n in known:
            v = 'KFAIL2'
        # start of this pass: the earlier coverage/2 case set (linecov_base.json, made from it
        # before any change here): executed = at least one body line ran under a valid differential
        L0 = lc0.get(n, {})
        sv = ('executed' if L0.get('exec_lines') else 'not executed') if lc0 else '-'
        dp, dt = (int(r[4]), int(r[5])) if r else (0, 0)
        L0, L = lc0.get(n, {}), lc.get(n, {})
        m0, m = mu0.get(n, {}), mu.get(n, {})
        was = stock_ctx.get(n, [0, 0])
        row = dict(name=n, group=man[n]['subsystem'], addr=man[n]['addr'], size=man[n]['size'],
                   stock='context' if (was[0] or was[1]) else 'none', start=sv, verdict=v, diffs='%d/%d' % (dp, dt),
                   cases='/'.join(str(cnt[k][n]) for k, _ in FILES[:5]), findings=cnt['find'][n],
                   lines0=frac(L0.get('exec_lines', 0), L0.get('code_lines', 0)) if L0 else '-',
                   lines=frac(L.get('exec_lines', 0), L.get('code_lines', 0)),
                   linefrac=(L.get('exec_lines', 0) / L['code_lines']) if L.get('code_lines') else None,
                   mut0=frac(m0.get('killed', 0), m0.get('mutants', 0)) if m0 else '-',
                   mut=frac(m.get('killed', 0), m.get('mutants', 0)) if m else '-',
                   kill=(m['killed'] / m['mutants']) if m.get('mutants') else None,
                   msites='%s/%s' % (m.get('sites_executed', '-'), m.get('sites_total', '-')) if m else '-',
                   survivors=[x for x in m.get('log', []) if 'SURVIVED' in x],
                   pert=pst.get(n, {}).get('kept', 0), sk=surv_kinds(m.get('log', [])))
        weak = []
        if v in ('UNTESTED', 'NO-CASE', 'HELD-BACK'):
            weak.append('not executed')
        else:
            if row['linefrac'] is not None and row['linefrac'] < 0.5:
                weak.append('lines %s' % row['lines'])
            if row['kill'] is not None and m['mutants'] >= 2 and row['kill'] < 0.5:
                weak.append('mutants %s' % row['mut'])
            if not m and v == 'PASS' and L.get('code_lines'):
                weak.append('no mutant site on executed lines')
        row['weak'] = '; '.join(weak)
        row['note'] = NOTES.get(n, known.get(n, ''))
        rows.append(row); per[row['group']].append(row)
    os.makedirs(os.path.join(COV, 'reports'), exist_ok=True)
    cols = ['name', 'group', 'addr', 'size', 'stock', 'start', 'verdict', 'diffs', 'cases', 'findings',
            'lines0', 'lines', 'mut0', 'mut', 'msites', 'weak', 'note']
    with open(os.path.join(COV, 'reports', 'functions.tsv'), 'w') as f:
        f.write('\t'.join(cols) + '\n')
        for r in rows:
            f.write('\t'.join(str(r[c]) for c in cols) + '\n')

    def agg(rs):
        c = Counter(r['verdict'] for r in rs)
        ex = sum(1 for r in rs if r['verdict'] in ('PASS', 'FAIL', 'KFAIL2'))
        ex0 = sum(1 for r in rs if r['start'] == 'executed')

        def sm(key, i):
            return sum(int(r[key].split('/')[i]) for r in rs if r[key] != '-')
        return dict(c=c, ex=ex, ex0=ex0, stock=sum(1 for r in rs if r['stock'] == 'context'),
                    el0=sm('lines0', 0), tl0=sm('lines0', 1), el=sm('lines', 0), tl=sm('lines', 1),
                    mk0=sm('mut0', 0), mt0=sm('mut0', 1), mk=sm('mut', 0), mt=sm('mut', 1))
    summ = ['# Coverage group 2 — summary', '',
            'GENERATED by `tools/report.py`. Oracle = ROM code in mipsi vs the generated C on the same state, all 8 MB',
            'RDRAM + return compared (stock `gamecore/ported` oracle); final columns use **oracle2** (`tools/oracle2`: stock',
            'oracle + perturbation/bounding case ops + held-back ports, run with `-K`: also compares the caller stack',
            'frames above sp+48, which the stock oracle never checked). Executed = at least one valid differential.',
            '"start" = this pass\'s starting point (the earlier coverage/2 case set, stock oracle). Lines = executed lines of',
            'the function\'s own body (pp_NAME .. thunk, llvm-cov of the instrumented oracle). Mutants = tools/port/mutate.py',
            'operators on EXECUTED lines only (tools/mutate2.py, up to 30 sites per function spread over distinct lines),',
            'killed = the oracle FAILs; a survivor = executed but not pinned by any case.', '',
            '| group | functions | stock had context | executed (start) | executed (now) | PASS | KFAIL2 | FAIL | '
            'body lines (start) | body lines (now) | mutants killed (start) | mutants killed (now) |',
            '|---|---|---|---|---|---|---|---|---|---|---|---|']
    tot = []
    for g in GROUPS + [None]:
        rs = per[g] if g else tot
        a = agg(rs)
        if g:
            tot += rs
        summ.append('| %s | %d | %d | %d | %d | %d | %d | %d | %s (%s) | %s (%s) | %s (%s) | %s (%s) |' % (
            g or '**total**', len(rs), a['stock'], a['ex0'], a['ex'], a['c']['PASS'], a['c']['KFAIL2'], a['c']['FAIL'],
            frac(a['el0'], a['tl0']), pct(a['el0'], a['tl0']), frac(a['el'], a['tl']), pct(a['el'], a['tl']),
            frac(a['mk0'], a['mt0']), pct(a['mk0'], a['mt0']), frac(a['mk'], a['mt']), pct(a['mk'], a['mt'])))
    ncase = {k: sum(cnt[k].values()) for k, _ in FILES}
    summ += ['', 'Case lines: %s.' % ', '.join('%s %d' % (f, ncase[k]) for k, f in FILES), '']
    summ += ['## Not executed', '']
    ne = [r for r in tot if r['weak'].startswith('not executed')]
    summ += ['none — every function in the ten groups has at least one valid ROM-vs-C differential.'] if not ne else \
        ['| function | group | verdict | why |', '|---|---|---|---|'] + \
        ['| %s | %s | %s | %s |' % (r['name'], r['group'], r['verdict'], r['note']) for r in ne]
    summ += ['', '## Newly executed in this pass', '', '| function | group | how |', '|---|---|---|']
    for r in tot:
        if r['start'] != 'executed' and r['verdict'] in ('PASS', 'FAIL', 'KFAIL2'):
            summ.append('| %s | %s | %s |' % (r['name'], r['group'], r['note'].replace('|', '\\|')))
    summ += ['', '## Classified FAILs (known_failures2.txt)', '', '| function | class / evidence |', '|---|---|']
    for r in tot:
        if r['verdict'] in ('KFAIL2', 'FAIL'):
            summ.append('| %s | %s |' % (r['name'], r['note'] or 'UNCLASSIFIED'))
    summ += ['', '## Findings on perturbed states (cases_pert_findings.txt, not gating)', '']
    fl = [r for r in tot if r['findings']]
    summ += ['none'] if not fl else ['| function | lines | note |', '|---|---|---|'] + \
        ['| %s | %d | %s |' % (r['name'], r['findings'], r['note'].replace('|', '\\|')) for r in fl]
    tk = Counter()
    for r in tot:
        tk.update(r['sk'])
    summ += ['', '## Surviving mutants by kind (all groups)', '',
             ', '.join('%s %d' % (k, v) for k, v in tk.most_common()) + '.', '',
             '- boundary (`<`->`<=`, `>=`->`>`): killed only by an input exactly at the boundary; in clamps/min/max',
             '  (`x < 0 ? 0 : x`, `t < a ? t : a`) both branches agree at equality, so these are EQUIVALENT mutants.',
             '- sign (`pp_ld_s16`->`pp_ld_u16`): the loaded field is never negative in any real or perturbed state the',
             '  ROM accepts (or only feeds a same-width store / mask).',
             '- fp-const (`c` -> `c*1.0001f`): the result is consumed by a comparison or an int conversion that the',
             '  tiny change does not flip.',
             '- offset (`+N /*field*/` -> `+N+4`): the neighbouring field holds the same value in every case',
             '  (poison candidates cover written fields; read-only neighbours are often equal, e.g. zero padding).',
             '- equality / arith: value-dependent; listed per function in the group reports.']
    summ += ['', '## Weakly covered (executed, but < 50% body lines or < 50% executed-line mutants killed)', '',
             '| function | group | lines | mutants (start -> now) | weak | why / first survivors |', '|---|---|---|---|---|---|']
    for r in tot:
        if r['weak'] and not r['weak'].startswith('not executed'):
            sk = ', '.join('%d %s' % (v, k) for k, v in r['sk'].most_common())
            why = (r['note'] + ('<br>' if r['note'] else '')) + ('survivors: ' + sk if sk else '')
            summ.append('| %s | %s | %s | %s -> %s | %s | %s |' % (r['name'], r['group'], r['lines'], r['mut0'], r['mut'],
                                                                 r['weak'], why))
    summ += ['', '## For other owners (not changed here)', '',
             '1. **Stock oracle blind spot** (`game/runtime/test/oracle.c`, tools/port): only RDRAM is compared, so a',
             '   captured call writing through a pointer to its caller\'s stack-local (vectors, matrices; the oracle stack',
             '   lives above 8 MB) is never checked. oracle2 `-K` compares the caller frames above sp+48 (sp+16..47 hold',
             '   stack args the oracle replicates for REF only, after the snapshot). No new FAIL appeared with `-K`;',
             '   euler_to_matrix went 0/30 -> 25/30 killed on the same cases.',
             '2. **Runtime float->unsigned** (`rt/pp_rt.h`): IDO\'s inline unsigned conversion saturates a negative',
             '   result to 0xFFFFFFFF (`bltz` after `cvt.w.s`); `pp_f2i_u32` returns (u32)(s32)trunc(v) and',
             '   `pp_f2i_u8/u16` take the low bits of the signed result. Seen on perturbed inputs in MP_TargetSteerPos',
             '   (u8 volume/pan) and ghost_frame (cases_pert_findings.txt).',
             '3. **Missing IPA argument maps** (tools/port/data/argmaps.txt): car_reset_position `args=s3`,',
             '   res_ensure_active `args=t0` (both found by perturbing the captured a0: the ROM ignored it),',
             '   snd_node_requeue_state3 takes n in `$s0` (direct cases). Stock capture cases pass only because the callers',
             '   happen to have a0 equal to the real register. Here: argmaps2.txt.',
             '4. **Variable shifts** (port.py): `1 << n` with n >= 32 is UB in C; MIPS `sllv` uses n & 31',
             '   (target_pickup_collect on a perturbed byte). Emitting `(n & 31)` would make the port total.',
             '5. **mipsi FCSR** (`rt/mipsi.c`): cvt/trunc never set cause/flag bits, so IDO\'s float->unsigned path for',
             '   values >= 2^31 (which tests the Invalid flag) takes the wrong branch in REF; `pp_f2i_u32` matches the',
             '   hardware there. Not hit by any case; a REF-vs-hardware caveat.',
             '6. **test.sh** does not pick up coverage/*/: see README.md for the one-line hook.']
    open(os.path.join(COV, 'reports', 'summary.md'), 'w').write('\n'.join(summ) + '\n')
    for g in GROUPS:
        out = ['# Coverage group 2 — %s' % g, '', 'GENERATED by `tools/report.py`; columns as in summary.md. '
               'cases = capture/direct/struct/pert/hand lines.', '',
               '| function | addr | size | stock | start | verdict | diffs | cases | body lines start -> now | '
               'mutants start -> now (executed sites/all sites) | weak | note |',
               '|---|---|---|---|---|---|---|---|---|---|---|---|']
        for r in per[g]:
            out.append('| %s | %s | %d | %s | %s | %s | %s | %s | %s -> %s | %s -> %s (%s) | %s | %s |' % (
                r['name'], r['addr'], r['size'], r['stock'], r['start'], r['verdict'], r['diffs'], r['cases'],
                r['lines0'], r['lines'], r['mut0'], r['mut'], r['msites'], r['weak'], r['note'].replace('|', '\\|')))
        out += ['', '## Surviving mutants (executed lines)', '']
        for r in per[g]:
            for s in r['survivors']:
                out.append('- `%s`: %s' % (r['name'], s))
        open(os.path.join(COV, 'reports', '%s.md' % g), 'w').write('\n'.join(out) + '\n')
    print('reports written to', os.path.join(COV, 'reports'))


if __name__ == '__main__':
    main()
