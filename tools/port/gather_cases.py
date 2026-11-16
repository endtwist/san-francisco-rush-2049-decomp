#!/usr/bin/env python3
"""gather_cases.py — every gating oracle case source of gamecore/ported, merged.

  gather_cases.py OUT_CASES OUT_SHARD_PREFIX NSHARDS

Sources (docs/059 sec. 2): gamecore/ported/test/cases.txt, the gate's own
discriminating contexts gamecore/ported/test/cases_gate*.txt, plus EVERY
gamecore/ported/coverage/*/cases*.txt (auto-globbed, so a new case file gates
the day it lands), INCLUDING the files that hold findings (`*finding*`,
`*failing*`: real ROM-vs-port disagreements). Since docs/059 sec. 8 every one
of those lines gates: a disagreement fails unless the line carries
`xfail=TAG` and known_failures.txt lists `NAME@TAG` with the reason (the oracle
enforces it; xfail=NAN only for NaN-only differences). `cases_loop*.txt` lines are
bounded loop differentials (coverage/1 loopdiff format) and get the `loop`
mode word. Placeholders are expanded here:
  ${ROOT} ${M64CTL} ${W2CAP}       as the oracle does
  ${COV1_PATCHED}                  $GCB/cov1/patched   (coverage/1/tools/materialize.py)
  ${COV2VAR}                       $GCB/ported/cov2/variants (coverage/2/tools/variants.py)
Identical lines (comment stripped) are run once. Lines whose dump (or entry
register file) is missing are kept (the oracle counts them per function) and
counted here per source: printed as SKIP lines, never silent.
Writes OUT_CASES and OUT_SHARD_PREFIX<k> (comma lists of function names,
balanced by an estimated cost) for k < NSHARDS.
"""
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')   # the tree: gamecore (reference, default) | game | a path (tools/refactor/tree.sh, docs/129)
GCN = os.path.basename(os.path.normpath(GCT))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout (docs/133): ported/ is tests/oracle/ in the subsystem layout
P = layout.path(GCT, 'ported')
TMP = os.environ.get('TMPDIR', '/tmp')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(TMP, GCN + '-build')).rstrip('/')
VARS = {
    '${ROOT}': ROOT,
    '${M64CTL}': os.environ.get('M64CTL', '/tmp/m64ctl'),
    '${W2CAP}': os.environ.get('W2CAP', '/tmp/m64-w2/cap'),
    '${COV1_PATCHED}': os.path.join(GCB, 'cov1/patched'),
    '${COV2VAR}': os.path.join(GCB, 'ported/cov2/variants'),
}


def sources():
    out = [('wave1', os.path.join(P, 'test/cases.txt'))]
    # gate-generated discriminating contexts (tools/port/discrim.py)
    for f in sorted(glob.glob(os.path.join(P, 'test/cases_gate*.txt'))):
        out.append(('gate' + os.path.basename(f)[len('cases_gate'):-4], f))
    for f in sorted(glob.glob(os.path.join(P, 'coverage/*/cases*.txt'))):
        rel = os.path.relpath(f, P)
        out.append((rel.replace('coverage/', 'cov').replace('/cases', '').replace('.txt', ''), f))
    return out


def strip(l):
    m = re.search(r'(^|\s)#', l)
    if m:
        l = l[:m.start()]
    return ' '.join(l.split())


def expand(l):
    for k, v in VARS.items():
        l = l.replace(k, v)
    return l


def main():
    out_cases, prefix, nshards = sys.argv[1], sys.argv[2], int(sys.argv[3])
    seen, lines, cost = set(), [], {}
    print('== case sources (gating) ==')
    exists = {}
    def have(p):
        if p not in exists:
            exists[p] = os.path.exists(p)
        return exists[p]
    tot = [0, 0, 0, 0]
    for label, f in sources():
        n = dup = skip = 0
        ex = ''
        loop = os.path.basename(f).startswith('cases_loop')
        for raw in open(f):
            if not raw.strip() or raw.lstrip().startswith('#'):
                continue
            l = strip(expand(raw.rstrip('\n')))
            if not l:
                continue
            if loop and not l.startswith('loop '):
                l = 'loop ' + l
            n += 1
            if l in seen:
                dup += 1
                continue
            seen.add(l)
            t = l.split()
            if len(t) < 3:
                continue
            mode, name, dump = t[0], t[1], t[2]
            miss = not have(dump) or (mode.startswith('entry') and len(t) > 3 and not have(t[3]))
            if miss:
                skip += 1
                ex = ex or (dump if not have(dump) else t[3])
            w = 1
            if mode in ('capture', 'capos'):
                try:
                    w = 2 + int(t[4])
                except (IndexError, ValueError):
                    w = 6
            elif mode == 'loop':
                w = 3
            if not miss:
                cost[name] = cost.get(name, 0) + w
            else:
                cost.setdefault(name, 0)
            lines.append(l)
        tot[0] += n; tot[1] += dup; tot[2] += skip
        print('  %-22s %6d lines  %5d duplicate  %5d run%s' % (label, n, dup, n - dup - skip,
              ('   SKIP %d (dump missing, e.g. %s)' % (skip, ex)) if skip else ''))
    print('  %-22s %6d lines  %5d duplicate  %5d unique, %d skipped (dump missing)' %
          ('total', tot[0], tot[1], len(lines), tot[2]))
    if tot[2]:
        print('SKIP: %d case lines have a missing dump (counted per function in the report; set M64CTL/W2CAP or '
              're-create the captures)' % tot[2])
    with open(out_cases, 'w') as o:
        o.write('# GENERATED by tools/port/gather_cases.py (all gating case sources, expanded, deduplicated)\n')
        o.write('\n'.join(lines) + '\n')
    bins = [[0, []] for _ in range(nshards)]
    for name, c in sorted(cost.items(), key=lambda kv: -kv[1]):
        b = min(bins, key=lambda x: x[0])
        b[0] += max(c, 1); b[1].append(name)
    for k, (c, names) in enumerate(bins):
        open('%s%d' % (prefix, k), 'w').write(','.join(names) + '\n')


if __name__ == '__main__':
    main()
