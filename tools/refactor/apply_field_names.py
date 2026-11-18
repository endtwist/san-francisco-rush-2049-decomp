#!/usr/bin/env python3
"""tools/refactor/apply_field_names.py -- merge the lane name files into state_map.tsv (phase 2 field naming).

Input:  names/N*.tsv (key, struct_path, name, type, confidence, evidence), state_map.tsv.
Output: state_map.tsv rows named by key; data/field_name_conflicts.tsv (everything not applied or worth a look).

A row's address and size stay. Set from the lane: struct_path, name, c_type (from `type`), confidence,
name_source (the lane file name, e.g. N1.tsv); the lane evidence goes in front of the row's old evidence.

Rules (nothing is guessed; a held key leaves its row untouched and is listed):
  dup_same       the same key in several lanes with the same name/path/type: applied once (counted, not a conflict)
  name_conflict  the same key named differently by two lanes (or twice in one lane): held
  type_conflict  the same key and name but different types or struct paths: held
  not_found      key is not an addr of state_map.tsv: listed
  multi-row key  several state_map rows share the addr and one size (the same field seen with an inner index, an
                 'overlaps previous field' shadow, an address-passed row): named on all rows
  ambiguous_row  the rows of one key differ in size (a union): held
  vs_existing    the row already has a medium/high name that differs: held. A blank or low confidence name (decomp
                 global, unk_, trace placeholder) is replaced: the lanes also flagged wrong old names.
  size_warn      applied, but the type's width differs from the row size (struct/pointer types are not checked)

  python3 tools/refactor/apply_field_names.py [--dry]
"""
import argparse, collections, glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
WIDTH = {'u8': 1, 's8': 1, 'bool': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4, 'u64': 8, 's64': 8, 'f64': 8}
LANE = re.compile(r'^N\d+[a-z]?\.tsv$')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--map', default=os.path.join(HERE, 'state_map.tsv'))
    ap.add_argument('--names', default=os.path.join(HERE, 'names'))
    ap.add_argument('--out', default=os.path.join(HERE, 'data', 'field_name_conflicts.tsv'))
    ap.add_argument('--dry', action='store_true')
    o = ap.parse_args()
    lines = open(o.map).read().split('\n')
    if lines and lines[-1] == '':
        lines.pop()
    rows = collections.defaultdict(list)      # key -> [line index]
    for i, l in enumerate(lines):
        if l.startswith('#') or l.startswith('addr\t'):
            continue
        rows[l.split('\t')[0]].append(i)
    lane = collections.defaultdict(list)      # key -> [(file, rec)]
    nin = 0
    for p in sorted(glob.glob(os.path.join(o.names, 'N*.tsv'))):
        f = os.path.basename(p)
        if not LANE.match(f):
            continue
        for l in open(p).read().split('\n'):
            if not l or l.startswith('#') or l.startswith('key\t'):
                continue
            t = (l.split('\t') + [''] * 6)[:6]
            lane[t[0]].append((f, t))
            nin += 1
    conf, applied, dup_same, warn, multi = [], 0, 0, 0, 0
    by_lane = collections.Counter()
    def apply_row(i, key, f, path, name, ty, cf, ev):
        nonlocal applied, warn
        c = (lines[i].split('\t') + [''] * 11)[:11]
        oname, ocf = c[6], c[8]
        if ocf in ('medium', 'high') and oname != name and not LANE.match(c[7]):
            conf.append(('vs_existing', key, f, name, 'existing %s (%s, %s) kept' % (oname, ocf, c[7])))
            return
        w = WIDTH.get(ty)
        if w and c[1].isdigit() and int(c[1]) != w:
            conf.append(('size_warn', key, f, name, 'type %s is %d bytes, row size %s (applied)' % (ty, w, c[1])))
            warn += 1
        c[2], c[5], c[6], c[7], c[8] = ty, path, name, f, cf
        c[9] = ('lane: %s | %s' % (ev, c[9])) if ev and not c[9].startswith('lane: ') else c[9]
        lines[i] = '\t'.join(c)
        applied += 1
        by_lane[f] += 1

    for key, recs in sorted(lane.items()):
        files = ','.join(sorted({f for f, _ in recs}))
        if key not in rows:
            conf.append(('not_found', key, files, recs[0][1][2], 'key is not an addr of state_map.tsv'))
            continue
        names = {t[2] for _, t in recs}
        full = {tuple(t[1:5]) for _, t in recs}
        if len(names) > 1:
            conf.append(('name_conflict', key, files, '/'.join(sorted(names)), '; '.join('%s:%s' % (f, t[2]) for f, t in recs)))
            continue
        if len(full) > 1:
            conf.append(('type_conflict', key, files, recs[0][1][2],
                         '; '.join('%s:%s,%s,%s' % (f, t[1], t[3], t[4]) for f, t in recs)))
            continue
        if len(recs) > 1:
            dup_same += 1
        sizes = {(lines[i].split('\t') + [''] * 2)[1] for i in rows[key]} - {'0'}
        if len(sizes) > 1:
            conf.append(('ambiguous_row', key, files, recs[0][1][2],
                         '%d state_map rows with different sizes %s: a union, name one explicitly' % (len(rows[key]), sorted(sizes))))
            continue
        f, (k, path, name, ty, cf, ev) = recs[0]
        if len(rows[key]) > 1:
            multi += 1
        for i in rows[key]:
            apply_row(i, key, f, path, name, ty, cf, ev)
    kinds = collections.Counter(k for k, *_ in conf)
    if not o.dry:
        open(o.map, 'w').write('\n'.join(lines) + '\n')
        with open(o.out, 'w') as w:
            w.write('# GENERATED by tools/refactor/apply_field_names.py\nkind\tkey\tlanes\tname\tdetail\n')
            for r in conf:
                w.write('\t'.join(x.replace('\t', ' ') for x in r) + '\n')
    print('lane rows %d (%d keys); applied %d (%s); same-key duplicates with identical content %d; keys on several same-size rows (applied to all) %d' % (
        nin, len(lane), applied, ', '.join('%s %d' % kv for kv in sorted(by_lane.items())), dup_same, multi))
    print('held/listed: ' + (', '.join('%s %d' % kv for kv in sorted(kinds.items())) or 'none'))


if __name__ == '__main__':
    main()
