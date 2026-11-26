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

  python3 tools/refactor/gen_records_h.py [--check]
"""
import argparse, collections, csv, os, re, sys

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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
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
    if a.check:
        ok = open(OUT_H).read() == txt and open(OUT_T).read() == ttxt and open(OUT_S).read() == stxt
        print('records.h up to date' if ok else 'records.h STALE')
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
