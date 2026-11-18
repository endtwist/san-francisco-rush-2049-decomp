#!/usr/bin/env python3
"""tools/refactor/field_coverage.py -- field naming coverage and the work lists of the next naming round.

Run field_accessors.py first (data/field_accessors.tsv), after field_groupings.py when splits are wanted.

COVERAGE. Sites = RDRAM load/store sites of game/ C source (scan.py, prod set, parameters resolved as statemap.py does,
a site resolved through several callers counted once). A site is resolved when its address maps to a state_map row
(SiteResolver: scalar, array field, with the real element counts of field_groupings.py); named when that row has a
confidence (a lane, rushtherock, our #define or a decomp global name; blank = unk_/placeholder).
  denominator = sites - blob sites.  named% = named / denominator.  Also shown: resolved% = resolved sites of the
  denominator, and named of resolved (pointer-relative and computed-address sites cannot be named by field naming:
  they need struct types at their allocation sites).
BLOB RULE. A row is a blob when every function that touches it is bulk-style (fieldlib.is_bulk: heap, memcpy/memmove/
memset, str*, DMA, relocate/rebase/poison/checksum/fixup, *_copy, zero, inflate, pool alloc/free, ...) or touches
>= 3000 distinct rows (a sweeper such as the heap poisoner or display-list relocator); or when no function touched it at
all in scan or trace (orphan: a trace artifact). Such rows are buffers whose content has no field structure to name.
LANES. A function's lane comes from its name prefix first (fieldlib.NAME_LANE: audio_options_*, video_options_*,
mainui_*, hud_*, split_views_* ... go by what they do, not by game/<dir>), else from game/<dir> (fieldlib.DIR_LANE;
battle/debugmenu/modes -> N3; unlisted dirs -> N4). A field belongs to the lane with most distinct accessing functions,
not counting bulk functions and generic helpers (touching > 300 rows); ties go to static accessors, then the lower lane.
WORK LISTS names/worklist_N<k>.tsv: unnamed non-blob rows of the lane, sorted by static site count then trace count,
each with its full accessor list.

  python3 tools/refactor/field_coverage.py [--map FILE] [--no-splits] [--scan FILE] [--lists] [--json OUT]
"""
import argparse, collections, json, os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fieldlib as fl
import field_accessors as fa
import rtree

DATA = fl.DATA
SWEEP = 3000
GENERIC = 300


def load_acc(path):
    """key -> (struct_path, name, source, static_sites, trace_ports, trace_count, [(rom, name, file)])"""
    out = {}
    for l in open(path):
        if l.startswith('#') or l.startswith('key\t'):
            continue
        t = l.rstrip('\n').split('\t')
        al = []
        for fe in t[7].split(';') if len(t) > 7 else []:
            if fe:
                rom, name, file = (fe.split(':', 2) + ['', ''])[:3]
                al.append((rom, name, file))
        out.setdefault(t[0], (t[1], t[2], t[3], int(t[4]), int(t[5]), int(t[6]), al))
    return out


def classify(acc):
    """-> (blob set, generic function names)"""
    rows_of = collections.Counter()
    for key, v in acc.items():
        for n in {n for _, n, _ in v[6]}:
            rows_of[n] += 1
    blob = set()
    for key, v in acc.items():
        names = {n for _, n, _ in v[6]}
        if not names:
            blob.add(key)
        elif all(fl.is_bulk(n) or rows_of[n] >= SWEEP for n in names):
            blob.add(key)
    return blob, {n for n, c in rows_of.items() if c > GENERIC}


def coverage(sites, resolver, named, blob, tree):
    sub = collections.defaultdict(collections.Counter)
    per_key = collections.Counter()
    for a in sites:
        s = rtree.subsystem(tree, os.path.join(tree, a.file))
        k = resolver.key(a)
        c = sub[s]
        c['sites'] += 1
        if k is None:
            continue
        per_key[k] += 1
        if k in blob:
            c['blob'] += 1
            continue
        c['resolved'] += 1
        if k in named:
            c['named'] += 1
    return sub, per_key


def table(sub):
    rows, tot = [], collections.Counter()
    for s in sorted(sub):
        c = sub[s]
        # blob sites are resolved sites; unresolved sites stay in the denominator
        den = c['sites'] - c['blob']
        rows.append((s, c['sites'], c['blob'], den, c['resolved'], c['named']))
        for k in ('sites', 'blob', 'resolved', 'named'):
            tot[k] += c[k]
    return rows, tot


def show(title, sub):
    rows, tot = table(sub)
    print(title)
    print('%-14s %7s %6s %7s %8s %7s %8s %9s' % ('subsystem', 'sites', 'blob', 'denom', 'resolved', 'named', 'named%', 'of-resolv'))
    for s, n, b, d, r, nm in rows + [('TOTAL', tot['sites'], tot['blob'], tot['sites'] - tot['blob'], tot['resolved'], tot['named'])]:
        print('%-14s %7d %6d %7d %8d %7d %7.1f%% %8.1f%%' % (s, n, b, d, r, nm, 100.0 * nm / d if d else 0, 100.0 * nm / r if r else 0))
    return rows, tot


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--map', default=os.path.join(HERE, 'state_map.tsv'))
    ap.add_argument('--acc', default=os.path.join(DATA, 'field_accessors.tsv'))
    ap.add_argument('--no-splits', action='store_true', help='ignore array_real_counts/field_splits (the map before field_groupings.py)')
    ap.add_argument('--scan')
    ap.add_argument('--lists', action='store_true', help='write names/worklist_N<k>.tsv')
    ap.add_argument('--json')
    ap.add_argument('--tree', default=os.path.join(rtree.REPO, 'game'))
    o = ap.parse_args()
    scan = o.scan
    if not scan:
        scan = os.path.join(tempfile.mkdtemp(prefix='fieldcov-'), 'accesses.tsv')
        subprocess.run([sys.executable, os.path.join(HERE, 'scan.py'), '--out', scan], check=True)
    rows = fa.load_rows(o.map)
    named = {r[0] for r in rows if r[8]}
    acc = load_acc(o.acc)
    blob, generic = classify(acc)
    sites = fl.load_sites(scan)
    res = fl.SiteResolver(counts={} if o.no_splits else None)
    sub, per_key = coverage(sites, res, named, blob, os.path.abspath(o.tree))
    out_rows, tot = show('field naming coverage (%s)%s' % (os.path.relpath(o.map, rtree.REPO), ', no splits' if o.no_splits else ''), sub)
    if o.json:
        json.dump(dict(subsystems=[dict(zip(('subsystem', 'sites', 'blob', 'denom', 'resolved', 'named'), r)) for r in out_rows],
                       total=dict(tot)), open(o.json, 'w'), indent=1)
    if not o.lists:
        return
    # ---- work lists
    seen, lists = set(), collections.defaultdict(list)
    nblob = nnamed = 0
    for r in rows:
        key = r[0]
        if key in seen:
            continue
        seen.add(key)
        if r[8]:
            nnamed += 1
            continue
        if key in blob:
            nblob += 1
            continue
        v = acc.get(key)
        al = v[6] if v else []
        votes = collections.Counter()
        svote = collections.Counter()
        seenfn = set()
        for rom, n, f in al:
            if (rom, n) in seenfn:
                continue
            seenfn.add((rom, n))
            ln = fl.lane_of(n, f)
            if ln and not fl.is_bulk(n) and n not in generic:
                votes[ln] += 1
        if not votes:
            for rom, n, f in al:
                ln = fl.lane_of(n, f)
                if ln:
                    votes[ln] += 1
        lane = max(votes, key=lambda x: (votes[x], -x)) if votes else 4
        nsite = per_key.get(key, 0)
        lists[lane].append((nsite, v[5] if v else 0, key, r, v, votes, al))
    for lane in (1, 2, 3, 4):
        L = sorted(lists[lane], key=lambda x: (-x[0], -x[1], x[2]))
        with open(os.path.join(HERE, 'names', 'worklist_N%d.tsv' % lane), 'w') as w:
            w.write('# GENERATED by tools/refactor/field_coverage.py --lists: unnamed non-blob fields of lane N%d, most source access '
                    'sites first. accessors = ROM:name:file, all of them (static scan + trace)\n' % lane)
            w.write('key\tstruct_path\tname\ttype\tsize\trw\tsites\ttrace_ports\ttrace_count\tlane_votes\taccessors\n')
            for nsite, tc, key, r, v, votes, al in L:
                w.write('\t'.join([key, r[5], r[6], r[2], r[1], r[4], str(nsite), str(v[4] if v else 0), str(tc),
                                   ','.join('N%d:%d' % kv for kv in sorted(votes.items())),
                                   ';'.join('%s:%s:%s' % x for x in al)]) + '\n')
    print('work lists: %s; unnamed rows %d (blob %d excluded), already named %d' % (
        ', '.join('N%d %d' % (l, len(lists[l])) for l in (1, 2, 3, 4)), sum(len(v) for v in lists.values()) + nblob, nblob, nnamed))
    print('sites in the lists: %s' % ', '.join('N%d %d' % (l, sum(x[0] for x in lists[l])) for l in (1, 2, 3, 4)))


if __name__ == '__main__':
    main()
