#!/usr/bin/env python3
"""tools/refactor/statemap.py -- address inventory and state-map seed (docs/130).

Input: the access table of scan.py and the integer macros of defines.py (run them first, or pass
--scan to run both). Output:
  data/address_inventory.tsv   one row per (region, offset, width): every RDRAM field the game C
                               touches, its access types, read/write, and every function doing it
  data/pointer_fields.tsv      fields reached through a pointer loaded from a known address
                               (*[0x8017A4E4]+8) or through a typed parameter (decomp struct comment)
  data/conflicts.tsv           one address with two widths or float/int (union candidates),
                               overlapping fields, name conflicts, overlay-shared addresses
  state_map.tsv                the seed: one row per field with type, struct path, name, name
                               source, confidence and evidence
  data/inventory_summary.json  the counts quoted in docs/130

Resolution steps (all on the scan's symbolic address forms):
  1. parameter resolution: a pointer parameter whose every call site (direct C calls and pp_call
     registry calls by ROM address) passes a known address / array element is replaced by it,
     to a fixed point (so car pointers passed down two levels resolve too)
  2. arrays: indexed accesses are grouped by stride; the base is the curated array
     (data/arrays.tsv) when the stride matches and the address falls in it, else the RDRAM literal
     the code wrote (anchor); anchors of one stride closer than one stride apart are one array
  3. absolute accesses that land on a field offset of a known array (element k < count, or < 8
     when the count is unknown) are folded into that field
Naming, in order (docs/121 sec. 2.5): rushtherock (data/rushtherock_names.tsv) > our code's
#defines proven by the access arithmetic > our curated array names > the port generator's
decomp struct comments (/*Struct.field*/) > the decomp's global names (include/game_globals.h,
symbol_addrs.us.txt) > unk_<addr>.
"""
import argparse, collections, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rtree

DATA = os.path.join(HERE, 'data')
SIZE = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4, 'u64': 8, 's64': 8, 'f64': 8}
OVL_LO, OVL_HI = 0x8038A400, 0x803BB380
def _find_decomp():
    """SFRush2049-decomp: $SFRUSH_DECOMP, else the nearest one in the repo or a parent directory (a worktree
    under .claude/worktrees finds the main checkout's)"""
    if os.environ.get('SFRUSH_DECOMP'):
        return os.environ['SFRUSH_DECOMP']
    d = rtree.REPO
    while d and d != os.path.dirname(d):
        if os.path.isdir(os.path.join(d, 'SFRush2049-decomp')):
            return os.path.join(d, 'SFRush2049-decomp')
        d = os.path.dirname(d)
    return os.path.join(rtree.REPO, 'SFRush2049-decomp')


DECOMP = _find_decomp()
UNK = re.compile(r'^(unk|pad|D_|field|filler|byte\d|value\d|word\d|half\d|data\d|var\d|f[0-9A-Fa-f]{2,}$|x[0-9A-Fa-f]+$|'
                 r'_?[0-9A-Fa-f]+$|s\d+$|u\d+$|off\d)', re.I)


def H(v):
    return '0x%08X' % v


def tsv(path):
    rows = []
    for line in open(path):
        if line.startswith('#') or not line.strip():
            continue
        rows.append(line.rstrip('\n').split('\t'))
    return rows[0], rows[1:]


# ---- symbolic terms ------------------------------------------------------------------------
def split_terms(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch == '[':
            depth += 1
        elif ch == ']':
            depth -= 1
        if ch == '+' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    if cur:
        out.append(cur)
    res = []
    for t in out:
        m = re.match(r'^(.*)\*(-?\d+)$', t) if not t.endswith(']') else None
        if m and not m.group(1).endswith('['):
            res.append((m.group(1), int(m.group(2))))
        else:
            res.append((t, 1))
    return res


class Acc:
    __slots__ = ('file', 'line', 'func', 'rom', 'kind', 'acc', 'cls', 'addr', 'anchor', 'stride', 'terms', 'hint',
                 'via', 'written')

    def __init__(self, r):
        (self.file, self.line, self.func, self.rom, self.kind, self.acc, self.cls, self.addr, self.anchor,
         self.stride, self.terms, self.hint) = r[:12]
        self.written = r[12] if len(r) > 12 else ''
        self.via = ''


def load_scan(path):
    hdr, rows = tsv(path)
    return [Acc(r + [''] * (13 - len(r))) for r in rows]


# ---- step 1: parameter resolution ----------------------------------------------------------
def resolve_params(accs):
    sigs = {}
    byname, byrom = collections.defaultdict(list), collections.defaultdict(list)
    for a in accs:
        if a.kind == 'sig':
            key = (a.file, a.func)
            sigs[key] = a.terms.split(',') if a.terms else []
            byname[a.func].append(key)
            if a.rom:
                byrom[a.rom.upper()].append(key)
    incoming = collections.defaultdict(list)    # (funckey, param index) -> [(caller key, arg Acc)]
    for a in accs:
        if a.kind != 'arg':
            continue
        callee = a.hint
        if callee.startswith('c:'):
            ks = byname.get(callee[2:], [])
            same = [k for k in ks if k[0] == a.file]
            ks = same or ks
        elif callee.startswith('rom:'):
            ks = byrom.get(callee[4:].upper().replace('0X', '0x'), []) or byrom.get(callee[4:], [])
        else:
            ks = []
        for k in ks:
            incoming[(k, int(a.acc))].append(((a.file, a.func), a))
    forms = {}       # (funckey, pname) -> list of (addr int, strides tuple, anchor) or None

    def arg_forms(caller, a):
        if a.cls == 'abs':
            return [(int(a.addr, 16), (), None)]
        if a.cls == 'indexed':
            st = tuple(int(x) for x in a.stride.split(',') if x)
            return [(int(a.addr, 16), st, int(a.anchor, 16) if a.anchor else None)]
        if a.cls == 'ptr':
            ts = split_terms(a.terms)
            base = [t for t, k in ts if k == 1 and t.startswith('%')]
            if len(base) != 1:
                return None
            f = forms.get((caller, base[0][1:]))
            if not f:
                return None
            extra = tuple(abs(k) for t, k in ts if t != base[0])
            return [(fa + int(a.addr), fs + extra, an) for fa, fs, an in f]
        return None

    for it in range(8):
        changed = False
        for (fk, idx), lst in incoming.items():
            ps = sigs.get(fk)
            if ps is None or idx >= len(ps):
                continue
            key = (fk, ps[idx])
            if key in forms:
                continue
            out = []
            ok = True
            for caller, a in lst:
                f = arg_forms(caller, a)
                if f is None:
                    ok = False
                    break
                out += f
            if ok and out:
                forms[key] = sorted(set(out), key=lambda x: (x[0], x[1]))[:16]
                changed = True
        if not changed:
            break
    # rewrite ptr accesses through resolved parameters
    out = []
    nres = 0
    for a in accs:
        if a.kind in ('ld', 'st') and a.cls == 'ptr':
            ts = split_terms(a.terms)
            base = [t for t, k in ts if k == 1 and t.startswith('%')]
            f = forms.get(((a.file, a.func), base[0][1:])) if len(base) == 1 else None
            if f:
                extra = tuple(abs(k) for t, k in ts if t != base[0])
                nres += 1
                for fi, (fa, fs, an) in enumerate(f):
                    b = Acc([a.file, a.line, a.func, a.rom, a.kind, a.acc, '', '', '', '', a.terms, a.hint, a.written])
                    addr = fa + int(a.addr)
                    st = fs + extra
                    b.cls = 'indexed' if st else 'abs'
                    b.addr = H(addr)
                    b.stride = ','.join(str(x) for x in sorted(st, reverse=True))
                    b.anchor = H(an) if an else ''
                    b.via = ('param-extra ' if fi else 'param ') + base[0][1:]
                    out.append(b)
                continue
        out.append(a)
    return out, nres, len(forms)


# ---- names: defines, decomp, docs ----------------------------------------------------------
PREFIXES = sorted(['RACE_G_', 'RACE_K_', 'RACE_', 'IN_A_G_', 'IN_A_', 'IN_PAD_', 'IN_REC_', 'IN_CAR_', 'IN_',
                   'HUD_A_', 'HUD_', 'OBJ_G_', 'OBJ_', 'UNL_', 'PAK_', 'CAR_', 'REC_', 'CPH_', 'CP_', 'G_', 'A_',
                   'K_', 'DM_', 'BX_', 'W2_', 'FE_', 'TRK_', 'AUD_', 'STUNT_', 'CRASH_', 'GHOST_'], key=len,
                  reverse=True)


def nice(define):
    n = define
    if n.startswith('PPS_'):
        return n[4:]          # libultra/runtime names keep their case (gScTimeEnabled)
    for p in PREFIXES:
        if n.startswith(p) and len(n) > len(p):
            n = n[len(p):]
            break
    return n.lower()


def load_decomp():
    names = {}
    gg = os.path.join(DECOMP, 'include', 'game_globals.h')
    if os.path.exists(gg):
        for line in open(gg, errors='replace'):
            m = re.match(r'\s*extern\s+([\w ]+?)\s+\**(\w+)\s*((?:\[[^\]]*\])*)\s*;\s*/\*\s*([0-9A-Fa-f]{8})', line)
            if m and not m.group(2).startswith('D_'):
                names.setdefault(int(m.group(4), 16), (m.group(2), m.group(1) + m.group(3), 'decomp include/game_globals.h'))
    sa = os.path.join(DECOMP, 'symbol_addrs.us.txt')
    if os.path.exists(sa):
        for line in open(sa, errors='replace'):
            if 'type:func' in line:
                continue
            m = re.match(r'\s*(\w+)\s*=\s*0x([0-9A-Fa-f]{8})\s*;\s*(?://\s*(.*))?', line)
            if m and not m.group(1).startswith(('D_', 'func_')):
                names.setdefault(int(m.group(2), 16), (m.group(1), (m.group(3) or '').strip(),
                                                       'decomp symbol_addrs.us.txt'))
    return names


def load_docs():
    idx = collections.defaultdict(set)
    ddir = os.path.join(rtree.REPO, 'docs')
    for f in sorted(os.listdir(ddir)):
        if not f.endswith('.md'):
            continue
        num = f.split('-')[0]
        for m in re.finditer(r'0x(80[0-7][0-9A-Fa-f]{5})\b', open(os.path.join(ddir, f), errors='replace').read()):
            idx[int(m.group(1), 16)].add(num)
    return idx


# ---- main build -----------------------------------------------------------------------------
def build(scan_path, defs_path, tree, outdir, mapout):
    accs = load_scan(scan_path)
    nsig = sum(1 for a in accs if a.kind == 'sig')
    raw = [a for a in accs if a.kind in ('ld', 'st')]
    cls0 = collections.Counter(a.cls for a in raw)
    accs, nparam_rows, nparams = resolve_params(accs)
    mem = [a for a in accs if a.kind in ('ld', 'st', 'ref')]

    # curated arrays
    _, arows = tsv(os.path.join(DATA, 'arrays.tsv'))
    curated = {}
    for r in arows:
        b, s = int(r[0], 16), int(r[1], 16)
        curated[b] = dict(base=b, stride=s, count=int(r[2]) if r[2] else None, path=r[3], struct=r[4],
                          source=r[5], evidence=r[6])
    _, rrows = tsv(os.path.join(DATA, 'rushtherock_names.tsv'))
    rock = {}
    for r in rrows:
        m = re.match(r'(\w+)(?:\[(\d+)\])?', r[2])
        rock[(int(r[0], 16), int(r[1], 16))] = dict(type=m.group(1), n=int(m.group(2) or 1), name=r[3], file=r[4],
                                                     evidence=r[5], conf=r[6] if len(r) > 6 else 'high')

    # step 2: arrays
    by_stride = collections.defaultdict(set)
    for a in mem:
        if a.cls == 'indexed':
            S = int(a.stride.split(',')[0])
            if a.anchor:
                by_stride[S].add(int(a.anchor, 16))
    canon = {}
    for S, bases in by_stride.items():
        bs = sorted(bases)
        root = None
        for b in bs:
            if root is None or b - root >= S:
                root = b
            canon[(S, b)] = root

    def place(addr, S, anchor):
        for b, c in curated.items():
            if c['stride'] == S:
                n = c['count'] or 64
                if b - S < addr < b + S * n:
                    return b, (addr - b) % S, (addr - b) // S
        if anchor is not None:
            b = canon.get((S, anchor), anchor)
            if b <= addr:
                return b, addr - b, 0
        return addr, 0, 0

    fields = {}   # key -> dict

    def field(key, **kw):
        f = fields.get(key)
        if f is None:
            f = fields[key] = dict(types=collections.Counter(), rw=set(), sites=0, funcs=collections.Counter(),
                                   hints=collections.Counter(), macros=collections.Counter(), via=set(), elems=set(),
                                   refs=collections.Counter(), **kw)
        return f

    def fname(a):
        return '%s@%s' % (a.func[3:] if a.func.startswith('pp_') else a.func, a.rom or a.file)

    nfold = 0
    for a in mem:
        if a.cls not in ('abs', 'indexed'):
            continue
        addr = int(a.addr, 16)
        if a.cls == 'indexed':
            strides = [int(x) for x in a.stride.split(',') if x]
            S = strides[0]
            base, off, k = place(addr, S, int(a.anchor, 16) if a.anchor else None)
            inner = ','.join(str(x) for x in strides[1:])
            key = ('arr', base, S, off, a.acc if a.kind != 'ref' else 'ref', inner)
            f = field(key, region='array', base=base, stride=S, off=off, inner=inner)
            if k:
                f['elems'].add(k)
        else:
            key = ('abs', addr, a.acc if a.kind != 'ref' else 'ref')
            f = field(key, region='scalar', base=addr, stride=0, off=0, inner='')
        if a.kind == 'ref':
            f['refs'][a.hint] += 1
        else:
            f['types'][a.acc] += 1
            f['rw'].add('R' if a.kind == 'ld' else 'W')
        f['sites'] += 1
        f['funcs'][fname(a)] += 1
        if a.via:
            f['via'].add(a.via)
        if a.kind != 'ref':
            for h in a.hint.split():
                if h.startswith('#'):
                    for m in h[1:].split(','):
                        f['macros'][m] += 1
                elif ':' in h:
                    for e in h.split(','):
                        k, _, sf = e.partition(':')
                        if k:
                            f['hints'][(int(k), sf)] += 1

    # array field offsets, for folding absolute accesses (step 3)
    arr_offsets = collections.defaultdict(set)
    for key, f in fields.items():
        if key[0] == 'arr':
            arr_offsets[(f['base'], f['stride'])].add(f['off'])
    fold = {}
    for key, f in list(fields.items()):
        if key[0] != 'abs':
            continue
        addr = key[1]
        best = None
        for (b, S), offs in arr_offsets.items():
            if S < 8 or addr < b:
                continue
            k, off = divmod(addr - b, S)
            c = curated.get(b)
            n = (c['count'] if c and c['count'] else 8) if c and c['stride'] == S else 8
            if k < n and (off in offs or (c and c['stride'] == S)):
                if best is None or (b in curated and best[0] not in curated):
                    best = (b, S, off, k)
        if best:
            b, S, off, k = best
            nk = ('arr', b, S, off, key[2], '')
            g = field(nk, region='array', base=b, stride=S, off=off, inner='')
            for x in ('types', 'funcs', 'hints', 'macros', 'refs'):
                g[x].update(f[x])
            g['rw'] |= f['rw']
            g['sites'] += f['sites']
            g['elems'].add(k)
            g['via'].add('abs element %d' % k)
            fold[key] = nk
            del fields[key]
            nfold += 1

    # names --------------------------------------------------------------------------------
    _, drows = tsv(defs_path)
    addr_defs = collections.defaultdict(list)
    off_defs = collections.defaultdict(list)
    for r in drows:
        v = int(r[3], 16)
        d = dict(file=r[0], line=r[1], name=r[2], value=v, comment=r[4] if len(r) > 4 else '')
        if 0x80000000 <= v < 0x80800000:
            addr_defs[v].append(d)
        elif v < 0x10000:
            off_defs[r[2]].append(d)
    decomp = load_decomp()
    docs = load_docs()

    def pick_define(cands, macros):
        if not cands:
            return None
        # shared (header) names with a comment first: file-local short names (CNT, PTR, MODE) are
        # the weakest; being seen at an access site breaks ties
        def score(d):
            return (d['file'].endswith('.h'), bool(d['comment']), len(nice(d['name'])) >= 5, d['name'] in macros,
                    macros.get(d['name'], 0), len(d['name']))
        return sorted(cands, key=score, reverse=True)[0]

    # group fields per region (array base/stride or scalar)
    regions = collections.defaultdict(list)
    for key, f in fields.items():
        regions[(f['region'], f['base'], f['stride'])].append(f)

    conflicts = []
    maprows = []
    for (region, base, S), fs in sorted(regions.items(), key=lambda x: (x[0][1], x[0][2])):
        c = curated.get(base) if region == 'array' and curated.get(base, {}).get('stride') == S else None
        # array name
        if region == 'array':
            if c:
                aname, asrc, aconf, aev = c['path'], c['source'], 'high', c['evidence']
            else:
                d = pick_define(addr_defs.get(base, []), collections.Counter())
                if d:
                    aname, asrc, aconf = nice(d['name']), 'ours %s:%s (%s)' % (d['file'], d['line'], d['name']), 'medium'
                    aev = d['comment']
                elif base in decomp:
                    aname, asrc, aconf, aev = decomp[base][0], decomp[base][2], 'low', decomp[base][1]
                else:
                    aname, asrc, aconf, aev = 'arr_%08X' % base, '', '', ''
        # merge per offset (several access types per offset)
        byoff = collections.defaultdict(list)
        for f in fs:
            byoff[(f['off'], f['inner'])].append(f)
        prev_end = None
        for (off, inner), group in sorted(byoff.items()):
            types = collections.Counter()
            rw, funcs, hints, macros, refs, via, elems = set(), collections.Counter(), collections.Counter(), \
                collections.Counter(), collections.Counter(), set(), set()
            sites = 0
            for f in group:
                types.update(f['types'])
                rw |= f['rw']
                funcs.update(f['funcs'])
                hints.update(f['hints'])
                macros.update(f['macros'])
                refs.update(f['refs'])
                via |= f['via']
                elems |= f['elems']
                sites += f['sites']
            addr = base + off
            sizes = {SIZE[t] for t in types if t in SIZE}
            size = max(sizes) if sizes else 0
            flags = []
            kinds = {('f' if t.startswith('f') else 'i') for t in types if t in SIZE}
            if len(sizes) > 1 or len(kinds) > 1:
                flags.append('union? ' + '/'.join(sorted(types)))
                conflicts.append(('width', H(addr) if region == 'scalar' else '%s+0x%X' % (H(base), off),
                                  '/'.join('%s:%d' % kv for kv in sorted(types.items())), ';'.join(sorted(funcs)[:6])))
            if OVL_LO <= addr < OVL_HI:
                flags.append('overlay range (image A and B share it)')
            if prev_end is not None and off < prev_end and size:
                flags.append('overlaps previous field')
                conflicts.append(('overlap', '%s+0x%X' % (H(base), off) if region == 'array' else H(addr),
                                  'starts inside the field before it', ';'.join(sorted(funcs)[:6])))
            if size:
                prev_end = max(prev_end or 0, off + size)
            # C type
            if not types:
                ctype = '?'
            else:
                t0 = types.most_common(1)[0][0]
                ctype = t0
                if t0 == 'blk':
                    ctype = 'u8[]'
            if not types and refs:
                ctype = '(address passed)'
            # ---- naming ----
            name = src = conf = ''
            ev = []
            rk = rock.get((base, off)) if c else None
            if c and not rk:
                for (rb, ro), rv in rock.items():
                    if rb == base and ro < off < ro + rv['n'] * SIZE[rv['type']]:
                        rk = dict(rv, idx=(off - ro) // SIZE[rv['type']])
                        break
            if rk:
                nm = rk['name'] + ('[%d]' % rk['idx'] if 'idx' in rk else ('[0]' if rk['n'] > 1 else ''))
                name, src, conf = nm, 'rushtherock ' + rk['file'], rk['conf']
                ev.append(rk['evidence'])
                if ctype not in (rk['type'], '?', '(address passed)'):
                    conf = 'low'
                    flags.append('rushtherock type %s != code %s' % (rk['type'], ctype))
            if region == 'scalar':
                d = pick_define(addr_defs.get(addr, []), macros)
            else:
                cand = [dd for m in macros for dd in off_defs.get(m, []) if dd['value'] == off and len(m) >= 4 and '_' in m]
                d = pick_define(cand, macros)
                if d is None and off == 0 and elems == set():
                    d = None
            if d:
                alts = sorted({x['name'] for x in (addr_defs.get(addr, []) if region == 'scalar' else [])} - {d['name']})
                if not name and re.match(r'^[a-z_][a-z0-9_]*$', nice(d['name'])) and not UNK.match(nice(d['name'])):
                    name = nice(d['name'])
                    src = 'ours %s:%s (%s)' % (d['file'], d['line'], d['name'])
                    strong = d['file'].endswith('.h') or (bool(d['comment']) and len(nice(d['name'])) >= 5)
                    conf = 'high' if (d['name'] in macros or region == 'scalar') and strong else 'medium'
                else:
                    ev.append('ours: %s (%s:%s)' % (d['name'], d['file'], d['line']))
                if d['comment']:
                    ev.append('"%s"' % d['comment'][:100])
                if len(alts) > 0:
                    ev.append('also named ' + ','.join(alts[:6]))
                    if len({nice(x) for x in alts} | {nice(d['name'])}) > 1:
                        conflicts.append(('name', H(addr), ' / '.join([d['name']] + alts[:8]), ''))
            # port generator comments `K /*Struct.field*/`: usable when K is this field's offset
            exact, inside = collections.Counter(), collections.Counter()
            here = off if region == 'array' else addr
            for (k, sf), n in hints.items():
                fld = sf.split('.')[-1]
                if UNK.match(fld):
                    continue
                if k == here:
                    exact[sf] += n
                elif region == 'array' and size and 0 < here - k <= 32 and (here - k) % size == 0:
                    inside['%s[%d]' % (sf, (here - k) // size)] += n
            hc = exact or inside
            if hc:
                h = hc.most_common(1)[0][0]
                fld = h.split('.', 1)[1]
                if not name:
                    name = fld
                    src = 'decomp struct field %s (port generator comment)' % h
                    # decomp drafts name fields per file: medium only when two or more independent
                    # struct drafts give this field the same name at this exact offset
                    structs = {k_.split('.')[0] for k_ in exact if k_.split('.', 1)[1] == fld}
                    conf = 'medium' if (exact and len(exact) == 1 and len(structs - {''}) >= 2) else 'low'
                    if len(hc) > 1:
                        ev.append('other decomp names ' + ','.join(x for x, _ in hc.most_common()[1:4]))
                else:
                    ev.append('decomp field %s' % h)
            if region == 'scalar' and addr in decomp:
                dn, dt, ds = decomp[addr]
                if not name:
                    name, src, conf = dn, ds, 'low'
                    ev.append('decomp: %s' % dt[:80])
                elif dn.lower() != name.lower():
                    ev.append('decomp name %s' % dn)
            if region == 'array' and off == 0 and not inner and base in decomp and not name:
                ev.append('decomp array name %s' % decomp[base][0])
            if region == 'array' and not c and addr in decomp and off:
                ev.append('decomp names %s %s (inside an array record)' % (H(addr), decomp[addr][0]))
            if region == 'array' and c and (base + off) in decomp:
                ev.append('decomp global %s at %s is element 0 of this array' % (decomp[base + off][0], H(base + off)))
            if not name:
                name = 'unk_%X' % (off if region == 'array' else addr)
                src, conf = '', ''
            # struct path
            if region == 'array':
                path = '%s[i].%s' % (aname, name)
                if inner:
                    path += '[j]'
                if not c:
                    ev.insert(0, 'array %s stride 0x%X%s' % (H(base), S, (' (' + asrc + ')') if asrc else ''))
            else:
                path = name
            dl = sorted(docs.get(addr, set()) | (docs.get(base, set()) if region == 'array' and off == 0 else set()))
            if dl:
                ev.append('docs ' + ','.join('docs/%s' % x for x in dl[:4]))
            if elems:
                ev.append('absolute accesses to element(s) %s' % ','.join(str(x) for x in sorted(elems)[:8]))
            if via:
                vs = sorted(v for v in via if v.startswith('param'))
                if vs:
                    ev.append('via ' + ','.join(vs[:3]))
            fl = sorted(funcs)
            fev = ';'.join(fl[:5]) + (' (+%d more)' % (len(fl) - 5) if len(fl) > 5 else '')
            maprows.append(dict(
                addr=H(addr) if region == 'scalar' else '%s+0x%X' % (H(base), off),
                region=region, base=H(base), stride='0x%X' % S if S else '', off='0x%X' % off,
                inner=inner, size=size, ctype=ctype, types='/'.join('%s:%d' % kv for kv in sorted(types.items())),
                rw=''.join(sorted(rw)), sites=sites, nfuncs=len(funcs), funcs=';'.join(fl), path=path, name=name,
                src=src, conf=conf, evidence=' | '.join([fev] + ev), flags='; '.join(flags),
                refs=';'.join('%s:%d' % kv for kv in refs.most_common(5))))

    # one proposed path per field: a name used for two different scalars gets the address appended
    seen = collections.defaultdict(list)
    for r in maprows:
        if r['region'] == 'scalar':
            seen[r['path']].append(r)
    for pth, rs in seen.items():
        if len(rs) > 1:
            conflicts.append(('dup-name', pth, ' '.join(r['addr'] for r in rs), ''))
            for r in rs:
                if r['conf']:
                    r['name'] = r['path'] = '%s_%s' % (r['name'], r['addr'][4:])
                    r['flags'] = (r['flags'] + '; ' if r['flags'] else '') + 'name shared with another address'
                    if r['conf'] == 'high':
                        r['conf'] = 'medium'

    # name conflicts between arrays: one curated base also named differently elsewhere
    for b, c in curated.items():
        names = sorted({d['name'] for d in addr_defs.get(b, [])})
        if len({nice(n) for n in names}) > 2:
            conflicts.append(('name', H(b), ' / '.join(names[:10]), 'array %s' % c['path']))

    # ---- pointer fields --------------------------------------------------------------------
    ptrf = collections.defaultdict(lambda: dict(types=collections.Counter(), funcs=set(), hints=collections.Counter()))
    for a in mem:
        if a.kind == 'ref' or a.cls not in ('ptrglob', 'ptr'):
            continue
        ts = split_terms(a.terms)
        if a.cls == 'ptrglob':
            base = [t for t, k in ts if k == 1 and t.startswith('*[')]
            src = base[0] if len(base) == 1 else a.terms
            if not re.match(r'^\*\[0x80[0-7][0-9A-F]{5}\]$', src):
                src = '*[computed]'
        else:
            hs = [e.partition(':')[2] for h in a.hint.split() if ':' in h and not h.startswith('#') for e in h.split(',')]
            st = hs[-1].split('.')[0] if hs and hs[-1].split('.')[0] else ''
            if not st:
                continue
            src = 'struct ' + st
        key = (src, int(a.addr), a.acc)
        p = ptrf[key]
        p['types'][a.acc] += 1
        p['funcs'].add(fname(a))
        for h in a.hint.split():
            if ':' in h and not h.startswith('#'):
                for e in h.split(','):
                    p['hints'][e] += 1

    # function addresses passed as arguments (registration, callbacks) are code, not state
    funcaddrs = set()
    for line in open(os.path.join(rtree.REPO, 'tools', 'coverage', 'data', 'levels.tsv')):
        t = line.split('\t')
        if len(t) > 2 and t[1].startswith('0x'):
            funcaddrs.add(t[1].upper())
    ncode = sum(1 for r in maprows if r['region'] == 'scalar' and r['ctype'] == '(address passed)'
                and r['addr'].upper() in funcaddrs)
    maprows = [r for r in maprows if not (r['region'] == 'scalar' and r['ctype'] == '(address passed)'
                                          and r['addr'].upper() in funcaddrs)]
    os.makedirs(outdir, exist_ok=True)
    with open(os.path.join(outdir, 'address_inventory.tsv'), 'w') as o:
        o.write('# GENERATED by tools/refactor/statemap.py (docs/130): every RDRAM field the production game C '
                'touches, one row per field offset.\n')
        o.write('addr\tregion\tbase\tstride\toffset\tinner_stride\tsize\ttypes\trw\tsites\tnfuncs\taddr_escapes_to\t'
                'functions\n')
        for r in maprows:
            o.write('\t'.join(str(r[k]) for k in ('addr', 'region', 'base', 'stride', 'off', 'inner', 'size', 'types',
                                                   'rw', 'sites', 'nfuncs', 'refs', 'funcs')) + '\n')
    with open(os.path.join(outdir, 'pointer_fields.tsv'), 'w') as o:
        o.write('# GENERATED by tools/refactor/statemap.py: fields reached through a pointer (not yet typed).\n')
        o.write('# via: *[ADDR] = pointer loaded from ADDR; struct S = the decomp struct type the port generator '
                'named in a comment; *[computed] = pointer from a computed address\n')
        o.write('via\toffset\tacc\tsites\thints\tfunctions\n')
        for (src, off, acc), p in sorted(ptrf.items(), key=lambda x: (x[0][0], x[0][1], x[0][2])):
            o.write('%s\t%d\t%s\t%d\t%s\t%s\n' % (src, off, acc, sum(p['types'].values()),
                                                  ','.join(h for h, _ in p['hints'].most_common(3)),
                                                  ';'.join(sorted(p['funcs'])[:8]) +
                                                  (' (+%d)' % (len(p['funcs']) - 8) if len(p['funcs']) > 8 else '')))
    with open(os.path.join(outdir, 'conflicts.tsv'), 'w') as o:
        o.write('# GENERATED by tools/refactor/statemap.py: candidate unions (two widths / float+int at one '
                'address), overlapping fields, name conflicts.\n')
        o.write('kind\twhere\twhat\tfunctions\n')
        for c_ in sorted(set(conflicts)):
            o.write('\t'.join(c_) + '\n')
    with open(mapout, 'w') as o:
        o.write('# tools/refactor/state_map.tsv -- state-map SEED (docs/121 sec. 5 phase 0, docs/130). GENERATED '
                'by tools/refactor/statemap.py from the libclang access scan; curated inputs in tools/refactor/data/.\n')
        o.write('# addr: scalar address, or array base+offset (record 0). size/c_type from the widths the code uses '
                '(types = every accessor with its site count). confidence: high = name from rushtherock with doc '
                'evidence, or from our #define proven by the access arithmetic; medium = our define not seen at the '
                'site, or one decomp struct-field comment; low = decomp global name / conflicting hints; blank = '
                'unnamed (unk_). evidence: functions (name@ROM) | further support.\n')
        o.write('addr\tsize\tc_type\ttypes\trw\tstruct_path\tname\tname_source\tconfidence\tevidence\tflags\n')
        for r in maprows:
            o.write('\t'.join(str(r[k]).replace('\t', ' ') for k in
                              ('addr', 'size', 'ctype', 'types', 'rw', 'path', 'name', 'src', 'conf', 'evidence',
                               'flags')) + '\n')

    # ---- summary ----------------------------------------------------------------------------
    after = collections.Counter()
    for a in accs:
        if a.kind in ('ld', 'st'):
            after['param' if a.via else a.cls] += 1
    # count param-resolved by original rows (one row can expand to several forms)
    n_ldst = len(raw)
    s = dict(
        files=len({a.file for a in raw}), functions=nsig, access_sites=n_ldst, ref_sites=sum(1 for a in mem if a.kind == 'ref'),
        classes_before=dict(cls0), param_resolved_sites=nparam_rows, params_resolved=nparams,
        resolved_sites=cls0['abs'] + cls0['indexed'] + nparam_rows,
        unresolved_sites=cls0['ptr'] + cls0['ptrglob'] + cls0['opaque'] - nparam_rows,
        stack_sites=cls0['stack'],
        distinct_abs_addresses=len({int(a.addr, 16) for a in raw if a.cls == 'abs'}),
        fields=len(maprows), arrays=len({(r['base'], r['stride']) for r in maprows if r['region'] == 'array'}),
        scalars=sum(1 for r in maprows if r['region'] == 'scalar'), folded_abs_into_arrays=nfold,
        named=collections.Counter(r['conf'] or 'unnamed' for r in maprows),
        name_sources=collections.Counter((r['src'].split()[0] if r['src'] else 'unnamed') for r in maprows),
        conflicts=collections.Counter(c_[0] for c_ in set(conflicts)),
        pointer_fields=len(ptrf), code_address_args_dropped=ncode)
    json.dump(s, open(os.path.join(outdir, 'inventory_summary.json'), 'w'), indent=1, sort_keys=True)
    return s


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default=os.path.join(rtree.REPO, 'gamecore'))
    ap.add_argument('--accesses', help='scan.py output (default: run scan.py into --work)')
    ap.add_argument('--defines', help='defines.py output (default: run defines.py into --work)')
    ap.add_argument('--manifest', help='merge.py manifest.tsv for scan.py')
    ap.add_argument('--work', default=os.path.join(os.environ.get('TMPDIR', '/tmp'), 'refactor-work'))
    ap.add_argument('--outdir', default=DATA)
    ap.add_argument('--map', default=os.path.join(HERE, 'state_map.tsv'))
    o = ap.parse_args()
    os.makedirs(o.work, exist_ok=True)
    acc = o.accesses or os.path.join(o.work, 'accesses.tsv')
    dfs = o.defines or os.path.join(o.work, 'defines.tsv')
    if not o.accesses:
        cmd = [sys.executable, os.path.join(HERE, 'scan.py'), '--tree', o.tree, '--out', acc]
        if o.manifest:
            cmd += ['--manifest', o.manifest]
        subprocess.run(cmd, check=True)
    if not o.defines:
        subprocess.run([sys.executable, os.path.join(HERE, 'defines.py'), '--tree', o.tree, '--out', dfs], check=True)
    s = build(acc, dfs, os.path.abspath(o.tree), o.outdir, o.map)
    print(json.dumps(s, indent=1, sort_keys=True))


if __name__ == '__main__':
    main()
