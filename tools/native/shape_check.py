#!/usr/bin/env python3
"""tools/native/shape_check.py -- checks every interior-base shape struct of game/native/ptr_placeholders.h against the native storage
it points into, writes tools/native/shape_check.tsv and the generated static check game/native/shape_check.c.

  tools/native/shape_check.py

A shape (Vec3, ptrshape_N) is the N64 layout of the sub-record a pointer variable reaches: the members are the offsets and widths of the
accesses made through the variable (pointer_typing.py). The storage is the native struct of the container the variable's record type
names (`Car+*`, `View+*`, ...; tools/refactor/data/pointer_types.tsv): a shape fits it when, for some base offset b inside the container,
every shape member (offset o, width w) lands on a native member of the same width at N64 offset b + o. Where the 22 sessions
(site_trace.tsv.gz) saw constant-offset accesses through the variable, the base offset is taken from the observed addresses (the access
address minus the offset, taken inside the container); otherwise every consistent base is listed.

Verdicts (one per shape variable):
  EXACT      b = 0 is consistent: the shape is a partial view of the storage struct itself; the variable can be typed as that struct
  INTERIOR   only b > 0 is consistent (the sub-record is inside the struct at b): members all exist, no struct of its own
  MISSING    no base is consistent: the offsets that have no member (or another width) are listed; the model needs those members
  EXACT      (evidence `concrete`) the shape is Vec3 / Mat4, a complete record (three / sixteen floats) that generic helpers take: it needs no storage struct, each
             caller passes a pointer to such a run (checked per caller when that caller converts)
  NOSTORE    the container has no native struct (a loader array, a raw byte run): the shape is checked against the loader types by hand
The evidence column says what picked the base: trace (observed bases), unique (one consistent base), ambiguous (several: the first is
used for the static check), none.
shape_check.c holds one _Static_assert per (shape member, storage member) pair of every EXACT / INTERIOR verdict: offsetof in the shape
(N64 layout) against the N64 offset in the storage, and offsetof in the native storage struct against the generated native offset.
"""
import collections, csv, gzip, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
TW = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4, 'u64': 8, 's64': 8, 'f64': 8}


def load_shapes():
    """shape name -> [(offset, ctype)]"""
    out = {}
    cur = None
    for l in open(os.path.join(ROOT, 'game/native/ptr_placeholders.h')):
        m = re.match(r'typedef struct (\w+) \{', l)
        if m:
            cur = m.group(1)
            out[cur] = []
            continue
        if cur:
            m = re.match(r'\s+(\w+) f_(\d+);\s+/\* N64 \+0x', l)
            if m:
                out[cur].append((int(m.group(2)), m.group(1)))
            elif l.startswith('}'):
                cur = None
    return out


def load_layout():
    members = collections.defaultdict(list)       # struct -> [(n64_off, native_off, width, count, es, name, kind)]
    roots = {}                                    # root name -> row
    for l in open(os.path.join(ROOT, 'tools/native/native_layout.tsv')):
        if l.startswith('#') or l.startswith('scope'):
            continue
        r = l.rstrip('\n').split('\t')
        if r[0] == 'member':
            members[r[1]].append((int(r[3], 16), int(r[4]), int(r[5]), int(r[6]), int(r[7]), r[2], r[9]))
        elif r[0] == 'root':
            roots[r[1]] = r
    return members, roots


def cells(ms):
    """(offset, width) -> (member name, native_off of the element, kind), for every element of every member"""
    c = {}
    for (o, no, w, cnt, es, name, kind) in ms:
        if kind == 'bytes':
            continue
        for k in range(max(cnt, 1)):
            c[(o + k * es, w)] = (name, no + k * (w if kind not in ('ptr', 'fn') else 8), kind, k, (w if kind not in ('ptr', 'fn') else 8), no)
    return c


def main():
    shapes = load_shapes()
    members, roots = load_layout()
    rsm = {}
    for l in open(os.path.join(ROOT, 'tools/refactor/data/record_struct_map.tsv')):
        if l.startswith('#') or l.startswith('record_type'):
            continue
        p = l.rstrip('\n').split('\t')
        rsm[p[0]] = p[1]
    pt = {}
    for l in open(os.path.join(ROOT, 'tools/refactor/data/pointer_types.tsv')):
        if l.startswith('#') or l.startswith('function'):
            continue
        p = l.rstrip('\n').split('\t')
        pt[(p[0], p[2])] = p
    # observed bases: (function, variable) -> {(container record, base offset)}
    obs = collections.defaultdict(set)
    for i, l in enumerate(gzip.open(os.path.join(ROOT, 'tools/refactor/data/site_trace.tsv.gz'), 'rt')):
        if i == 0:
            continue
        p = l.rstrip('\n').split('\t')
        if not re.fullmatch(r'-?\d+', p[6]):
            continue
        off = int(p[6])
        for b in p[13].split(','):
            m = re.match(r'^(?:addr:)?0x[0-9A-Fa-f]+:\d+:(\w+):(\w+)\+(\d+)$', b)
            if m:
                obs[(p[2], p[5])].add((m.group(2), int(m.group(3)) - off))
    rows = []
    for r in csv.reader(open(os.path.join(ROOT, 'tools/native/pointer_types_extra.tsv')), delimiter='\t'):
        if r[3] != 'shape':
            continue
        fn, var, sh = r[0], r[1], r[2]
        want = shapes[sh]
        p = pt.get((fn, var)) or pt.get((fn[3:], var))
        cont = p[3].split('+')[0] if p else ''
        if sh in ('Vec3', 'Mat4'):
            rows.append((fn, var, sh, cont, sh, 0, len(want), 'EXACT', 'concrete',
                         'a complete concrete struct of its own (%s: %d floats, sizeof asserted in shape_check.c): the variable is typed %s *; the container the votes name (%s) is one of many callers' % (sh, len(want), sh, cont or '?')))
            continue
        st = rsm.get(cont)
        if st is None and cont in roots and roots[cont][9] == 'struct':
            st = roots[cont][10]
        if st is None or st not in members:
            rows.append((fn, var, sh, cont, '', '', len(want), 'NOSTORE', 'none',
                         'container %s has no native struct in native_layout.tsv' % (cont or '?')))
            continue
        c = cells(members[st])
        spans = max((o + w for (o, w) in c), default=0)
        wmem = [(o, TW[t]) for o, t in want]
        cand = [b for b in range(0, spans) if all((b + o, w) in c for o, w in wmem)]
        seen = sorted({b for (rc, b) in obs.get((fn, var), set()) if rc == cont and b >= 0})
        ev = 'none'
        if cand:
            tr = [b for b in cand if b in seen]
            if tr:
                cand, ev = tr, 'trace'
            elif len(cand) == 1:
                ev = 'unique'
            else:
                ev = 'ambiguous'
            b = cand[0]
            verdict = 'EXACT' if 0 in cand else 'INTERIOR'
            if verdict == 'EXACT':
                b = 0
            rows.append((fn, var, sh, cont, st, b, len(want), verdict, ev, 'bases %s' % ','.join(str(x) for x in cand[:6])))
        else:
            miss = []
            for b in (seen or [0]):
                miss = [o for o, w in wmem if (b + o, w) not in c]
                break
            rows.append((fn, var, sh, cont, st, (seen or [0])[0], len(want), 'MISSING', 'trace' if seen else 'none',
                         'no member at +%s' % ','.join(str(x) for x in miss[:8])))
    # variables a decision (pointer_decided.tsv, evidence `round 4 shape:`) typed by a record of its own: shape_replaced.tsv keeps their shape, which is
    # checked against the decided record at base 0 (the variable points at the record itself) or, for a scalar type, against the element type
    rp = os.path.join(ROOT, 'tools/native/shape_replaced.tsv')
    if os.path.exists(rp):
        for r in csv.reader(open(rp), delimiter='\t'):
            if r[0] == 'function':
                continue
            fn, var, sh, dt = r
            want = shapes[sh]
            if dt in TW:
                ok = all(TW[t] == TW[dt] for o, t in want)
                rows.append((fn, var, sh, dt, dt, 0, len(want), 'EXACT' if ok else 'MISSING', 'decided',
                             'the variable is typed %s *: every access of the shape is an element of that scalar type' % dt if ok else 'an access of another width than %s' % dt))
                continue
            if dt not in members:
                rows.append((fn, var, sh, dt, '', '', len(want), 'NOSTORE', 'decided', 'the decided record %s has no native struct in native_layout.tsv' % dt))
                continue
            c = cells(members[dt])
            wmem = [(o, TW[t]) for o, t in want]
            miss = [o for o, w in wmem if (o, w) not in c]
            if not miss:
                rows.append((fn, var, sh, dt, dt, 0, len(want), 'EXACT', 'decided', 'the variable is typed %s *: every member of the shape is a member of %s at the same offset and width' % (dt, dt)))
            else:
                rows.append((fn, var, sh, dt, dt, 0, len(want), 'MISSING', 'decided', 'no member of %s at +%s' % (dt, ','.join(str(x) for x in miss[:8]))))
    out = os.path.join(ROOT, 'tools/native/shape_check.tsv')
    with open(out, 'w') as f:
        f.write('function\tvariable\tshape\tcontainer\tstorage_struct\tbase\tmembers\tverdict\tevidence\tdetail\n')
        for r in sorted(rows):
            f.write('\t'.join(str(x) for x in r) + '\n')
    cnt = collections.Counter((r[7], r[8]) for r in rows)
    print(len(rows), 'shape variables;', dict(cnt))
    # static check
    L = ['/* GENERATED by tools/native/shape_check.py -- do not edit. One _Static_assert per (shape member, storage member) of every',
         ' * shape variable whose verdict is EXACT or INTERIOR (tools/native/shape_check.tsv): the shape (N64 layout) has the member at the',
         ' * offset, and the native storage struct has a member of the same width at base + offset with the generated native offset. */',
         '#include "native/types.h"', '#include "native/ptr_placeholders.h"', '#include <stddef.h>', '',
         '/* the complete records (verdict EXACT, evidence concrete): three and sixteen consecutive floats, no padding */',
         '_Static_assert(sizeof(Vec3) == 12 && offsetof(Vec3, y) == 4 && offsetof(Vec3, z) == 8, "Vec3 is three floats");',
         ] + (['_Static_assert(sizeof(Mat4) == 64, "Mat4 is sixteen floats");'] if any(r[2] == 'Mat4' for r in rows) else []) + ['']
    done = set()
    for r in sorted(rows):
        fn, var, sh, cont, st, b, n, verdict, ev, det = r
        if verdict not in ('EXACT', 'INTERIOR') or (sh, st, b) in done or sh in ('Vec3', 'Mat4') or sh not in shapes or st not in members:   # a shape ptr_placeholders.h no longer declares was typed as the native struct
            continue
        done.add((sh, st, b))
        c = cells(members[st])
        for (o, t) in shapes[sh]:
            nm, no, kind, k, ew, no0 = c[(b + o, TW[t])]
            if sh != 'Vec3':
                L.append('_Static_assert(offsetof(%s, f_%d) == %d, "%s: %s.%s");' % (sh, o, o, sh, st, nm))
            L.append('_Static_assert(offsetof(%s, %s) + %d == %d, "%s.%s native offset");' % (st, nm, k * ew, no, st, nm))
    open(os.path.join(ROOT, 'game/native/shape_check.c'), 'w').write('\n'.join(L) + '\n')


if __name__ == '__main__':
    main()
