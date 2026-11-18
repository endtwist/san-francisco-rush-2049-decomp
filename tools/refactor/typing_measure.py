#!/usr/bin/env python3
"""tools/refactor/typing_measure.py -- DRY-RUN measurement of four type-refinement passes for rewrite_records.py.

Nothing in game/ or in the data tables is changed. For each configuration of passes the real classifier of
rewrite_records.py (process(): address parsing, record_table field rows, overlaid / conflict / macro checks) is run over
every raw pointer-field site of game/, with the base-variable type supplied by the refinement instead of
data/pointer_types.tsv; the sites that end up REWRITTEN are counted (sites, not variables) and compared with the
baseline run. A site is one pp_ld_*/pp_st_* call (or alias macro) in the source.

Passes (flags):
  p1  split record types. p1a: by allocation site (allocating port, port below it, size: `heap_X@p2` when one
      allocating port is reached through several callers); p1b: by record kind inside a heap block / region (a block
      holds several records: the base offset of the variable inside the block, `heap_X+b`, one type per sub-record).
      A split type has no rows in record_table.tsv. Two readings are measured: `strict` (the new type must already have
      field rows: none do, so a split never makes a site rewritable) and `inherit` (the split type takes the rows of
      its parent type for the offsets its sites use, conflicts re-evaluated among those offsets; this is only sound
      if the names were derived for that record kind, so it is an UPPER BOUND needing a naming review).
  p2  context-sensitive parameter typing: a parameter (of a function whose body does not reassign it) is typed when
      every static call edge to the function passes a typed pointer and all agree (call graph from the scan IR).
  p3  per-site trace typing: every base value the trace recorded at a site falls in one record (same naming as the
      variable-level types); the site is typed even if its variable is ambiguous elsewhere.
  p4  untyped variables from their defining expressions: every assignment of the variable (copy of a typed pointer,
      load of a typed pointer field, return of a typed function, store to a frame slot) gives one type.

Evidence the passes use that the baseline types did not: the trace is re-read per site (data/site_trace_raw.tsv.gz,
joined to the current source by file, function, address text, width/kind, rw and the order of the lines: the
recorded line numbers are stale), static calls/assignments come from the clang scan of the current tree
(type_propagate.run_scan, or --ir FILE saved by `type_propagate.py --save-ir`).

Output data/typing_measure.tsv (section, key, sites, note) plus a summary on stdout.

  python3 tools/refactor/typing_measure.py [--ir FILE] [--save-ir FILE] [--out FILE]
"""
import argparse, collections, gzip, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
DATA = os.path.join(HERE, 'data')
import rewrite_records as RR
import type_propagate as TP
import site_trace as ST
import gen_records_h as G

NORM = lambda t: re.sub(r'\s+', '', re.sub(r'/\*.*?\*/', '', t))
STACK_T = 'stack'


def tsv(path):
    return RR.read_tsv(path, gz=path.endswith('.gz'))


# --------------------------------------------------------------------------------- the classifier harness
def all_files():
    return sorted({os.path.relpath(os.path.join(d, f), RR.GAME) for d, _, fs in os.walk(RR.GAME) for f in fs
                   if f.endswith('.c') and not os.path.relpath(os.path.join(d, f), RR.GAME).startswith(('tests/', 'runtime/'))})


def run_classifier(D, al):
    """-> {site key (rel, line index, column): (outcome, D.cur, site tuple or None)}; REWRITTEN outcomes are 'REWRITTEN'"""
    res = {}

    def hook(k):
        c = D.cur
        key = (c[0], c[2], c[3])
        k = 'REWRITTEN' if k.startswith('REWRITTEN') else k
        if k == 'REWRITTEN' and key in res and res[key][0] == 'REWRITTEN':
            return
        res[key] = (k, c, D.cur_site)
    RR.Rec.hook = hook
    st, ist = RR.Rec(), RR.Rec()
    for rel in all_files():
        if rel in D.funcs_of_file:
            RR.process(rel, D, al, st, False, False, ist)
    RR.Rec.hook = None
    return res


def addr_shape(a):
    """why parse_addr gave up on an address text"""
    t = re.sub(r'/\*.*?\*/', '', a)
    if re.match(r'^\(?\s*(?:\(u32\)\s*)?0[xX][0-9A-Fa-f]{6,8}[uU]?\b', t.strip()):
        return 'absolute address (static data / global array, not a typed-pointer field)'
    if re.fullmatch(r'\s*(\+\+\w+|\w+\+\+)\s*', t):
        return 'pointer post/pre-increment'
    if '?' in t:
        return 'conditional address'
    if re.search(r'pp_ld_|\bLD[A-Z0-9_]*\(|\bLDR', t):
        return 'base loaded from memory / call result'
    if re.search(r'\b[A-Za-z_]\w*\s*\(', t.replace('(u32)', '')):
        return 'call or macro in the address'
    vs = [v for v in re.findall(r'\b[A-Za-z_]\w*\b', t) if v not in ('u32', 's32', 'u8', 's8', 'u16', 's16', 'int', 'unsigned')]
    if len(set(vs)) >= 2:
        return 'two or more variables (base + index variable, pointer difference)'
    if '-' in t:
        return 'subtraction / negative offset'
    return 'other expression shape'


# --------------------------------------------------------------------------------- trace
class Trace:
    """per-site base placements from site_trace_raw.tsv.gz, in the refined vocabulary"""
    def __init__(self):
        self.regs = ST.Regions()
        self.rows = collections.defaultdict(list)       # key -> [row]
        self.reached = set()                            # (file, func)
        self.p2sets = collections.defaultdict(set)      # (p1, size) -> {p2}
        for l in TP.gzip.open(os.path.join(DATA, 'site_trace_raw.tsv.gz'), 'rt'):
            if l.startswith('file\t'):
                continue
            f = l.rstrip('\n').split('\t')
            if f[0] == '-':
                continue
            file = TP.norm_file(f[0])
            base, off, idx = ST.split_text(f[2])
            if not base:
                continue
            ad = []
            for e in f[9].split(',') if f[9] else []:
                a, c, ak = e.split(':')
                ad.append((int(a, 16), int(c), ak))
                if ak != '-':
                    p1, p2, sz = ak.rsplit('+', 1)[0].split('/')
                    self.p2sets[(p1, sz)].add(p2)
            row = dict(file=file, line=int(f[1]), fn=f[3], text=f[2], base=base, off=off, idx=idx, var=ST.base_var(base),
                       wk='%s:%s' % (f[4], f[5]), rw=f[6], count=int(f[7]), over=int(f[8]), addrs=ad)
            self.reached.add((file, f[3]))
            self.rows[(file, f[3], NORM(f[2]), row['wk'], f[6])].append(row)
        for v in self.rows.values():
            v.sort(key=lambda r: r['line'])

    def place(self, a, ak, off, idx):
        """-> ('stack',) | ('heap', container, p2, base offset in block or None, size) | ('reg', type string)"""
        if a == 0xFFFFFFFF:
            return ('stack',)
        b = a if idx else (a - off) & 0xFFFFFFFF
        if (b & 0x1FFFFFFF) >= 0x800000:
            return ('stack',)
        if ak != '-':
            key, rel = ak.rsplit('+', 1)
            p1, p2, sz = key.split('/')
            return ('heap', 'heap_%s_%s' % (p1[2:], sz), p2, None if idx else int(rel) - off, int(sz), p1)
        kind, typ, el = ST.place(b, '-', self.regs)
        if kind == 'none':
            return ('none',)
        return ('reg', typ + ('+%d' % el if el else ''))

    def tname(self, pl, p1a, p1b):
        if pl[0] in ('stack', 'none'):
            return pl[0]
        if pl[0] == 'reg':
            return pl[1]
        _, cont, p2, b, size, p1 = pl
        t = cont
        if p1a and len(self.p2sets[(p1, str(size))]) > 1:
            t += '@' + p2[2:]
        if p1b:
            t += '+*' if b is None or not 0 <= b < size else ('+%d' % b if b else '')
        return t

    def votes(self, row, p1a, p1b):
        v = collections.Counter()
        for a, c, ak in row['addrs']:
            v[self.tname(self.place(a, ak, row['off'], row['idx']), p1a, p1b)] += c
        return v


def container(t):
    return TP.container(t)


def top_unique(v, need_all=True):
    """votes {type: n} -> the single type all (placed) bases agree on, or None; ('stack', ...) kept for the caller"""
    real = {t: c for t, c in v.items() if t not in ('none',)}
    if not real:
        return None
    ts = [t for t in real]
    return ts[0] if len(ts) == 1 else None


# --------------------------------------------------------------------------------- static evidence (call graph, definitions)
class Static:
    def __init__(self, rows, ir, edges, regs):
        self.params = {}
        by_rom, by_name = collections.defaultdict(list), collections.defaultdict(list)
        for r in rows:
            if r[4] == 'sig':
                fid = (r[0], r[2])
                self.params[fid] = [p for p in r[10].split(',') if p]
                if r[3]:
                    by_rom[r[3].lower()].append(fid)
                by_name[r[2]].append(fid)
        self.by_rom = {k: sorted(set(v)) for k, v in by_rom.items()}
        self.by_name = by_name
        self.edges = edges
        self.calls = collections.defaultdict(list)      # param node -> [(src desc, c, caller fid)]
        self.nargs = collections.Counter()
        self.nabs = 0
        for r in rows:
            if r[4] == 'arg' and r[6] == 'abs' and re.match(r'^0x[0-9A-Fa-f]+$', r[7]):
                kind, typ, el = ST.place(int(r[7], 16), '-', regs)
                if kind in ('none', 'stack') or not typ:
                    continue
                for cid in self.callee_ids(r[11], r[0]):
                    pl = self.params.get(cid, [])
                    if int(r[5]) < len(pl):
                        self.calls[('v', cid[0], cid[1], pl[int(r[5])])].append(('abs', typ + ('+%d' % el if el else '')))
                        self.nabs += 1
            if r[4] == 'arg' and r[6] in ('ptr', 'ptrglob'):
                off = int(r[7]) if re.match(r'^-?\d+$', r[7]) else 0
                bd = TP.base_desc((off, TP.parse_lin(r[10])[1]))
                for cid in self.callee_ids(r[11], r[0]):
                    pl = self.params.get(cid, [])
                    if int(r[5]) < len(pl):
                        self.calls[('v', cid[0], cid[1], pl[int(r[5])])].append((bd[0], bd[1], (r[0], r[2])) if bd else None)
        self.defs = collections.defaultdict(list)       # node -> [('c', src desc, c, fid) | ('call', key, fid) | None]
        self.rets = collections.defaultdict(list)       # fid -> [same]
        for r in ir:
            kind, file, fn = r[0], r[1], r[2]
            kind_ = kind
            fid = (file, fn)
            if kind == 'A':
                dst, v = ('v', file, fn, r[3]), r[4]
            elif kind == 'R':
                dst, v = ('r', file, fn), r[3]
            else:
                dst, v = ('s', file, fn, int(r[3])), r[4]
            if v.startswith('C:'):
                it = ('call', v[2:], fid)
            else:
                lin = TP.parse_lin(v[2:])
                bd = TP.base_desc(lin)
                if not lin[1] and v.startswith('L:') and v[2:] and not v[2:].startswith('?'):
                    if lin[0] == 0:
                        continue                    # p = 0 (NULL) carries no type
                    if 0x80000000 <= lin[0] < 0x80800000:
                        kind, typ, el = ST.place(lin[0], '-', regs)
                        (self.rets[fid] if kind_ == 'R' else self.defs[dst]).append(
                            ('abs', typ + ('+%d' % el if el else '')) if kind not in ('none', 'stack') and typ else None)
                        continue
                if bd is None:
                    it = None
                else:
                    selfref = (bd[0][0] == 'v' and dst == ('v', file, fn, bd[0][1])) or \
                              (bd[0][0] == 's' and dst == ('s', file, fn, bd[0][1]))
                    if selfref:
                        continue
                    it = ('c', bd[0], bd[1], fid)
            (self.rets[fid] if kind == 'R' else self.defs[dst]).append(it)

    def callee_ids(self, key, caller_file):
        if key.startswith('rom:'):
            return self.by_rom.get(key[4:].lower(), [])
        c = self.by_name.get(key[2:], [])
        same = [x for x in c if x[0] == caller_file]
        return same or (c if len(set(c)) == 1 else [])

    def callee_of(self, key, fid):
        return self.callee_ids(key, fid[0])

    # ---- evaluation under a type map V
    def desc_type(self, d, fid, V):
        if d[0] in ('v',):
            return V.get(('v', fid[0], fid[1], d[1]))
        if d[0] == 's':
            return V.get(('s', fid[0], fid[1], d[1]))
        if d[0] == 'g':
            return V.get(('g', d[1]))
        if d[0] == 'f':
            u = self.desc_type(d[1], fid, V)
            return self.edges.get((u, d[2])) if u else None
        return None

    def item_type(self, it, V):
        if it is None:
            return None
        if it[0] == 'abs':
            return it[1]
        if it[0] == 'c':
            t = self.desc_type(it[1], it[3], V)
            if not t or container(t) == STACK_T:
                return None
            return TP.shift(t, it[2])
        if it[0] == 'call':
            ids = self.callee_of(it[1], it[2])
            ts = set()
            for cid in ids:
                r = V.get(('r', cid[0], cid[1]))
                if r is None:
                    return None
                ts.add(r)
            return ts.pop() if len(ts) == 1 else None
        return None

    def call_type(self, e, V):
        if e is None:
            return None
        if e[0] == 'abs':
            return e[1]
        t = self.desc_type(e[0], e[2], V)
        if not t or container(t) == STACK_T:
            return None
        return TP.shift(t, e[1])


# --------------------------------------------------------------------------------- the refinement model
class Model:
    def __init__(self, base, S, T, sites):
        self.base, self.S, self.T = base, S, T
        # baseline variable types
        self.pt = base.ptypes
        self.V0 = {}
        self.kind = {}       # (file, fn, var) -> ('ok', type) | ('stack',) | ('mixed',) | ('alt',) | ('multi',)
        for k, r in self.pt.items():
            if r['source'] == 'mixed':
                self.kind[k] = ('mixed',)
            elif r['record_type'] == 'stack':
                self.kind[k] = ('stack',)
            elif r['record_type'] == '-':
                self.kind[k] = ('mixed',)
            elif r['alt_types']:
                self.kind[k] = ('alt', r['record_type'])
            elif r['distinct_types'] != '1':
                self.kind[k] = ('multi', r['record_type'])
            else:
                self.kind[k] = ('ok', r['record_type'])
                self.V0[('v',) + k] = r['record_type']
        # trace -> site rows joined to static sites; var-level refined votes
        self.keysites = collections.defaultdict(list)
        for key, (out, cur, site) in sites.items():
            self.keysites[(cur[0], cur[1], NORM(cur[6]), cur[5], 'R' if cur[4] == 'ld' else 'W')].append(key)
        for v in self.keysites.values():
            v.sort(key=lambda k: (k[1], k[2]))
        self.joinkind = {}
        self.joined = {}     # site key -> list of trace rows (ordinal match when counts agree, else all rows)
        self.join_exact = collections.Counter()
        for tk, ks in self.keysites.items():
            rows = T.rows.get(tk)
            if not rows:
                continue
            if len(rows) == len(ks):
                for k, r in zip(ks, rows):
                    self.joined[k] = [r]
                    self.joinkind[k] = 'ordinal'
                self.join_exact['ordinal'] += len(ks)
            else:
                for k in ks:
                    self.joined[k] = rows
                    self.joinkind[k] = 'by key'
                self.join_exact['by key (counts differ)'] += len(ks)
        self.vvotes = {}
        self._engine = {}

    def varvotes(self, p1a, p1b):
        """(file, fn, var) -> Counter of placement types from every trace row of that variable"""
        k = (p1a, p1b)
        if k not in self.vvotes:
            d = collections.defaultdict(collections.Counter)
            for rows in self.T.rows.values():
                for r in rows:
                    if r['var']:
                        d[(r['file'], r['fn'], r['var'])].update(self.T.votes(r, p1a, p1b))
            self.vvotes[k] = d
        return self.vvotes[k]

    # ---- P2/P4 fixpoint
    def engine(self, p2, p4):
        key = (p2, p4)
        if key in self._engine:
            return self._engine[key]
        S = self.S
        V = dict(self.V0)
        # global pointer slots typed by the trace (as type_propagate does: top container, share >= 0.5)
        for (file, fn, var), v in self.varvotes(False, False).items():
            m = TP.GLOB.match(var)
            if m:
                real = {t: c for t, c in v.items() if t not in ('none', STACK_T)}
                if real:
                    typ, conf, nt = TP.top_type(real)
                    if conf >= 0.5:
                        V[('g', int(m.group(1), 16))] = typ
        cand = set()
        for (file, fn, var), kd in self.kind.items():
            if kd[0] in ('mixed', 'alt'):
                cand.add(('v', file, fn, var))
        for (file, fn, var) in self.varsites:
            if (file, fn, var) not in self.kind:
                cand.add(('v', file, fn, var))
        nodes = set(cand)
        if p4:
            nodes |= {n for n in S.defs if n[0] in ('s',)} | {('r', f[0], f[1]) for f in S.rets}
        why = {}
        for it in range(30):
            new = {}
            for n in sorted(nodes, key=repr):
                if n in V:
                    continue
                items = []
                if n[0] == 'v':
                    isparam = n[3] in S.params.get((n[1], n[2]), [])
                    defs = S.defs.get(n, [])
                    if p2 and isparam and (p4 or not defs):
                        items += [('call', e) for e in S.calls.get(n, [])]
                    if p4:
                        items += [('def', d) for d in defs]
                elif n[0] == 's':
                    items = [('def', d) for d in S.defs.get(n, [])]
                elif n[0] == 'r':
                    items = [('def', d) for d in S.rets.get((n[1], n[2]), [])]
                if not items:
                    continue
                ts = []
                for kind, x in items:
                    ts.append(S.call_type(x, V) if kind == 'call' else S.item_type(x, V))
                if all(ts) and len(set(ts)) == 1:
                    t = ts[0]
                    kd = self.kind.get(n[1:]) if n[0] == 'v' else None
                    if kd and kd[0] in ('alt', 'multi') and container(kd[1]) != container(t):
                        continue
                    new[n] = t
            if not new:
                break
            V.update(new)
        # per candidate node: why unresolved, for the residue breakdown
        res = {n: V[n] for n in nodes if n in V and n not in self.V0}
        self._engine[key] = (res, V)
        return self._engine[key]

    @staticmethod
    def site_type(v):
        """votes {type name: n} of one site -> ('ok', type) | ('poly',) | ('stack',) | ('none',)
        every base in one container (allocation site family / array / struct); one name -> that name; several names of
        one container (different sub-record offsets or allocation callers) -> a heap block's parent type, or X+* for an
        array / struct (the pointer walks sub-records, as pointer_types.py names it)"""
        v = {t: c for t, c in v.items() if t != 'none'}
        if not v:
            return ('none',)
        if STACK_T in v:
            return ('stack',)
        par = lambda t: re.sub(r'\+(\d+|\*)$', '', re.sub(r'@\w+', '', t))
        conts = {par(t) for t in v}
        if len(conts) > 1:
            return ('poly',)
        if len(v) == 1:
            return ('ok', next(iter(v)))
        c = conts.pop()
        return ('ok', c if c.startswith('heap_') else c + '+*')

    # ---- the refined type of a site
    def refine(self, site, cfg):
        """-> (type, provenance) | (None, reason)"""
        rel, fn, var, i, col = site[:5]
        p1a, p1b, p2, p3, p4 = cfg
        kd = self.kind.get((rel, fn, var))
        t = prov = None
        if kd and kd[0] == 'ok':
            t, prov = kd[1], 'baseline'
        else:
            if p3:                       # the site's own trace is direct evidence: it goes before the static passes
                rows = self.joined.get((rel, i, col))
                if rows:
                    v = collections.Counter()
                    for r in rows:
                        v.update(self.T.votes(r, p1a, p1b))
                    st = self.site_type(v)
                    if st and st[0] == 'ok':
                        t, prov = st[1], 'p3'
            if t is None and (p2 or p4):
                res, V = self.engine(p2, p4)
                x = res.get(('v', rel, fn, var))
                if x:
                    t, prov = x, 'p2' if (p2 and not p4) else 'p4' if (p4 and not p2) else 'p2+p4'
        if t is None:
            return None, ('variable has no record type' if kd is None else 'type ambiguous (alt_types / mixed / stack)')
        if (p1a or p1b) and prov != 'p3' and re.fullmatch(r'heap_[0-9A-F]+_\d+', t):
            v = self.varvotes(p1a, p1b).get((rel, fn, var))
            if v:
                sub = {x: c for x, c in v.items() if container(x).split('@')[0] == t}
                if sub:
                    tot = sum(sub.values())
                    top = max(sub.items(), key=lambda x: (x[1], x[0]))
                    cont = collections.Counter()
                    for x, c in sub.items():
                        cont[x.split('+')[0]] += c
                    # one record kind: one container (allocation site) and one base offset carrying all the bases
                    if len(sub) == 1 and top[1] == tot and top[0] != t:
                        t = top[0]
                        prov += '+p1'
        return t, prov


# --------------------------------------------------------------------------------- Data used by the classifier
class MData(RR.Data):
    def __init__(self, base, M, cfg, inherit, layouts):
        self.__dict__.update(base.__dict__)
        self.M, self.cfg, self.inherit, self.layouts = M, cfg, inherit, layouts
        self.prov = {}
        self.types = {}
        self.assigned = collections.defaultdict(set)      # type -> {(off, wk)} (phase A)

    def resolve(self, site):
        t, p = self.M.refine(site, self.cfg)
        if t is None:
            return None, p
        self.prov[(site[0], site[3], site[4])] = p
        self.types[(site[0], site[3], site[4])] = t
        self.assigned[t].add((site[7], site[6]))
        return t, None

    def _parent(self, t):
        b1 = re.sub(r'\+\d+$', '', t)
        b2 = re.sub(r'@\w+$', '', b1)
        for p in (b1, b2, b2 + '+*'):
            if p != t and p in self.type_status:
                return p
        return None

    @staticmethod
    def is_split(t):
        return re.fullmatch(r'heap_[0-9A-F]+_\d+(@\w+)?(\+\d+)?', t) is not None and ('@' in t or '+' in t)

    def has_rows(self, t):
        if t in self.type_status:
            return True
        return bool(self.inherit and self.is_split(t) and self._parent(t))

    def layout_has(self, rel, off, wk, t, site):
        if self.prov.get((site[0], site[3], site[4]), 'baseline') != 'baseline':
            return True
        return super().layout_has(rel, off, wk, t, site)

    def row(self, t, off, wk):
        if t in self.type_status:
            return self.table.get((t, off, wk))
        p = self._parent(t)
        if not self.inherit or not p or not self.is_split(t):
            return None
        r = self.table.get((p, off, wk))
        if r is None:
            return None
        r = dict(r)
        if r['status'] == 'overlaid' or r['status'] == 'conflict':
            # re-evaluate among the offsets this child's sites use
            used = self.layouts.get(t, set())
            named = []
            for (o, w) in used:
                x = self.table.get((p, o, w))
                if x and x['status'] in ('ok', 'conflict', 'overlaid'):
                    named.append((int(x['offset']), int(w.split(':')[0]), x['field']))
            names = collections.Counter(n for _, _, n in named)
            bad = names[r['field']] > 1
            ow = int(wk.split(':')[0])
            for (o, w_, n) in named:
                if (o, w_, n) != (off, ow, r['field']) and o < off + ow and off < o + w_:
                    bad = True
            r['status'] = 'conflict' if bad else 'ok'
        return r


# --------------------------------------------------------------------------------- driver
def evaluate(base, al, M, cfg, inherit):
    """two phases: A assigns types (collects each split type's offsets), B classifies with them"""
    D = MData(base, M, cfg, inherit, {})
    run_classifier(D, al)
    layouts = {t: set(v) for t, v in D.assigned.items()}
    D = MData(base, M, cfg, inherit, layouts)
    res = run_classifier(D, al)
    return res, D


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--ir')
    ap.add_argument('--save-ir')
    ap.add_argument('--out', default=os.path.join(DATA, 'typing_measure.tsv'))
    a = ap.parse_args()
    base = RR.Data()
    al = RR.aliases()
    rows, ir = None, None
    if a.ir:
        rows, ir = TP.load_ir(a.ir)
    else:
        rows, ir = TP.run_scan(max(1, (os.cpu_count() or 4) - 2))
        if a.save_ir:
            TP.save_ir(a.save_ir, rows, ir)
    edges = {}
    for r in tsv(os.path.join(DATA, 'record_layouts.tsv')):
        if r['width_kind'] == '4:ptr' and r['points_to'] and not r['points_to'].startswith('?'):
            edges[(r['record_type'], int(r['offset']))] = r['points_to'].split(';')[0].split(':')[0]
    T = Trace()
    S = Static(rows, ir, edges, T.regs)
    # the classifier's own sites, baseline
    base_res = run_classifier(base, al)
    M = Model(base, S, T, base_res)
    M.varsites = {(st[0], st[1], st[2]) for (o, c, st) in base_res.values() if st is not None}
    out = []

    def emit(sec, key, n, note=''):
        out.append((sec, key, n, note))
    total = len(base_res)
    base_ok = {k for k, v in base_res.items() if v[0] == 'REWRITTEN'}
    emit('total', 'raw pointer-field sites seen by the classifier', total, 'pp_ld_*/pp_st_* and alias macros, game/ excluding tests/ runtime/')
    emit('total', 'already rewritable at baseline (not counted as gains)', len(base_ok), 'rewrite_records.py dry run: constant-offset sites in a file not yet rewritten')
    skip0 = {k: v for k, v in base_res.items() if v[0] != 'REWRITTEN'}
    for r, n in collections.Counter(v[0] for v in skip0.values()).most_common():
        emit('baseline_skip_reason', r, n)
    emit('baseline_skip_reason', 'TOTAL skipped', len(skip0))
    # shapes of the complex-address residue
    for r, n in collections.Counter(addr_shape(v[1][6]) for v in skip0.values() if v[0] == 'complex address').most_common():
        emit('complex_address_shape', r, n)
    # ---- trace coverage
    sites_t = [(k, v) for k, v in base_res.items() if v[2] is not None]
    nj = sum(1 for k, v in sites_t if k in M.joined)
    reached = sum(1 for k, v in sites_t if (v[1][0], v[1][1]) in T.reached)
    emit('trace', 'sites that reach the type resolver (address parses, variable base)', len(sites_t))
    emit('trace', '  with a trace row (executed)', nj)
    emit('trace', '  no trace row, function executed by some session', reached - nj, 'branch not taken, or the recorded row did not join (text changed)')
    emit('trace', '  function never executed in any session', len(sites_t) - reached)
    for kk, n in M.join_exact.items():
        emit('trace', '  join: ' + kk, n)
    unj = sum(len(v) for tk, v in T.rows.items() if tk not in M.keysites)
    emit('trace', 'trace rows (game/ ptr sites) with no static site by the join key', unj, 'out of %d rows' % sum(len(v) for v in T.rows.values()))
    emit('trace', 'trace rows covering <50% of their accesses (over > count/2): per-site base set is a sample', sum(1 for v in T.rows.values() for r in v if r['over'] * 2 > r['count']))

    allj = sum(1 for k in base_res if k in M.joined)
    emit('trace', 'ALL classifier sites (incl. complex / constant addresses): with a trace row', allj, 'of %d' % total)
    emit('trace', 'ALL classifier sites: no trace row (never executed, or not joined)', total - allj)
    # validation of the per-site join: baseline-typed sites whose own trace agrees with the variable's type
    agree = dis = 0
    for k, (o, c, site) in base_res.items():
        if site is None or k not in M.joined:
            continue
        kd = M.kind.get((site[0], site[1], site[2]))
        if not kd or kd[0] != 'ok':
            continue
        v = collections.Counter()
        for r in M.joined[k]:
            v.update(T.votes(r, 0, 0))
        st = M.site_type(v)
        if st[0] != 'ok':
            continue
        if container(st[1]) == container(kd[1]):
            agree += 1
        else:
            dis += 1
    emit('validation', 'baseline-typed sites whose own trace names the same container', agree, 'disagree: %d (join / placement errors or polymorphic variables)' % dis)
    nest = collections.Counter()
    for k, (o, c, site) in base_res.items():
        if o == 'complex address' and addr_shape(c[6]) == 'base loaded from memory / call result':
            st = M.site_type(sum((T.votes(r, 0, 0) for r in M.joined.get(k, [])), collections.Counter())) if k in M.joined else None
            nest['trace gives one container' if st and st[0] == 'ok' else 'no usable trace' if not st or st[0] == 'none' else 'polymorphic / stack'] += 1
    for kk, n in nest.most_common():
        emit('nested_base', 'address base is a loaded pointer (not a variable): ' + kk, n, 'rewrite_records has no form for LDR(T, LDR(U, ..), f); typing is available only through the trace')
    # ---- extra baselines: how much of the skipped set is the layout-data staleness, and what P1 sees on the overlaid types
    class NoLayout(RR.Data):
        pass
    Dn = RR.Data.__new__(NoLayout)
    Dn.__dict__.update(base.__dict__)
    Dn.layout_has = lambda rel, off, wk, t, site: True
    rn = run_classifier(Dn, al)
    gn = {k for k, v in rn.items() if v[0] == 'REWRITTEN'} - base_ok
    emit('staleness', 'baseline with the layout-site check bypassed (layouts regenerated from the current tree): newly rewritable', len(gn),
         'record_layouts_sites.tsv.gz lacks (file, offset, width) for typed variables: data is older than game/; not a typing gap')
    ov = [k for k, v in skip0.items() if v[0] == 'overlaid type']
    cat = collections.Counter()
    for k in ov:
        site = skip0[k][2]
        v = M.varvotes(1, 1).get((site[0], site[1], site[2]))
        if not v:
            cat['no trace votes for the variable'] += 1
            continue
        sub = {x: c for x, c in v.items() if x.startswith('heap_800CA3B4_200576') or x.startswith('ghost')}
        if not sub:
            cat['variable trace is in other records'] += 1
        elif len(sub) == 1:
            cat['single sub-record offset (splittable)'] += 1
        else:
            cat['bases at %s sub-record offsets (walks sub-records or several kinds)' % ('2-3' if len(sub) <= 3 else '4+')] += 1
    for kk, n in cat.most_common():
        emit('p1_overlaid', kk, n, 'of %d sites skipped as overlaid type' % len(ov))
    emit('p1_overlaid', 'overlaid types: distinct allocation sites (p1,p2,size) behind heap_800CA3B4_200576', len(T.p2sets[('0x800CA3B4', '200576')]), 'one allocation site: p1a cannot split it')
    emit('p1_alloc_split', 'heap types (p1,size) reached through more than one allocating caller (p2)', sum(1 for v in T.p2sets.values() if len(v) > 1), 'of %d heap types' % len(T.p2sets))
    # engine diagnostics
    for nm, (p2, p4) in (('p2', (1, 0)), ('p4', (0, 1)), ('p2+p4', (1, 1))):
        res, V = M.engine(p2, p4)
        emit('engine', nm + ': variables newly typed', sum(1 for n in res if n[0] == 'v'), 'frame slots/returns typed: %d' % sum(1 for n in res if n[0] != 'v'))
    emit('engine', 'static call edges with a pointer/abs argument bound to a parameter', sum(len(v) for v in S.calls.values()), 'constant-address args typed by region: %d' % S.nabs)

    # ---- passes
    CFG = collections.OrderedDict([
        ('p1a alloc-site (p1,p2,size) alone', ((1, 0, 0, 0, 0), None)),
        ('p1b record kind (base offset in block) alone', ((0, 1, 0, 0, 0), None)),
        ('p1 = p1a+p1b alone', ((1, 1, 0, 0, 0), None)),
        ('p2 callers agree alone', ((0, 0, 1, 0, 0), None)),
        ('p3 per-site trace alone', ((0, 0, 0, 1, 0), None)),
        ('p4 defining expressions alone', ((0, 0, 0, 0, 1), None)),
        ('cum p1+p2', ((1, 1, 1, 0, 0), None)),
        ('cum p1+p2+p3', ((1, 1, 1, 1, 0), None)),
        ('cum p1+p2+p3+p4', ((1, 1, 1, 1, 1), None)),
    ])
    final = None
    for name, (cfg, _) in CFG.items():
        cfg_s = (0, 0) + tuple(cfg[2:])        # strict: a split type has no rows, falling back to the parent type is the baseline
        r_strict, Ds = evaluate(base, al, M, cfg_s, False)
        r_inh, Di = evaluate(base, al, M, cfg, True)
        gs = {k for k, v in r_strict.items() if v[0] == 'REWRITTEN'} - base_ok
        gi = {k for k, v in r_inh.items() if v[0] == 'REWRITTEN'} - base_ok
        sec = 'pass_alone' if 'alone' in name else 'pass_cumulative'
        emit(sec, name + ' | newly rewritable, existing field rows only', len(gs))
        emit(sec, name + ' | newly rewritable, split types inherit parent field names (upper bound)', len(gi))
        # typed-but-blocked: sites the pass typed (provenance != baseline) that the classifier still rejects
        typed = [k for k in skip0 if (k[0], k[1], k[2]) in Di.prov and Di.prov[(k[0], k[1], k[2])] != 'baseline']
        blocked = collections.Counter(r_inh[k][0] for k in typed if k not in gi)
        emit(sec, name + ' | typed by the pass, then blocked in the field table (inherit reading)', sum(blocked.values()),
             '; '.join('%s %d' % x for x in blocked.most_common(5)))
        byb = collections.Counter(skip0[k][0] for k in gi)
        emit(sec, name + ' | (inherit) gains by baseline reason', len(gi), '; '.join('%s %d' % x for x in byb.most_common()))
        if name.startswith('cum p1+p2+p3+p4'):
            tt = collections.Counter()
            for k in typed:
                if k not in gi and r_inh[k][0] in ('type has no field rows', 'no field row (offset, width)', 'field unnamed'):
                    tt[Di_type(Di, k)] += 1
            emit(sec, name + ' | typed-but-blocked: top types', sum(tt.values()), '; '.join('%s %d' % x for x in tt.most_common(12)))
            jk = collections.Counter(M.joinkind.get(k, '-') for k in gi if Di.prov.get((k[0], k[1], k[2])) == 'p3')
            emit(sec, name + ' | p3 gains by trace join', sum(jk.values()), '; '.join('%s %d' % x for x in jk.most_common()))
        byp = collections.Counter(Di.prov.get((k[0], k[1], k[2]), '?') for k in gi)
        emit(sec, name + ' | (inherit) gains by provenance', len(gi), '; '.join('%s %d' % x for x in byp.most_common()))
        if name.startswith('cum p1+p2+p3+p4'):
            final = (r_strict, r_inh, Ds, Di, gs, gi)
    # ---- residue after all four passes (inherit reading), by reason
    r_strict, r_inh, Ds, Di, gs, gi = final
    res = collections.Counter()
    for k, (o, c, site) in r_inh.items():
        if o == 'REWRITTEN':
            continue
        res[residue_reason(o, k, site, M, S, T, Di)] += 1
    emit('residue', 'TOTAL still not rewritable (inherit reading)', sum(res.values()))
    for r, n in res.most_common():
        emit('residue', r, n)
    res2 = collections.Counter()
    for k, (o, c, site) in r_strict.items():
        if o != 'REWRITTEN':
            res2[residue_reason(o, k, site, M, S, T, Ds)] += 1
    emit('residue_strict', 'TOTAL still not rewritable (existing field rows only)', sum(res2.values()))
    for r, n in res2.most_common():
        emit('residue_strict', r, n)
    placeholder_measure(base, al, M, base_ok, skip0, emit)
    with open(a.out, 'w') as f:
        f.write('# GENERATED by tools/refactor/typing_measure.py: dry-run measurement of four type-refinement passes (no game/ change).\n')
        f.write('# sites = raw pointer-field sites (one pp_ld/pp_st call), counted by the real rewrite_records.py classifier. See the tool docstring.\n')
        f.write('section\tkey\tsites\tnote\n')
        for sec, key, n, note in out:
            f.write('%s\t%s\t%d\t%s\n' % (sec, key, n, note))
    for sec, key, n, note in out:
        print('%-18s %7d  %s  %s' % (sec, n, key, note[:150]))


class PData(MData):
    """placeholder reading: a type with no field rows, or a missing (offset, width) row, gets an invented field name"""
    def has_rows(self, t):
        return True

    def row(self, t, off, wk):
        r = MData.row(self, t, off, wk) if MData.has_rows(self, t) else None
        if r is None:
            return {'field': 'ph_%x' % off, 'status': 'ok', 'offset': str(off), 'placeholder': 1}
        return r


def placeholder_measure(base, al, M, base_ok, skip0, emit):
    for label, cfg in (('P3 only', (0, 0, 0, 1, 0)), ('P1+P2+P3+P4', (1, 1, 1, 1, 1))):
        D = PData(base, M, cfg, True, {})
        run_classifier(D, al)
        D = PData(base, M, cfg, True, {t: set(v) for t, v in D.assigned.items()})
        res = run_classifier(D, al)
        gain = {k for k, v in res.items() if v[0] == 'REWRITTEN'} - base_ok
        fields, bytype = set(), collections.Counter()
        real = MData(base, M, cfg, True, {})
        nph = 0
        for k in gain:
            site = res[k][2]
            t = D.types.get((k[0], k[1], k[2]))
            if D.row.__func__(D, t, site[7], site[6]).get('placeholder'):
                nph += 1
                fields.add((t, site[7], site[6]))
                bytype[t] += 1
        emit('placeholder', label + ' | sites rewritable with placeholder names (gain over baseline)', len(gain),
             'of which depend on a placeholder: %d; the rest are the existing-rows gains' % nph)
        emit('placeholder', label + ' | distinct (type, offset, width) fields needing names', len(fields), '')
        emit('placeholder', label + ' | top 10 types by sites unlocked', sum(bytype.values()),
             '; '.join('%s %d (%d fields)' % (t, n, sum(1 for f in fields if f[0] == t)) for t, n in bytype.most_common(10)))


def Di_type(D, k):
    return D.types.get((k[0], k[1], k[2]), '?')


def residue_reason(o, k, site, M, S, T, D):
    """the reason a site stays unresolved after all passes, in terms of the evidence"""
    if o in ('complex address', 'constant / macro address', 'multi-line call', 'more than one index term'):
        return o
    if o in ('variable has no record type', 'type ambiguous (alt_types / mixed / stack)'):
        rel, fn, var, i, col = site[:5]
        kd = M.kind.get((rel, fn, var))
        rows = M.joined.get((rel, i, col))
        if kd and kd[0] == 'stack':
            return 'frame-local record (shadow stack), no heap/array type'
        if rows:
            v = collections.Counter()
            for r in rows:
                v.update(T.votes(r, 1, 1))
            st = M.site_type(v)
            if st[0] == 'stack':
                return 'site base on the shadow stack (frame-local)'
            if st[0] == 'poly':
                return 'polymorphic: the site\'s own bases span several record types'
            if st[0] == 'none':
                return 'trace placed no record (bases outside every known region)'
            return 'trace typed the site, no pass could use it (' + (kd[0] if kd else 'untyped variable') + ')'
        node = ('v', rel, fn, var)
        executed = (rel, fn) in T.reached
        params = S.params.get((rel, fn), [])
        pre = 'no runtime data (function never executed)' if not executed else 'no runtime data (site not executed)'
        if kd and kd[0] in ('mixed', 'alt', 'multi'):
            return pre + ', variable ambiguous: callers/assignments disagree'
        if var in params:
            cs = S.calls.get(node, [])
            if not cs:
                return pre + ', parameter with no static caller (callback / table entry / unseen call)'
            return pre + ', parameter: some caller passes an untyped pointer'
        ds = S.defs.get(node, [])
        if not ds:
            return pre + ', no pointer definition seen (never assigned / initialised from NULL)'
        V = M.engine(1, 1)[1]
        for d in ds:
            if S.item_type(d, V) is None:
                if d is None:
                    return pre + ', local: assigned from an expression the scan cannot reduce (arithmetic, table index, non-pointer value)'
                if d[0] == 'call':
                    return pre + ', local: assigned from a call to a function with no typed return'
                if d[0] == 'c' and d[1][0] == 'f':
                    return pre + ', local: assigned from a pointer-field load with no known field type'
                if d[0] == 'c' and d[1][0] in ('s', 'g'):
                    return pre + ', local: assigned from a frame/global slot with no typed store'
                return pre + ', local: assigned from an untyped variable/parameter'
        return pre + ', local: its assignments give different types'
    return 'typed, blocked: ' + o


if __name__ == '__main__':
    main()
