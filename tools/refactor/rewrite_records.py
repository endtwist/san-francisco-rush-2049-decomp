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

Indexed addresses (comments /*..*/ and 32-bit casts are ignored, constant products fold): `var + off + idx * S`
  - S == width of the field at `off` (an array field: element 0 is the named field, the next named field is at least
    two elements further) -> LDA(T, var, field, idx) / STA(T, var, field, idx, v)
  - S == the stride of T (curated array element, rec_T padded to it, record_strides.tsv)
    -> LDR_IX(T, var, idx, field) / STR_IX(T, var, idx, field, v), ((T *)var)[idx].field
  idx must be a pure expression (no assignment, ++/--, statement expression, call other than loads); one index term only.
  The macros compute (p) + OFS + (u32)(idx) * S, the same u32 sum as the raw address (G-obj proves it per file).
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
KC = r'(?:0[xX][0-9A-Fa-f]+|\d+)[uU]?'
ADDR_OLD = re.compile(r'^(\w+)(?:\s*\+\s*(0[xX][0-9A-Fa-f]+|\d+)[uU]?)?$')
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
        self.cur = self.cur_site = None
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
        self.strides = {}
        self.macros = G.game_macros()
        sp = os.path.join(DATA, 'record_strides.tsv')
        if os.path.exists(sp):
            for r in read_tsv(sp):
                self.strides[r['type']] = int(r['stride'])
        self.offs = collections.defaultdict(list)
        self.type_status = collections.defaultdict(set)
        for r in read_tsv(os.path.join(DATA, 'record_table.tsv')):
            self.type_status[r['type']].add(r['status'])
            self.table[(r['type'], int(r['offset']), r['width_kind'])] = r
            if r['status'] == 'ok':
                self.offs[r['type']].append(int(r['offset']))
        for t in self.offs:
            self.offs[t].sort()


    def resolve(self, site):
        """-> (record type, None) or (None, reason): the type of the base variable of a site"""
        rel, fn, var = site[:3]
        pr = self.ptypes.get((rel, fn, var))
        if pr is None:
            return None, 'variable has no record type'
        if pr['source'] == 'mixed' or pr['alt_types'] or pr['distinct_types'] != '1' or pr['record_type'] in ('-', 'stack'):
            return None, 'type ambiguous (alt_types / mixed / stack)'
        return pr['record_type'], None

    def has_rows(self, t):
        return self.type_status.get(t) is not None

    def layout_has(self, rel, off, wk, t, site):
        lt = self.lines.get((rel, off, wk))
        return bool(lt) and t in lt

    def row(self, t, off, wk):
        return self.table.get((t, off, wk))

    def overlaid(self, t):
        return t in G.OVERLAID


def _strip(a):
    a = re.sub(r'/\*.*?\*/', '', a)
    return re.sub(r'\((?:u32|s32|int|unsigned)\)\s*', '', a).strip()


def _split_top(a):
    out, d, cur = [], 0, ''
    for c in a:
        if c in '([{':
            d += 1
        elif c in ')]}':
            d -= 1
        if c == '+' and d == 0:
            out.append(cur)
            cur = ''
        else:
            cur += c
    out.append(cur)
    return [x.strip() for x in out]


def _unparen(t):
    while t.startswith('(') and t.endswith(')'):
        d = 0
        for i, c in enumerate(t):
            d += (c == '(') - (c == ')')
            if d == 0 and i < len(t) - 1:
                return t
        t = t[1:-1].strip()
    return t


def _num(x):
    return int(x.rstrip('uU'), 0)


PURE = re.compile(r'^[\w\s\(\)\+\-\*<>&\|\^~/]*$')


def pure(e):
    """an index expression whose evaluation has no side effect: names, numbers, arithmetic, casts, loads"""
    if '++' in e or '--' in e or '=' in e or '{' in e or '?' in e or ',' in e:
        return False
    for m in re.finditer(r'(\w+)\s*\(', e):
        if not (m.group(1) in ('u32', 's32', 'u16', 's16', 'u8', 's8', 'int', 'unsigned') or re.match(r'pp_ld_|LD[A-Z0-9]*$|LDR', m.group(1))):
            return False
    return bool(PURE.match(e))


class Rec(collections.Counter):
    """Counter that also reports each count to a hook: hook(key) for the site being classified (rewrite_records.process
    sets .hook before each site; typing_measure.py collects per-site outcomes through it)"""
    hook = None

    def __setitem__(self, k, v):
        super().__setitem__(k, v)
        if Rec.hook:
            Rec.hook(k)


def parse_addr(a):
    """`var + c + idx * S ...` -> (var, constant offset, [(idx expr, stride)]) or None. Comments, 32-bit casts ignored;
    constant products and shifts fold into the offset; a term that is none of constant / idx*S / idx<<k -> None"""
    a = _strip(a)
    ts = _split_top(a)
    if not re.fullmatch(r'[A-Za-z_]\w*', ts[0]):
        return None
    c, ix, nz = 0, [], 0
    for t in ts[1:]:
        t = _unparen(t)
        if re.fullmatch(KC, t):
            c += _num(t)
            nz += _num(t) != 0
            continue
        m = re.fullmatch(r'(.+?)\s*\*\s*(' + KC + ')', t)
        n = re.fullmatch('(' + KC + r')\s*\*\s*(.+)', t)
        sh = re.fullmatch(r'(.+?)\s*<<\s*(\d+)', t)
        if m and re.fullmatch(KC, _unparen(m.group(1))):
            c += _num(_unparen(m.group(1))) * _num(m.group(2))
            nz += _num(_unparen(m.group(1))) * _num(m.group(2)) != 0
        elif n and re.fullmatch(KC, _unparen(n.group(2))):
            c += _num(n.group(1)) * _num(_unparen(n.group(2)))
            nz += _num(n.group(1)) * _num(_unparen(n.group(2))) != 0
        elif m:
            ix.append((_unparen(m.group(1)), _num(m.group(2))))
        elif n:
            ix.append((_unparen(n.group(2)), _num(n.group(1))))
        elif sh and not re.fullmatch(KC, _unparen(sh.group(1))):
            ix.append((_unparen(sh.group(1)), 1 << int(sh.group(2))))
        else:
            return None
    return ts[0], c, ix, nz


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


def process(rel, D, al, pstats, apply, strict=False, istats=None):
    stats = pstats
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
            D.cur_site = None
            D.cur = (rel, fn_of[i], i, m.start(), kind, wk, l[m.end():r[0]].strip() if r else '')
            if r is None:
                stats['multi-line call'] += 1
                continue
            e, ch = r
            if (kind == 'ld') != (ch == ')'):
                stats['complex address'] += 1
                continue
            addr = l[m.end():e].strip()
            pa = parse_addr(addr)
            if pa is None:
                stats['complex address'] += 1
                continue
            var, off, ix, nz = pa
            stats = pstats if not ix else istats
            if nz > 1 and strict:
                stats['several constant terms (folding them reassociates the sum: object code differs)'] += 1
                continue
            if re.fullmatch(r'0[xX][0-9A-Fa-f]+|\d+', var) or var.isupper():
                stats['constant / macro address'] += 1
                continue
            if len(ix) > 1:
                stats['more than one index term'] += 1
                continue
            fn = fn_of[i]
            site = (rel, fn, var, i, m.start(), kind, wk, off, addr, bool(ix))
            D.cur_site = site
            t, why = D.resolve(site)
            if why:
                stats[why] += 1
                continue
            if G.sname(t) in D.macros:
                stats['type name is a macro of game/'] += 1
                continue
            if not D.has_rows(t):
                stats['type has no field rows'] += 1
                continue
            if D.overlaid(t):
                stats['overlaid type'] += 1
                continue
            if not ix and not D.layout_has(rel, off, wk, t, site):
                stats['no layout site in file'] += 1
                continue
            row = D.row(t, off, wk)
            if row is None:
                stats['no field row (offset, width)'] += 1
                continue
            if row['status'] != 'ok':
                stats['field %s' % {'unk': 'unnamed', 'conflict': 'in conflict with another named field',
                                    'name': 'name clashes with a macro', 'overlaid': 'overlaid type',
                                    'ctype': 'bad c type', 'negative': 'before the pointer'}[row['status']]] += 1
                continue
            mode = None
            if ix:
                idx, S = ix[0]
                if not pure(idx):
                    stats['index has a side effect'] += 1
                    continue
                w = int(wk.split(':')[0])
                if S == D.strides.get(t):
                    mode = 'IX'
                elif S == w:
                    nxt = [o for o in D.offs[t] if o > off]
                    if nxt and nxt[0] - off < 2 * w:
                        stats['index: array field overlaps the next named field'] += 1
                        continue
                    mode = 'A'
                else:
                    stats['index stride is neither the field width nor the record stride'] += 1
                    continue
            sn = G.sname(t)
            fld = row['field']
            if mode is None:
                new = ('LDR(%s, %s, %s)' if kind == 'ld' else 'STR(%s, %s, %s,') % (sn, var, fld)
            elif mode == 'A':
                new = ('LDA(%s, %s, %s, %s)' if kind == 'ld' else 'STA(%s, %s, %s, %s,') % (sn, var, fld, idx)
            else:
                new = ('LDR_IX(%s, %s, %s, %s)' if kind == 'ld' else 'STR_IX(%s, %s, %s, %s,') % (sn, var, idx, fld)
            end = e + 1
            stats['REWRITTEN ' + ('indexed field array' if mode == 'A' else 'indexed record array' if mode else 'constant offset')] += 1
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
    ap.add_argument('--strict', nargs='*', default=[], help='files where a site with several constant terms is left alone (folding them can change the object code at -O2; gate-checked per file)')
    a = ap.parse_args()
    D = Data()
    al = aliases()
    files = a.only or sorted({os.path.relpath(os.path.join(d, f), GAME)
                              for d, _, fs in os.walk(GAME) for f in fs if f.endswith('.c')
                              and not os.path.relpath(os.path.join(d, f), GAME).startswith(('tests/', 'runtime/'))})
    stats = Rec()
    istats = Rec()
    tot = 0
    touched = []
    for rel in files:
        if rel not in D.funcs_of_file:
            continue
        n = process(rel, D, al, stats, a.apply, rel in a.strict, istats)
        if n:
            touched.append(rel)
            tot += n
        if a.limit and tot >= a.limit:
            break
    for k, v in stats.most_common():
        print('%7d  %s' % (v, k))
    print('-- indexed addresses (var + off + idx * S):')
    for k, v in istats.most_common():
        print('%7d  %s' % (v, k))
    print('%d sites in %d files%s' % (tot, len(touched), '' if a.apply else ' (dry run)'))
    if a.touched:
        open(a.touched, 'w').write('\n'.join(touched) + '\n')


if __name__ == '__main__':
    main()
