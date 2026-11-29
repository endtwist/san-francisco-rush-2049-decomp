#!/usr/bin/env python3
"""tools/refactor/gen_records_h.py -- write game/runtime/records.h: one struct per record type, with the named fields of
names/rec_fields.tsv at their offsets (phase 2, record types).

A record type (data/pointer_types.tsv) is a container the typed pointer points into: a pointer variable is a u32
address, so a field is read as LDR(Car, car, speed) = pp_ld_f32(car + offsetof(rec_Car, speed)), the same call and the
same u32 arithmetic as the raw `pp_ld_f32(car + 0x10)` (the offset is an int constant, like the literal it replaces).
Memory is still the big-endian mirror: the structs are never dereferenced, only offsetof'd.

Per type: the named (non-unk_) rows of rec_fields.tsv, in offset order, `u8 _padN[gap]` between them, packed, and a
_Static_assert(offsetof(...)) on every field. Left out:
  - the overlaid types (OVERLAID: the playgame_state heap block and ghost+*, two different data sets share the memory)
  - a type with named fields that overlap each other (two widths or types at one offset): no field of it is declared
  - a field whose name is a macro of game/ (it would be expanded inside the struct)
Also writes data/record_table.tsv (type, struct, field, offset, width_kind, c_type, status) which rewrite_records.py reads.

  python3 tools/refactor/gen_records_h.py --check               the frozen header against its inputs (below); exit 0 iff it holds
  python3 tools/refactor/gen_records_h.py --check-regenerate    the files equal what the generator writes from the working tree
  python3 tools/refactor/gen_records_h.py --regenerate          write records.h, record_table.tsv and record_strides.tsv

records.h, data/record_table.tsv and data/record_strides.tsv are frozen: the generator does not reproduce them, and
--regenerate would make them worse. No game unit includes records.h any more (the native conversion replaced every LDR / STR
site with native records); core_tests.sh builds its reference files with the reference commit's copy, and record_table.tsv is read by
apply_names_s2.py and rewrite_records.py. The generator's output stopped matching for three reasons:
  - 88a1d38b6 merged the rushtherock names (rec_fields_rr.tsv: Car from MODELDAT, CarData from CAR_DATA, SlotStatus,
    StuntTrick) into names/rec_fields.tsv and did not regenerate. --check passed last at its parent 3e515ab46 and has failed
    on main at every commit since (the rename commits below are on merged branches, not on main's first-parent line). A
    regenerate now declares those fields (rec_Car grows from 43 members to 374, F_x .. TIRERWR_3_z), and their
    struct names come back as key-derived placeholders (rec_Car_100, rec_CarData_232, ...: 146 placeholder names that the
    readability gate counts, against 0 in the frozen header);
  - one of its inputs is every macro of game/ (a field named after a macro is kept out), and the native conversion rewrote
    game/: the macro `flags` of game/physics/car_physics.h went at the merge of native/rest2-L03 (83cfc90a1), so a
    regenerate adds the 17 `flags` members the check had kept out;
  - the header was then renamed in place with names_s2.tsv (c503d32d0, 65faa55d7) and given pp_mem.h by hand (ed0812185),
    which a regenerate drops.
--check checks what has to hold for the frozen header:
  - every member of records.h has an offsetof _Static_assert, and the members and asserts of records.h are exactly the
    `ok` rows of record_table.tsv (struct, field, offset, C type);
  - every such row has a row of names/rec_fields.tsv (the authoritative field table) for its record type at its offset
    with its width and C type; the type key is the one record_table.tsv gives, or the key names_s2.tsv renamed to it;
  - every sizeof _Static_assert is the record_strides.tsv stride of its type and the data/arrays.tsv stride of its
    element struct, and every record_strides.tsv row has one;
  - records.h compiles on its own with its _Static_asserts (which tie the padding to the asserted offsets).
The member names are not checked against rec_fields.tsv: the in-place renames went into records.h and record_table.tsv only.
--check-regenerate last passed on main at 3e515ab46.
"""
import argparse, collections, csv, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
DATA = os.path.join(HERE, 'data')
FIELDS = os.path.join(HERE, 'names', 'rec_fields.tsv')
OUT_H = os.path.join(ROOT, 'game', 'runtime', 'records.h')
OUT_T = os.path.join(DATA, 'record_table.tsv')
ARRAYS = os.path.join(DATA, 'arrays.tsv')
OUT_S = os.path.join(DATA, 'record_strides.tsv')
OVERLAID = {'heap_800CA3B4_200576', 'ghost+*'}
CT = {'u8', 's8', 'u16', 's16', 'u32', 's32', 'u64', 's64', 'f32', 'f64'}
KEYWORDS = {'auto', 'break', 'case', 'char', 'const', 'continue', 'default', 'do', 'double', 'else', 'enum', 'extern',
            'float', 'for', 'goto', 'if', 'inline', 'int', 'long', 'register', 'return', 'short', 'signed', 'sizeof',
            'static', 'struct', 'switch', 'typedef', 'union', 'unsigned', 'void', 'volatile', 'while'}


def array_strides():
    """element struct of a curated array (data/arrays.tsv) -> stride"""
    out = {}
    for l in open(ARRAYS):
        if l.startswith('#') or l.startswith('base\t'):
            continue
        f = l.rstrip('\n').split('\t')
        if len(f) > 4 and f[1]:
            out[f[4]] = int(f[1], 0)
    return out


def sname(t):
    """record type -> C identifier: Car+* -> Car_x, CarData+788 -> CarData_788"""
    return re.sub(r'[^A-Za-z0-9_]', lambda m: 'x' if m.group() == '*' else '_', t)


def game_macros():
    names = set()
    rx = re.compile(r'^\s*#\s*define\s+([A-Za-z_]\w*)')
    for d, _, fs in os.walk(os.path.join(ROOT, 'game')):
        for f in fs:
            if f.endswith(('.h', '.c')):
                try:
                    for l in open(os.path.join(d, f), errors='replace'):
                        m = rx.match(l)
                        if m:
                            names.add(m.group(1))
                except OSError:
                    pass
    return names


def load_fields():
    rows = [r for r in csv.reader((l for l in open(FIELDS) if not l.startswith('#')), delimiter='\t')]
    h = rows[0]
    return [dict(zip(h, r)) for r in rows[1:]]


def build():
    """-> {type: [row dict with off, w, status]}; status ok = a member of the struct"""
    macros = game_macros()
    by = {}
    for r in load_fields():
        by.setdefault(r['type'], []).append(r)
    out = {}
    for t, rs in sorted(by.items()):
        for r in rs:
            r['off'] = int(r['offset'])
            r['w'] = int(r['width_kind'].split(':')[0])
            r['status'] = 'ok'
            if r['field_name'].startswith('unk_'):
                r['status'] = 'unk'
            elif r['c_type'] not in CT:
                r['status'] = 'ctype'
            elif r['off'] < 0:
                r['status'] = 'negative'      # before the typed pointer: no struct member
            elif r['field_name'] in macros or r['field_name'] in KEYWORDS or r['field_name'].startswith('_pad'):
                r['status'] = 'name'
        named = sorted((r for r in rs if r['status'] == 'ok'), key=lambda r: (r['off'], r['w']))
        if t in OVERLAID:
            for r in named:
                r['status'] = 'overlaid'
        else:
            # drop only the fields in conflict: those overlapping another named field, and every holder of a duplicated name
            while True:
                live = sorted((r for r in rs if r['status'] == 'ok'), key=lambda r: (r['off'], r['w']))
                bad = set()
                for i, a in enumerate(live):
                    for b in live[i + 1:]:
                        if b['off'] >= a['off'] + a['w']:
                            break
                        bad.add(id(a)); bad.add(id(b))
                names = collections.Counter(r['field_name'] for r in live)
                bad |= {id(r) for r in live if names[r['field_name']] > 1}
                if not bad:
                    break
                for r in live:
                    if id(r) in bad:
                        r['status'] = 'conflict'
        out[t] = rs
    return out


def header_structs(h):
    """the structs of records.h: {struct: {'members': [(field, C type, offset from the padding)], 'asserts': {field: offset},
    'sizeof': asserted size or None}}"""
    out = {}
    for m in re.finditer(r'^typedef struct __attribute__\(\(packed\)\) (\w+)_s \{\n(.*?)\n\} \1;\n((?:_Static_assert\([^\n]*\n)*)', h, re.M | re.S):
        st, body, asserts = m.group(1), m.group(2), m.group(3)
        members, pos = [], 0
        for d in body.split('\n'):
            pad = re.match(r'^    u8 _pad[0-9A-F]+\[0x([0-9A-F]+)\];$', d)
            mem = re.match(r'^    (\w+) (\w+);$', d)
            if pad:
                pos += int(pad.group(1), 16)
            elif mem and mem.group(1) in CT:
                members.append((mem.group(2), mem.group(1), pos))
                pos += int(re.search(r'\d+', mem.group(1)).group()) // 8
            else:
                members.append((d.strip(), '?', pos))
        offs = {a.group(1): int(a.group(2), 16) for a in re.finditer(r'offsetof\(%s, (\w+)\) == 0x([0-9A-F]+),' % st, asserts)}
        sz = re.search(r'sizeof\(%s\) == 0x([0-9A-F]+),' % st, asserts)
        out[st] = {'members': members, 'asserts': offs, 'sizeof': int(sz.group(1), 16) if sz else None}
    return out


def frozen_check():
    """--check: the frozen records.h against record_table.tsv, record_strides.tsv, rec_fields.tsv and arrays.tsv, and compiled on its own"""
    h = open(OUT_H).read()
    structs = header_structs(h)
    bad = []
    if len(structs) != h.count('typedef struct'):
        bad.append('records.h: %d typedef structs, %d of the form the check reads' % (h.count('typedef struct'), len(structs)))
    table = [r for r in csv.DictReader(open(OUT_T), delimiter='\t') if r['status'] == 'ok']
    rows = {(r['struct'], r['field']): r for r in table}
    if len(rows) != len(table):
        bad.append('record_table.tsv: %d ok rows, %d distinct (struct, field)' % (len(table), len(rows)))
    type_of = {}
    for r in table:
        type_of.setdefault(r['struct'], set()).add(r['type'])
    nm = 0
    for st, s in sorted(structs.items()):
        for f, t, pos in s['members']:
            nm += 1
            r = rows.get((st, f))
            if t == '?':
                bad.append('records.h %s: member line `%s` is not a C scalar member or a _pad' % (st, f))
            elif f not in s['asserts']:
                bad.append('records.h %s.%s: no offsetof _Static_assert' % (st, f))
            elif s['asserts'][f] != pos:
                bad.append('records.h %s.%s: the padding puts it at 0x%X, its _Static_assert says 0x%X' % (st, f, pos, s['asserts'][f]))
            elif r is None:
                bad.append('records.h %s.%s: no ok row in record_table.tsv' % (st, f))
            elif (int(r['offset']), r['c_type']) != (s['asserts'][f], t):
                bad.append('records.h %s.%s (%s at 0x%X): record_table.tsv has %s at 0x%X' % (st, f, t, s['asserts'][f], r['c_type'], int(r['offset'])))
        for f in set(s['asserts']) - {m[0] for m in s['members']}:
            bad.append('records.h %s: _Static_assert of %s, which is not a member' % (st, f))
    for (st, f) in sorted(set(rows) - {(st, m[0]) for st, s in structs.items() for m in s['members']}):
        bad.append('record_table.tsv %s.%s: ok row with no records.h member' % (st, f))
    # the layout of every member: a rec_fields.tsv row of its record type at its offset with its width and C type
    old_of = collections.defaultdict(set)
    for l in open(os.path.join(HERE, 'names_s2.tsv')):
        c = l.rstrip('\n').split('\t')
        if len(c) > 2 and not l.startswith(('#', 'old\t')):
            old_of[c[1]].add(c[0])
    at = collections.defaultdict(set)
    for r in load_fields():
        at[(r['type'], int(r['offset']))].add((r['width_kind'], r['c_type']))
    known = {k[0] for k in at}

    def keys(t):
        base, sep, rest = t.partition('+')
        return [t] + [o + sep + rest for o in sorted(old_of.get(base, ())) if o + sep + rest in known]
    for r in table:
        ks = [k for k in keys(r['type']) if k in known]
        if not ks:
            bad.append('record_table.tsv %s.%s: record type %s has no rows in rec_fields.tsv' % (r['struct'], r['field'], r['type']))
        elif not any((r['width_kind'], r['c_type']) in at[(k, int(r['offset']))] for k in ks):
            bad.append('record_table.tsv %s.%s (%s %s at 0x%X): no rec_fields.tsv row of that width and type there for %s'
                       % (r['struct'], r['field'], r['width_kind'], r['c_type'], int(r['offset']), '/'.join(ks)))
    # strides: sizeof asserts against record_strides.tsv and arrays.tsv
    strides = {}
    for l in open(OUT_S).read().split('\n')[1:]:
        if l:
            t, n = l.split('\t')
            strides[t] = int(n)
    arr = array_strides()
    sized = set()
    for st, s in sorted(structs.items()):
        ts = type_of.get(st, set())
        if s['sizeof'] is None:
            for t in ts & set(strides):
                bad.append('records.h %s: record_strides.tsv gives %s stride %d, no sizeof _Static_assert' % (st, t, strides[t]))
            continue
        for t in ts:
            sized.add(t)
            ok = strides.get(t) == s['sizeof'] and any(arr.get(k.split('+')[0]) == s['sizeof'] for k in keys(t))
            if not ok:
                bad.append('records.h %s: sizeof asserted 0x%X; record_strides.tsv %s: %s, arrays.tsv %s: %s' % (
                    st, s['sizeof'], t, strides.get(t), t.split('+')[0], arr.get(t.split('+')[0])))
    for t in sorted(set(strides) - sized):
        bad.append('record_strides.tsv %s: no records.h struct with a sizeof _Static_assert' % t)
    inc = ['-I' + os.path.join(ROOT, 'game', 'runtime'), '-I' + os.path.join(ROOT, 'game', 'core'), '-I' + os.path.join(ROOT, 'game')]
    cc = subprocess.run(['cc', '-std=gnu11', '-fsyntax-only', '-x', 'c', '-'] + inc, input='#include "records.h"\n',
                        capture_output=True, text=True, timeout=120)
    if cc.returncode:
        bad.append('records.h does not compile on its own:\n' + cc.stderr[-2000:])
    for b in bad[:40]:
        print(b)
    print('records.h (frozen): %d structs, %d members checked against record_table.tsv and rec_fields.tsv, %d strides against '
          'record_strides.tsv and arrays.tsv, compiled on its own with its _Static_asserts: %s'
          % (len(structs), nm, len(sized), 'OK' if not bad else '%d problems' % len(bad)))
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description='records.h is frozen since the native conversion: see the top of the file')
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument('--check', action='store_true', help='check the frozen records.h against its tables, and compile it')
    g.add_argument('--check-regenerate', action='store_true', help='compare the files with what the generator writes from this tree')
    g.add_argument('--regenerate', action='store_true', help='write the three files from this tree')
    a = ap.parse_args()
    if a.check:
        return frozen_check()
    types = build()
    L = ['/* GENERATED by tools/refactor/gen_records_h.py from tools/refactor/names/rec_fields.tsv -- do not edit.',
         ' *',
         ' * One packed struct per record type (data/pointer_types.tsv): the named fields at their offsets, padding between,',
         ' * _Static_assert on every offset. A record is reached through a u32 address variable and the memory stays the',
         ' * big-endian mirror, so a struct is never dereferenced: LDR(Car, car, speed) is pp_ld_f32(car + offsetof(rec_Car,',
         ' * speed)), the raw access with a named offset. Types: Car_x = Car+* (the pointer walks sub-records), T_N = T+N',
         ' * (N bytes into T).',
         ' */',
         '#ifndef RECORDS_H', '#define RECORDS_H', '#include "pp_rt.h"', '#include <stddef.h>', '',
         '#define PP_REC_OFS(T, f) ((s32)offsetof(rec_##T, f))',
         '#define PP_REC_G(T, f, U8, S8, U16, S16, U32, S32, U64, S64, F32, F64) \\',
         '    _Generic(((rec_##T *)0)->f, u8: U8, s8: S8, u16: U16, s16: S16, u32: U32, s32: S32, u64: U64, s64: S64, f32: F32, f64: F64)',
         '/* LDR(Car, car, speed): load of a record field at a u32 address; STR(Car, car, speed, v): store */',
         '#define LDR(T, p, f) PP_REC_G(T, f, pp_ld_u8, pp_ld_s8, pp_ld_u16, pp_ld_s16, pp_ld_u32, pp_ld_s32, pp_ld_u64, pp_ld_s64, pp_ld_f32, pp_ld_f64)((p) + PP_REC_OFS(T, f))',
         '#define STR(T, p, f, v) PP_REC_G(T, f, pp_st_u8, pp_st_s8, pp_st_u16, pp_st_s16, pp_st_u32, pp_st_s32, pp_st_u64, pp_st_s64, pp_st_f32, pp_st_f64)((p) + PP_REC_OFS(T, f), (v))',
         '/* LDA(Car, car, field, i): load of element i of an array field (element = the field type, stride sizeof(field)); STA store */',
         '#define LDA(T, p, f, i) PP_REC_G(T, f, pp_ld_u8, pp_ld_s8, pp_ld_u16, pp_ld_s16, pp_ld_u32, pp_ld_s32, pp_ld_u64, pp_ld_s64, pp_ld_f32, pp_ld_f64)((p) + PP_REC_OFS(T, f) + (u32)(i) * (u32)sizeof(((rec_##T *)0)->f))',
         '#define STA(T, p, f, i, v) PP_REC_G(T, f, pp_st_u8, pp_st_s8, pp_st_u16, pp_st_s16, pp_st_u32, pp_st_s32, pp_st_u64, pp_st_s64, pp_st_f32, pp_st_f64)((p) + PP_REC_OFS(T, f) + (u32)(i) * (u32)sizeof(((rec_##T *)0)->f), (v))',
         '/* LDR_IX(T, base, i, f): load of field f of element i of an array of records T, ((T *)base)[i].f; STR_IX store. sizeof(rec_T) is the array stride (asserted). */',
         '#define LDR_IX(T, p, i, f) PP_REC_G(T, f, pp_ld_u8, pp_ld_s8, pp_ld_u16, pp_ld_s16, pp_ld_u32, pp_ld_s32, pp_ld_u64, pp_ld_s64, pp_ld_f32, pp_ld_f64)((p) + (u32)(i) * (u32)sizeof(rec_##T) + PP_REC_OFS(T, f))',
         '#define STR_IX(T, p, i, f, v) PP_REC_G(T, f, pp_st_u8, pp_st_s8, pp_st_u16, pp_st_s16, pp_st_u32, pp_st_s32, pp_st_u64, pp_st_s64, pp_st_f32, pp_st_f64)((p) + (u32)(i) * (u32)sizeof(rec_##T) + PP_REC_OFS(T, f), (v))',
         '']
    T = ['type\tstruct\tfield\toffset\twidth_kind\tc_type\tstatus']
    nst = nf = 0
    strides = array_strides()
    S = ['type\tstride']
    for t, rs in types.items():
        ok = sorted((r for r in rs if r['status'] == 'ok'), key=lambda r: r['off'])
        for r in sorted(rs, key=lambda r: (r['off'], r['w'])):
            T.append('\t'.join([t, 'rec_' + sname(t), r['field_name'], str(r['off']), r['width_kind'], r['c_type'], r['status']]))
        if not ok:
            continue
        n = sname(t)
        L.append('/* %s */' % t)
        L.append('typedef struct __attribute__((packed)) rec_%s_s {' % n)
        pos = 0
        for r in ok:
            if r['off'] > pos:
                L.append('    u8 _pad%X[0x%X];' % (pos, r['off'] - pos))
            L.append('    %s %s;' % (r['c_type'], r['field_name']))
            pos = r['off'] + r['w']
        stride = strides.get(t.split('+')[0])
        if stride and pos <= stride:
            # a record of a curated array: the struct is one element long, so sizeof is the array stride (LDR_IX)
            if pos < stride:
                L.append('    u8 _pad%X[0x%X];' % (pos, stride - pos))
            S.append('%s\t%d' % (t, stride))
        L.append('} rec_%s;' % n)
        if stride and pos <= stride:
            L.append('_Static_assert(sizeof(rec_%s) == 0x%X, "rec_%s stride");' % (n, stride, n))
        for r in ok:
            L.append('_Static_assert(offsetof(rec_%s, %s) == 0x%X, "rec_%s.%s");' % (n, r['field_name'], r['off'], n, r['field_name']))
        L.append('')
        nst += 1
        nf += len(ok)
    L.append('#endif')
    txt = '\n'.join(L) + '\n'
    ttxt = '\n'.join(T) + '\n'
    # the real names of the step 2 readability table (tools/refactor/names_s2.tsv) over the key-derived ones
    sys.path.insert(0, HERE)
    import apply_names_s2
    txt = apply_names_s2.rename_text(txt, records_h=True)
    ttxt = apply_names_s2.rename_text(ttxt)
    stxt = '\n'.join(S) + '\n'
    if a.check_regenerate:
        ok = open(OUT_H).read() == txt and open(OUT_T).read() == ttxt and open(OUT_S).read() == stxt
        print('records.h / record_table.tsv / record_strides.tsv up to date' if ok else 'records.h / record_table.tsv / record_strides.tsv '
              'differ from what the generator writes from this tree (as they have since 88a1d38b6: see the top of gen_records_h.py)')
        return 0 if ok else 1
    open(OUT_H, 'w').write(txt)
    open(OUT_T, 'w').write(ttxt)
    open(OUT_S, 'w').write(stxt)
    c = collections.Counter(r['status'] for rs in types.values() for r in rs)
    print('structs %d, fields %d; rows by status %s' % (nst, nf, dict(c)))
    ct = sorted({r['type'] for rs in types.values() for r in rs if r['status'] == 'conflict'})
    print('conflict types %d: %s' % (len(ct), ct[:20]))


if __name__ == '__main__':
    sys.exit(main())
