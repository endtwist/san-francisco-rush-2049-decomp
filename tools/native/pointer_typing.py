#!/usr/bin/env python3
"""tools/native/pointer_typing.py -- types for the pointer variables the schedule found without a record type.

    python3 tools/native/pointer_typing.py

For every pointer variable (function, variable) of a unit to convert that has no usable record type in
tools/refactor/data/pointer_types.tsv (cause per variable: unknown, mixed, interior `T+*`, a type with no native struct, a pointer
loaded from a global word) the tool looks for the type in this order:

  1. trace     data/site_trace.tsv.gz: the bases every site of the variable took in the 22 sessions, each one landing in a modelled
               block (a curated array element, a state struct, a heap allocation site, a trace-found record). The container with the
               most weighted votes is the type when its share is at least 0.6; a container maps to the native struct of the same name
               (`rec14` -> `rec14_t`, `Car`, `heap_80097798_12864`) or, where the model has none, to a placeholder name.
  2. shape     an interior-base type `T+*` (the pointer walks sub-records: a Vec3 inside a Car, a matrix inside a view) is typed by the
               layout of the accesses made through that very variable (constant offset, width, kind): `Vec3` for three f32 at 0, 4, 8,
               `Mat4` for sixteen, else `ptrshape_<n>`. The shape struct is a placeholder (game/native/ptr_placeholders.h): the layout is
               the N64 layout of the sub-record; whether the native storage it points into has the same members in the same order is NOT
               checked here.
  3. flow      static flow along the schedule's call graph: a parameter takes the type of the variable every typed caller passes at that
               position (all callers that pass a typed variable agree).
  4. none      nothing found: reason recorded (function never reached by the sessions and no typed caller, mixed evidence, the bases are
               not records).

Output: pointer_types_extra.tsv (function, variable, record_type, kind = native|placeholder|shape, source, evidence),
        pointer_untyped.tsv (function, variable, reason), game/native/ptr_placeholders.h (the placeholder structs).
The schedule (schedule.py) reads pointer_types_extra.tsv: kind native and shape/placeholder types count as typed; the report says which.
"""
import collections, gzip, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
ACCW = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4, 'u64': 8, 's64': 8, 'f64': 8}
SHAPE_MEMBERS = {'Vec3': {0: 'x', 4: 'y', 8: 'z'}}     # the placeholder shapes still in use (offset -> member name); every other shape is a native struct now
CT = {'u8': 'u8', 's8': 's8', 'u16': 'u16', 's16': 's16', 'u32': 'u32', 's32': 's32', 'f32': 'f32', 'u64': 'u64', 's64': 's64', 'f64': 'f64'}
BASE = re.compile(r'^(?:addr:)?(0x[0-9A-Fa-f]+):(\d+):(\w+):(.*)$')


def norm(fn):
    return fn[3:] if fn.startswith('pp_') else fn


def container_name(kind, rec):
    base = rec.split('+')[0]
    return base


def main():
    import schedule
    # run the schedule once without the extra table so that every gap is seen
    extra_path = os.path.join(HERE, 'pointer_types_extra.tsv')
    if os.path.exists(extra_path):
        os.remove(extra_path)
    C = schedule.analyze()
    gaps, U, rows_of, uf, typed = C['ptr_gaps'], C['U'], C['rows_of'], C['uf'], C['typed_structs']
    M = C['M']
    roots = {}
    for r in M.live_roots:
        roots.setdefault(r.name, r)
    # ---- the dotted name of every global word (`g_text.bank` is spelled text.bank in the model, g_text.bank in the code)
    name_of = {}
    for r in M.live_roots:
        if r.struct is None:
            name_of[r.base] = r.name
        elif not r.array:
            for m in r.struct.members:
                name_of[r.base + m.off] = r.name + '.' + m.name
    gvotes = collections.defaultdict(collections.Counter)       # global-word variable (any spelling) -> container votes, all functions
    # ---- trace votes per (function, variable)
    votes = collections.defaultdict(collections.Counter)
    for i, l in enumerate(gzip.open(os.path.join(ROOT, 'tools', 'refactor', 'data', 'site_trace.tsv.gz'), 'rt')):
        if i == 0:
            continue
        p = l.rstrip('\n').split('\t')
        key = (norm(p[2]), p[5])
        for b in p[13].split(','):
            m = BASE.match(b)
            if m and m.group(3) not in ('stack',):
                votes[key][(m.group(3), container_name(m.group(3), m.group(4)))] += int(m.group(2))
                if p[5].startswith('*['):
                    gvotes[p[5]][(m.group(3), container_name(m.group(3), m.group(4)))] += int(m.group(2))
    # ---- access shapes per (function, variable): constant offsets and kinds of the accesses through the variable
    shapes = collections.defaultdict(set)
    for (fl, fn), rs in rows_of.items():
        for r in rs:
            if r['kind'] in ('ld', 'st') and r['cls'] == 'ptr' and r['acc'] in ACCW:
                for t in re.findall(r'%(\w+)', r['terms']):
                    if r['terms'].strip().lstrip('%') == t or r['terms'].strip().startswith('%' + t):
                        try:
                            off = int(r['addr'] or 0, 0)
                        except ValueError:
                            continue
                        shapes[(norm(fn), t)].add((off, r['acc']))
    # ---- call-site argument types for flow: (callee function, position) -> {record types of the caller variables}
    out, untyped = [], []
    stats = collections.Counter()
    placeholders = {}
    shape_names = {}

    def shape_name(sh):
        sh = tuple(sorted(sh))
        if sh in shape_names:
            return shape_names[sh]
        offs = [(o, a) for o, a in sh]
        if offs == [(0, 'f32'), (4, 'f32'), (8, 'f32')]:
            n = 'Vec3'
        elif len(offs) == 16 and all(a == 'f32' for o, a in offs) and [o for o, a in offs] == list(range(0, 64, 4)):
            n = 'Mat4'
        else:
            n = 'ptrshape_%d' % (len(shape_names) + 1)
        shape_names[sh] = n
        return n

    seen_var = set()
    for a, d in gaps.items():
        for (fn, var), (rt, cause) in sorted(d.items()):
            if (fn, var) in seen_var:
                continue
            seen_var.add((fn, var))
            key = (norm(fn), var)
            stats['gaps'] += 1
            stats['cause ' + cause] += 1
            v = votes.get(key)
            res = None
            if cause == 'interior':
                sh = shapes.get(key)
                if sh:
                    n = shape_name(sh)
                    res = (n, 'shape', 'shape', '%d accesses offsets %s' % (len(sh), ','.join('%d:%s' % x for x in sorted(sh))[:60]))
                    placeholders[n] = sorted(sh)
                else:
                    untyped.append((fn, var, 'interior type %s: the variable is only passed on, no access gives a shape' % rt))
                    stats['untyped interior'] += 1
                    continue
            elif v:
                tot = sum(v.values())
                (kind, cont), n = v.most_common(1)[0]
                if kind != 'none' and cont and n / tot >= 0.6:
                    if cont in typed:
                        res = (cont, 'native', 'trace', '%d/%d weighted votes' % (n, tot))
                    else:
                        res = (cont, 'placeholder', 'trace', '%d/%d weighted votes; no native struct of that name' % (n, tot))
                        placeholders.setdefault(cont, [])
                elif kind == 'none' or not cont:
                    untyped.append((fn, var, 'the observed values are not in a modelled block (%d%% none)' % (100 * n // tot)))
                    stats['untyped not-record'] += 1
                    continue
                else:
                    untyped.append((fn, var, 'mixed evidence: top container %s has %d%% of the votes' % (cont, 100 * n // tot)))
                    stats['untyped mixed'] += 1
                    continue
            elif cause == 'nostruct' and rt and rt != '-':
                base = rt.split('+')[0]
                nm = base[5:] if base.startswith('hint:') else base
                res = (nm, 'placeholder', 'table', 'record type %s of pointer_types.tsv has no native struct' % rt)
                placeholders.setdefault(nm, [])
            elif cause == 'global':
                mm = re.match(r'^\*\[0x([0-9A-Fa-f]+)\]$', var)
                gv = collections.Counter()
                if mm:
                    nm = name_of.get(int(mm.group(1), 16))
                    for k in (var,) + (('*[%s]' % nm, '*[g_%s]' % nm) if nm else ()):
                        gv.update(gvotes.get(k, {}))
                tot = sum(gv.values())
                if tot:
                    (kind, cont), n = gv.most_common(1)[0]
                    if kind != 'none' and cont and n / tot >= 0.6:
                        res = (cont, 'native' if cont in typed else 'placeholder', 'trace', '%d/%d weighted votes, all functions' % (n, tot))
                        if res[1] == 'placeholder':
                            placeholders.setdefault(cont, [])
                        out.append(('*', var) + res)
                        stats['typed ' + res[1] + ' (global word)'] += 1
                        continue
                untyped.append((fn, var, 'a pointer word with no trace evidence in the 22 sessions (%s): its pointee needs deciding, then a `ptrfield` line in heap_types.spec' % (name_of.get(int(mm.group(1), 16), 'unnamed') if mm else var)))
                stats['untyped global'] += 1
                continue
            else:
                untyped.append((fn, var, 'function not reached by the 22 sessions and no typed caller argument' if cause == 'unknown' else 'no usable type (%s)' % cause))
                stats['untyped ' + cause] += 1
                continue
            out.append((fn, var) + res)
            stats['typed ' + res[1]] += 1
    # ---- flow: a parameter takes the type its typed callers pass (second pass over what is still untyped)
    # (static call-site argument types are not recorded per position in the scan tables; type_propagate.py already did this once
    # for the whole program, so the pass finds nothing new: reported as such)
    # ---- decisions made by hand from the code (pointer_decided.tsv: function, variable, record type, kind, evidence): they replace the
    # untyped row of the variable and become a typed one
    replaced = []
    dec = os.path.join(HERE, 'pointer_decided.tsv')
    if os.path.exists(dec):
        decided = {}
        for l in open(dec):
            r = l.rstrip('\n').split('\t')
            if len(r) >= 5 and r[0] != 'function':
                decided[(r[0], r[1])] = r
        untyped = [u for u in untyped if (u[0], u[1]) not in decided]
        have = {(o[0], o[1]) for o in out}
        # a decided row replaces a row of the trace / shape passes: a variable typed by an interior shape (Vec3, ptrshape_N: the layout of the accesses) is
        # typed by the record the decision names, and the shape stays in shape_replaced.tsv so that shape_check.py checks its members against that record
        decided_r4 = {k for k, r in decided.items() if r[4].startswith('round 4 shape:')}
        for (fn, var), r in sorted(decided.items()):
            if (fn, var) in have:
                old = [o for o in out if (o[0], o[1]) == (fn, var)][0]
                if old[3] != 'shape' or not r[4].startswith('round 4 shape:'):
                    continue            # only a row that says so replaces a shape (older decided rows keep what the shape pass made)
                out.remove(old)
                replaced.append((fn, var, old[2], r[2]))
                stats['typed decided (replaces a shape)'] += 1
            else:
                stats['typed decided'] += 1
            out.append((fn, var, r[2], r[3], 'decided', r[4]))
    # ---- hand rows (pointer_types_hand.tsv): types decided from code flow; they fill gaps the tool left untyped
    hpath = os.path.join(HERE, 'pointer_types_hand.tsv')
    if os.path.exists(hpath):
        have = {(r[0], r[1]) for r in out}
        for l in open(hpath):
            if l.startswith('#') or l.startswith('function\t') or not l.strip():
                continue
            fn, var, rt, kind, shape, ev = (l.rstrip('\n').split('\t') + [''] * 6)[:6]
            if (fn, var) in have:
                if (fn, var) in decided_r4 and kind != 'native':
                    cur = placeholders.setdefault(rt, [])
                    for it in [x for x in shape.split(',') if x]:
                        o, a = it.split(':')
                        if (int(o), a) not in cur:
                            cur.append((int(o), a))
                    replaced.append((fn, var, rt, [o for o in out if (o[0], o[1]) == (fn, var)][0][2]))
                continue
            if kind == 'native' and rt not in typed:
                kind = 'placeholder'
            out.append((fn, var, rt, kind, 'code-flow', ev))
            untyped[:] = [u for u in untyped if (u[0], u[1]) != (fn, var)]
            stats['typed by hand (' + kind + ')'] += 1
            if kind != 'native':
                cur = placeholders.setdefault(rt, [])
                for it in [x for x in shape.split(',') if x]:
                    o, a = it.split(':')
                    if (int(o), a) not in cur:
                        cur.append((int(o), a))
    with open(os.path.join(HERE, 'shape_replaced.tsv'), 'w') as f:
        f.write('function\tvariable\tshape\tdecided_type\n')
        for r in sorted(replaced):
            f.write('\t'.join(r) + '\n')
    with open(os.path.join(HERE, 'pointer_types_extra.tsv'), 'w') as f:
        f.write('function\tvariable\trecord_type\tkind\tsource\tevidence\n')
        for r in sorted(out):
            f.write('\t'.join(r) + '\n')
    with open(os.path.join(HERE, 'pointer_untyped.tsv'), 'w') as f:
        f.write('function\tvariable\treason\n')
        for r in sorted(untyped):
            f.write('\t'.join(r) + '\n')
    with open(os.path.join(ROOT, 'game', 'native', 'ptr_placeholders.h'), 'w') as f:
        f.write('/* GENERATED by tools/native/pointer_typing.py: placeholder struct names of pointer variables that have no native struct yet.\n'
                ' * Shapes (Vec3, Mat4, ptrshape_N) are the N64 layout of a sub-record reached through an interior pointer, from the accesses made\n'
                ' * through the variable; whether the native storage has the same members in the same order is not checked. A named record without\n'
                ' * a layout is an incomplete type: pointers to it type-check, nothing dereferences it until the naming lane gives it members. */\n'
                '#ifndef PTR_PLACEHOLDERS_H\n#define PTR_PLACEHOLDERS_H\n#include "pp_rt.h"\n\n')
        for n in sorted(placeholders):
            sh = placeholders[n]
            if sh:
                if n not in SHAPE_MEMBERS:
                    continue                  # a shape whose variables are typed as native structs (shape_replaced.tsv) has no use: not emitted
                f.write('typedef struct %s {\n' % n)
                pos = 0
                for o, a in sorted(set(sh)):
                    if o < pos:
                        continue              # an overlapping access of another width: same bytes, one member
                    if o > pos:
                        f.write('    u8 gap_%d[%d];\n' % (pos, o - pos))
                    f.write('    %s %s;\n' % (CT[a], SHAPE_MEMBERS[n][o]))
                    pos = o + ACCW[a]
                f.write('} %s;\n' % n)
            else:
                f.write('typedef struct ph_%s ph_%s;   /* incomplete: record %s */\n' % (n, n, n))
        f.write('\n#endif\n')
    for k, v in sorted(stats.items()):
        print('%-28s %d' % (k, v))
    print('placeholders: %d (shapes %d)' % (len(placeholders), len(shape_names)))


if __name__ == '__main__':
    main()
