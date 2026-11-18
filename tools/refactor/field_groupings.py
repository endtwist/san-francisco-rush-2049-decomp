#!/usr/bin/env python3
"""tools/refactor/field_groupings.py -- find and fix wrong groupings of the state map.

The static map folds an absolute access that lands inside a known array (below its element count, or below 8 when the
count is not known) into that array's field. A scratch area that merely sits at base + k*stride then becomes "field
f of car k" (game_car[i] with audio-options and split-view addresses inside it). Three checks:

  A. Real element count (split). Per static array of stride >= 0x20 the access trace gives, per element, the set of
     functions that touched it. The strongly touched leading elements (>= 5 functions each) are the candidates; the
     iterating functions are the ones that touch >= 4 of them (>= 2 when only 2-3 candidates); element e is a record
     when it holds >= 60% of the iterating functions. The first element below that bar ends the array: the real count
     n (written to data/array_real_counts.tsv only when n < 16 and an element >= n is touched). Absolute static sites
     folded into an element >= n are cut out of the array field and become scalar rows at their own address
     (name_source=split, unnamed); data/field_splits.tsv lists them, and the functions that touch a field only through
     such sites are dropped from that field's accessor list.
  B. mixed lanes (listed). An array whose fields' accessing functions (fieldlib.lane_of) fall into two or more lanes,
     the second owning >= 25% of the fields: members of different things share one base.
  C. name source mismatch (listed). The array's name came from our own code (name_source 'ours <file>:..') but no
     accessor of any field lies in that file's lane (tlut_scratch: named from test_oracle.c, used by boot_online.c).
Output: data/field_splits.tsv, data/array_real_counts.tsv, data/field_grouping_flags.tsv, state_map.tsv (split rows
replace those of an earlier run).

  python3 tools/refactor/field_groupings.py [--scan FILE] [--dry]
"""
import argparse, bisect, collections, gzip, os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fieldlib as fl
import field_accessors as fa
import statemap as sm

DATA = fl.DATA
OVL_LO, OVL_HI = 0x8038A400, 0x803BB380
WIN = 16


def trace_by_addr():
    per = collections.defaultdict(set)
    with gzip.open(os.path.join(DATA, 'access_trace.tsv.gz'), 'rt') as f:
        next(f)
        for l in f:
            t = l.split('\t', 2)
            per[int(t[1], 16)].add(int(t[0], 16))
    return per


def real_counts(arrays, per):
    """{(base, stride): (n, touched_last, it, strong)}"""
    sa = sorted(per)
    out = {}
    for (b, S) in sorted(arrays):
        if S < 0x20:
            continue
        lo, hi = bisect.bisect_left(sa, b), bisect.bisect_left(sa, b + S * WIN)
        el = collections.defaultdict(set)
        for a in sa[lo:hi]:
            el[(a - b) // S] |= per[a]
        m = 0
        while m < WIN and len(el[m]) >= 5:
            m += 1
        if m < 2:
            continue
        c = collections.Counter(f for e in range(m) for f in el[e])
        need = 4 if m >= 4 else 2
        it = {f for f, k in c.items() if k >= need}
        if len(it) < 3:
            continue
        n = 0
        while n < m and len(el[n] & it) >= 0.6 * len(it):
            n += 1
        last = max(el) if el else -1
        if 2 <= n < WIN and last >= n:
            out[(b, S)] = (n, last, len(it), m)
    return out


def fmt(a):
    return '%s:%s:%s' % (('0x%s' % a.rom[2:].upper().zfill(8)) if a.rom else '', a.func, a.file)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--scan')
    ap.add_argument('--dry', action='store_true')
    o = ap.parse_args()
    scan = o.scan
    if not scan:
        scan = os.path.join(tempfile.mkdtemp(prefix='fieldgrp-'), 'accesses.tsv')
        subprocess.run([sys.executable, os.path.join(HERE, 'scan.py'), '--out', scan], check=True)
    mapf = os.path.join(HERE, 'state_map.tsv')
    # state_map without the rows of an earlier split run
    lines = open(mapf).read().split('\n')
    lines = [l for l in lines if not (l and not l.startswith('#') and l.split('\t')[7:8] == ['split'])]
    while lines and lines[-1] == '':
        lines.pop()
    # ---- A
    _, irows = sm.tsv(os.path.join(DATA, 'address_inventory.tsv'))
    arrays = {(int(r[2], 16), int(r[3], 16)) for r in irows if r[1] == 'array'}
    rc = real_counts(arrays, trace_by_addr())
    sites = fl.load_sites(scan)
    free = fl.SiteResolver(counts={})
    cut = fl.SiteResolver(counts={k: v[0] for k, v in rc.items()})
    keyrow = {}
    for l in lines:
        if l and not l.startswith('#') and not l.startswith('addr\t'):
            t = l.split('\t')
            keyrow.setdefault(t[0], t)
    moved = collections.defaultdict(lambda: dict(accs=[], widths=collections.Counter(), types=collections.Counter(), rw=set()))
    kept = collections.defaultdict(set)         # old key -> {(rom, name)} functions with a site still on it
    gone = collections.defaultdict(set)         # old key -> {(rom, name)} functions with a moved site
    split_from = {}
    for a in sites:
        if a.cls != 'abs':
            continue
        k0, k1 = free.key(a), cut.key(a)
        rn = (('0x%s' % a.rom[2:].upper().zfill(8)) if a.rom else '', a.func)
        if k0 and k0 != k1:
            ad = int(a.addr, 16)
            key = '0x%08X' % ad
            m = moved[key]
            m['accs'].append(fmt(a))
            m['widths'][sm.SIZE.get(a.acc, 4)] += 1
            m['types'][a.acc] += 1
            m['rw'].add('R' if a.kind == 'ld' else 'W')
            split_from[key] = k0
            gone[k0].add(rn)
        elif k0:
            kept[k0].add(rn)
    new_rows, split_lines = [], []
    for key, m in sorted(moved.items()):
        if key in keyrow:
            continue            # a scalar row of this address already exists: its accessors are not touched
        ad = int(key, 16)
        w = max(m['widths'])
        ty = m['types'].most_common(1)[0][0]
        old = split_from[key]
        orow = keyrow.get(old)
        b = int(old.split('+')[0], 16)
        S = next(S for (bb, S) in rc if bb == b and (ad - b) // S >= rc[(bb, S)][0])
        el = (ad - b) // S
        evid = 'split from %s (%s): element %d of an array with %d real records (trace) | %s' % (
            old, orow[5] if orow else '?', el, rc[(b, S)][0], ';'.join(sorted({x.split(':')[1] + '@' + (x.split(':')[0] or x.split(':')[2]) for x in m['accs']})))
        new_rows.append('\t'.join([key, str(w), ty, '/'.join('%s:%d' % kv for kv in sorted(m['types'].items())),
                                   ''.join(sorted(m['rw'])), 'unk_%08X' % ad, 'unk_%08X' % ad, 'split', '', evid,
                                   'split: array 0x%08X stride 0x%X element %d' % (b, S, el)]))
        split_lines.append(('split', key, old, str(el), str(w), ty, ''.join(sorted(m['rw'])), ';'.join(sorted(set(m['accs'])))))
    drops = []
    for old, fns in sorted(gone.items()):
        d = fns - kept.get(old, set())
        if d:
            drops.append(('drop', old, old, '', '', '', '', ';'.join('%s:%s:' % x for x in sorted(d))))
    # ---- counts file
    counts_txt = ['# GENERATED by tools/refactor/field_groupings.py (check A): arrays whose trace shows fewer real records than '
                  'the static fold assumed', 'base\tstride\treal_count\tlast_touched_element\titerating_fns\tstrong_prefix']
    for (b, S), (n, last, it, m) in sorted(rc.items()):
        counts_txt.append('0x%08X\t0x%X\t%d\t%d\t%d\t%d' % (b, S, n, last, it, m))
    if not o.dry:
        open(os.path.join(DATA, 'array_real_counts.tsv'), 'w').write('\n'.join(counts_txt) + '\n')
        with open(os.path.join(DATA, 'field_splits.tsv'), 'w') as w:
            w.write('# GENERATED by tools/refactor/field_groupings.py (check A). split = new scalar row cut out of an array field; '
                    'drop = functions removed from that old field (all their sites moved). functions = ROM:name:file\n')
            w.write('kind\tkey\told_key\telement\tsize\tctype\trw\tfunctions\n')
            for r in split_lines + drops:
                w.write('\t'.join(r) + '\n')
        open(mapf, 'w').write('\n'.join(lines + new_rows) + '\n')
    print('A: %d arrays with fewer real records than the fold assumed (%s); %d absolute sites cut out -> %d new scalar rows; '
          '%d fields lose functions' % (len(rc), ', '.join('0x%08X x%d' % (b, v[0]) for (b, S), v in sorted(rc.items())),
                                         sum(len(m['accs']) for m in moved.values()), len(new_rows), len(drops)))
    if o.dry:
        return
    # ---- B, C on the accessor table with the new counts and drops
    rows, acc, stat = fa.accessor_table(scan)
    by = collections.defaultdict(list)
    for r in rows:
        if '+' in r[0]:
            b = int(r[0].split('+')[0], 16)
            by[(b, r[5].split('[')[0])].append(r)
    gen = collections.Counter()
    for key, al in acc.items():
        for _, n, _ in al:
            gen[n] += 1
    flags = []
    for (b, base), rs in sorted(by.items()):
        if rs[0][7] == 'trace':
            continue
        lanes = collections.defaultdict(set)
        for r in rs:
            cnt = collections.Counter()
            for rom, n, f in acc[r[0]]:
                if fl.is_bulk(n) or gen[n] > 300:
                    continue
                ln = fl.lane_of(n, f)
                if ln:
                    cnt[ln] += 1
            if cnt:
                lanes[cnt.most_common(1)[0][0]].add(r[0].split('+')[1])
        tot = sum(len(v) for v in lanes.values())
        if len(rs) >= 4 and tot >= 4 and len(lanes) >= 2:
            ranked = sorted(lanes.items(), key=lambda kv: -len(kv[1]))
            if len(ranked[1][1]) >= 0.25 * tot and len(ranked[1][1]) >= 2:
                flags.append(('mixed_lanes', '0x%08X' % b, base, '; '.join('N%d: %s' % (ln, ','.join(sorted(v, key=lambda x: int(x, 16))[:12]) +
                              (' (+%d)' % (len(v) - 12) if len(v) > 12 else '')) for ln, v in ranked),
                              ('overlay range (image A and B share it): ' if OVL_LO <= b < OVL_HI else '') +
                              'fields of different things share this base: split by evidence or name the groups separately'))
        src = next((r[7] for r in rows if r[0] == '0x%08X' % b), rs[0][7])
        if src.startswith('ours '):
            sfile = src.split()[1].split(':')[0]
            sl = fl.lane_of('', sfile)
            alns = collections.Counter()
            for r in rs:
                for rom, n, f in acc[r[0]]:
                    if not fl.is_bulk(n) and gen[n] <= 300 and fl.lane_of(n, f):
                        alns[fl.lane_of(n, f)] += 1
            if alns and sl not in alns:
                flags.append(('name_source_mismatch', '0x%08X' % b, base,
                              'name from %s (lane N%d); accessors are in lanes %s' % (sfile, sl, ', '.join('N%d x%d' % kv for kv in sorted(alns.items()))),
                              'the name describes another use of this address range than the code that touches it'))
    with open(os.path.join(DATA, 'field_grouping_flags.tsv'), 'w') as w:
        w.write('# GENERATED by tools/refactor/field_groupings.py (checks B, C)\nkind\tbase\tarray\tdetail\taction\n')
        for r in flags:
            w.write('\t'.join(r) + '\n')
    print('B/C: %s' % ', '.join('%s %d' % kv for kv in sorted(collections.Counter(f[0] for f in flags).items())))


if __name__ == '__main__':
    main()
