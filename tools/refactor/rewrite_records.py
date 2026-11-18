#!/usr/bin/env python3
"""tools/refactor/rewrite_records.py -- rewrite raw record accesses of game/ into named record fields (phase 2).

A site `pp_ld_u32(car + 0x10)` / `pp_st_s16(nav + 6, v)` (or a local alias such as LDF / STH) whose address is one u32
variable plus a constant becomes `LDR(Car, car, field)` / `STR(Car, nav, field, v)` (game/runtime/records.h) when
  1. the variable has one record type in data/pointer_types.tsv for its function (distinct_types 1, no alt_types, not
     mixed),
  2. data/record_layouts_sites.tsv.gz lists this file for (type, offset, width kind) (the recorded line numbers are
     stale: the fieldrw pass moved lines after the data was generated, so the file is matched, not the line),
  3. data/record_table.tsv has a field of that type at that offset and width kind with status ok (named, no overlap with
     another named field of the type, not an overlaid type).
Same call, same u32 arithmetic (the offset is an int constant): the object code must not change (G-obj).
Everything else is counted by reason and left as it is.

  python3 tools/refactor/rewrite_records.py [--apply] [--limit N] [--only FILE...] [--exclude-from FILE] [--touched OUT]
"""
import argparse, collections, csv, gzip, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
DATA = os.path.join(HERE, 'data')
GAME = os.path.join(ROOT, 'game')
sys.path.insert(0, HERE)
import gen_records_h as G

WK = {'u8': '1:u', 's8': '1:s', 'u16': '2:u', 's16': '2:s', 'u32': '4:u', 's32': '4:s', 'f32': '4:f', 'u64': '8:u',
      's64': '8:s', 'f64': '8:f'}
HEAD = re.compile(r'\b(pp_ld_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)|pp_st_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)'
                  r'|[A-Z][A-Z0-9_]*)\(')
ADDR = re.compile(r'^(\w+)(?:\s*\+\s*(0[xX][0-9A-Fa-f]+|\d+)[uU]?)?$')
FUNC = re.compile(r'^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\(')


def read_tsv(path, gz=False):
    op = gzip.open(path, 'rt') if gz else open(path)
    rows = [l.rstrip('\n').split('\t') for l in op if not l.startswith('#')]
    h = rows[0]
    return [dict(zip(h, r)) for r in rows[1:]]


def aliases():
    """NAME -> ('ld'|'st', width_kind) for `#define NAME(a) pp_ld_x(a)` / `#define NAME(a, v) pp_st_x((a), (v))`"""
    out = {}
    bad = set()
    rl = re.compile(r'^\s*#\s*define\s+([A-Z][A-Z0-9_]*)\(\s*(\w+)\s*\)\s+pp_ld_(\w+)\(\s*\2\s*\)\s*$')
    rs = re.compile(r'^\s*#\s*define\s+([A-Z][A-Z0-9_]*)\(\s*(\w+)\s*,\s*(\w+)\s*\)\s+pp_st_(\w+)\(\s*\(?\2\)?\s*,\s*\(?\3\)?\s*\)\s*$')
    for d, _, fs in os.walk(GAME):
        for f in fs:
            if not f.endswith(('.h', '.c')):
                continue
            for l in open(os.path.join(d, f), errors='replace'):
                m = rl.match(l)
                k = None
                if m and m.group(3) in WK:
                    k = (m.group(1), ('ld', WK[m.group(3)]))
                else:
                    m = rs.match(l)
                    if m and m.group(4) in WK:
                        k = (m.group(1), ('st', WK[m.group(4)]))
                if k:
                    if k[0] in out and out[k[0]] != k[1]:
                        bad.add(k[0])
                    out[k[0]] = k[1]
    # a name defined as anything else somewhere (e.g. a different macro) is not trusted
    other = re.compile(r'^\s*#\s*define\s+([A-Z][A-Z0-9_]*)\(')
    for d, _, fs in os.walk(GAME):
        for f in fs:
            if f.endswith(('.h', '.c')):
                for l in open(os.path.join(d, f), errors='replace'):
                    m = other.match(l)
                    if m and m.group(1) in out and not (rl.match(l) or rs.match(l)):
                        bad.add(m.group(1))
    return {k: v for k, v in out.items() if k not in bad}


class Data:
    def __init__(self):
        self.ptypes = {}
        for r in read_tsv(os.path.join(DATA, 'pointer_types.tsv')):
            self.ptypes[(r['file'], r['function'], r['variable'])] = r
        self.funcs_of_file = collections.defaultdict(set)
        for (f, fn, v) in self.ptypes:
            self.funcs_of_file[f].add(fn)
        self.lines = collections.defaultdict(set)
        for r in read_tsv(os.path.join(DATA, 'record_layouts_sites.tsv.gz'), gz=True):
            for s in r['sites'].split(','):
                f, _, ln = s.rpartition(':')
                self.lines[(f, int(r['offset']), r['width_kind'])].add(r['record_type'])
        self.table = {}
        self.type_status = collections.defaultdict(set)
        for r in read_tsv(os.path.join(DATA, 'record_table.tsv')):
            self.type_status[r['type']].add(r['status'])
            self.table[(r['type'], int(r['offset']), r['width_kind'])] = r


def functions(lines):
    """line index -> function name, by the col-0 definition head of the game/ style"""
    cur = None
    out = []
    for i, l in enumerate(lines):
        if l and not l[0].isspace() and l[0] not in '#/{}*)' and '(' in l and not l.rstrip().endswith(';'):
            m = FUNC.match(l)
            if m and m.group(1) not in ('if', 'while', 'for', 'switch', 'sizeof', 'return'):
                cur = m.group(1)
        out.append(cur)
    return out


def scan_args(s, i):
    """s[i] is just after '('; returns (index of top-level ',' or ')', char) or None"""
    d = 0
    while i < len(s):
        c = s[i]
        if c in '([{':
            d += 1
        elif c in ')]}':
            if d == 0:
                return i, c
            d -= 1
        elif c == ',' and d == 0:
            return i, c
        i += 1
    return None


def process(rel, D, al, stats, apply):
    path = os.path.join(GAME, rel)
    src = open(path, errors='surrogateescape').read()
    lines = src.split('\n')
    fn_of = functions(lines)
    n = 0
    in_macro = False
    for i, l in enumerate(lines):
        was = in_macro
        in_macro = l.rstrip().endswith('\\') and (was or l.lstrip().startswith('#'))
        if was or l.lstrip().startswith('#'):
            continue
        out = []
        pos = 0
        for m in HEAD.finditer(l):
            if m.start() < pos:
                continue
            name = m.group(1)
            if name.startswith('pp_ld_'):
                kind, wk = 'ld', WK[name[6:]]
            elif name.startswith('pp_st_'):
                kind, wk = 'st', WK[name[6:]]
            elif name in al:
                kind, wk = al[name]
            else:
                continue
            r = scan_args(l, m.end())
            if r is None:
                stats['multi-line call'] += 1
                continue
            e, ch = r
            if (kind == 'ld') != (ch == ')'):
                stats['complex address'] += 1
                continue
            addr = l[m.end():e].strip()
            am = ADDR.match(addr)
            if not am:
                stats['complex address'] += 1
                continue
            var = am.group(1)
            off = int(am.group(2), 0) if am.group(2) else 0
            if re.fullmatch(r'0[xX][0-9A-Fa-f]+|\d+', var) or var.isupper():
                stats['constant / macro address'] += 1
                continue
            fn = fn_of[i]
            pr = D.ptypes.get((rel, fn, var))
            if pr is None:
                stats['variable has no record type'] += 1
                continue
            if pr['source'] == 'mixed' or pr['alt_types'] or pr['distinct_types'] != '1' or pr['record_type'] in ('-', 'stack'):
                stats['type ambiguous (alt_types / mixed / stack)'] += 1
                continue
            t = pr['record_type']
            ts = D.type_status.get(t)
            if ts is None:
                stats['type has no field rows'] += 1
                continue
            if t in G.OVERLAID:
                stats['overlaid type'] += 1
                continue
            lt = D.lines.get((rel, off, wk))
            if not lt or t not in lt:
                stats['no layout site in file'] += 1
                continue
            row = D.table.get((t, off, wk))
            if row is None:
                stats['no field row (offset, width)'] += 1
                continue
            if row['status'] != 'ok':
                stats['field %s' % {'unk': 'unnamed', 'conflict': 'in a type with conflicting widths',
                                    'name': 'name clashes with a macro', 'overlaid': 'overlaid type',
                                    'ctype': 'bad c type', 'negative': 'before the pointer'}[row['status']]] += 1
                continue
            sn = G.sname(t)
            fld = row['field']
            if kind == 'ld':
                new = 'LDR(%s, %s, %s)' % (sn, var, fld)
                end = e + 1
            else:
                new = 'STR(%s, %s, %s,' % (sn, var, fld)
                end = e + 1
            out.append((m.start(), end, new))
            pos = end
            stats['REWRITTEN'] += 1
            n += 1
        if out:
            for s_, e_, new in reversed(out):
                l = l[:s_] + new + l[e_:]
            lines[i] = l
    if n and apply:
        if not any(re.match(r'\s*#\s*include\s+"records\.h"', x) for x in lines):
            last = None
            for i, x in enumerate(lines):
                if re.match(r'\s*#\s*include\s', x):
                    last = i
                elif last is not None and x.strip() and not x.lstrip().startswith(('/*', '*', '//')) and not x.startswith('#'):
                    break
            if last is None:
                raise SystemExit('no include block in ' + rel)
            lines.insert(last + 1, '#include "records.h"')
        open(path, 'w', errors='surrogateescape').write('\n'.join(lines))
    return n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('--limit', type=int, default=0, help='stop after the file that takes the total to N sites')
    ap.add_argument('--only', nargs='*')
    ap.add_argument('--touched')
    a = ap.parse_args()
    D = Data()
    al = aliases()
    files = a.only or sorted({os.path.relpath(os.path.join(d, f), GAME)
                              for d, _, fs in os.walk(GAME) for f in fs if f.endswith('.c')
                              and not os.path.relpath(os.path.join(d, f), GAME).startswith(('tests/', 'runtime/'))})
    stats = collections.Counter()
    tot = 0
    touched = []
    for rel in files:
        if rel not in D.funcs_of_file:
            continue
        n = process(rel, D, al, stats, a.apply)
        if n:
            touched.append(rel)
            tot += n
        if a.limit and tot >= a.limit:
            break
    for k, v in stats.most_common():
        print('%7d  %s' % (v, k))
    print('%d sites in %d files%s' % (tot, len(touched), '' if a.apply else ' (dry run)'))
    if a.touched:
        open(a.touched, 'w').write('\n'.join(touched) + '\n')


if __name__ == '__main__':
    main()
