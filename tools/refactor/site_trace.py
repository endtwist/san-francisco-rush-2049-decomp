#!/usr/bin/env python3
"""tools/refactor/site_trace.py -- the per-source-site access trace (recorder v2) and its join with the static scan.

merge(): record_access.sh gives each session a site table (game/runtime/pp_registry.c, $PP_TRACE_SITE_OUT): per
(file, line, column, width/kind/rw) the access count and up to 16 RDRAM addresses with their counts and the heap
allocation each belonged to (allocating port, the port below it, size). merge() folds the sessions into
data/site_trace_raw.tsv.gz (addresses and allocations keyed by value, not by session-local id).

  python3 tools/refactor/site_trace.py [--raw FILE] [--scan FILE] [--out data/site_trace.tsv.gz]

Join. The scan (scan.py) has one row per static access: file, line[:col], function, accessor type, class and, for a
pointer access (class ptr/ptrglob), the constant offset and the variable terms of the address expression
(`obj + 496` -> offset 496, terms %obj). The recorder's file:line:col is the accessor call, the scan's too, so rows
join one to one; where a line holds several accessors the column separates them. A site whose address is base +
constant offset (single variable term, coefficient 1) gets base = address - offset for every recorded address; the
site's base set is those values with counts. Each base is placed in (1) a heap allocation (allocating port + size:
the allocation site), else (2) a known array / record of the state map, else (3) the shadow stack, else unplaced.
Output data/site_trace.tsv.gz: one row per ptr/ptrglob site the trace reached:
  file line col function acc cls offset terms width type rw count nbase over bases  where
`bases` = base:count,...; `where` = the placement of the most-counted base (kind:name).
"""
import argparse, bisect, collections, gzip, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
DATA = os.path.join(HERE, 'data')
CAP = 16


def opener(p, m='rt'):
    return gzip.open(p, m) if p.endswith('.gz') else open(p, m)


def rel(p):
    i = p.rfind('/game/')
    return p[i + 6:] if i >= 0 else p


def merge(files, out):
    rows = {}      # (file,line,col,w,k,rw) -> [func, count, over, {addr: [count, allockey]}]
    for fn in files:
        if not os.path.exists(fn):
            continue
        al = {}
        for l in open(fn):
            f = l.rstrip('\n').split('\t')
            if f[0] == 'A':
                al[f[1]] = (f[4], f[5], f[3], int(f[2], 16))
            elif f[0] == 'S':
                key = (rel(f[1]), int(f[2]), f[3], f[5], f[6], f[7])
                r = rows.setdefault(key, [f[4], 0, 0, {}])
                r[1] += int(f[8]); r[2] += int(f[9])
                for e in f[10].split(',') if len(f) > 10 and f[10] else []:
                    a, c, b = e.split(':')
                    ak = ('%s/%s/%s+%d' % (al[b][0], al[b][1], al[b][2], int(a, 16) - al[b][3])) if b != '0' and b in al else '-'
                    d = r[3].setdefault(a, [0, ak])
                    d[0] += int(c)
                    if d[1] == '-': d[1] = ak
    with opener(out, 'wt') as o:
        o.write('file\tline\ttext\tfunc\twidth\ttype\trw\tcount\tover\taddr:count:alloc(port1/port2/size+rel)\n')
        for k in sorted(rows):
            r = rows[k]
            ad = sorted(r[3].items(), key=lambda x: -x[1][0])
            over = r[2] + max(0, len(ad) - CAP * 2)
            o.write('%s\t%d\t%s\t%s\t%s\t%s\t%s\t%d\t%d\t%s\n' % (k[0], k[1], k[2].replace('\t', ' '), r[0], k[3], k[4], k[5], r[1], over,
                    ','.join('%s:%d:%s' % (a, c, ak) for a, (c, ak) in ad[:CAP * 2])))
    return len(rows)


ACCW = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'u64': 8, 's64': 8, 'f32': 4, 'f64': 8}
NUM = re.compile(r'^-?\d+$')


def load_scan(path):
    """-> {(file, line, col, acc type, rw): [row]} for ld/st rows (file line func rom kind acc cls addr anchor stride terms hint)"""
    d = collections.defaultdict(list)
    for l in open(path):
        f = l.rstrip('\n').split('\t')
        if len(f) < 11 or f[4] not in ('ld', 'st') or f[5] not in ACCW:
            continue
        ln = f[1].split('.')[0].split(':')
        col = int(ln[1]) if len(ln) > 1 else 0
        d[(f[0], int(ln[0]), col, f[5], 'R' if f[4] == 'ld' else 'W')].append(f)
    return d


class Regions:
    """static arrays / records: curated arrays.tsv, state-map struct roots (field_table.tsv), trace_records.tsv"""
    def __init__(self):
        self.r = []   # (lo, hi, stride, name, kind)
        cur = []
        for l in open(os.path.join(DATA, 'arrays.tsv')):
            if l.startswith('#') or l.startswith('base'):
                continue
            f = l.rstrip('\n').split('\t')
            b, st = int(f[0], 16), int(f[1], 16)
            n = int(f[2]) if f[2] else 8    # races run with up to 8 cars: curated arrays with no count
            cur.append([b, b + st * n, st, f[4] or f[3], 'array'])
        cur.sort()
        for i, c in enumerate(cur):           # curated arrays whose count is a guess end where the next one starts
            if i + 1 < len(cur) and cur[i + 1][0] > c[0]:
                c[1] = min(c[1], cur[i + 1][0])
            self.r.append(tuple(c))
        roots = {}
        for l in open(os.path.join(DATA, 'field_table.tsv')):
            if l.startswith('#') or l.startswith('addr'):
                continue
            f = l.rstrip('\n').split('\t')
            if len(f) < 7:
                continue
            root = re.split(r'[.\[]', f[6])[0]
            a = int(f[0], 16)
            lo, hi, st = roots.get(root, (a, a, 0))
            roots[root] = (min(lo, a), max(hi, a + 8), max(st, int(f[1] or 0)))
        for n, (lo, hi, st) in roots.items():
            if st == 0:
                self.r.append((lo, hi, 0, n, 'struct'))
        for l in open(os.path.join(DATA, 'trace_records.tsv')):
            if l.startswith('#') or l.startswith('name'):
                continue
            f = l.rstrip('\n').split('\t')
            b, st, n = int(f[2], 16), int(f[3], 16), int(f[4])
            if st >= 4 and n >= 1:
                self.r.append((b, b + st * n, st, f[0], f[1]))
        self.r.sort()
        self.los = [x[0] for x in self.r]

    def find(self, a):
        """smallest region containing a"""
        i = bisect.bisect_right(self.los, a) - 1
        best = None
        for j in range(i, max(-1, i - 40), -1):
            lo, hi, st, n, k = self.r[j]
            if lo <= a < hi and (best is None or hi - lo < best[1] - best[0]):
                best = self.r[j]
        return best


def place(base, ak, regs, shift=None):
    """-> (kind, record type, offset of base inside its element). ak = alloc key 'p1/p2/size+rel' of the ACCESSED address."""
    if base == 0xFFFFFFFF or (base & 0x1FFFFFFF) >= 0x800000:
        return 'stack', 'stack', 0
    if ak != '-':
        key, rel = ak.rsplit('+', 1)
        p1, p2, size = key.split('/')
        el = int(rel) - shift if shift is not None else 0
        return 'heap', 'heap_%s_%s' % (p1[2:], size), 0
    r = regs.find(base)
    if r:
        lo, hi, st, n, k = r
        if st and (base - lo) % st == 0:
            return k, n, 0
        return k, n, (base - lo) % st if st else base - lo
    return 'none', '', 0


COMMENT = re.compile(r'/\*.*?\*/')
LIT = re.compile(r'^\(?(?:u32|s32|u8|s8|u16|s16|int|unsigned)?\)?\s*(0x[0-9A-Fa-f]+|[0-9]+)[uUlL]*$')


def split_text(txt):
    """address expression text -> (base expression, constant offset, has an index term).
    Top-level + / - terms; a term that is an integer literal (casts and suffixes allowed) goes to the offset,
    a term with * or << is an index, the rest is the base."""
    t = COMMENT.sub('', txt).strip()
    while t.startswith('(') and t.endswith(')'):
        d = 0
        for i, ch in enumerate(t):
            d += ch == '('
            d -= ch == ')'
            if d == 0 and i < len(t) - 1:
                break
        else:
            t = t[1:-1].strip()
            continue
        break
    terms, d, cur, sign = [], 0, '', 1
    for ch in t:
        if ch in '([{':
            d += 1
        elif ch in ')]}':
            d -= 1
        if d == 0 and ch in '+-' and cur.strip() and not cur.rstrip().endswith(('<<', '>>', '*', '/', '&', '|')):
            terms.append((sign, cur.strip()))
            cur, sign = '', 1 if ch == '+' else -1
            continue
        cur += ch
    if cur.strip():
        terms.append((sign, cur.strip()))
    off, base, idx = 0, [], False
    for sg, x in terms:
        m = LIT.match(x)
        if m:
            off += sg * int(m.group(1), 0)
        elif re.search(r'\*|<<', re.sub(r'\([^()]*\)', '', x)) and not re.match(r'^\*?\s*\w+\s*\(', x):
            idx = True
        elif sg < 0:
            idx = True
        else:
            base.append(x)
    return ' + '.join(base), off, idx


def base_var(b):
    """a base expression -> the name that identifies the pointer: a variable, or *[0xADDR] for a pointer loaded from a
    known address (pp_ld_u32(0x80156D44u), LD(g_x)); '' when it is neither"""
    b = b.strip()
    while b.startswith('(') and b.endswith(')') and b.count('(') == b.count(')'):
        b = b[1:-1].strip()
    m = re.match(r'^\(?(?:u32|s32)?\)?\s*pp_ld_[us]32\(\s*0x([0-9A-Fa-f]+)[uU]?\s*\)$', b)
    if m:
        return '*[0x%08X]' % int(m.group(1), 16)
    m = re.match(r'^LD\(\s*([\w.]+)\s*\)$', b)
    if m:
        return '*[%s]' % m.group(1)
    m = re.match(r'^(?:\(u32\)\s*)?([A-Za-z_]\w*)$', b)
    if m:
        return m.group(1)
    return ''


def run(raw, scanf, out):
    regs = Regions()
    n_ptr = n_idx = 0
    with opener(out, 'wt') as o:
        o.write('file\tline\tfunction\ttext\tbase\tvariable\toffset\twidth\ttype\trw\tcount\tnbase\tover\tbases(base:count:kind:record)\twhere\n')
        for l in opener(raw):
            if l.startswith('file\t'):
                continue
            f = l.rstrip('\n').split('\t')
            file, line, txt, fn, w, t, rw, cnt, over = f[0], int(f[1]), f[2], f[3], f[4], f[5], f[6], int(f[7]), int(f[8])
            if file == '-':
                continue
            base, off, idx = split_text(txt)
            if not base:
                continue                      # an absolute address (named / table access): not a pointer site
            var = base_var(base)
            bases = collections.OrderedDict()
            where = collections.Counter()
            for e in f[9].split(',') if f[9] else []:
                a, k, ak = e.split(':')
                a = int(a, 16)
                if a == 0xFFFFFFFF:
                    bases['stack'] = (int(k), 'stack:stack')
                    where[('stack', 'stack')] += int(k)
                    continue
                if idx:                       # base + index: only the accessed address is known
                    kind, typ, el = place(a, ak, regs)
                    key = 'addr:0x%08X' % a
                else:
                    b = (a - off) & 0xFFFFFFFF
                    kind, typ, el = place(b, ak, regs, off)
                    key = '0x%08X' % b
                bases[key] = (int(k), '%s:%s%s' % (kind, typ, '+%d' % el if el else ''))
                where[(kind, typ)] += int(k)
            top = where.most_common(1)
            wh = '%s:%s' % top[0][0] if top else ''
            n_ptr += 1
            n_idx += idx
            o.write('%s\t%d\t%s\t%s\t%s\t%s\t%d%s\t%s\t%s\t%s\t%d\t%d\t%d\t%s\t%s\n' % (
                file, line, fn, txt, base, var, off, '+idx' if idx else '', w, t, rw, cnt, len(bases), over,
                ','.join('%s:%d:%s' % (b, v[0], v[1]) for b, v in list(bases.items())[:CAP]), wh))
    print('site_trace: %d pointer sites reached (%d with an index term: placed by address only) -> %s' % (n_ptr, n_idx, out))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--raw', default=os.path.join(DATA, 'site_trace_raw.tsv.gz'))
    ap.add_argument('--scan')
    ap.add_argument('--out', default=os.path.join(DATA, 'site_trace.tsv.gz'))
    o = ap.parse_args()
    run(o.raw, o.scan, o.out)


if __name__ == '__main__':
    main()
