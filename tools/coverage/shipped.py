#!/usr/bin/env python3
"""tools/coverage/shipped.py — shipped-port audit (docs/126).

Owner rule (docs/056 sec. 9, tools/coverage/data/unshipped.tsv): a port that production does not run is never
credited. The done count (reachmap.py report -> data/levels.tsv) credits ports from oracle evidence and lane
docs; this tool checks every LIVE function the report counts as done against what production actually
dispatches, read from the running programs themselves (not from source tables):

  ports lists  `tools/playable/run --list-ports FILE` (the headless runner: the apps' boot path, boot_install)
               and `tools/gate/standalone_app.sh --list-ports FILE` (the Mac app's GameCoreBridge: gcb_init +
               boot_install, RUSH_BOOT=1 as GameCore.swift sets it). Both are boot_list_ports() output
               (gamecore/boot/boot_overlay.c): every ROM address pp_call resolves to C code (hand table >
               merged registry > shim table of the production fallback), overlay addresses per image
               (A front end = inventory ovl1, B battle = ovl2), with the registration source.

Checks, per live done function (levels.tsv class in V3 / NOMUT / NOOUT / EMPTY / REPLACED, dead '-'):
  V3, NOMUT, NOOUT, EMPTY   the address must be dispatched to C code in EVERY ports list, at the function's
                            image (main for static/game, A for ovl1, B for ovl2). EMPTY follows docs/056 sec. 9
                            ("C body of the registered port"): the empty port must be registered; the loud stub
                            is not the ROM's jr ra.                                     -> MISSING
                            and the code that runs must be the credited implementation:
                              report:<part>   the merged registry entry of that part and name (no hand entry
                                              in front of it)
                              lane:<src>      a hand entry (the lane's hand port)
                              SHIM            the shim table entry (no port in front of it)
                              hand_empty.tsv  a hand entry
                            otherwise                                                   -> OTHER_IMPL
                            and every ports list must run the same implementation        -> OTHER_IMPL
  REPLACED                  the replaced.tsv row's replacement must exist (direct/doc: the file exists and names
                            the function's address or name; via: every named routine is itself a REPLACED row;
                            native: libgcc, the host compiler) and its gate script must exist -> BAD_REPLACED.
                            Whether production dispatches the address is reported (column `dispatched`), not
                            gated: a REPLACED routine can be internal to a replaced library call.

Reviewed exceptions (data/shipped_review.tsv, machine-checked on every run, docs/126 sec. 3): `inside` (code that
only runs inside another port: an IPA helper the container's C calls directly, or a ROM tail; the container must be
dispatched in every list) and `wrapper` (a host wrapper in front of the credited port that calls it unchanged in the
default configuration; every list must run the credited port or exactly that wrapper). A finding a review row
covers is written as REVIEWED_INSIDE / REVIEWED_WRAPPER and does not fail the gate; a review row whose check fails
is BAD_REVIEW.

Output: data/shipped.tsv (every finding, with the evidence and a suggested fix) and data/shipped_ports.tsv
(the production dispatch table: the first ports list, with a column naming the lists that agree). Exit 1 when
any finding other than REVIEWED_* is present (the coordinator decides each: register the port, or add an
unshipped.tsv row).

reachmap.py report applies data/shipped.tsv by default (docs/127; `--no-shipped` skips it): every function listed
there is reclassified UNPORTED and report exits 1. levels.tsv then keeps the credit the finding took away in its
`credit_before_shipped` column (CLASS|source); this tool checks that credit, so a finding stays until production
runs the credited code (no flip-flop between two report runs).

usage: shipped.py --ports LABEL=FILE [--ports LABEL=FILE ...] [--levels FILE] [--out FILE] [--ports-out FILE]
                  [--quiet]
"""
import argparse, csv, glob, os, re, sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')   # the tree: gamecore (reference, default) | game | a path (tools/refactor/tree.sh, docs/129)
GCN = os.path.basename(os.path.normpath(GCT))
DATA = os.path.join(HERE, 'data')
DONE = ('V3', 'EMPTY', 'NOMUT', 'NOOUT', 'REPLACED')
IMG = {'static': 'main', 'game': 'main', 'ovl1': 'A', 'ovl2': 'B'}


def rows(path):
    return csv.DictReader((l for l in open(path) if not l.startswith('#')), delimiter='\t')


def load_ports(spec):
    label, _, path = spec.partition('=')
    if not path:
        label, path = os.path.splitext(os.path.basename(spec))[0], spec
    t = {}
    for r in rows(path):
        t[(r['image'], int(r['addr'], 16))] = r
    if not t:
        sys.exit('shipped: %s: empty ports list' % path)
    return label, path, t


_PROD = None


def prod_registry():
    """{addr: (part, name)} of registry_prod.c (tools/port/merge.py manifest), as reachmap.py reads it"""
    global _PROD
    if _PROD is None:
        sys.path.insert(0, HERE)
        import reachmap
        _PROD = reachmap.prod_registry()
    return _PROD


_TREE = None


def tree_ports():
    """{addr: [(file, line, name)]} every PPPortInfo-like definition naming an address in gamecore/ and the apps
    (where a port of a missing address exists in the source tree)"""
    global _TREE
    if _TREE is None:
        _TREE = defaultdict(list)
        pat = re.compile(r'"([^"]+)"\s*,\s*0x(8[0-9A-Fa-f]{7})u?\s*,')
        for p in glob.glob(os.path.join(GCT, '**/*.c'), recursive=True) + \
                glob.glob(os.path.join(ROOT, 'Rush2049-Mac/Sources/**/*.c'), recursive=True):
            rel = os.path.relpath(p, ROOT)
            for i, l in enumerate(open(p, errors='ignore'), 1):
                for m in pat.finditer(l):
                    _TREE[int(m.group(2), 16)].append((rel, i, m.group(1)))
    return _TREE


def evidence_rows():
    ev = defaultdict(list)
    for r in csv.DictReader(open(os.path.join(DATA, 'evidence.tsv')), delimiter='\t'):
        if r['addr']:
            ev[int(r['addr'], 16)].append(r)
    return ev


GATE_PATHS = {'modes': 'tools/playable/run', 'pak': 'tools/gate/pak.sh', 'selftest': 'tools/gate/app_selftest.sh',
              'run_all': 'gamecore/run_all.sh', 'keys': 'tools/gate/playable_keys.sh', 'norom': 'tools/gate/no_rom.sh'}


def check_replaced(rp, by_name_replaced):
    """-> None (ok) or the reason the REPLACED row's replacement / gate cannot be found"""
    how, repl, gate = rp['how'], rp['replacement'], rp['gate']
    probs = []
    if how in ('direct', 'doc', 'boot'):
        f = re.sub(r'\s*\(\+\d+\)\s*$', '', repl).strip()
        p = os.path.join(ROOT, f)
        if not f or not os.path.exists(p):
            probs.append('replacement file %r missing' % f)
        else:
            t = open(p, errors='ignore').read()
            a = int(rp['addr'], 16)
            if not re.search(r'0x%08X' % a, t, re.I) and not re.search(r'\b%s\b' % re.escape(rp['name']), t):
                probs.append('replacement file %s names neither 0x%08X nor %s' % (f, a, rp['name']))
    elif how == 'via':
        names = [x.strip() for x in repl.replace('inside', '').split(',') if x.strip()]
        bad = [n for n in names if n not in by_name_replaced]
        if not names or bad:
            probs.append('via %s: not REPLACED rows: %s' % (repl, ', '.join(bad) or '(none named)'))
    elif how == 'native':
        pass
    else:
        probs.append('no replacement (how %r)' % how)
    if how != 'native':
        keys = [k.strip() for k in re.split(r'[;]', gate) if k.strip()]
        if not keys:
            probs.append('no gate')
        for k in keys:
            w = k.split()[0]
            gp = GATE_PATHS.get(w)
            if gp is None:
                probs.append('gate %r unknown' % k)
            elif not os.path.exists(os.path.join(ROOT, gp)):
                probs.append('gate %s: %s missing' % (w, gp))
    return '; '.join(probs) or None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--ports', action='append', required=True, help='LABEL=FILE (boot_list_ports TSV); repeatable')
    ap.add_argument('--levels', default=os.path.join(DATA, 'levels.tsv'))
    ap.add_argument('--out', default=os.path.join(DATA, 'shipped.tsv'))
    ap.add_argument('--ports-out', default=os.path.join(DATA, 'shipped_ports.tsv'))
    ap.add_argument('--review', default=os.path.join(DATA, 'shipped_review.tsv'))
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args()
    lists = [load_ports(s) for s in a.ports]
    ev = evidence_rows()
    rep = {(r['image'], int(r['addr'], 16)): r for r in rows(os.path.join(ROOT, 'tools/port/data/replaced.tsv'))}
    by_name_replaced = {r['name'] for r in rep.values() if r['status'] == 'REPLACED'}
    review = {(r['image'], int(r['addr'], 16)): r for r in rows(a.review)} if os.path.exists(a.review) else {}
    findings = []
    n_checked = defaultdict(int)
    for r in rows(a.levels):
        cbs = r.get('credit_before_shipped') or '-'
        if cbs != '-':                       # reachmap report took this credit away for an earlier finding: re-check it
            r = dict(r, **dict(zip(('class', 'level_source'), cbs.split('|', 1))))
        if r['class'] not in DONE or r['dead'] != '-':
            continue
        img, addr, cls, src = r['image'], int(r['addr'], 16), r['class'], r['level_source']
        n_checked[cls] += 1
        k = (IMG[img], addr)
        disp = {lb: t.get(k) for lb, _, t in lists}
        dstr = '; '.join('%s: %s' % (lb, ('%s %s [%s]' % (d['tier'], d['name'], d['source'])) if d else 'STUB')
                         for lb, d in disp.items())
        base = {'image': img, 'addr': '0x%08X' % addr, 'name': r['name'], 'class': cls, 'level_source': src,
                'dispatched': dstr}
        if cls == 'REPLACED':
            rp = rep.get((img, addr))
            why = check_replaced(rp, by_name_replaced) if rp else 'no replaced.tsv row'
            if why:
                findings.append(dict(base, finding='BAD_REPLACED', reason=why))
            continue
        missing = [lb for lb, d in disp.items() if d is None]
        rv = review.get((img, addr))
        if missing and rv and rv['kind'] == 'inside':
            ca = int(rv['ref'], 16)
            cm = [lb for lb, _, t in lists if (IMG[img], ca) not in t]
            if cm:
                findings.append(dict(base, finding='BAD_REVIEW', reason='shipped_review.tsv: container 0x%08X not dispatched in %s'
                                     % (ca, ', '.join(cm))))
            else:
                findings.append(dict(base, finding='REVIEWED_INSIDE', reason='runs inside 0x%08X %s (dispatched in every list): %s' % (
                    ca, lists[0][2][(IMG[img], ca)]['name'], rv['reason'])))
            continue
        if missing:
            findings.append(dict(base, finding='MISSING',
                                 reason='no C port dispatched at %s 0x%08X in %s: production runs the loud stub'
                                        % (IMG[img], addr, ', '.join(missing))))
            continue
        wrapper = rv['ref'] if rv and rv['kind'] == 'wrapper' else None
        nfind = len(findings)
        # the code that runs vs the credited implementation
        want = None
        if src.startswith('report:'):
            part = src[len('report:'):]
            er = [e for e in ev.get(addr, []) if e['part'] == part]
            nm = er[0]['name'] if er else r['name']
            want = 'the merged registry entry %s:%s' % (part, nm)
            pr = prod_registry().get(addr)
            for lb, d in disp.items():
                if d['tier'] != 'registry' and d['name'] == wrapper:
                    continue
                if d['tier'] != 'registry':
                    findings.append(dict(base, finding='OTHER_IMPL', reason='%s runs %s %s (%s), not %s' % (
                        lb, d['tier'], d['name'], d['source'], want)))
                    break
                if pr != (part, nm):
                    findings.append(dict(base, finding='OTHER_IMPL', reason='%s: registry_prod.c ships %s for 0x%08X, not %s'
                                         % (lb, '%s:%s' % pr if pr else 'nothing', addr, want)))
                    break
        elif src.startswith('lane:') or src.startswith('hand_empty.tsv'):
            for lb, d in disp.items():
                if d['tier'] != 'hand':
                    findings.append(dict(base, finding='OTHER_IMPL', reason='%s runs %s %s (%s), not a hand port (credit %s)' % (
                        lb, d['tier'], d['name'], d['source'], src[:80])))
                    break
        elif src.startswith('SHIM'):
            for lb, d in disp.items():
                if d['tier'] != 'shim' and d['name'] == wrapper:
                    continue
                if d['tier'] != 'shim':
                    findings.append(dict(base, finding='OTHER_IMPL', reason='%s runs %s %s (%s) in front of the credited shim' % (
                        lb, d['tier'], d['name'], d['source'])))
                    break
        else:
            findings.append(dict(base, finding='UNKNOWN_SOURCE', reason='level source %r: no rule' % src[:80]))
        if len(findings) == nfind:
            impls = {(d['tier'], d['name']) for d in disp.values()}
            if len(impls) > 1 and not (wrapper and len({x for x in impls if x[1] != wrapper}) <= 1):
                findings.append(dict(base, finding='OTHER_IMPL', reason='the ports lists run different implementations: %s' % '; '.join(
                    '%s %s %s (%s)' % (lb, d['tier'], d['name'], d['source']) for lb, d in disp.items())))
            elif wrapper and any(d['name'] == wrapper for d in disp.values()):
                findings.append(dict(base, finding='REVIEWED_WRAPPER', reason='%s: %s' % (wrapper, rv['reason'])))
    # where a port of each missing / other address exists in the tree, and the evidence row's dispatch column
    for f in findings:
        addr = int(f['addr'], 16)
        tp = tree_ports().get(addr, [])
        f['tree'] = '; '.join('%s:%d %s' % t for t in tp[:6]) or '-'
        er = [e for e in ev.get(addr, [])]
        f['evidence_dispatch'] = '; '.join('%s:%s %s %s' % (e['part'], e['name'], e['level'], e['dispatch'] or '-') for e in er) or '-'
    cols = ['finding', 'image', 'addr', 'name', 'class', 'level_source', 'reason', 'dispatched', 'tree', 'evidence_dispatch']
    with open(a.out, 'w') as o:
        o.write('# GENERATED by tools/coverage/shipped.py (docs/126): live functions counted as done whose credited code '
                'production does not run. ports lists: %s. levels: %s\n' % (
                    ', '.join('%s=%s' % (lb, os.path.basename(p)) for lb, p, _ in lists), os.path.relpath(a.levels, ROOT)))
        o.write('\t'.join(cols) + '\n')
        for f in sorted(findings, key=lambda f: (f['finding'], f['image'], f['addr'])):
            o.write('\t'.join(str(f.get(c, '')).replace('\t', ' ') for c in cols) + '\n')
    if a.ports_out:
        lb0, p0, t0 = lists[0]
        keys = sorted(set().union(*[set(t) for _, _, t in lists]), key=lambda k: (k[1], k[0]))
        with open(a.ports_out, 'w') as o:
            o.write('# GENERATED by tools/coverage/shipped.py (docs/126) from boot_list_ports output (%s): every ROM address '
                    'production dispatches to C code. per-list columns: tier name (registration source); "-" = not dispatched\n'
                    % ', '.join(lb for lb, _, _ in lists))
            o.write('addr\timage\t' + '\t'.join(lb for lb, _, _ in lists) + '\tsame\n')
            for k in keys:
                cells = []
                for _, _, t in lists:
                    d = t.get(k)
                    cells.append('%s %s (%s)' % (d['tier'], d['name'], d['source']) if d else '-')
                o.write('0x%08X\t%s\t%s\t%s\n' % (k[1], k[0], '\t'.join(cells), 'yes' if len(set(cells)) == 1 else 'no'))
    for (img, addr), rv in review.items():   # review rows that no longer match a finding: stale
        if not any(f['image'] == img and int(f['addr'], 16) == addr and f['finding'].startswith(('REVIEWED', 'BAD_REVIEW'))
                   for f in findings):
            findings.append({'finding': 'BAD_REVIEW', 'image': img, 'addr': '0x%08X' % addr, 'name': rv['name'], 'class': '-',
                             'level_source': '-', 'dispatched': '-', 'tree': '-', 'evidence_dispatch': '-',
                             'reason': 'stale shipped_review.tsv row (%s %s): no longer needed or no longer a live done function'
                                       % (rv['kind'], rv['ref'])})
    cnt = defaultdict(int)
    for f in findings:
        cnt[f['finding']] += 1
    print('shipped: checked %d live done functions (%s) against %s: %d findings (%s) -> %s' % (
        sum(n_checked.values()), ' '.join('%s %d' % kv for kv in sorted(n_checked.items())),
        ' + '.join('%s (%d addresses)' % (lb, len(t)) for lb, _, t in lists), len(findings),
        ' '.join('%s %d' % kv for kv in sorted(cnt.items())) or 'none', os.path.relpath(a.out, ROOT)))
    if not a.quiet:
        for f in sorted(findings, key=lambda f: (f['finding'], f['image'], f['addr'])):
            print('  %-12s %s:%s %-28s %-8s %s\n      %s' % (f['finding'], f['image'], f['addr'], f['name'][:28], f['class'],
                                                         f['level_source'][:60], f['reason']))
    return 1 if any(not f['finding'].startswith('REVIEWED') for f in findings) else 0


if __name__ == '__main__':
    sys.exit(main())
