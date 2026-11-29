#!/usr/bin/env python3
"""tools/refactor/gen_state_h.py -- phase 2: the typed state header and the rewrite table.

Reads tools/refactor/state_map.tsv (names, paths, types) joined with tools/refactor/data/address_inventory.tsv
(region, base, stride, offset, inner stride of every field the production code touches) and writes

  game/runtime/state.h                 one C struct per state object, explicit padding, placed at its ROM address by a
                                       macro (#define cars ((cars_t *)0x8014A250u)), _Static_assert on every size
                                       and field offset (the N64-portable rule of references/code-conventions.md), and the LD / ST
                                       accessors: the field lvalue -> its RDRAM address -> pp_ld_<t> / pp_st_<t>
  tools/refactor/data/field_table.tsv  one row per inventory field: the template the rewriter pass (rush-rewrite
                                       --passes=fieldrw) turns a pp_ld_* / pp_st_* call into, or why the field stays raw

  python3 tools/refactor/gen_state_h.py --check               the frozen header against its inputs (below); exit 0 iff it holds
  python3 tools/refactor/gen_state_h.py --check-regenerate    the files equal what the generator writes from the working tree
  python3 tools/refactor/gen_state_h.py --regenerate          write the three files from the working tree

Since the native conversion state.h, field_table.tsv and state_macros.tsv are frozen: the generator does not reproduce them,
and --regenerate would make them worse. No game unit includes state.h any more: it is the address view of the reference
layout for the call registry, the oracles and the recording and test builds (game/runtime/pp_registry.c, shims/shim_oracle.c,
shims/test_shims_prod.c, game/boot/test/audio_adapters.c, tools/render/rdl_live_check.c), and field_table.tsv is the template
of the fieldrw rewrite of pp_ld_* / pp_st_* calls, which the game no longer has. The generator's output stopped matching for
two reasons:
  - one of its inputs is every identifier and macro of game/ (the name clash check), and the native conversion rewrote game/.
    At the merge of native/rest2-L03 (83cfc90a1) the macro `flags` of game/physics/car_physics.h went, so a regenerate adds
    the `flags` members the check had kept raw (vi_mgr_thread_t grows from 0xC to 0x10 bytes); later native names give
    names like frame_ticks a g_ prefix;
  - the header was then renamed in place (e2fbda4ce, 6b02d8a8b, c503d32d0, 65faa55d7, d1369059a) and given pp_mem.h by hand
    (ed0812185), with names that are not all in state_map.tsv or names_s2.tsv: a regenerate brings back about 35 placeholder
    names (pool_0354C4, pl_3a0, page_3BA804, ...) that the readability gate counts.
--check checks what has to hold for the frozen header: every typed macro and every member of state.h has a row in
state_map.tsv at its address with its type (an array member: at one of its elements), and state.h compiles on its own with
its _Static_asserts. field_table.tsv is not checked: the in-place renames went into state.h only, so its templates still
carry the older names (ticks_02EB98, pool_0354C4), and it has no consumer left. --check-regenerate last passed on main at
73e5d9219 (and at the reference build c6757b7a8).

Only fields with a real name (no unk_ in the path or name) become members. A field the C struct cannot hold
(overlap with a better-used member, a second width, a stride that does not fit, a name that clashes with a macro or
an identifier of game/) stays raw: its row says why.  Deterministic: the output depends on the inputs only.
"""
import collections, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
D = os.path.join(HERE, 'data')
OUT_H = os.path.join(REPO, 'game', 'runtime', 'state.h')
OUT_T = os.path.join(D, 'field_table.tsv')

SIZE = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'u64': 8, 's64': 8, 'f32': 4, 'f64': 8}
KEYWORDS = set('auto break case char const continue default do double else enum extern float for goto if inline int long '
               'register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while '
               'bool true false NULL'.split())
COMP = re.compile(r'^([A-Za-z_]\w*)((?:\[\w+\])*)$')


def rows_of(path):
    return [l.rstrip('\n').split('\t') for l in open(path) if not l.startswith('#') and not l.startswith('addr\t')]


def hx(s):
    return int(s, 16) if s else 0


def game_identifiers():
    ids, macros = set(), set()
    gdir = os.path.join(REPO, 'game')
    for r, ds, fs in os.walk(gdir):
        ds[:] = [d for d in ds if not d.startswith('.')]
        for f in fs:
            if f.endswith(('.c', '.h', '.inc')) and not r.endswith('/runtime') or f == 'pp_rt.h':
                try:
                    t = open(os.path.join(r, f), errors='replace').read()
                except OSError:
                    continue
                ids.update(re.findall(r'[A-Za-z_]\w*', t))
                macros.update(re.findall(r'^\s*#\s*define\s+([A-Za-z_]\w*)', t, re.M))
    return ids, macros


def system_identifiers():
    ids, macros = set(), set()
    inc = ['-I' + os.path.join(REPO, 'game', 'runtime'), '-I' + os.path.join(REPO, 'game', 'core'), '-I' + os.path.join(REPO, 'game')]
    src = '#include "pp_rt.h"\n#include <stddef.h>\n#include <stdint.h>\n#include <math.h>\n#include <string.h>\n#include <stdio.h>\n#include <stdlib.h>\n'
    p = subprocess.run(['cc', '-E', '-P', '-x', 'c', '-'] + inc, input=src, capture_output=True, text=True)
    ids.update(re.findall(r'[A-Za-z_]\w*', p.stdout))
    p = subprocess.run(['cc', '-E', '-dM', '-x', 'c', '-'] + inc, input=src, capture_output=True, text=True)
    macros.update(re.findall(r'#define\s+([A-Za-z_]\w*)', p.stdout))
    return ids, macros


class Row:
    pass


def load():
    inv = collections.defaultdict(list)
    for r in rows_of(os.path.join(D, 'address_inventory.tsv')):
        inv[r[0]].append(r)
    sm = collections.defaultdict(list)
    for r in rows_of(os.path.join(HERE, 'state_map.tsv')):
        sm[r[0]].append(r)
    out = []
    for a in sorted(inv, key=lambda k: (hx(k.split('+')[0]), hx(k.split('+')[1]) if '+' in k else -1)):
        for n, r in enumerate(inv[a]):
            s = sm[a][n]
            w = Row()
            w.addr, w.region, w.base, w.stride, w.off = r[0], r[1], hx(r[2]), hx(r[3]), hx(r[4])
            w.inner = (int(r[5]) if r[5] else 0) if ',' not in r[5] else -1
            w.size, w.sites = int(r[6] or 0), int(r[9] or 0)
            w.ctype, w.path, w.name, w.conf = s[2], s[5], s[6], s[8]
            w.const = (w.base + w.off) if w.region == 'array' else hx(a.split('+')[0])
            w.reason = None      # None = candidate; '-' unnamed; '!x' named but unrepresentable
            w.comps = None
            out.append(w)
    return out


def classify(w):
    """parse the path; set w.comps = [(ident, [subs])] of the full expression, or w.reason"""
    if not w.name or w.name.startswith('unk_') or re.search(r'(^|\.)unk_', w.path):
        w.reason = '-'
        return
    if w.inner < 0:
        w.reason = '!inner-array'
        return
    if w.ctype not in SIZE or SIZE[w.ctype] != w.size:
        w.reason = '!type'
        return
    parts = w.path.split('.')
    comps = []
    for p in parts:
        m = COMP.match(p)
        if not m:
            w.reason = '!path'
            return
        comps.append((m.group(1), re.findall(r'\[(\w+)\]', m.group(2))))
    last = parts[-1]
    if last != w.name:
        m = COMP.match(w.name)
        if not m or m.group(1).startswith('unk_'):
            w.reason = '!name'
            return
        comps.append((m.group(1), re.findall(r'\[(\w+)\]', m.group(2))))
    nvar = 0
    for i, (id_, subs) in enumerate(comps):
        for s in subs:
            if s.isdigit():
                if i != len(comps) - 1 or len(subs) != 1:
                    w.reason = '!literal-index'
                    return
            else:
                nvar += 1
    var_pos = [i for i, (id_, subs) in enumerate(comps) for s in subs if not s.isdigit()]
    want = (1 if w.stride else 0) + (1 if w.inner else 0)
    if nvar != want or (w.region == 'array') != bool(w.stride):
        w.reason = '!index-shape'
        return
    if w.stride and var_pos[0] != 0:
        w.reason = '!nested-array'
        return
    if w.inner:
        if var_pos[1] != len(comps) - 1 or len(comps[-1][1]) != 1 or w.inner != w.size:
            w.reason = '!inner-array'
            return
    if len(comps) == 1 and w.stride:
        w.reason = '!path'
        return
    w.comps = comps


class Node:
    def __init__(self, name):
        self.name = name
        self.kids = collections.OrderedDict()   # name -> Node | Leaf
        self.off = None


class Leaf:
    def __init__(self, name, ctype, off, count, rows):
        self.name, self.ctype, self.off, self.count, self.rows = name, ctype, off, count, rows   # count None = scalar


def weight(x):
    if isinstance(x, Leaf):
        return sum(r.sites for r in x.rows) + 0.001 * len(x.rows)
    return sum(weight(k) for k in x.kids.values())


def align_of(x):
    if isinstance(x, Leaf):
        return SIZE[x.ctype]
    return max([align_of(k) for k in x.kids.values()] or [1])


def extent(x):
    if isinstance(x, Leaf):
        return x.off + SIZE[x.ctype] * (x.count or 1)
    return max(extent(k) for k in x.kids.values())


def minoff(x):
    return x.off if isinstance(x, Leaf) else min(minoff(k) for k in x.kids.values())


def build_tree(rows):
    """rows of one object -> root Node with offsets relative to the object base; rows that conflict get .reason"""
    root = Node('')
    # leaves keyed by (path of struct names, member name)
    leaves = collections.OrderedDict()
    for w in rows:
        comps = w.comps[1:] if w.comps[0][1] or w.stride else w.comps[1:]
        pre = tuple(c[0] for c in comps[:-1])
        nm, subs = comps[-1]
        rel = (w.const - w.base) if w.stride else None
        lit = int(subs[0]) if subs and subs[0].isdigit() else None
        arr = bool(subs) and not subs[0].isdigit()
        leaves.setdefault((pre, nm), []).append((w, lit, arr))
    members = []   # (pre, Leaf)
    for (pre, nm), lst in leaves.items():
        # one member per name: all rows must agree on shape; otherwise the best-used shape wins
        shapes = collections.defaultdict(list)
        for w, lit, arr in lst:
            shapes['arr' if arr else ('lit' if lit is not None else 'one')].append((w, lit, arr))
        best = max(shapes, key=lambda k: (sum(x[0].sites for x in shapes[k]), k))
        for k, v in shapes.items():
            if k != best:
                for w, _, _ in v:
                    w.reason = '!shape-conflict'
        v = shapes[best]
        if best == 'one':
            ws = sorted(v, key=lambda x: -x[0].sites)
            keep = ws[0][0]
            for w, _, _ in ws[1:]:
                w.reason = '!dup-name' if w.const != keep.const or w.ctype != keep.ctype else None
            members.append((pre, Leaf(nm, keep.ctype, keep.const - keep.base if keep.stride else keep.const, None, [keep] + [w for w, _, _ in ws[1:] if w.reason is None])))
        elif best == 'arr':
            ws = sorted(v, key=lambda x: -x[0].sites)
            keep = ws[0][0]
            for w, _, _ in ws[1:]:
                if w.reason is None and (w.const != keep.const or w.ctype != keep.ctype):
                    w.reason = '!dup-name'
            members.append((pre, Leaf(nm, keep.ctype, keep.const - keep.base if keep.stride else keep.const, -1, [x[0] for x in v if x[0].reason is None])))
        else:
            # literal elements k of one array member
            ct = collections.Counter(x[0].ctype for x in v).most_common(1)[0][0]
            base_offs = collections.Counter((x[0].const - x[0].base if x[0].stride else x[0].const) - x[1] * SIZE[ct] for x in v if x[0].ctype == ct)
            bo = base_offs.most_common(1)[0][0]
            ok = []
            for w, k, _ in v:
                cur = (w.const - w.base if w.stride else w.const) - k * SIZE[ct]
                if w.ctype != ct or cur != bo:
                    w.reason = '!lit-array'
                else:
                    ok.append((w, k))
            if ok:
                members.append((pre, Leaf(nm, ct, bo, max(k for _, k in ok) + 1, [w for w, _ in ok])))
    # insert into the tree
    for pre, lf in members:
        n = root
        for p in pre:
            if p not in n.kids or isinstance(n.kids[p], Leaf):
                if p in n.kids:       # a member and a struct share the name: the better used wins
                    old = n.kids[p]
                    if weight(old) >= weight(lf):
                        for w in lf.rows:
                            w.reason = '!shape-conflict'
                        n = None
                        break
                    for w in old.rows:
                        w.reason = '!shape-conflict'
                n.kids[p] = Node(p)
            n = n.kids[p]
        if n is None:
            continue
        if lf.name in n.kids:
            old = n.kids[lf.name]
            if weight(old) >= weight(lf):
                for w in lf.rows:
                    w.reason = '!shape-conflict'
                continue
            for w in leaves_of(old):
                w.reason = '!shape-conflict'
        n.kids[lf.name] = lf
    return root


def leaves_of(x):
    if isinstance(x, Leaf):
        return list(x.rows)
    return [r for k in x.kids.values() for r in leaves_of(k)]


def settle(node, limit, is_root, stride_obj):
    """give a Node its offsets, resolve overlaps/alignment recursively. limit: members must end at or before it (None = no limit).
    Returns nothing; drops (reason) the conflicting rows."""
    for k in list(node.kids.values()):
        if isinstance(k, Node):
            settle(k, None, False, None)
    for nm in list(node.kids):
        k = node.kids[nm]
        if isinstance(k, Node) and not k.kids:
            del node.kids[nm]
    for k in node.kids.values():
        if isinstance(k, Node):
            k.off = minoff(k)
    # inner struct offsets are absolute within the object here; drop misaligned / out of range members, then overlaps
    changed = True
    while changed:
        changed = False
        ms = sorted(node.kids.values(), key=lambda x: (minoff(x) if isinstance(x, Node) else x.off, -weight(x)))
        for m in ms:
            a = align_of(m)
            o = minoff(m) if isinstance(m, Node) else m.off
            bad = None
            if o % a:
                bad = '!align'
            elif limit is not None and extent(m) > limit:
                bad = '!beyond-stride'
            if bad:
                for w in leaves_of(m):
                    w.reason = bad
                del node.kids[m.name]
                changed = True
                break
        if changed:
            continue
        ms = sorted(node.kids.values(), key=lambda x: (minoff(x) if isinstance(x, Node) else x.off))
        for a, b in zip(ms, ms[1:]):
            if minoff(b) < extent(a):
                lose = b if weight(b) <= weight(a) else a
                for w in leaves_of(lose):
                    w.reason = '!overlap'
                del node.kids[lose.name]
                changed = True
                break


def finalize_arrays(node, end):
    """variable-index array members: count = room up to the next member (or end)"""
    ms = sorted(node.kids.values(), key=lambda x: (minoff(x) if isinstance(x, Node) else x.off))
    for i, m in enumerate(ms):
        nxt = minoff(ms[i + 1]) if i + 1 < len(ms) else end
        if isinstance(m, Node):
            finalize_arrays(m, extent(m))
        elif m.count == -1:
            m.count = max(1, (nxt - m.off) // SIZE[m.ctype])


def emit_members(node, base, ind, lines, names, pathpre):
    """members of a node in offset order with explicit padding; base = offset of the node start"""
    ms = sorted(node.kids.values(), key=lambda x: (minoff(x) if isinstance(x, Node) else x.off))
    pos = base
    for m in ms:
        o = minoff(m) if isinstance(m, Node) else m.off
        if o > pos:
            lines.append('%su8 _pad%02X[0x%X];' % (ind, pos, o - pos))
        if isinstance(m, Leaf):
            decl = '%s %s' % (m.ctype, m.name)
            if m.count is not None:
                decl += '[%d]' % m.count
            lines.append('%s%s;  /* +0x%X */' % (ind, decl, m.off))
            names.append((pathpre + m.name, m.off))
            pos = extent(m)
        else:
            lines.append('%sstruct {' % ind)
            emit_members(m, o, ind + '    ', lines, names, pathpre + m.name + '.')
            e = extent(m)
            al = align_of(m)
            sz_end = o + ((e - o + al - 1) // al) * al
            if sz_end > e:
                lines.append('%s    u8 _pad%02X[0x%X];' % (ind, e, sz_end - e))
            lines.append('%s} %s;  /* +0x%X */' % (ind, m.name, o))
            pos = sz_end
    return pos


def state_map_types():
    """{address: the C types state_map.tsv gives the field there (its c_type and every access width it saw)}"""
    out = collections.defaultdict(set)
    for c in rows_of(os.path.join(HERE, 'state_map.tsv')):
        addr = sum(int(x, 16) for x in c[0].split('+'))
        out[addr].add(c[2])
        out[addr].update(t.split(':')[0] for t in c[3].split('/') if ':' in t)
    return out


def header_fields(h):
    """the typed macros and struct members of state.h: [(name, C type, address, element count, element size)]"""
    fields = []
    for m in re.finditer(r'^#define (\w+) \(\*\((\w+) \*\)0x([0-9A-F]+)u\)', h, re.M):
        if not m.group(2).endswith('_t'):
            fields.append((m.group(1), m.group(2), int(m.group(3), 16), 1, SIZE.get(m.group(2), 0)))
    for m in re.finditer(r'typedef struct \{\n(.*?)\n\} (\w+);\n(.*?)\n#define (\w+) (?:\(\*\(\w+ \*\)0x([0-9A-F]+)u\)|0x([0-9A-F]+)u)',
                         h, re.S):
        body, ty, asserts = m.group(1), m.group(2), m.group(3)
        base = int(m.group(5) or m.group(6), 16)
        decl = {}
        for d in re.finditer(r'^    (\w+) (\w+)((?:\[\w+\])*);', body, re.M):
            n = 1
            for dim in re.findall(r'\[(\w+)\]', d.group(3)):
                n *= int(dim, 0)
            decl[d.group(2)] = (d.group(1), n)
        offs = {a.group(1): int(a.group(2), 16) for a in re.finditer(r'offsetof\(%s, ([\w.]+)\) == 0x([0-9A-F]+)' % ty, asserts)}
        for path, off in offs.items():
            if path in decl and decl[path][0] in SIZE:
                t, n = decl[path]
                fields.append(('%s.%s' % (ty, path), t, base + off, n, SIZE[t]))
    return fields


def frozen_check():
    """--check: the frozen state.h against state_map.tsv, and compiled on its own"""
    sm = state_map_types()
    fields = header_fields(open(OUT_H).read())
    bad = []
    for name, t, addr, n, es in fields:
        if not any(t in sm.get(addr + k * es, ()) for k in range(n)):
            bad.append('state.h %s (%s at 0x%08X): no state_map.tsv row of that type there' % (name, t, addr))
    inc = ['-I' + os.path.join(REPO, 'game', 'runtime'), '-I' + os.path.join(REPO, 'game', 'core'), '-I' + os.path.join(REPO, 'game')]
    cc = subprocess.run(['cc', '-std=gnu11', '-fsyntax-only', '-x', 'c', '-'] + inc, input='#include "state.h"\n', capture_output=True, text=True)
    if cc.returncode:
        bad.append('state.h does not compile on its own:\n' + cc.stderr[-2000:])
    for b in bad[:40]:
        print(b)
    print('state.h (frozen): %d typed fields checked against state_map.tsv, compiled on its own with its _Static_asserts: %s'
          % (len(fields), 'OK' if not bad else '%d problems' % len(bad)))
    sys.exit(1 if bad else 0)


def main():
    if '--check' in sys.argv:
        frozen_check()
    if '--check-regenerate' not in sys.argv and '--regenerate' not in sys.argv:
        sys.exit('gen_state_h.py: --check, --check-regenerate or --regenerate (the files are frozen since the native conversion: see the top of the file)')
    check = '--check-regenerate' in sys.argv
    rows = load()
    for w in rows:
        classify(w)
    gids, gmacros = game_identifiers()
    sids, smacros = system_identifiers()
    taken = gids | sids
    mtaken = gmacros | smacros | KEYWORDS
    # objects: by top identifier
    tops = collections.OrderedDict()
    for w in rows:
        if w.reason is None:
            tops.setdefault(w.comps[0][0], []).append(w)
    real = {}
    for r in rows_of(os.path.join(D, 'array_real_counts.tsv')):
        if r[0].startswith('0x'):
            real[(hx(r[0]), hx(r[1]))] = int(r[2])
    curated = {}
    for l in open(os.path.join(D, 'arrays.tsv')):
        if l.startswith('#') or not l.strip():
            continue
        t = l.rstrip('\n').split('\t')
        if len(t) > 2 and t[2].isdigit() and t[0].startswith('0x'):
            curated[(hx(t[0]), hx(t[1]))] = int(t[2])
    objs = []   # (top, macro, kind, data)
    used_macros = set()
    mac_of = {}
    # names chosen by an earlier run stay (the rewritten sources use them, so a scan of game/ would call them taken)
    keep_path = os.path.join(D, 'state_macros.tsv')
    kept = dict(l.rstrip('\n').split('\t') for l in open(keep_path)) if os.path.exists(keep_path) else {}
    for top, ws0 in tops.items():
        isarr = any(w.stride for w in ws0)
        if top in kept:
            macro = kept[top]
            used_macros.update([macro] if not isarr else [macro + '_base', macro + '_count'])
            mac_of[top] = macro
            continue
        isarr = any(w.stride for w in ws0)
        macro = top
        # an array object is never a macro (LD(cars, i, field) pastes cars_t / cars_base); its identifiers are cars_t,
        # cars_base, cars_count. A scalar leaf / struct object is the macro itself.
        names = [macro + '_t', macro + '_base', macro + '_count'] if isarr else [macro]
        if any(n in taken or n in mtaken or n in used_macros for n in names) or macro.endswith('_t'):
            for pre in ('g_', 'st_', 'ram_'):
                macro = pre + top
                names = [macro + '_t', macro + '_base', macro + '_count'] if isarr else [macro]
                if not any(n in taken or n in mtaken or n in used_macros for n in names):
                    break
            else:
                continue
        used_macros.update(names if isarr else [macro])
        if isarr:
            used_macros.discard(macro + '_t')
        mac_of[top] = macro
    for top, ws in tops.items():
        # dominant group: (region, base, stride) with the most sites
        grp = collections.defaultdict(list)
        for w in ws:
            grp[(w.region, w.base if w.stride else 0, w.stride)].append(w)
        best = max(grp, key=lambda k: (sum(x.sites for x in grp[k]), k))
        for k, v in grp.items():
            if k != best:
                for w in v:
                    w.reason = '!object-conflict'
        ws = grp[best]
        # a scalar leaf object (path == name == top) and a struct object cannot share a top name
        isleaf = [w for w in ws if len(w.comps) == 1]
        if isleaf and len(isleaf) != len(ws):
            keepleaf = sum(w.sites for w in isleaf) >= sum(w.sites for w in ws if len(w.comps) > 1)
            for w in ws:
                if (len(w.comps) == 1) != keepleaf:
                    w.reason = '!object-conflict'
            ws = [w for w in ws if w.reason is None]
        if not ws:
            continue
        macro = mac_of.get(top)
        if macro is None:
            for w in ws:
                w.reason = '!macro-name'
            continue
        for w in ws:
            for c in w.comps[1:]:
                if c[0] in mtaken or c[0] in used_macros:
                    w.reason = '!member-name'
        ws = [w for w in ws if w.reason is None]
        if not ws:
            continue
        if len(ws[0].comps) == 1:                      # scalar leaf object
            ws.sort(key=lambda w: (-w.sites, w.const))
            keep = ws[0]
            for w in ws[1:]:
                w.reason = '!dup-name'
            used_macros.add(macro)
            objs.append((top, macro, 'leaf', keep))
            continue
        arrayobj = bool(ws[0].stride)
        root = build_tree(ws)
        ws = [w for w in ws if w.reason is None]
        if not ws:
            continue
        if arrayobj:
            S = ws[0].stride
            settle(root, S, True, S)
            # the element struct is padded to the stride: it must be a multiple of its alignment
            al = align_of(root) if root.kids else 1
            if root.kids and S % al:
                for w in leaves_of(root):
                    w.reason = '!stride-align'
                continue
            base0 = ws[0].base
        else:
            settle(root, None, True, None)
        if not root.kids:
            continue
        if not arrayobj:
            base0 = min(minoff(k) if isinstance(k, Node) else k.off for k in root.kids.values())
            al = align_of(root)
            if base0 % al:
                for w in leaves_of(root):
                    w.reason = '!align'
                continue
        used_macros.add(macro)
        objs.append((top, macro, 'array' if arrayobj else 'struct', (root, base0, ws[0].stride if arrayobj else 0)))
    # leaves that survived but whose Leaf was dropped carry reasons already; rebuild the table
    # ---- header
    H = []
    H.append('/* GENERATED by tools/refactor/gen_state_h.py from tools/refactor/state_map.tsv -- do not edit.\n'
             ' *\n'
             ' * The game state as C structs laid over the RDRAM mirror at the ROM addresses.\n'
             ' * Memory stays the big-endian mirror: a field is never read through its C type. LD(x) and ST(x, v) take the\n'
             ' * field lvalue, compute its RDRAM address and call the pp_ld_<t> / pp_st_<t> of the field type, so the object\n'
             ' * code is the one of the raw access. Every struct has _Static_asserts on its size and field offsets (the\n'
             ' * layout must match the ROM\'s so the code can compile back to the N64). Fields without a real name, and\n'
             ' * fields a C struct cannot hold, stay raw pp_ld_* / pp_st_* calls (field_table.tsv says why).\n'
             ' */\n'
             '#ifndef STATE_H\n#define STATE_H\n#include "pp_rt.h"\n#include <stddef.h>\n#include <stdint.h>\n')
    H.append('#define PP_ADDR(x) ((u32)(uintptr_t)&(x))')
    LDG = 'u8: pp_ld_u8, s8: pp_ld_s8, u16: pp_ld_u16, s16: pp_ld_s16, u32: pp_ld_u32, s32: pp_ld_s32, u64: pp_ld_u64, s64: pp_ld_s64, f32: pp_ld_f32, f64: pp_ld_f64'
    STG = LDG.replace('pp_ld_', 'pp_st_')
    H.append('/* An array element field: the address is the same u32 arithmetic as the raw access (a struct lvalue cars[i].f would')
    H.append(' * make the compiler widen the index to 64 bits and change the object code). o = the object (cars), i = the index,')
    H.append(' * f = the member path, j = the index into an array member. */')
    H.append('#define PP_AT(o, i, f) ((u32)(o##_base + (u32)(i) * (u32)sizeof(o##_t) + (u32)offsetof(o##_t, f)))')
    H.append('#define PP_AT2(o, i, f, j) ((u32)(o##_base + (u32)(i) * (u32)sizeof(o##_t) + (u32)offsetof(o##_t, f) + (u32)(j) * (u32)sizeof(((o##_t *)0)->f[0])))')
    H.append('#define PP_SEL(_1, _2, _3, _4, _5, N, ...) N')
    H.append('#define LD_1(x) _Generic((x), %s)(PP_ADDR(x))' % LDG)
    H.append('#define LD_3(o, i, f) _Generic(((o##_t *)0)->f, %s)(PP_AT(o, i, f))' % LDG)
    H.append('#define LD_4(o, i, f, j) _Generic(((o##_t *)0)->f[0], %s)(PP_AT2(o, i, f, j))' % LDG)
    H.append('#define ST_2(x, v) _Generic((x), %s)(PP_ADDR(x), (v))' % STG)
    H.append('#define ST_4(o, i, f, v) _Generic(((o##_t *)0)->f, %s)(PP_AT(o, i, f), (v))' % STG)
    H.append('#define ST_5(o, i, f, j, v) _Generic(((o##_t *)0)->f[0], %s)(PP_AT2(o, i, f, j), (v))' % STG)
    H.append('/* LD(race.mode)  LD(cars, i, step_dt)  LD(table, i, row, j)    ST(race.mode, v)  ST(cars, i, step_dt, v)  ST(table, i, row, j, v) */')
    H.append('#define LD(...) PP_SEL(__VA_ARGS__, LD_WRONG_ARGS, LD_4, LD_3, LD_WRONG_ARGS, LD_1)(__VA_ARGS__)')
    H.append('#define ST(...) PP_SEL(__VA_ARGS__, ST_5, ST_4, ST_WRONG_ARGS, ST_2, ST_WRONG_ARGS)(__VA_ARGS__)\n')
    table_obj = {}
    for top, macro, kind, data in objs:
        if kind == 'leaf':
            w = data
            H.append('#define %s (*(%s *)0x%08Xu)' % (macro, w.ctype, w.const))
            table_obj[top] = macro
            continue
        root, base0, S = data
        t = macro + '_t'
        lines = []
        names = []
        finalize_arrays(root, S if kind == 'array' else extent(root))
        if kind == 'array':
            end = emit_members(root, 0, '    ', lines, names, '')
            if S > end:
                lines.append('    u8 _pad%02X[0x%X];' % (end, S - end))
            size = S
        else:
            # offsets of a struct object are relative to its base: shift
            end = emit_members_shift(root, base0, lines, names)
            al = align_of(root)
            size = ((end - base0 + al - 1) // al) * al
            if size > end - base0:
                lines.append('    u8 _pad%02X[0x%X];' % (end - base0, size - (end - base0)))
        H.append('typedef struct {')
        H.extend(lines)
        H.append('} %s;' % t)
        H.append('_Static_assert(sizeof(%s) == 0x%X, "%s size");' % (t, size, t))
        for nm, off in names:
            H.append('_Static_assert(offsetof(%s, %s) == 0x%X, "%s.%s");' % (t, nm, off, t, nm))
        if kind == 'array':
            H.append('#define %s_base 0x%08Xu' % (macro, base0))
            n = real.get((base0, S)) or curated.get((base0, S))
            if n:
                H.append('#define %s_count %d' % (macro, n))
        else:
            H.append('#define %s (*(%s *)0x%08Xu)' % (macro, t, base0))
        H.append('')
        table_obj[top] = macro
    H.append('#endif /* STATE_H */\n')
    # ---- table
    T = ['# GENERATED by tools/refactor/gen_state_h.py -- the rewrite table of rush-rewrite --passes=fieldrw.',
         '# addr = base+offset (the constant part of the address), stride/inner = index coefficients (0 = none), ctype, template.',
         '# template: the field expression with $0 / $1 for the indices; "-" = no real name; "!why" = named but stays raw.',
         'addr\tstride\tinner\tctype\ttemplate\tsites\tpath']
    stats = collections.Counter()
    for w in rows:
        if w.reason == '-':
            tpl = '-'
        elif w.reason:
            tpl = w.reason
        else:
            if w.comps[0][0] not in table_obj:
                tpl = '!object'
            else:
                if w.stride:
                    mem = '.'.join(id_ + ''.join('[%s]' % x for x in subs if x.isdigit()) for id_, subs in w.comps[1:])
                    s = '%s, $0, %s' % (table_obj[w.comps[0][0]], mem)
                    if w.inner:
                        s += ', $1'
                else:
                    s = ''
                    for i, (id_, subs) in enumerate(w.comps):
                        s += ('.' if i else '') + (table_obj[id_] if i == 0 else id_)
                        for sub in subs:
                            s += '[%s]' % sub
                tpl = s
        stats[tpl if tpl.startswith(('-', '!')) else 'ok'] += w.sites
        T.append('0x%08X\t%d\t%d\t%s\t%s\t%d\t%s' % (w.const, w.stride, w.inner, w.ctype, tpl, w.sites, w.path))
    hs = '\n'.join(H)
    ts = '\n'.join(T) + '\n'
    # the real names of the step 2 readability table (tools/refactor/names_s2.tsv) over the address-derived ones
    sys.path.insert(0, HERE)
    import apply_names_s2
    hs = apply_names_s2.rename_text(hs, state_h=True)
    ts = apply_names_s2.rename_text(ts)
    if check:
        ok = open(OUT_H).read() == hs and open(OUT_T).read() == ts
        print('state.h / field_table.tsv up to date' if ok else 'state.h / field_table.tsv differ from what the generator writes from this tree '
              '(as they have since the native conversion: see the top of gen_state_h.py)')
        sys.exit(0 if ok else 1)
    open(keep_path, 'w').write(apply_names_s2.rename_text(''.join('%s\t%s\n' % kv for kv in sorted(mac_of.items()))))
    open(OUT_H, 'w').write(hs)
    open(OUT_T, 'w').write(ts)
    print('objects %d; inventory site weight by outcome: %s' % (len(objs), ', '.join('%s=%d' % kv for kv in sorted(stats.items(), key=lambda kv: -kv[1]))))


def emit_members_shift(root, base0, lines, names):
    """a struct object: members' offsets are absolute addresses; emit relative to base0"""
    def shift(x, d):
        if isinstance(x, Leaf):
            x.off -= d
        else:
            for k in x.kids.values():
                shift(k, d)
            x.off = None if False else x.off
    shift(root, base0)
    for k in root.kids.values():
        if isinstance(k, Node):
            k.off = minoff(k)
    return emit_members(root, 0, '    ', lines, names, '') + base0


if __name__ == '__main__':
    main()
