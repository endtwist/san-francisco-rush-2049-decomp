#!/usr/bin/env python3
"""tools/refactor/type_propagate.py -- static type propagation over the pointer accesses (phase 2, recorder v2 follow-up).

pointer_types.py types a pointer variable from the 22 recorded sessions (container the recorded bases fall in).
This tool extends those types to the code the sessions did not reach, and to bases that are not a plain variable, by
propagating them through the program, to a fixpoint:

  copies      v2 = v1 + c            v2 gets v1's type shifted by c (and v1 gets v2's, shifted back)
  calls       typed call wrappers / pp_call_* / direct calls: a typed argument types the callee's parameter at that
              position, a typed parameter types the caller's argument variable; a function that returns a typed
              pointer types every variable assigned from the call (callee found by ROM address or by name)
  stack slots a pointer stored to a frame slot (`pp_st_u32(sp + K, p)`) types the loads `*[sp + K]` of that function
  nested      if p is type T and T's field at offset k is a pointer to U, then `pp_ld_u32(p + k)` is U. The edge
  loads       (T, k) -> U is learned only from trace-typed evidence (a variable assigned from the load that the trace
              typed U, a nested site the trace typed U), never from a propagated type, so propagation cannot feed itself
  hints       the port generator's `/*Struct.field*/` comments (lowest priority, source `hint`)

Conflicts: the trace wins (the alternatives are kept in alt_types); without a trace type, a propagated type needs a
share of at least 0.7 of the evidence, else the variable is `mixed` (no type, both counts kept).

Input:  the static parse (scan.py machinery: access rows, call arguments, signatures) plus assignments, returns and
        stack-slot stores extracted from the same AST; data/site_trace.tsv.gz; data/pointer_types.tsv's trace votes
        are recomputed here by pointer_types.trace_proposals().
Output: data/pointer_types.tsv  (function, file, variable, record_type, confidence, trace_accesses, distinct_types,
                                 static_sites, source = trace|propagated|hint|mixed, alt_types)
        data/record_layouts.tsv (scalar fields per record type, and pointer-field edges: width_kind `4:ptr`, points_to)
        a summary on stdout. Deterministic: two runs give identical files.

  python3 tools/refactor/type_propagate.py [--ir FILE] [--save-ir FILE] [--out-dir DIR]
"""
import argparse, collections, glob, gzip, multiprocessing as mp, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
DATA = os.path.join(HERE, 'data')
import rtree
import scan

K = scan.K
ACCW = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'u64': 8, 's64': 8, 'f32': 4, 'f64': 8}
MIN_CONF = 0.5          # trace type of a variable
PROP_SHARE = 0.7        # propagated type: share of the evidence
ROUNDS = 40


# ------------------------------------------------------------------ IR extraction (runs inside the scan workers)
IR = []


class IRFunc(scan.Func):
    """scan.Func that also records, while the translation unit is alive, the pointer-relevant data flow of the function:
    A file func var val   an assignment (or initializer) of a variable
    R file func val       a return value
    S file func K val     a store of a 32-bit value to the frame slot sp + K"""
    def __init__(self, cur, src):
        super().__init__(cur, src)
        try:
            self._ir(cur)
        except Exception:
            pass

    def val(self, e):
        s = scan.strip(e)
        while s.kind == K.CALL_EXPR and scan.callee_name(s) in ('pp_ai', 'pp_al'):
            a = list(s.get_arguments())
            if not a:
                break
            s = scan.strip(a[0])
        if s.kind == K.CALL_EXPR:
            name = scan.callee_name(s) or ''
            a = list(s.get_arguments())
            if scan.CALLERS.match(name):
                cv = scan.const_eval(a[0]) if a else None
                return 'C:rom:0x%08X' % cv if cv is not None else None
            if scan.accessor(name)[0] is None and s.referenced is not None and s.referenced.kind == K.FUNCTION_DECL \
                    and not name.startswith('pp_'):
                return 'C:c:' + name
        return 'L:' + scan.fmt_lin(self.ev(e))

    def _ir(self, fn):
        fpath = os.path.abspath(fn.location.file.name)
        fl = os.path.relpath(fpath, self.tree) if getattr(self, 'tree', None) else fpath
        name = fn.spelling
        out = []

        def isvar(d):
            return d is not None and d.kind in (K.VAR_DECL, K.PARM_DECL)
        for c in fn.walk_preorder():
            k = c.kind
            if k == K.VAR_DECL:
                ex = [x for x in c.get_children() if x.kind.is_expression()]
                if ex:
                    v = self.val(ex[-1])
                    if v:
                        out.append(('A', fl, name, c.spelling, v))
            elif k == K.BINARY_OPERATOR and c.binary_operator == scan.BO.Assign:
                ch = list(c.get_children())
                lhs = scan.strip(ch[0])
                if lhs.kind == K.DECL_REF_EXPR and isvar(lhs.referenced):
                    v = self.val(ch[1])
                    if v:
                        out.append(('A', fl, name, lhs.referenced.spelling, v))
            elif k == K.RETURN_STMT:
                ch = [x for x in c.get_children()]
                if ch:
                    v = self.val(ch[0])
                    if v:
                        out.append(('R', fl, name, v))
            elif k == K.CALL_EXPR:
                kd, ac = scan.accessor(scan.callee_name(c))
                a = list(c.get_arguments())
                if kd == 'st' and ac in ('u32', 's32') and len(a) == 2:
                    l = self.ev(a[0])
                    if set(l.t) == {('stack',)} and l.t[('stack',)] == 1:
                        v = self.val(a[1])
                        if v:
                            out.append(('S', fl, name, str(l.c), v))
        IR.extend(out)


scan.Func = IRFunc


def ir_scan_file(job):
    del IR[:]
    IRFunc.tree = job[1]
    path, rows, errs = scan.scan_file(job)
    return path, rows, errs, list(IR)


def run_scan(jobs_n):
    tree = os.path.join(rtree.REPO, 'game')
    files = rtree.prod_files(tree, None)
    names = {}
    for line in open(os.path.join(rtree.REPO, 'tools', 'coverage', 'data', 'levels.tsv')):
        t = line.rstrip('\n').split('\t')
        if len(t) > 3 and t[1].startswith('0x'):
            names.setdefault(t[2], t[1].upper().replace('0X', '0x'))
    sysargs = ['-resource-dir', glob.glob(os.path.join(rtree.LLVM, 'lib', 'clang', '*'))[0]]
    try:
        sdk = subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True).stdout.strip()
        if sdk:
            sysargs += ['-isysroot', sdk]
    except OSError:
        pass
    jobs = []
    for f in files:
        args = ['-std=gnu11', '-I' + os.path.join(tree, 'ported', 'rt'), '-I' + os.path.join(tree, 'runtime'),
                '-I' + os.path.join(tree, 'core'), '-I' + tree, '-I' + os.path.join(tree, 'ported'),
                '-I' + os.path.dirname(f), '-w', '-ferror-limit=0', '-DBX_ON_PP'] + sysargs
        jobs.append((os.path.abspath(f), tree, args, names))
    rows, ir, seen = [], [], set()
    with mp.Pool(jobs_n) as pool:
        for path, rs, errs, irs in pool.imap_unordered(ir_scan_file, jobs, chunksize=4):
            for r in rs:
                key = (r[0], r[1], r[2], r[4], r[5], r[7], r[10])
                if key not in seen:
                    seen.add(key)
                    rows.append(tuple(str(x) for x in r))
            ir.extend(irs)
    rows.sort()
    ir = sorted(set(ir))
    return rows, ir


def save_ir(path, rows, ir):
    with gzip.open(path, 'wt') as o:
        for r in rows:
            o.write('X\t' + '\t'.join(r) + '\n')
        for r in ir:
            o.write('I\t' + '\t'.join(r) + '\n')


def load_ir(path):
    rows, ir = [], []
    for l in gzip.open(path, 'rt'):
        f = l.rstrip('\n').split('\t')
        (rows if f[0] == 'X' else ir).append(tuple(f[1:]))
    return rows, ir


# ------------------------------------------------------------------ expression parsing (scan.fmt_lin text)
def split_top(s):
    parts, depth, cur = [], 0, ''
    for ch in s:
        if ch == '[':
            depth += 1
        elif ch == ']':
            depth -= 1
        if ch == '+' and depth == 0:
            parts.append(cur)
            cur = ''
        else:
            cur += ch
    parts.append(cur)
    return parts


def parse_lin(s):
    """-> (const, [(term, coef)]); term = ('v', name) | ('d', Lin) | ('sp',) | ('rdram',) | ('o', desc)"""
    c, ts = 0, []
    for p in split_top(s):
        if not p:
            continue
        m = re.match(r'^(-?)0x([0-9A-Fa-f]+)$', p)
        if m:
            c += (-1 if m.group(1) else 1) * int(m.group(2), 16)
            continue
        if p.startswith('*['):
            depth, i = 0, 1
            while i < len(p):
                if p[i] == '[':
                    depth += 1
                elif p[i] == ']':
                    depth -= 1
                    if depth == 0:
                        break
                i += 1
            term, rest = ('d', parse_lin(p[2:i])), p[i + 1:]
        else:
            m = re.match(r'^(.*?)(\*-?\d+)?$', p)
            body, rest = m.group(1), m.group(2) or ''
            if body == 'sp':
                term = ('sp',)
            elif body == 'rdram':
                term = ('rdram',)
            elif body.startswith('?'):
                term = ('o', body[1:])
            else:
                term = ('v', body.lstrip('%'))
        coef = int(rest[1:]) if rest.startswith('*') and rest[1:].lstrip('-').isdigit() else 1
        ts.append((term, coef))
    return c, ts


def base_desc(lin, depth=0):
    """the pointer a Lin is based on, with the constant offset: (desc, c) or None.
    desc: ('v', name) | ('g', addr) | ('s', K) | ('f', desc, k)"""
    c, ts = lin
    cands = [t for t, k in ts if k == 1 and t[0] in ('v', 'd')]
    if len(cands) != 1 or depth > 8:
        return None
    t = cands[0]
    if t[0] == 'v':
        return ('v', t[1]), c
    ic, its = t[1]
    ib = [x for x, k in its if k == 1 and x[0] in ('v', 'd')]
    if not ib:
        if any(x[0] == 'sp' for x, k in its):
            if len(its) == 1 and its[0][1] == 1:
                return ('s', ic), c
            return None
        if 0x80000000 <= ic < 0x80800000:
            return ('g', ic), c
        return None
    inner = base_desc(t[1], depth + 1)
    if inner is None:
        return None
    return ('f', inner[0], inner[1]), c


def split_type(t):
    m = re.match(r'^(.*?)(?:\+(\*|\d+))?$', t)
    return m.group(1), (m.group(2) if m.group(2) is None or m.group(2) == '*' else int(m.group(2)))


def shift(t, c):
    cont, off = split_type(t)
    if off == '*':
        return t
    n = (off or 0) + c
    if n < 0:
        return None
    return cont + ('+%d' % n if n else '')


def container(t):
    return split_type(t)[0]


# ------------------------------------------------------------------ trace votes (the pointer_types.py method)
PLACE = re.compile(r'^([a-z]+):([^+]*)(?:\+(\d+))?$')
GLOB = re.compile(r'^\*\[(0x[0-9A-Fa-f]+)\]$')


def norm_file(p):
    m = re.search(r'/rush-2149-rebuild/(?:\.claude/worktrees/[^/]+/)?(.*)$', p)
    p = m.group(1) if m else p
    return p[5:] if p.startswith('game/') else p


def top_type(real):
    """container vote -> type string; the interior offset is kept when one offset carries half of the container's votes"""
    cont = collections.Counter()
    for t, c in real.items():
        cont[container(t)] += c
    top, c = sorted(cont.items(), key=lambda x: (-x[1], x[0]))[0]
    full = sorted(((t, n) for t, n in real.items() if container(t) == top), key=lambda x: (-x[1], x[0]))[0]
    return (full[0] if full[1] * 2 >= c else top + '+*'), c / sum(real.values()), len(cont)


def read_trace(path):
    """-> votes {(file, func, var): Counter(type: n)}, plus rows of the sites with no variable base"""
    votes = collections.defaultdict(collections.Counter)
    nested = []
    reached = set()
    for l in gzip.open(path, 'rt'):
        if l.startswith('file\t'):
            continue
        f = l.rstrip('\n').split('\t')
        file, line, fn, txt, base, var, off, w, t, rw, cnt, nb, over, bases, where = f[:15]
        file = norm_file(file)
        reached.add((file, fn))
        v = collections.Counter()
        for e in bases.split(',') if bases else []:
            b, c, pl = (e[5:].split(':', 2) if e.startswith('addr:') else e.split(':', 2))
            m = PLACE.match(pl)
            if not m or m.group(1) == 'none' or not m.group(2):
                key = 'stack' if m and m.group(1) == 'stack' else '-'
            else:
                key = m.group(2) + ('+%s' % m.group(3) if m.group(3) and m.group(3) != '0' else '')
            v[key] += int(c)
        if var:
            votes[(file, fn, var)].update(v)
        elif not off.endswith('+idx'):
            nested.append((file, int(line), fn, int(off), w, t, rw, int(cnt), v))
    return votes, nested, reached


# ------------------------------------------------------------------ the propagation
def wk_of(acc):
    return '%d:%s' % (ACCW[acc], 'f' if acc[0] == 'f' else acc[0])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--ir')
    ap.add_argument('--save-ir')
    ap.add_argument('--trace', default=os.path.join(DATA, 'site_trace.tsv.gz'))
    ap.add_argument('--out-dir', default=DATA)
    ap.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 4) - 2))
    o = ap.parse_args()
    if o.ir:
        rows, ir = load_ir(o.ir)
    else:
        rows, ir = run_scan(o.jobs)
        if o.save_ir:
            save_ir(o.save_ir, rows, ir)

    votes, nested_trace, reached_fn = read_trace(o.trace)

    # ---- functions, call targets
    params = {}                                  # (file, func) -> [params]
    by_rom = collections.defaultdict(list)
    by_name = collections.defaultdict(list)
    for r in rows:
        if r[4] == 'sig':
            fid = (r[0], r[2])
            params[fid] = [p for p in r[10].split(',') if p]
            if r[3]:
                by_rom[r[3].lower().replace('0x', '0x')].append(fid)
            by_name[r[2]].append(fid)
    by_rom = {k.lower(): sorted(set(v)) for k, v in by_rom.items()}

    def callee_ids(key, caller_file):
        if key.startswith('rom:'):
            return by_rom.get(key[4:].lower(), [])
        n = key[2:]
        c = by_name.get(n, [])
        same = [x for x in c if x[0] == caller_file]
        return same or (c if len(set(c)) == 1 else [])

    # ---- static sites (denominator, as pointer_types.py counts it)
    sites = []                                   # dict per site
    for r in rows:
        if len(r) < 11 or r[4] not in ('ld', 'st') or r[5] not in ACCW or r[6] not in ('ptr', 'ptrglob'):
            continue
        off = int(r[7]) if re.match(r'^-?\d+$', r[7]) else 0
        lin = parse_lin(r[10])
        bd = base_desc((off, lin[1]))
        sites.append({'file': r[0], 'line': int(r[1].split('.')[0].split(':')[0]), 'func': r[2], 'off': off, 'acc': r[5],
                      'rw': 'R' if r[4] == 'ld' else 'W', 'terms': r[10], 'lin': lin, 'base': bd[0] if bd else None,
                      'hint': r[11] if len(r) > 11 else ''})
    static_sites = collections.defaultdict(list)   # var node -> sites
    for s in sites:
        if s['base'] and s['base'][0] == 'v':
            static_sites[(s['file'], s['func'], s['base'][1])].append(s)

    # ---- nodes: ('v', file, func, var) | ('g', addr) | ('s', file, func, K) | ('r', file, func) | ('f', T, k)
    trace_t = {}                                 # node -> (type, conf, trace weight, ntypes, alt Counter)
    frame_local = set()
    gvotes = collections.defaultdict(collections.Counter)
    for (file, fn, var), v in sorted(votes.items()):
        if not var:
            continue
        real = {t: c for t, c in v.items() if t not in ('-', 'stack')}
        tot = sum(v.values())
        m = GLOB.match(var)
        node = ('g', int(m.group(1), 16)) if m else ('v', file, fn, var)
        if not real:
            if v.get('stack') and not m:
                frame_local.add(node)
            continue
        if m:
            gvotes[node].update(real)
            continue
        typ, conf, nt = top_type(real)
        if conf >= MIN_CONF:
            trace_t[node] = (typ, conf, tot, nt, collections.Counter(real))
    for node, real in gvotes.items():
        typ, conf, nt = top_type(real)
        if conf >= MIN_CONF:
            trace_t[node] = (typ, conf, sum(real.values()), nt, collections.Counter(real))

    # hints: `K:Struct.field` of the sites based on a variable, K = the site's offset
    hint_t = {}
    for node_key, ss in static_sites.items():
        c = collections.Counter()
        for s in ss:
            for h in s['hint'].split(' ')[0].split(','):
                m = re.match(r'^(\d*):([A-Za-z_]\w*)\.\w+$', h)
                if m and (m.group(1) == str(s['off'])):
                    c[m.group(2)] += 1
        if c:
            t, n = sorted(c.items(), key=lambda x: (-x[1], x[0]))[0]
            if n * 2 >= sum(c.values()):
                hint_t[('v',) + node_key] = ('hint:' + t, n / sum(c.values()), c)

    # ---- edges (static)
    def node_of_desc(d, fid, R):
        """type of the pointer a desc names: (type, src) or None, under the current resolution R"""
        if d[0] == 'v':
            return R.get(('v', fid[0], fid[1], d[1]))
        if d[0] == 'g':
            return R.get(('g', d[1]))
        if d[0] == 's':
            return R.get(('s', fid[0], fid[1], d[1]))
        if d[0] == 'f':
            p = node_of_desc(d[1], fid, R)
            if p is None:
                return None
            return R.get(('f', p[0], d[2]))
        return None

    def desc_node(d, fid, R):
        """the node whose type the desc's value has, or None if its container type is not resolved yet"""
        if d[0] == 'v':
            return ('v', fid[0], fid[1], d[1])
        if d[0] == 'g':
            return ('g', d[1])
        if d[0] == 's':
            return ('s', fid[0], fid[1], d[1])
        p = node_of_desc(d[1], fid, R)
        return ('f', p[0], d[2]) if p else None

    copies = []     # (dst node, src desc, c, fid)    dst = src + c
    rets = []       # (fid, src desc, c)
    callres = []    # (dst node, callee key, fid)
    callret = []    # (fid, callee key)
    slots = []      # (slot node, src desc, c, fid)
    for r in ir:
        kind = r[0]
        file, fn = r[1], r[2]
        fid = (file, fn)
        if kind == 'A':
            dst, v = ('v', file, fn, r[3]), r[4]
        elif kind == 'R':
            dst, v = ('r', file, fn), r[3]
        else:
            dst, v = ('s', file, fn, int(r[3])), r[4]
        if v.startswith('C:'):
            callres.append((dst, v[2:], fid))
            continue
        bd = base_desc(parse_lin(v[2:]))
        if bd:
            selfref = (bd[0][0] == 'v' and dst == ('v', file, fn, bd[0][1])) or \
                      (bd[0][0] == 's' and dst == ('s', file, fn, bd[0][1]))
            if not selfref:             # p = p + k and slot = *slot + k walk the pointer, they say nothing new
                copies.append((dst, bd[0], bd[1], fid))
    args = []       # (callee key, idx, src desc, c, caller fid)
    for r in rows:
        if r[4] == 'arg' and r[6] in ('ptr', 'ptrglob'):
            off = int(r[7]) if re.match(r'^-?\d+$', r[7]) else 0
            bd = base_desc((off, parse_lin(r[10])[1]))
            if bd:
                args.append((r[11], int(r[5]), bd[0], bd[1], (r[0], r[2])))

    # nested trace sites joined to the static sites: (file,line,func,off,width:kind,rw) -> trace type
    tsite = {}
    for (file, line, fn, off, w, t, rw, cnt, v) in nested_trace:
        real = {k: c for k, c in v.items() if k not in ('-', 'stack')}
        if real:
            typ, conf, nt = top_type(real)
            if conf >= MIN_CONF:
                tsite[(file, line, fn, off, '%s:%s' % (w, t), rw)] = typ
    for s in sites:
        s['tt'] = tsite.get((s['file'], s['line'], s['func'], s['off'], wk_of(s['acc']), s['rw']))

    # ---- fixpoint (each round reads the previous round's resolution)
    R = {}
    for n, t in sorted(trace_t.items()):
        R[n] = (t[0], 'trace')
    conflicts = {}

    def resolve(node, prop):
        if node in trace_t:
            return (trace_t[node][0], 'trace')
        c = prop.get(node)
        if c:
            tot = sum(c.values())
            top, n = sorted(c.items(), key=lambda x: (-x[1], x[0]))[0]
            if n / tot >= PROP_SHARE:
                return (top, 'propagated')
            return None
        return None

    def contribute(prop, node, typ, w=1):
        if typ and node and typ[0] not in ('-',) and container(typ[0]) != 'stack':
            prop[node][typ[0]] += w

    prop = {}
    for it in range(ROUNDS):
        prop = collections.defaultdict(collections.Counter)
        # field edges, learned from trace-typed evidence only
        for dst, src, c, fid in copies:
            if c == 0 and src[0] == 'f' and dst in trace_t and dst[0] in ('v', 'g'):
                p = node_of_desc(src[1], fid, R)
                if p:
                    prop[('f', p[0], src[2])][trace_t[dst][0]] += 1
        for s in sites:
            if s['tt'] and s['base'] and s['base'][0] == 'f':
                p = node_of_desc(s['base'][1], (s['file'], s['func']), R)
                if p:
                    prop[('f', p[0], s['base'][2])][s['tt']] += 1
        newR = dict(R)
        for n in list(prop):
            if n[0] == 'f':
                r = resolve(n, prop)
                if r:
                    newR[n] = r
                else:
                    newR.pop(n, None)
        # copies, forward and backward
        for dst, src, c, fid in copies:
            tt = node_of_desc(src, fid, R)
            if tt and tt[0] != 'stack':
                contribute(prop, dst, (shift(tt[0], c),) if shift(tt[0], c) else None)
            if src[0] == 'v':
                d = R.get(dst)
                if d:
                    contribute(prop, ('v', fid[0], fid[1], src[1]), (shift(d[0], -c),) if shift(d[0], -c) else None)
        # calls
        for key, idx, src, c, fid in args:
            for cid in callee_ids(key, fid[0]):
                pl = params.get(cid, [])
                if idx >= len(pl):
                    continue
                pn = ('v', cid[0], cid[1], pl[idx])
                tt = node_of_desc(src, fid, R)
                if tt:
                    sh = shift(tt[0], c)
                    contribute(prop, pn, (sh,) if sh else None)
                d = R.get(pn)
                if d and src[0] == 'v':
                    sh = shift(d[0], -c)
                    contribute(prop, ('v', fid[0], fid[1], src[1]), (sh,) if sh else None)
        for dst, key, fid in callres:
            for cid in callee_ids(key, fid[0]):
                d = R.get(('r', cid[0], cid[1]))
                if d:
                    contribute(prop, dst, d)
        # field nodes feed into dst through copies (node_of_desc handles 'f'); now resolve everything
        nodes = set(prop) | set(trace_t) | {x[0] for x in copies} | {x[0] for x in callres}
        newR = dict(R)
        for n in sorted(nodes, key=repr):
            if n in newR:
                continue
            r = resolve(n, prop)
            if r:
                newR[n] = r
        if newR == R:
            break
        R = newR
    # a last pass with the accumulated resolution: a node's final type is the vote of the final evidence
    ROUNDS_USED = it + 1
    final = {}
    for n in sorted(set(prop) | set(trace_t), key=repr):
        r = resolve(n, prop)
        if r:
            final[n] = r
    for n, r in R.items():
        if n not in final and n not in prop:
            final[n] = r
    R = final
    ROUNDS_USED = it + 1

    # ---- typed-ness of every static site
    reasons = collections.Counter()
    typed = collections.Counter()
    site_type = {}
    rows_out = []
    for i, s in enumerate(sites):
        fid = (s['file'], s['func'])
        b = s['base']
        src = typ = None
        if b is None:
            reason = 'base not a single pointer expression (index loaded from a table, mask, arithmetic)'
        else:
            if s['tt'] and b[0] != 'v':
                typ, src = s['tt'], 'trace'
            else:
                node = desc_node(b, fid, R) if b[0] != 'f' else None
                if b[0] == 'f':
                    p = node_of_desc(b[1], fid, R)
                    fnode = ('f', p[0], b[2]) if p else None
                    r = R.get(fnode) if fnode else None
                    if r:
                        typ, src = r[0], 'propagated' if r[1] != 'trace' else 'propagated'
                else:
                    r = R.get(node)
                    if r:
                        typ, src = r
                    elif node in frame_local:
                        src, typ = 'stack', 'stack'
                    elif node in hint_t:
                        typ, src = hint_t[node][0], 'hint'
            if typ is None:
                if b[0] == 'v':
                    node = ('v', s['file'], s['func'], b[1])
                    if prop.get(node) and len(prop[node]) > 1:
                        reason = 'mixed: conflicting propagated types, no trace'
                    elif (s['file'], s['func']) not in reached_fn:
                        reason = 'function never executed, no typed caller, callee or assignment'
                    else:
                        reason = 'executed function, variable has no recorded type and nothing to propagate'
                elif b[0] == 'g':
                    reason = 'nested: global pointer slot never typed'
                elif b[0] == 's':
                    reason = 'nested: stack slot (no typed store)'
                else:
                    p = node_of_desc(b[1], fid, R)
                    reason = ('nested: container of the loaded pointer untyped' if not p
                              else 'nested: container typed, no pointer-field edge at that offset')
        s['type'], s['src'] = typ, src
        if typ is None:
            reasons[reason] += 1
        else:
            typed[src] += 1

    if os.environ.get('TP_DEBUG'):
        import pickle
        dbg = collections.Counter()
        for s in sites:
            if s['type'] is None:
                dbg[(str(s['base'][0]) if s['base'] else 'none', re.sub(r'0x[0-9A-Fa-f]+', 'K', s['terms'])[:60] if not s['base'] or s['base'][0] != 'v' else s['base'][1])] += 1
        for k, v in dbg.most_common(60):
            print('DBG', v, k)
    n = len(sites)
    # ---- outputs
    typed_nodes = {}
    for nd in sorted(set(R) | set(trace_t) | set(hint_t) | set(frame_local) | {('v',) + k for k in static_sites}, key=repr):
        if nd[0] != 'v':
            continue
        typed_nodes[nd] = None
    ptfile = os.path.join(o.out_dir, 'pointer_types.tsv')
    nvars = collections.Counter()
    with open(ptfile, 'w') as out:
        out.write('# GENERATED by tools/refactor/type_propagate.py: PROPOSED record type of each pointer variable.\n')
        out.write('# source: trace = the recorded sessions (container the recorded bases fall in); propagated = static propagation through\n')
        out.write('# copies, calls, returns, stack slots and pointer-field edges (record_layouts.tsv rows with width_kind 4:ptr);\n')
        out.write('# hint = the port generator\'s /*Struct.field*/ comment; mixed = conflicting evidence, no type. alt_types = other\n')
        out.write('# candidate types with their counts. record type: heap_<allocating port ROM address>_<size> (one allocation site), an\n')
        out.write('# array element type (Car, ...), a state struct, recN / unk_<addr> (trace-found); +N = N bytes into the container,\n')
        out.write('# +* = the pointer walks sub-records; stack = frame-local record. confidence = share of the evidence on the type.\n')
        out.write('function\tfile\tvariable\trecord_type\tconfidence\ttrace_accesses\tdistinct_types\tstatic_sites\tsource\talt_types\n')
        for nd in sorted(typed_nodes):
            key = nd[1:]
            ns = len(static_sites.get(key, []))
            r = R.get(nd)
            alts = ''
            if nd in trace_t:
                t = trace_t[nd]
                typ, conf, tot, nt, c = t
                other = {k: v for k, v in prop.get(nd, {}).items() if container(k) != container(typ)}
                alts = ';'.join('%s:%d' % (k, v) for k, v in sorted(other.items(), key=lambda x: (-x[1], x[0]))[:4])
                out.write('%s\t%s\t%s\t%s\t%.2f\t%d\t%d\t%d\ttrace\t%s\n' % (nd[2], nd[1], nd[3], typ, conf, tot, nt, ns, alts))
            elif r:
                c = prop[nd]
                tot = sum(c.values())
                other = {k: v for k, v in c.items() if k != r[0]}
                alts = ';'.join('%s:%d' % (k, v) for k, v in sorted(other.items(), key=lambda x: (-x[1], x[0]))[:4])
                out.write('%s\t%s\t%s\t%s\t%.2f\t0\t%d\t%d\tpropagated\t%s\n' % (nd[2], nd[1], nd[3], r[0], c[r[0]] / tot, len(c), ns, alts))
            elif nd in frame_local:
                out.write('%s\t%s\t%s\tstack\t1.00\t0\t1\t%d\ttrace\t\n' % (nd[2], nd[1], nd[3], ns))
            elif nd in prop and len(prop[nd]) > 1:
                c = prop[nd]
                alts = ';'.join('%s:%d' % (k, v) for k, v in sorted(c.items(), key=lambda x: (-x[1], x[0]))[:6])
                out.write('%s\t%s\t%s\t-\t0.00\t0\t%d\t%d\tmixed\t%s\n' % (nd[2], nd[1], nd[3], len(c), ns, alts))
            elif nd in hint_t:
                h = hint_t[nd]
                out.write('%s\t%s\t%s\t%s\t%.2f\t0\t%d\t%d\thint\t\n' % (nd[2], nd[1], nd[3], h[0], h[1], len(h[2]), ns))
            else:
                continue

    # layouts: scalar fields from the static sites of every typed base (trace access counts where the trace reached them),
    # pointer-field edges from the learned field nodes
    tcount = {}
    layout = collections.defaultdict(lambda: collections.defaultdict(lambda: [set(), None]))
    for s in sites:
        if s['type'] and s['type'] != 'stack':
            e = layout[s['type']][(s['off'], wk_of(s['acc']))]
            e[0].add('%s:%d' % (s['file'], s['line']))
    edges = {}
    for nd, c in prop.items():
        if nd[0] == 'f':
            edges[nd] = c
    lf = os.path.join(o.out_dir, 'record_layouts.tsv')
    with open(lf, 'w') as out:
        out.write('# GENERATED by tools/refactor/type_propagate.py: the fields each proposed record type is accessed through\n')
        out.write('# (offset = the site\'s constant offset from the typed pointer; width_kind = width in bytes and u/s/f, or 4:ptr for a pointer\n')
        out.write('# field; site_count = static sites; points_to = the record type a pointer field points to, `type:count` alternatives after ;).\n')
        out.write('record_type\toffset\twidth_kind\tsite_count\tsites\tpoints_to\n')
        keys = set(layout) | {(nd[1]) for nd in edges}
        for t in sorted(keys):
            rowsl = []
            for (off, wk) in layout.get(t, {}):
                rowsl.append((off, wk, layout[t][(off, wk)][0], ''))
            for nd, c in edges.items():
                if nd[1] == t:
                    top = sorted(c.items(), key=lambda x: (-x[1], x[0]))
                    pt = ';'.join('%s:%d' % (k, v) for k, v in top[:4])
                    if top[0][1] / sum(c.values()) < PROP_SHARE:
                        pt = '?' + pt
                    rowsl.append((nd[2], '4:ptr', set(), pt))
            for off, wk, ss, pt in sorted(rowsl, key=lambda x: (x[0], x[1])):
                out.write('%s\t%d\t%s\t%d\t%s\t%s\n' % (t, off, wk, len(ss), ','.join(sorted(ss)[:6]), pt))

    # ---- report
    bytype = collections.Counter()
    for s in sites:
        if s['type'] and s['src'] in ('trace', 'propagated'):
            bytype[container(s['type'])] += 1
    nt = typed['trace'] + typed['propagated']
    print('pointer sites (ld/st, class ptr/ptrglob): %d; fixpoint rounds: %d' % (n, ROUNDS_USED))
    print('typed: %d (%.1f%%) = trace %d (%.1f%%) + propagated %d (%.1f%%); frame-local (stack) %d (%.1f%%); hint only %d (%.1f%%)' % (
        nt, 100.0 * nt / n, typed['trace'], 100.0 * typed['trace'] / n, typed['propagated'], 100.0 * typed['propagated'] / n,
        typed['stack'], 100.0 * typed['stack'] / n, typed['hint'], 100.0 * typed['hint'] / n))
    print('untyped by reason:')
    for r, c in reasons.most_common():
        print('  %6d (%.1f%%)  %s' % (c, 100.0 * c / n, r))
    nfe = len(edges)
    print('record types: %d containers (%d with interior-offset variants); pointer-field edges: %d (%d unambiguous)' % (
        len(bytype), len({s['type'] for s in sites if s['type'] and s['src'] in ('trace', 'propagated')}), nfe,
        sum(1 for c in edges.values() if max(c.values()) / sum(c.values()) >= PROP_SHARE)))
    print('typed variables: trace %d, propagated %d, mixed %d' % (
        sum(1 for x in typed_nodes if x in trace_t), sum(1 for x in typed_nodes if x in R and x not in trace_t),
        sum(1 for x in typed_nodes if x not in R and x in prop and len(prop[x]) > 1)))
    print('top 20 record types by sites (container):')
    for t, c in bytype.most_common(20):
        print('  %6d  %s' % (c, t))


if __name__ == '__main__':
    main()
