#!/usr/bin/env python3
"""eval.py — reclassify a shard's functions after feeding (docs/080).

  eval.py --shard NAME [--names a,b]   -> dumps/harvest10/NAME/eval/{report_<part>.tsv,eval.tsv}

For each oracle part of the shard, runs the part's oracle (as feed.py finds it in
$GC_BUILD_DIR) over ALL gating lines of the shard's functions: the build's cases_all.txt
plus every gamecore/.../test/cases_gate_harvest_*.txt of that part (de-duplicated), and
writes the per-function report. eval.tsv: before (worklist class) -> after, with
  VACUOUS / V1 (VALIDATED) / V2 (V1 + >= 80 % ROM branch outcomes + >= 2 dumps) /
  FAIL / KFAIL, and the docs/059 numbers behind it. V3 needs the mutation gate
  (tools/port/mutgate.py --names / mutgate_w2.py) on the newly V2 functions: run.sh --mutate.
The official count stays tools/port/report.py over the full test.sh runs."""
import argparse, glob, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, HERE)
from worklist import read_tsv  # noqa: E402
from feed import part_env, expand, GCB  # noqa: E402


def level(r):
    if r['verdict'] in ('FAIL', 'KFAIL', 'UNTESTED'):
        return r['verdict']
    if r['evidence'] != 'VALIDATED':
        return 'VACUOUS'
    bt, bo, ctx = int(r['br_total'] or 0), int(r['br_outcomes'] or 0), int(r['contexts'] or 0)
    brc = 1.0 if bt == 0 else bo / (2.0 * bt)
    return 'V2' if brc >= 0.8 and ctx >= 2 else 'V1'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--shard', required=True)
    ap.add_argument('--names', default='')
    a = ap.parse_args()
    rows = read_tsv(os.path.join(HERE, 'shards', a.shard + '.tsv'))
    if a.names:
        want = set(a.names.split(','))
        rows = [r for r in rows if r['name'] in want]
    wd = os.path.join(ROOT, 'dumps/harvest10', a.shard, 'eval')
    os.makedirs(wd, exist_ok=True)
    after = {}
    for part in sorted({r['part'] for r in rows}):
        names = [r['name'] for r in rows if r['part'] == part]
        pe = part_env(part)
        if not pe:
            print('SKIP %s: no oracle in %s' % (part, GCB))
            continue
        exe, opts, allc, env, cdir = pe
        seen, lines = set(), []
        srcs = ([allc] if os.path.exists(allc) else []) + sorted(glob.glob(os.path.join(cdir, 'cases_gate_harvest_*.txt')))
        for f in srcs:
            for l in open(f):
                if l.startswith('#') or len(l.split()) < 3 or l.split()[1] not in names:
                    continue
                e = expand(l.split('  #')[0].split(' #')[0].strip(), env)
                if e not in seen:
                    seen.add(e)
                    lines.append(e)
        cf = os.path.join(wd, 'cases_%s.txt' % part.replace('/', '_'))
        open(cf, 'w').write('\n'.join(lines) + '\n')
        rep = os.path.join(wd, 'report_%s.tsv' % part.replace('/', '_'))
        kn = os.path.join(ROOT, 'gamecore/ported/known_failures.txt') if part == 'wave1' else \
            os.path.join(os.path.dirname(exe), 'known.txt')
        brf = os.path.join(wd, 'branches_%s.txt' % part.replace('/', '_'))
        subprocess.run(['sh', os.path.join(HERE, 'slot.sh'), 'timeout', '7200', exe, cf, '-f', ','.join(names), '-r', rep, '-k', kn, '-C', brf] + opts,
                       capture_output=True, text=True, env=dict(os.environ, ROOT=ROOT, **env))
        if os.path.exists(rep):
            for r in read_tsv(rep):
                after[r['name']] = r
    out = os.path.join(wd, 'eval.tsv')
    tally = {}
    with open(out, 'w') as f:
        f.write('name\taddr\tpart\tbefore\tafter\tdiff_pass\tdiff_total\tref_changed\tret_distinct\tcontexts\tbr_outcomes/2*br_total\tnote\n')
        for r in rows:
            x = after.get(r['name'])
            lv = level(x) if x else 'NOT-RUN'
            tally[(r['cls'], lv)] = tally.get((r['cls'], lv), 0) + 1
            if x:
                f.write('\t'.join([r['name'], r['addr'], r['part'], r['cls'], lv, x['diff_pass'], x['diff_total'], x['ref_changed'],
                                   x['ret_distinct'], x['contexts'], '%s/%d' % (x['br_outcomes'], 2 * int(x['br_total'] or 0)), x['note']]) + '\n')
            else:
                f.write('\t'.join([r['name'], r['addr'], r['part'], r['cls'], lv] + [''] * 7) + '\n')
    print('eval %s: %s' % (a.shard, ', '.join('%s->%s %d' % (b, c, n) for (b, c), n in sorted(tally.items()))))
    print('wrote', os.path.relpath(out, ROOT))


if __name__ == '__main__':
    main()
