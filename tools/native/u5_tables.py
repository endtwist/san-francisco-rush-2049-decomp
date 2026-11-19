#!/usr/bin/env python3
"""tools/native/u5_tables.py -- lane r1-U5-pointers-audio-core: bring pointer_untyped.tsv and pointer_types_extra.tsv in line with the
units this lane converted (converted.tsv rows with lane r1-U5).

For every such unit the pointer parameters of its native prototype (`T *name`) become rows of pointer_types_extra.tsv (kind native when T
is a struct of game/native/types.h, scalar for f32 / u8 / u32 / char buffers; source `hand r1-U5`), and the unit's rows disappear from
pointer_untyped.tsv (the variable has a type now). Idempotent.

  python3 tools/native/u5_tables.py
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
SCALARS = {'f32', 'u8', 's8', 'u16', 's16', 'u32', 's32', 'char', 'void', 'f64'}


def main():
    conv = [l.rstrip('\n').split('\t') for l in open(os.path.join(HERE, 'converted.tsv'))][1:]
    mine = [(r[0], r[1]) for r in conv if len(r) > 3 and r[3] == 'r1-U5']
    structs = set(re.findall(r'^typedef struct (\w+) \w+;', open(os.path.join(ROOT, 'game/native/types.h')).read(), re.M))
    rows = []
    names = set()
    for fn, file in mine:
        names.add(fn)
        names.add('pp_' + fn)
        src = open(os.path.join(ROOT, 'game', file)).read()
        m = re.search(r'^[\w\s\*]+?\b(?:pp_)?%s\(([^)]*)\)\s*$' % re.escape(fn), src, re.M)
        if not m:
            m = re.search(r'\b(?:pp_)?%s\(([^)]*)\)\n\{' % re.escape(fn), src)
        if not m:
            continue
        for p in m.group(1).split(','):
            p = p.strip()
            mm = re.match(r'(?:const\s+)?(\w+)\s*\*+\s*(\w+)$', p)
            if not mm:
                continue
            t, v = mm.groups()
            kind = 'native' if t in structs else ('scalar' if t in SCALARS else 'native')
            rows.append(('pp_' + fn, v, t, kind, 'hand r1-U5', 'converted: parameter of the native function'))
    ep = os.path.join(HERE, 'pointer_types_extra.tsv')
    extra = [l.rstrip('\n') for l in open(ep)]
    have = set(tuple(l.split('\t')[:2]) for l in extra[1:])
    # a hand row replaces the generator's row of the same variable
    keep = [extra[0]] + [l for l in extra[1:] if tuple(l.split('\t')[:2]) not in set((r[0], r[1]) for r in rows)]
    for r in rows:
        keep.append('\t'.join(r))
    open(ep, 'w').write('\n'.join(keep) + '\n')
    up = os.path.join(HERE, 'pointer_untyped.tsv')
    lines = [l.rstrip('\n') for l in open(up)]
    kept = [lines[0]] + [l for l in lines[1:] if l.split('\t')[0] not in names]
    open(up, 'w').write('\n'.join(kept) + '\n')
    print('%d units, %d typed variables, %d untyped rows removed' % (len(mine), len(rows), len(lines) - len(kept)))


if __name__ == '__main__':
    main()
