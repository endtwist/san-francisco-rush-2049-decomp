#!/usr/bin/env python3
"""tools/native/schedule.py -- the conversion schedule of game/: call graph, strongly connected components, waves, and a
mechanical convertibility check per function. Writes tools/native/schedule.tsv and tools/native/schedule.md.

Inputs (all in the repository):
  tools/native/data/access_scan.tsv.gz   tools/refactor/scan.py over the production sources: every access / escaping address / sig
  tools/native/callgraph_static.tsv      tools/native/callgraph.py: static call edges (registry calls by address, direct C calls)
  tools/native/callgraph_dynamic.tsv     calls through the registry seen in the 22 sessions (caller port, callee address, count):
                                         the only source of the targets of calls through function pointers
  tools/native/address_audit.tsv         the 6,661 address-audit rows
  tools/refactor/data/pointer_types.tsv  the record type of every pointer variable (trace + propagation)
  the native model (gen_native.py)       which bytes have a member, which global words are typed pointers

Unit = one registry entry (pp_info_<name>: ROM address, name, file); the static helpers of its file belong to the units that
reach them. Status:
  native    the file includes native/types.h (converted, by a Stage 2 lane)
  memfree   the scan finds no access to emulated memory, no escaping address, no pointer argument: nothing to convert
  todo      everything else: gets a wave, an SCC and the checks below
Waves: wave 0 = every callee is native, memfree, a ROM-only function, or in the same SCC; wave n = 1 + the highest wave of a callee
outside its SCC (a callee that is not convertible does not delay its callers: the caller is blocked by the escape check instead).
Checks (a `todo` unit is convertible only when all pass; the first failing reason is written, all of them in the .md):
  access     every ld/st at a literal address lies in a byte the model maps to a typed member
  pointer    every pointer variable the scan sees has a record type that has a native struct (pointer_types.tsv), and every pointer
             loaded from a global word is a typed pointer member
  opaque     no access with a non-linear address expression
  escape     no literal N64 address passed to a callee that stays unconverted: the callee must be native, memfree, or a convertible
             unit of an earlier-or-same wave
  audit      the unit's address-audit rows have a native replacement and are not of a class that needs a design decision
             (DMA_CACHE_SEG, SYNC_LOCK, ALLOC_ORDER)
  python3 tools/native/schedule.py
"""
import collections, csv, glob, gzip, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
GAME = os.path.join(ROOT, 'game')
sys.path.insert(0, HERE)

INFO = re.compile(r'PPPortInfo\s+pp_info_(\w+)\s*=\s*\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]+)u?')
DESIGN_CLASSES = {'DMA_CACHE_SEG', 'SYNC_LOCK', 'ALLOC_ORDER'}


def read_tsv(path, opener=open):
    with opener(path, 'rt') as f:
        rows = [l.rstrip('\n').split('\t') for l in f if l.strip() and not l.startswith('#')]
    h = rows[0]
    return [dict(zip(h, r + [''] * (len(h) - len(r)))) for r in rows[1:]]


def units():
    out = {}
    for dp, dn, fs in os.walk(GAME):
        rel = os.path.relpath(dp, GAME)
        if rel.startswith(('native', 'tests')) or '/test' in rel or rel.startswith('test'):
            continue
        for f in fs:
            if not f.endswith('.c'):
                continue
            p = os.path.join(dp, f)
            s = open(p, errors='replace').read()
            for m in INFO.finditer(s):
                out[int(m.group(3), 16)] = dict(name=m.group(2), addr=int(m.group(3), 16), file=os.path.relpath(p, GAME),
                                                native='native/types.h' in s)
    return out


def scc(nodes, succ):
    """Tarjan, iterative"""
    index, low, on, stack, comps = {}, {}, set(), [], []
    counter = [0]
    for root in nodes:
        if root in index:
            continue
        work = [(root, iter(succ.get(root, ())))]
        index[root] = low[root] = counter[0]
        counter[0] += 1
        stack.append(root)
        on.add(root)
        while work:
            v, it = work[-1]
            adv = False
            for w in it:
                if w not in index:
                    index[w] = low[w] = counter[0]
                    counter[0] += 1
                    stack.append(w)
                    on.add(w)
                    work.append((w, iter(succ.get(w, ()))))
                    adv = True
                    break
                elif w in on:
                    low[v] = min(low[v], index[w])
            if adv:
                continue
            work.pop()
            if work:
                low[work[-1][0]] = min(low[work[-1][0]], low[v])
            if low[v] == index[v]:
                comp = []
                while True:
                    w = stack.pop()
                    on.discard(w)
                    comp.append(w)
                    if w == v:
                        break
                comps.append(comp)
    return comps


def main():
    import gen_native as G
    U = units()
    byname = {u['name']: a for a, u in U.items()}
    # ---- access rows by function
    scan = read_tsv(os.path.join(HERE, 'data', 'access_scan.tsv.gz'), gzip.open)
    sig_rom = {}                # (file, c function) -> rom address
    fn_file = collections.defaultdict(set)
    rows_of = collections.defaultdict(list)
    for r in scan:
        rows_of[(r['file'], r['func'])].append(r)
        if r['kind'] == 'sig':
            fn_file[r['file']].add(r['func'])
    # a unit's C functions: the ones in its file named pp_<name> / <name>; helpers of the file reached from them
    funcs_of_file = fn_file
    # ---- static edges
    cg = read_tsv(os.path.join(HERE, 'callgraph_static.tsv'))
    cedges = collections.defaultdict(lambda: collections.defaultdict(set))   # (file, func) -> kind -> targets
    cdef = collections.defaultdict(list)                                        # function name -> [(file, func)]
    for file, fs in fn_file.items():
        for f in fs:
            cdef[f].append((file, f))
    for e in cg:
        cedges[(e['file'], e['caller'])][e['kind']].add(e['callee'])
    # ---- the model
    M = G.build_model()
    G.finalize(M)
    G.resolve_ownership(M)
    G.add_placeholders(M)
    kind = G.coverage(M)
    typed_structs = set()
    for st in M.structs:
        typed_structs.add(getattr(st, 'rec_type', None) or st.name)
        typed_structs.add(st.name)
    ptr_words = {}
    for r in M.live_roots:
        if r.struct is None and r.ctype == 'ptr':
            ptr_words[r.base] = r.target
    for r in M.live_roots:
        if r.struct is not None:
            for m in r.struct.members:
                if m.ctype == 'ptr':
                    for e in range(r.count if r.array else 1):
                        ptr_words[r.base + e * (r.stride if r.array else 0) + m.off] = m.target
    # ---- pointer variable types
    ptype = {}
    for r in read_tsv(os.path.join(ROOT, 'tools', 'refactor', 'data', 'pointer_types.tsv')):
        ptype[(r['function'], r['variable'])] = r['record_type']
    # ---- audit rows
    audit = collections.defaultdict(list)
    for r in read_tsv(os.path.join(HERE, 'address_audit.tsv')):
        audit[r['function']].append(r)
    # ---- per unit: its C functions (the unit's own + helpers reachable by direct calls), edges
    uf = {}
    for a, u in U.items():
        own = [f for f in funcs_of_file.get(u['file'], ()) if f in ('pp_' + u['name'], u['name'])]
        seen = set()
        todo = [(u['file'], f) for f in own]
        while todo:
            k = todo.pop()
            if k in seen:
                continue
            seen.add(k)
            for callee in cedges[k]['c']:
                # a helper defined in the same file, or a function of another file that is not a unit entry
                for (fl, f) in cdef.get(callee, []):
                    if fl == u['file'] and not (f.startswith('pp_') and f[3:] in byname and byname[f[3:]] != a):
                        todo.append((fl, f))
        uf[a] = seen
    # c callee name -> unit
    c_unit = {}
    for a, u in U.items():
        c_unit['pp_' + u['name']] = a
        c_unit.setdefault(u['name'], a)
    succ = collections.defaultdict(set)
    rom_only = collections.defaultdict(set)
    ind_edges = collections.defaultdict(set)
    for a, u in U.items():
        for k in uf[a]:
            for t in cedges[k]['rom']:
                if t == '?':
                    continue
                v = int(t, 16)
                if v in U:
                    succ[a].add(v)
                else:
                    rom_only[a].add(v)
            for t in cedges[k]['c']:
                v = c_unit.get(t)
                if v is not None:
                    succ[a].add(v)
    dyn = read_tsv(os.path.join(HERE, 'callgraph_dynamic.tsv'))
    ndyn_new = 0
    for e in dyn:
        f, t = int(e['from'], 16), int(e['to'], 16)
        if f in U:
            if t in U:
                if t not in succ[f]:
                    ndyn_new += 1
                    ind_edges[f].add(t)
                succ[f].add(t)
            elif t not in U:
                rom_only[f].add(t)
    # ---- status
    status = {}
    for a, u in U.items():
        if u['native']:
            status[a] = 'native'
            continue
        rows = [r for k in uf[a] for r in rows_of.get(k, [])]
        mem = [r for r in rows if r['kind'] in ('ld', 'st', 'ref') or (r['kind'] == 'arg' and r['cls'] in ('abs', 'indexed', 'ptr', 'ptrglob'))]
        status[a] = 'memfree' if not mem else 'todo'
    todo = [a for a in U if status[a] == 'todo']
    # ---- SCC and waves over the todo units
    tset = set(todo)
    g = {a: [b for b in succ[a] if b in tset] for a in todo}
    comps = scc(sorted(todo), g)
    comp_of = {}
    for i, c in enumerate(sorted(comps, key=lambda c: (-len(c), min(c)))):
        for a in c:
            comp_of[a] = i
    ncomp = len(comps)
    members = collections.defaultdict(list)
    for a, i in comp_of.items():
        members[i].append(a)
    wave_c = {}
    sys.setrecursionlimit(100000)

    def wave(i):
        if i in wave_c:
            return wave_c[i]
        wave_c[i] = 0
        w = 0
        for a in members[i]:
            for b in g[a]:
                j = comp_of[b]
                if j != i:
                    w = max(w, 1 + wave(j))
        wave_c[i] = w
        return w
    for i in members:
        wave(i)
    W = {a: wave_c[comp_of[a]] for a in todo}
    # ---- checks
    reasons = {}
    conv = {}

    def audit_reasons(name):
        out = []
        for r in audit.get(name, []):
            if not r['native_replacement'].strip():
                out.append('audit %s row %s has no native replacement' % (r['class'], r['id']))
            elif r['class'] in DESIGN_CLASSES:
                out.append('audit %s (%s)' % (r['class'], r['subcategory'] or r['slice_category']))
        return out
    local = {}
    for a in todo:
        u = U[a]
        why = collections.OrderedDict()
        rows = [r for k in uf[a] for r in rows_of.get(k, [])]
        for r in rows:
            k = r['kind']
            if k in ('ld', 'st'):
                c = r['cls']
                if c in ('abs', 'indexed'):
                    try:
                        ad = int(r['addr'], 16) & 0x1FFFFFFF
                    except ValueError:
                        continue
                    w = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4, 'u64': 8, 's64': 8, 'f64': 8}.get(r['acc'], 1)
                    if ad + w <= 0x800000 and not all(kind[ad:ad + w]):
                        why.setdefault('access', 'literal address 0x%08X (%s %s) has no member' % (ad | 0x80000000, k, r['acc']))
                elif c == 'opaque':
                    why.setdefault('opaque', 'non-linear address expression at %s:%s' % (r['file'], r['line']))
                elif c == 'ptr':
                    for t in re.findall(r'%(\w+)', r['terms']):
                        rt = ptype.get((u['name'], t)) or ptype.get((r['func'][3:] if r['func'].startswith('pp_') else r['func'], t))
                        base = (rt or '').split('+')[0]
                        if not rt or rt.endswith('+*') or (base not in typed_structs and not rt.startswith('stack')):
                            why.setdefault('pointer', 'pointer variable %s has no record type (%s)' % (t, rt or 'unknown'))
                elif c == 'ptrglob':
                    m = re.search(r'\*\[(0x[0-9A-Fa-f]+)\]', r['terms'] or '')
                    if m:
                        wa = int(m.group(1), 16)
                        if wa not in ptr_words or ptr_words[wa] is None:
                            why.setdefault('pointer', 'pointer loaded from 0x%08X has no typed target' % wa)
        # escapes: literal addresses passed to callees
        for r in rows:
            if r['kind'] in ('ref', 'arg') and r['cls'] in ('abs', 'indexed', 'ptr', 'ptrglob'):
                callee = r['hint'] if r['kind'] == 'ref' else r['hint']
                callee = callee or r['written']
                local.setdefault(a, []).append((r['kind'], callee, r['addr']))
        for s in audit_reasons(u['name']):
            why.setdefault('design' if not s.startswith('audit ' + '$') and 'no native replacement' not in s else 'audit', ('design: ' + s) if 'no native replacement' not in s else s)
        reasons[a] = why
    # escape check needs the callees' final verdict: iterate to a fixed point on the units
    def verdict(a):
        return not reasons[a]
    changed = True
    rounds = 0
    while changed and rounds < 20:
        changed = False
        rounds += 1
        for a in todo:
            if 'escape' in reasons[a]:
                reasons[a].pop('escape')
            for kind_, callee, addr in local.get(a, []):
                nm = callee[2:] if callee.startswith('c:') else callee
                v = c_unit.get(nm) or c_unit.get('pp_' + nm) or byname.get(nm)
                if v is None:
                    m = re.match(r'rom:(0x[0-9A-Fa-f]+)', callee)
                    v = int(m.group(1), 16) if m else None
                if v is None:
                    # a host / runtime function (memcpy, pp_*, gc_*): the address cannot be replaced by a pointer there
                    if re.match(r'^(pp_|gc_|mem|str|os[A-Z]|__)', nm) or not nm:
                        reasons[a].setdefault('escape', ('address 0x%s passed to %s (host / runtime function: it keeps taking addresses)' % (addr.replace('0x', ''), nm)) if nm else ('address 0x%s is an argument of a call the scan could not resolve to a callee' % addr.replace('0x', '')))
                    continue
                if v not in U:
                    reasons[a].setdefault('escape', 'address %s passed to ROM-only function 0x%08X (no C source)' % (addr, v))
                    continue
                if status[v] in ('native', 'memfree'):
                    continue
                if reasons.get(v) or W[v] > W[a]:
                    reasons[a].setdefault('escape', 'address %s passed to %s, which is %s' % (addr, U[v]['name'], 'not convertible' if reasons.get(v) else 'in a later wave'))
            ok = not reasons[a]
            if ok != conv.get(a):
                conv[a] = ok
                changed = True
    # ---- output
    outp = os.path.join(HERE, 'schedule.tsv')
    sizes = {i: len(members[i]) for i in members}
    with open(outp, 'w') as f:
        f.write('function\tfile\trom\tstatus\twave\tscc\tscc_size\tconvertible\tblocking_reason\n')
        for a in sorted(U, key=lambda a: (status[a] != 'todo', W.get(a, -1), U[a]['file'], U[a]['name'])):
            u = U[a]
            if status[a] == 'todo':
                rs = reasons[a]
                f.write('\t'.join([u['name'], u['file'], '0x%08X' % a, 'todo', str(W[a]), 'S%d' % comp_of[a], str(sizes[comp_of[a]]),
                                   'yes' if not rs else 'no', '; '.join('%s: %s' % (k, v) for k, v in rs.items())]) + '\n')
            else:
                f.write('\t'.join([u['name'], u['file'], '0x%08X' % a, status[a], '', '', '', 'done' if status[a] == 'native' else 'n/a', '']) + '\n')
    # ---- report
    L = ['# Conversion schedule (generated by tools/native/schedule.py)', '']
    cnt = collections.Counter(status.values())
    L.append('- registry units: %d; native (converted by a lane): %d; memory-free (nothing to convert): %d; to convert: %d' % (len(U), cnt['native'], cnt['memfree'], cnt['todo']))
    L.append('- call graph over the units to convert: %d nodes, %d static edges, %d edges seen only in the 22 sessions (function pointers and computed addresses), %d SCCs'
             % (len(todo), sum(len(v) for v in g.values()), ndyn_new, ncomp))
    selfrec = sum(1 for a in todo if a in succ[a])
    L.append('- non-trivial SCCs: %d (static and traced edges together form a DAG over the units); units that call themselves: %d' % (sum(1 for m in members.values() if len(m) > 1), selfrec))
    L.append('')
    L.append('## Waves')
    L.append('| wave | functions | convertible | blocked |')
    L.append('|---:|---:|---:|---:|')
    byw = collections.defaultdict(list)
    for a in todo:
        byw[W[a]].append(a)
    for w in sorted(byw):
        c = sum(1 for a in byw[w] if not reasons[a])
        L.append('| %d | %d | %d | %d |' % (w, len(byw[w]), c, len(byw[w]) - c))
    tot = sum(1 for a in todo if not reasons[a])
    L.append('| total | %d | %d | %d |' % (len(todo), tot, len(todo) - tot))
    L.append('')
    L.append('## Blocked, by reason (a unit counts once per reason it has)')
    rc = collections.Counter()
    first = collections.Counter()
    for a in todo:
        for k in reasons[a]:
            rc[k] += 1
        if reasons[a]:
            first[next(iter(reasons[a]))] += 1
    for k, v in rc.most_common():
        L.append('- %s: %d units (%d with it as the first reason)' % (k, v, first[k]))
    L.append('')
    L.append('Blocked units by the set of reasons they have (what clearing one reason alone would free):')
    combo = collections.Counter(tuple(sorted(reasons[a])) for a in todo if reasons[a])
    for k, v in combo.most_common(10):
        L.append('- %s only: %d units' % ('+'.join(k), v))
    L.append('')
    L.append('Top reasons in detail:')
    det = collections.Counter()
    for a in todo:
        for k, v in reasons[a].items():
            det[(k, re.sub(r'0x[0-9A-Fa-f]{6,8}', '0xADDR', re.sub(r'at \S+', 'at SITE', v)))] += 1
    for (k, v), n in det.most_common(25):
        L.append('- %d x %s: %s' % (n, k, v))
    L.append('')
    L.append('## Largest SCCs (units to convert)')
    for i in sorted(members, key=lambda i: -len(members[i]))[:10]:
        if len(members[i]) < 2:
            break
        ms = sorted(members[i])
        L.append('- S%d: %d units (%s%s), wave %d' % (i, len(ms), ', '.join(U[a]['name'] for a in ms[:8]), ' ...' if len(ms) > 8 else '', wave_c[i]))
    L.append('')
    L.append('SCC sizes: ' + ', '.join('%d x%d' % (k, v) for k, v in sorted(collections.Counter(len(m) for m in members.values()).items())))
    open(os.path.join(HERE, 'schedule.md'), 'w').write('\n'.join(L) + '\n')
    print('\n'.join(L))


if __name__ == '__main__':
    main()
