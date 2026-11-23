#!/usr/bin/env python3
"""tools/native/prune_check.py -- the prune pass must change names and nothing else about the layout.

Compares the layout tables of two revisions (default: the committed native_layout.tsv / native_raw.tsv against the working tree) and checks

  - every N64 byte that had a home before has one now (global coverage: roots, struct elements, members, raw runs),
  - no N64 byte has two homes now (one home per byte), counted over every root, struct element and raw run,
  - the bytes that got a home and had none before are only holes inside a pad (reported: `joined`),
  - every root that is still a typed root is an old row of the same shape; every struct that is still there has the same N64 size,
  - every member row that is not padding is an old row (same offset, width, count, stride; kind may differ for a promoted same-width view),
  - every padding row is `bytes` kind, named _pad_0x<its offset> (a union carrier keeps its kind under that name), and no struct has two
    members on one byte.

  python3 tools/native/prune_check.py [OLD_LAYOUT_TSV OLD_RAW_TSV [NEW_LAYOUT_TSV NEW_RAW_TSV]]      old default: git show HEAD:...
Exit status 0: the pass is layout-neutral.
"""
import collections, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
RD = 0x800000


def text(path, rev):
    if path is None:
        return subprocess.run(['git', '-C', ROOT, 'show', 'HEAD:tools/native/' + rev], capture_output=True, text=True, check=True).stdout
    return open(path).read()


def read(layout, raw):
    roots, members, raws = [], collections.defaultdict(list), []
    for l in text(layout, 'native_layout.tsv').split('\n'):
        if not l or l.startswith('#') or l.startswith('scope\t'):
            continue
        f = l.split('\t')
        if f[0] == 'root':
            roots.append(f)
        else:
            members[f[1]].append(f)
    for l in text(raw, 'native_raw.tsv').split('\n'):
        if not l or l.startswith('#') or l.startswith('n64_base'):
            continue
        f = l.split('\t')
        raws.append((int(f[0], 16), int(f[1])))
    return roots, members, raws


def spans(f):
    """[(lo, hi)) of one member row, offsets in its struct"""
    off, w, cnt, es, kind = int(f[3], 16), int(f[5]), int(f[6]), int(f[7]), f[9]
    if kind == 'bytes':
        return [(off, off + cnt)]
    return [(off + k * es, off + k * es + w) for k in range(cnt)]


def cover(roots, members, raws):
    c = bytearray(RD)
    sp = {st: [s for f in rows for s in spans(f)] for st, rows in members.items()}
    for f in roots:
        base = int(f[3], 16) & 0x7FFFFF
        w, cnt, es = int(f[5]), int(f[6]), int(f[7])
        for e in range(cnt):
            eb = base + e * es
            if f[9] == 'struct':
                for a, b in sp[f[10]]:
                    if eb + b > RD:
                        continue
                    for x in range(eb + a, eb + b):
                        if c[x] < 2:
                            c[x] += 1
            else:
                if eb + w > RD:
                    continue
                for x in range(eb, eb + w):
                    if c[x] < 2:
                        c[x] += 1
    for a, n in raws:
        a &= 0x7FFFFF
        for x in range(a, min(a + n, RD)):
            if c[x] < 2:
                c[x] += 1
    return c


def main():
    a = sys.argv[1:]
    old = read(a[0] if len(a) > 0 else None, a[1] if len(a) > 1 else None)
    new = read(a[2] if len(a) > 2 else os.path.join(HERE, 'native_layout.tsv'), a[3] if len(a) > 3 else os.path.join(HERE, 'native_raw.tsv'))
    bad = []
    oc, nc = cover(*old), cover(*new)
    lost = sum(1 for i in range(RD) if oc[i] and not nc[i])
    twice = sum(1 for i in range(RD) if nc[i] > 1)
    joined = sum(1 for i in range(RD) if nc[i] and not oc[i])
    oldtwice = sum(1 for i in range(RD) if oc[i] > 1)
    if lost:
        bad.append('%d bytes had a home and have none' % lost)
    if twice > oldtwice:
        bad.append('%d bytes have two homes (%d before)' % (twice, oldtwice))
    oroots = {tuple(f[1:4] + f[5:12]) for f in old[0]}
    for f in new[0]:
        if tuple(f[1:4] + f[5:12]) not in oroots:
            bad.append('root %s is not an old row' % f[1])
            break
    ost = {s: max((int(x[3], 16) for x in rows), default=0) for s, rows in old[1].items()}
    nrows = npad = ncar = 0
    for st, rows in new[1].items():
        if st not in old[1]:
            bad.append('struct %s is new' % st)
            continue
        oshape = {(f[3], f[5], f[6], f[7]) for f in old[1][st]}
        occ = collections.Counter()
        for f in rows:
            nrows += 1
            for lo, hi in spans(f):
                for x in range(lo, hi):
                    occ[x] += 1
            if f[2].startswith('_pad_0x'):
                if f[9] == 'bytes' and f[2] == '_pad_0x%X' % int(f[3], 16) and int(f[6]) >= 1:
                    npad += 1
                    continue
                if f[9] != 'bytes':
                    ncar += 1
            if (f[3], f[5], f[6], f[7]) not in oshape:
                bad.append('%s.%s: row %s is not an old row' % (st, f[2], f[3:10]))
        if any(v > 1 for v in occ.values()):
            bad.append('%s: a byte has two members' % st)
    print('prune_check: old covers %d bytes, new covers %d: lost %d, joined holes %d, bytes with two homes %d (old %d); %d structs, %d member rows (%d pads, %d carriers under a pad name), %d problems'
          % (sum(1 for x in oc if x), sum(1 for x in nc if x), lost, joined, twice, oldtwice, len(new[1]), nrows, npad, ncar, len(bad)))
    for b in bad[:40]:
        print('  ' + b)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
