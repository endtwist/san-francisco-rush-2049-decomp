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
  opaque     no access with a non-linear address expression that is not a mechanical class (opaque_rules.py: the row becomes the
             pointer check of its base: variable, global pointer word, record pointer field, literal table)
  escape     no literal N64 address (or pointer variable) passed to a callee that cannot take a native pointer. Coexistence rule
             (plans/native-conversion.md): the native branch holds end-state code and a callee changes signature in the same
             branch, so a callee that is native, memory-free, or a convertible unit of an earlier-or-same wave is fine; a callee that
             is itself blocked blocks the caller (fixed point). Host / runtime / ROM-only callees: callee_interfaces.tsv (native,
             platform, scalar clear it; dispatch clears it when every observed target is convertible). State macros LD()/ST()
             are accesses, not calls. A function defined in the unit's own file is the unit's helper.
  audit      the unit's address-audit rows have a native replacement and are not of a class that needs a design decision
             (DMA_CACHE_SEG, SYNC_LOCK, ALLOC_ORDER) unless design_decisions.tsv decided it (drop the op, direct call, platform layer)
  Pointer types also come from pointer_types_extra.tsv (pointer_typing.py: trace votes, interior-base shapes, placeholder names).
  Regenerate everything: tools/native/unblock.sh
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


def analyze():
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
        if st.name.endswith('_t'):
            typed_structs.add(st.name[:-2])       # the record type `rec14` has the native struct `rec14_t`
    ptr_words = {}
    for r in M.live_roots:
        if r.struct is None and r.ctype == 'ptr':
            ptr_words[r.base] = r.target or r.ptype        # a model struct, a scalar (`u16`) or a loader type (`ext:NlProfile`)
    for r in M.live_roots:
        if r.struct is not None:
            for m in r.struct.members:
                if m.ctype == 'ptr':
                    for e in range(r.count if r.array else 1):
                        ptr_words[r.base + e * (r.stride if r.array else 0) + m.off] = m.target or m.ptype
    # ---- pointer variable types
    ptype = {}
    prow = {}
    for r in read_tsv(os.path.join(ROOT, 'tools', 'refactor', 'data', 'pointer_types.tsv')):
        ptype[(r['function'], r['variable'])] = r['record_type']
        prow[(r['function'], r['variable'])] = r
    # pointer types of tools/native/pointer_types_extra.tsv (pointer_typing.py): trace + static flow evidence the
    # refactor table does not carry; function, variable, record_type, source, evidence
    extra_path = os.path.join(HERE, 'pointer_types_extra.tsv')
    if os.path.exists(extra_path):
        for r in read_tsv(extra_path):
            if not ptype.get((r['function'], r['variable'])) or ptype[(r['function'], r['variable'])].endswith('+*'):
                ptype[(r['function'], r['variable'])] = r['record_type']
            if r['kind'] != 'native':
                typed_structs.add(r['record_type'])        # a placeholder or shape struct of game/native/ptr_placeholders.h
    ptr_gaps = collections.defaultdict(dict)       # unit -> (function, variable) -> (type in the table, cause)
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
        for k in sorted(uf[a]):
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
    # design decisions (design_decisions.tsv): what each DMA_CACHE_SEG / SYNC_LOCK / ALLOC_ORDER unit becomes
    decisions = {}
    dpath = os.path.join(HERE, 'design_decisions.tsv')
    if os.path.exists(dpath):
        for r in read_tsv(dpath):
            decisions[(r['function'], r['subcategory'])] = r
    platform_units = {fn for (fn, sub), r in decisions.items() if r['decision'] == 'platform'}
    for a, u in U.items():
        if u['native']:
            status[a] = 'native'
            continue
        if u['name'] in platform_units:
            status[a] = 'platform'
            continue
        rows = [r for k in sorted(uf[a]) for r in rows_of.get(k, [])]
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
                d = decisions.get((name, r['subcategory'] or r['slice_category']))
                if d and d['decision'] in ('drop', 'direct-call', 'platform'):
                    continue            # decided: the audit's native replacement is mechanical (drop the op / call directly)
                out.append('audit %s (%s)%s' % (r['class'], r['subcategory'] or r['slice_category'], (': ' + d['decision'] + ', ' + d['rule'][:80]) if d else ''))
        return out
    # ---- opaque rules (tools/native/opaque_rules.py): classes of non-linear address expressions that are mechanical rewrites
    opq, opq_glob = {}, {}
    if os.path.exists(os.path.join(HERE, 'opaque_classes.tsv')):
        for r_ in read_tsv(os.path.join(HERE, 'opaque_classes.tsv')):
            opq[r_['key']] = r_
        if os.path.exists(os.path.join(HERE, 'opaque_globals.tsv')):
            for r_ in read_tsv(os.path.join(HERE, 'opaque_globals.tsv')):
                opq_glob[r_['expr']] = int(r_['addr'], 16)

    def glob_typed(wa):
        rt = ptype.get(('*', '*[0x%08X]' % wa))
        return bool(rt) and rt.split('+')[0] in typed_structs

    def opq_key(r):
        return '%s:%s:%s:%s:%s' % (r['file'], r['line'], r['kind'], r['acc'], r['terms'])
    roots_by_name = {}
    for r_ in M.live_roots:
        roots_by_name.setdefault(r_.name, r_)

    structs_by_name = {st_.name: st_ for st_ in M.structs}

    def rec_ptr_typed(root, fld):
        # a decided row (pointer_decided.tsv / pointer_types_hand.tsv) for the word, else the pointer member of the root's struct (or of the
        # struct of a record type, `rec13` -> rec13_t, `ghost_44024` -> the struct the record lives in) with a target (a model struct, a
        # scalar or an `ext:` loader type)
        rt = ptype.get(('*', '%s.%s' % (root, fld)))
        if rt and rt.split('+')[0] in typed_structs:
            return True
        r_ = roots_by_name.get(root)
        st_ = r_.struct if (r_ is not None and r_.struct is not None) else (structs_by_name.get(root) or structs_by_name.get(root + '_t'))
        if st_ is None:
            return False
        return any(m.name == fld and m.ctype == 'ptr' and (m.target or m.ptype) for m in st_.members)

    def chk_var(a, u, r, t, why):
        """a pointer variable that is dereferenced needs a record type with a native struct"""
        # pointer_types.tsv names the function as the C function (pp_<name> for a generated port)
        rt = None
        for fk in (r['func'], r['func'][3:] if r['func'].startswith('pp_') else 'pp_' + r['func'], u['name'], 'pp_' + u['name']):
            rt = ptype.get((fk, t))
            if rt:
                break
        base = (rt or '').split('+')[0]
        if base.startswith('hint:'):       # a hinted type counts once the model has a struct of that name (the spec's internal_state, ct_data_s)
            base = base[5:]
        if not rt or rt.endswith('+*') or (base not in typed_structs and not rt.startswith('stack')):
            why.setdefault('pointer', 'pointer variable %s has no record type (%s)' % (t, rt or 'unknown'))
            fname = r['func']
            pr = prow.get((fname, t)) or prow.get((u['name'], t)) or prow.get(('pp_' + u['name'], t)) or {}
            cause = 'interior' if rt and rt.endswith('+*') else 'nostruct' if rt else ('mixed' if pr.get('source') == 'mixed' else 'unknown')
            ptr_gaps[a][(fname, t)] = (rt or '', cause)
    local = {}
    for a in todo:
        u = U[a]
        why = collections.OrderedDict()
        rows = [r for k in sorted(uf[a]) for r in rows_of.get(k, [])]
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
                    oc = opq.get(opq_key(r))
                    if oc and oc['class'] == 'mech':
                        # a mechanical class of opaque_rules.py: the row is the pointer check of its base
                        bk, _, bv = oc['base'].partition(':')
                        if bk == 'var':
                            chk_var(a, u, r, bv, why)
                        elif bk == 'glob':
                            wa = opq_glob.get(bv)
                            if wa is None or ((wa not in ptr_words or ptr_words[wa] is None) and not glob_typed(wa)):
                                why.setdefault('pointer', 'pointer loaded from %s has no typed target' % (('0x%08X' % wa) if wa else bv))
                                ptr_gaps[a][('*', '*[%s]' % (('0x%08X' % wa) if wa else bv))] = ('', 'global')
                        elif bk == 'rec':
                            root, _, fld = bv.partition(':')
                            if not rec_ptr_typed(root, fld):
                                why.setdefault('pointer', 'pointer field %s.%s has no typed target' % (root, fld))
                                ptr_gaps[a][('*', '%s.%s' % (root, fld))] = ('', 'global')
                        elif bk == 'field':
                            vname, _, off = bv.partition(':')
                            chk_var(a, u, r, vname, why)
                        elif bk == 'abs':
                            ad = int(bv, 16) & 0x1FFFFFFF
                            if ad < 0x800000 and not kind[ad]:
                                why.setdefault('access', 'literal address %s has no member' % bv)
                    else:
                        why.setdefault('opaque', 'non-linear address expression at %s:%s' % (r['file'], r['line']))
                elif c == 'ptr':
                    for t in re.findall(r'%(\w+)', r['terms']):
                        chk_var(a, u, r, t, why)
                elif c == 'ptrglob':
                    m = re.search(r'\*\[(0x[0-9A-Fa-f]+)\]', r['terms'] or '')
                    if m:
                        wa = int(m.group(1), 16)
                        if (wa not in ptr_words or ptr_words[wa] is None) and not glob_typed(wa):
                            why.setdefault('pointer', 'pointer loaded from 0x%08X has no typed target' % wa)
                            ptr_gaps[a][('*', '*[0x%08X]' % wa)] = ('', 'global')
        # escapes: literal addresses passed to callees
        for r in rows:
            if r['kind'] == 'ref' and not r['hint'] and r['cls'] in ('abs', 'indexed'):
                # LD(x) / ST(x, v) state-macro accesses: the accessor is a _Generic selection the scan cannot name, so it
                # reports the access as an address argument of an unnamed call. It is an access, not an escape: the address
                # needs a member (the `access` check), nothing else.
                try:
                    ad = int(r['addr'], 16) & 0x1FFFFFFF
                except ValueError:
                    continue
                if ad < 0x800000 and not kind[ad]:
                    why.setdefault('access', 'literal address 0x%08X (state macro) has no member' % (ad | 0x80000000))
                continue
            if r['kind'] in ('ref', 'arg') and r['cls'] in ('abs', 'indexed', 'ptr', 'ptrglob'):
                callee = r['hint'] if r['kind'] == 'ref' else r['hint']
                callee = callee or r['written']
                if r['kind'] == 'ref' and callee in ('pp_call_i', 'pp_call_v', 'pp_call_f'):
                    # the scan reports a call through a rom_<name> / registry wrapper twice: an `arg` row whose hint is the callee
                    # (rom:0xADDR, judged below with that callee's own verdict) and this `ref` row named after the registry call.
                    # Every such `ref` row (1651 of 1651) has the `arg` row at the same line and address: the target is a literal
                    # address, not a computed one, so there is no dispatch to judge here.
                    if any(q['kind'] == 'arg' and q['addr'] == r['addr'] and q['line'] == r['line'] and q['file'] == r['file'] and q['hint'].startswith('rom:') for q in rows):
                        continue
                elif r['kind'] == 'ref' and callee == 'indirect':
                    # an address passed to a call through a computed target: judged by that site's static target set (dispatch_sites.tsv)
                    callee = 'dispatch@%s:%s' % (r['file'], r['line'].split(':')[0])
                local.setdefault(a, []).append((r['kind'], callee, r['addr']))
        for s in audit_reasons(u['name']):
            why.setdefault('design' if not s.startswith('audit ' + '$') and 'no native replacement' not in s else 'audit', ('design: ' + s) if 'no native replacement' not in s else s)
        reasons[a] = why
    # ---- escape check. A literal address (or pointer variable) passed to a callee is an escape unless the callee takes a native
    # pointer. Coexistence rule (plans/native-conversion.md): the native branch holds end-state code and every callee changes
    # signature in the same branch, so a callee that is native, memory-free, or convertible in the same or an earlier wave is fine;
    # the callee's own verdict is what counts (fixed point below). Host / runtime / ROM-only callees are looked up in
    # tools/native/callee_interfaces.tsv (callee_interfaces.py): a disposition that gives them a native-pointer interface
    # (native, platform, scalar) clears the escape; keep / convert / helper keep it.
    iface = {}
    ipath = os.path.join(HERE, 'callee_interfaces.tsv')
    if os.path.exists(ipath):
        for r in read_tsv(ipath):
            iface[r['callee']] = r
    NONBLOCK = {'native', 'platform', 'scalar'}
    fnames = {a: {f for (_fl, f) in uf[a]} for a in todo}

    def callee_class(a, callee):
        """-> (class, key, unit address or None); class: internal | host | rom | unit"""
        if callee.startswith('dispatch@'):
            return 'dispatch', callee[9:], None
        nm = callee[2:] if callee.startswith('c:') else callee
        if nm and (nm in fnames[a] or ('pp_' + nm) in fnames[a] or (nm.startswith('pp_') and nm[3:] in fnames[a])):
            return 'internal', nm, None
        v = c_unit.get(nm) or c_unit.get('pp_' + nm) or byname.get(nm)
        if v is None:
            m = re.match(r'rom:(0x[0-9A-Fa-f]+)', callee)
            v = int(m.group(1), 16) if m else None
        if v is None:
            # a host / runtime function (memcpy, pp_*, gc_*, os*) keeps taking addresses unless callee_interfaces.tsv says otherwise;
            # any other name is a helper function of another file (not a registry unit): not checked here (it converts with its file)
            if re.match(r'^(pp_|gc_|mem|str|os[A-Z]|__)', nm) or not nm:
                return 'host', nm or '<unresolved>', None
            return 'helper', nm, None
        if v not in U:
            return 'rom', '0x%08X' % v, v
        return 'unit', U[v]['name'], v

    # static target sets of the computed call sites: tools/native/dispatch_sites.tsv (dispatch_sites.py): file:line -> target addresses
    dsites = {}
    dpath2 = os.path.join(HERE, 'dispatch_sites.tsv')
    if os.path.exists(dpath2):
        for r in read_tsv(dpath2):
            if r['form'] == 'computed':
                dsites.setdefault(r['site'], set()).update(int(t, 16) for t in r['static_targets'].split(',') if t.strip())

    # names of the hand ports / ROM-only functions that are not registry units: `{ "name", 0xADDRu, ...` of the PPPortInfo records
    hand_names = {}
    for dp, dn, fs_ in os.walk(GAME):
        if os.path.relpath(dp, GAME).startswith(('native', 'tests')):
            continue
        for f_ in fs_:
            if f_.endswith('.c'):
                for m_ in re.finditer(r'PPPortInfo\s+\w+\s*=\s*\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]{8})u', open(os.path.join(dp, f_), errors='replace').read()):
                    hand_names.setdefault(int(m_.group(2), 16), m_.group(1))

    def blocked_targets(site):
        """names of the static targets of a computed call that cannot take / give native pointers yet; a site without a recorded
        target set is `<no static target set>`"""
        tg = dsites.get(site)
        if not tg:
            return ['<no static target set>']
        bad = []
        for t in sorted(tg):
            if t in U:
                if status[t] in ('native', 'memfree', 'platform') or (t in conv and conv[t]):
                    continue
                bad.append(U[t]['name'])
            else:
                row = iface.get('0x%08X' % t)
                if not (row and row['disposition'] in NONBLOCK):
                    bad.append(hand_names.get(t, 'ROM-only 0x%08X' % t))
        return bad

    def dispatch_ok(a):
        tg = ind_edges.get(a, set())
        return bool(tg) and all(status.get(t) in ('native', 'memfree', 'platform') or (t in conv and conv[t]) for t in tg)

    changed = True
    rounds = 0
    while changed and rounds < 30:
        changed = False
        rounds += 1
        for a in todo:
            if 'escape' in reasons[a]:
                reasons[a].pop('escape')
            for kind_, callee, addr in local.get(a, []):
                cls, key, v = callee_class(a, callee)
                if cls in ('internal', 'helper'):
                    continue
                if cls == 'dispatch':
                    bad = blocked_targets(key)
                    if bad:
                        reasons[a].setdefault('escape', 'address %s passed to a computed call at %s whose targets are blocked: %s' % (addr, key, ', '.join(bad)))
                    continue
                if cls in ('host', 'rom'):
                    row = iface.get(key)
                    disp = row['disposition'] if row else 'keep'
                    if disp in NONBLOCK:
                        continue
                    if disp == 'dispatch' and dispatch_ok(a):
                        continue
                    what = ('ROM-only function %s' % key) if cls == 'rom' else key
                    reasons[a].setdefault('escape', 'address %s passed to %s (%s)' % (addr, what, ('disposition %s' % disp) if row else 'no native interface'))
                    continue
                if status[v] in ('native', 'memfree', 'platform'):
                    continue
                if reasons.get(v) or W[v] > W[a]:
                    reasons[a].setdefault('escape', 'address %s passed to %s, which is %s' % (addr, U[v]['name'], 'not convertible' if reasons.get(v) else 'in a later wave'))
            ok = not reasons[a]
            if ok != conv.get(a):
                conv[a] = ok
                changed = True
    # ---- every escape site (all of them, not the first per unit), for the callee interface table
    esc_sites = collections.defaultdict(lambda: collections.defaultdict(set))   # callee key -> class -> units
    for a in todo:
        for kind_, callee, addr in local.get(a, []):
            cls, key, v = callee_class(a, callee)
            if cls != 'internal' and not (cls == 'unit' and status[v] != 'todo'):
                esc_sites[key][cls].add(a)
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
                f.write('\t'.join([u['name'], u['file'], '0x%08X' % a, status[a], '', '', '', 'done' if status[a] == 'native' else 'platform' if status[a] == 'platform' else 'n/a', '']) + '\n')
    # ---- report
    L = ['# Conversion schedule (generated by tools/native/schedule.py)', '']
    cnt = collections.Counter(status.values())
    L.append('- registry units: %d; native (converted by a lane): %d; memory-free (nothing to convert): %d; platform layer (design_decisions.tsv, leave the schedule): %d; to convert: %d' % (len(U), cnt['native'], cnt['memfree'], cnt['platform'], cnt['todo']))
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
    # computed call sites (dispatch_sites.tsv): the static target set of each and the targets that are blocked units, by name
    L.append('## Computed calls (dispatch_sites.tsv)')
    ndisp = sum(1 for a in todo for r_ in reasons[a].values() if 'passed to pp_call_' in r_)
    L.append('- reasons of the form `passed to pp_call_i/_v/_f (disposition dispatch)`: %d; literal registry calls are judged with their callee, computed ones with the static target set of their site' % ndisp)
    for site in sorted(dsites):
        tg = sorted(dsites[site])
        bad = blocked_targets(site)
        L.append('- %s: %d static target(s) (%s)%s' % (site, len(tg), ', '.join(U[t]['name'] if t in U else hand_names.get(t, 'ROM-only 0x%08X' % t) for t in tg),
                                                    '; blocked: ' + ', '.join(bad) if bad else '; all convertible'))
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
    return dict(U=U, status=status, todo=todo, W=W, reasons=reasons, local=local, esc_sites=esc_sites, rows_of=rows_of, uf=uf, ptype=ptype,
                typed_structs=typed_structs, ptr_gaps=ptr_gaps, prow=prow, ptr_words=ptr_words, kind=kind, byname=byname, c_unit=c_unit, report=L, succ=succ, M=M)


def main():
    print('\n'.join(analyze()['report']))


if __name__ == '__main__':
    main()
