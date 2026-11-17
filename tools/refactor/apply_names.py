#!/usr/bin/env python3
"""tools/refactor/apply_names.py -- apply the reviewed function names (docs/132) to everything that is not C code.

The C identifiers (pp_<name>, pp_info_<name>, pp_thunk_<name>) are renamed by the rewriter's AST pass
(`apply_names.py rules` writes its map). This tool does the rest, in one pass over the old names (chained and
exchanged renames never apply twice):

  apply_names.py rules  OUT.tsv            the rewriter map (tools/refactor/build/rush-rewrite --rename=OUT.tsv)
  apply_names.py c      FILE...            C sources and headers: name strings, registry macros, comments
  apply_names.py data   FILE...            tabular data, case files, build lists: every whole-word name
  apply_names.py text   FILE...            scripts and prose: placeholder names (func_XXXXXXXX ...), pp_<name>, quoted names
  apply_names.py files  [--dry-run]        rename the files named after a function (git mv) and write layout_rename.tsv
  apply_names.py check                     the table against everything that survives the rename

Key map. Every row with a `proposed` name renames its `current` name, and the aliases that the ledgers and the
registrations carry for the same address (dispatch.tsv, levels.tsv, evidence.tsv, manifest.tsv, E()/HI() names).
Names that are the old name of one row and the new name of another (the 24 chained renames: __isnan/__isinf, osSendMesg/
osJamMesg, ...) are decided by the address on the same line: the registrations and shim calls of boot/ already carry
the corrected libultra names, the ledgers carry the decomp's. A chained name with no address next to it is left and listed.

Registry contexts (a string next to a ROM address: pp_call*(0xADDR, "sig", "name"), { "name", 0xADDR }, E(name, 0xADDR),
HI(x, "name", 0xADDR)) are keyed by the ADDRESS: the string becomes the new name of that address.
"""
import argparse, collections, csv, glob, io, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
TABLE = os.path.join(HERE, 'function_names.tsv')
EXTRA = os.path.join(HERE, 'function_names_extra.tsv')
COLS = ['image', 'addr', 'current', 'proposed', 'source', 'confidence', 'kind', 'summary', 'evidence']
HEX8 = re.compile(r'[0-9A-F]{8}')
ADDR_RE = re.compile(r'(?<![0-9A-Za-z_])(?:0x)?(8[0-9A-Fa-f]{7})(?![0-9A-Za-z_])')
OVL_LO = 0x8038A400


def read_rows(path):
    if not os.path.exists(path):
        return []
    lines = [l for l in open(path) if not l.startswith('#')]
    return list(csv.DictReader(lines, delimiter='\t'))


class Names:
    def __init__(self, with_aliases=True):
        # APPLY_NAMES_ROWS=FILE: apply only the rows of that table (a later pass over names the table already applied
        # would undo the earlier ones: chained renames, docs/140 sec. 5); the aliases are then computed from the ledgers
        rows_file = os.environ.get('APPLY_NAMES_ROWS')
        self.subset = bool(rows_file)
        self.rows = read_rows(rows_file) if rows_file else read_rows(TABLE) + read_rows(EXTRA)
        for r in self.rows:
            r['a'] = int(r['addr'], 16)
        self.ren = [r for r in self.rows if r['proposed']]
        self.by_cur = {}
        for r in self.ren:
            if r['current'] in self.by_cur:
                sys.exit('apply_names: %s is the current name of two rows' % r['current'])
            self.by_cur[r['current']] = r
        self.by_new = {}
        for r in self.ren:
            self.by_new.setdefault(r['proposed'], []).append(r)
        self.by_addr = collections.defaultdict(list)
        for r in self.ren:
            self.by_addr[r['a']].append(r)
        self.keys = dict(self.by_cur)             # old name -> row
        self.aliases = {}
        if with_aliases:
            self._aliases()
        # chained: an old name that is the new name of another row
        self.chain = {k for k, r in self.keys.items() if any(x is not r for x in self.by_new.get(k, []))}
        self.rx = None

    def row_at(self, addr, path=''):
        rs = self.by_addr.get(addr)
        if not rs:
            return None
        if len(rs) > 1:      # 0x8038A400: title screen of the front-end overlay, empty function of the battle image
            battle = '/battle/' in path.replace(os.sep, '/')
            for r in rs:
                if (r['image'] == 'ovl2') == battle:
                    return r
        return rs[0]

    def _aliases(self):
        """names the ledgers and the registrations give a renamed address besides its current/proposed name.
        Computed from the ledgers of the tree BEFORE the rename and cached (function_names_aliases.tsv), because the
        ledgers carry the new names afterwards."""
        cache = os.path.join(HERE, 'function_names_aliases.tsv')
        if os.path.exists(cache) and not self.subset:
            for l in open(cache):
                p = l.rstrip('\n').split('\t')
                if len(p) >= 2 and not l.startswith(('#', 'alias\t')):
                    rs = self.by_addr.get(int(p[1], 16))
                    if rs and len(rs) == 1:
                        self.aliases[p[0]] = rs[0]
                        self.keys[p[0]] = rs[0]
            return
        self._compute_aliases()

    def write_alias_cache(self):
        with open(os.path.join(HERE, 'function_names_aliases.tsv'), 'w') as f:
            f.write('# tools/refactor/function_names_aliases.tsv: names that the ledgers (dispatch, levels, evidence, manifest) gave a renamed\n'
                    '# address besides its current name, before the rename of docs/140. apply_names.py maps them to the new name of that address.\n')
            f.write('alias\taddr\n')
            for n, r in sorted(self.aliases.items()):
                f.write('%s\t%s\n' % (n, r['addr']))

    def _compute_aliases(self):
        seen = collections.defaultdict(set)      # name -> addresses
        src = []
        for l in open(os.path.join(ROOT, 'game/runtime/manifest.tsv')):
            p = l.rstrip('\n').split('\t')
            if len(p) > 1 and p[0].startswith('0x'):
                src.append((int(p[0], 16), p[1]))
        for l in open(os.path.join(ROOT, 'tools/coverage/data/dispatch.tsv')):
            p = l.rstrip('\n').split('\t')
            if len(p) > 1 and p[0].startswith('0x'):
                src.append((int(p[0], 16), p[1]))
        for r in csv.DictReader(open(os.path.join(ROOT, 'tools/coverage/data/levels.tsv')), delimiter='\t'):
            src.append((int(r['addr'], 16), r['name']))
        for r in csv.DictReader(open(os.path.join(ROOT, 'tools/coverage/data/evidence.tsv')), delimiter='\t'):
            if r.get('addr'):
                src.append((int(r['addr'], 16), r['name']))
        for a, n in src:
            seen[n].add(a)
        cand = collections.defaultdict(dict)       # name -> {addr: row}
        for a, n in src:
            rs = self.by_addr.get(a)
            if not rs or len(rs) > 1 or a == 0x8038A400:
                continue
            r = rs[0]
            if n in (r['current'], r['proposed']) or n in self.keys:
                continue
            cand[n][a] = r
        for n, rows_ in cand.items():
            if len(rows_) != 1:
                continue
            (a0, r), = rows_.items()
            # the name may also sit at other addresses, but only where it already is that row's new name
            if all(any(x['proposed'] == n for x in self.by_addr.get(a2, [])) for a2 in seen[n] if a2 != a0):
                self.aliases[n] = r
        for n, r in self.aliases.items():
            self.keys[n] = r

    def regex(self):
        if self.rx is None:
            ks = sorted(self.keys, key=len, reverse=True)
            self.rx = re.compile(r'(?<![A-Za-z0-9_])((?:pp_(?:info_|thunk_)?)?)(%s)(?![A-Za-z0-9_])'
                                 % '|'.join(re.escape(k) for k in ks))
        return self.rx


class Report:
    def __init__(self):
        self.changes = collections.Counter()    # (rule, old, new) -> n
        self.example = {}
        self.unresolved = collections.Counter()
        self.uex = {}

    def did(self, rule, old, new, where):
        k = (rule, old, new)
        self.changes[k] += 1
        self.example.setdefault(k, where)

    def left(self, why, tok, where):
        k = (why, tok)
        self.unresolved[k] += 1
        self.uex.setdefault(k, where)


def line_addrs(line):
    return [int(m.group(1), 16) for m in ADDR_RE.finditer(line)]


def resolve_chain(N, key, line, path):
    """the row a chained name on this line belongs to (decided by an address on the line), or None"""
    cands = [N.keys[key]] + [r for r in N.by_new.get(key, [])]
    for a in line_addrs(line):
        for r in cands:
            if r['a'] == a:
                return r
    return None


def rep_line(N, line, mode, path, rep, ln=0, only_code_hex=False):
    """name replacement inside one line of text. mode 'data': every key; 'prose': placeholder-style names and
    pp_ forms only; chained names by the address on the line."""
    rx = N.regex()

    def sub(m):
        pre, key = m.group(1), m.group(2)
        row = N.keys[key]
        if line[:m.start()].endswith(('blob/', 'src/game/')):
            return m.group(0)              # a file of the decomp checkout (SFRush2049-decomp/src/blob/<name>.c): not ours
        for pfx, ks in LOCAL_TARGETS.items():
            if path.startswith(pfx) and key in ks:
                return m.group(0)          # a test-local target name that only looks like a registry name
        if not pre and line[m.end():m.end() + 2] == '.c' and key in PLAN_BASE:
            new = PLAN_BASE[key]           # a path component: the file's own new name (plan of `files`)
            if new != key:
                rep.did('path', key + '.c', new + '.c', '%s:%d' % (path, ln))
            return new
        if key in N.chain:
            r2 = resolve_chain(N, key, line, path)
            if r2 is None and key in PREFER_OLD:
                r2 = row           # a name the ledgers and the case files only know in its old meaning
            if r2 is None:
                rep.left('chained name without an address on the line', key, '%s:%d' % (path, ln))
                return m.group(0)
            new = r2['proposed']
        else:
            new = row['proposed']
        if mode in ('prose', 'text') and not pre and not HEX8.search(key):
            return m.group(0)
        if new == key:
            return m.group(0)
        rep.did(mode, pre + key, pre + new, '%s:%d' % (path, ln))
        return pre + new
    return rx.sub(sub, line)


# chained names whose uses without an address are the OLD meaning: set_catchup is the name the dead 0x800A2CE4 carries in the
# case files and the manifest (the live 0x800DE860 is func_800DE860 there and takes the name only now)
PREFER_OLD = {'set_catchup'}
# suites whose case files name their own targets (game/race/test/race_hand_targets.inc: "countdown" is 0x800FBF2C there,
# while the ledger's `countdown` is 0x800FBF88): those names are not registry names and stay
LOCAL_TARGETS = {'game/race/test/': {'countdown'}}
PLAN_BASE = {}    # old basename (no .c) -> new basename of every function file that is renamed


def read_text(p):
    b = open(p, 'rb').read()
    try:
        return b.decode('utf-8'), 'utf-8'
    except UnicodeDecodeError:
        return b.decode('latin-1'), 'latin-1'


def write_text(p, s, enc):
    open(p, 'wb').write(s.encode(enc))


# ------------------------------------------------------------------ C ------------------------------------------

STR_RE = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
# the address that belongs to a string: pp_call*(0xADDR, "sig", "NAME" / { 0xADDR, "NAME" ... / "NAME", 0xADDR
_A = r'(0x[0-9A-Fa-f]{8}u?|[A-Za-z_]\w*)'
BEFORE_SIG = re.compile(_A + r'\s*,\s*"[^"]*"\s*,\s*$')
BEFORE_DIRECT = re.compile(_A + r'\s*,\s*$')
BEFORE_NAMEFIRST = re.compile(r'"[^"]*"\s*,\s*' + _A + r'\s*,\s*$')     # INFO(v, "name", ADDR, "sig": this string is the sig
SIGLIKE = re.compile(r'[ifdvlps]{0,16}')                                  # a signature string, never a name
DEF_RE = re.compile(r'^\s*#\s*define\s+([A-Za-z_]\w*)\s+\(?\s*(?:\(u32\)\s*)?0x([0-9A-Fa-f]{8})u?\s*\)?\s*(?:/\*.*)?$', re.M)


def addr_of(tok, defs):
    if tok.startswith('0x'):
        return int(tok[2:10], 16)
    return defs.get(tok)
AFTER_RE = re.compile(r'^\s*,\s*0x([0-9A-Fa-f]{8})u?\b')


def c_segments(s):
    """[(kind, a, b)] kind 'c' comment, 's' string, 'k' code (char literals and preprocessor text are code)"""
    out = []
    i, n = 0, len(s)
    k0 = 0
    def flush(j):
        if j > k0:
            out.append(('k', k0, j))
    while i < n:
        c = s[i]
        if s.startswith('/*', i):
            flush(i)
            k = s.find('*/', i + 2); k = n if k < 0 else k + 2
            out.append(('c', i, k)); i = k; k0 = i
        elif s.startswith('//', i):
            flush(i)
            k = s.find('\n', i); k = n if k < 0 else k
            out.append(('c', i, k)); i = k; k0 = i
        elif c == '"':
            flush(i)
            j = i + 1
            while j < n and s[j] != '"' and s[j] != '\n':
                j += 2 if s[j] == '\\' else 1
            out.append(('s', i, min(j + 1, n))); i = j + 1; k0 = i
        elif c == "'":
            j = i + 1
            while j < n and s[j] != "'" and s[j] != '\n':
                j += 2 if s[j] == '\\' else 1
            i = j + 1
        else:
            i += 1
    if k0 < n:
        out.append(('k', k0, n))
    return out


E_RE = re.compile(r'^(\s*)(E)\((\w+)(,\s*)0x([0-9A-Fa-f]{8})u')


def c_transform(N, s, path, rep):
    segs = c_segments(s)
    defs = {m.group(1): int(m.group(2), 16) for m in DEF_RE.finditer(s)}   # #define F_DRAW_TEXT 0x800B71D4u
    out = []
    lines_before = 0
    pos = 0
    for kind, a, b in segs:
        seg = s[a:b]
        ln = s.count('\n', 0, a) + 1
        if kind == 'c':
            new = '\n'.join(rep_line(N, l, 'prose', path, rep, ln + i) for i, l in enumerate(seg.split('\n')))
        elif kind == 's':
            body = seg[1:-1]
            line_start = s.rfind('\n', 0, a) + 1
            line_end = s.find('\n', b)
            line_end = len(s) if line_end < 0 else line_end
            before = s[line_start:a]
            after = s[b:line_end]
            row = None
            if BEFORE_NAMEFIRST.search(before) or SIGLIKE.fullmatch(body):
                out.append(seg)                       # INFO(v, "name", ADDR, "sig": a signature string
                continue
            m = BEFORE_SIG.search(before)             # pp_call*(ADDR, "sig", "name"
            is_call = bool(m)
            if not m:
                m = BEFORE_DIRECT.search(before)      # { ADDR, "name" ... (or, followed by a string, the sig of a call)
                if m and re.match(r'\s*,\s*"', after):
                    out.append(seg)
                    continue
            if m:
                a_ = addr_of(m.group(1), defs)
                row = N.row_at(a_, path) if a_ is not None else None
            if row is None:
                m = AFTER_RE.match(after)             # { "name", ADDR
                if m:
                    row = N.row_at(int(m.group(1), 16), path)
            tok = body
            pre = ''
            if body.startswith(('pp_info_', 'pp_thunk_')):
                pre = body[:body.index('_', 3) + 1]
                tok = body[len(pre):]
            elif body.startswith('pp_'):
                pre = 'pp_'
                tok = body[3:]
            new = seg
            if row is not None and re.fullmatch(r'[A-Za-z_]\w*', tok):
                # registry context: keyed by the address
                if tok != row['proposed']:
                    # the string must be a name of THIS function (its current name or a ledger alias); the name
                    # of another renamed function, or a label that is no key at all but another function's new name,
                    # is left and listed
                    if tok in N.keys and N.keys[tok] is row:
                        new = '"%s%s"' % (pre, row['proposed'])
                        rep.did('registry', pre + tok, pre + row['proposed'], '%s:%d' % (path, ln))
                    elif is_call:
                        # the debug label of a call names the callee: the address decides. A label that was another
                        # function's name is listed as forced.
                        new = '"%s%s"' % (pre, row['proposed'])
                        rep.did('registry-forced', pre + tok, pre + row['proposed'], '%s:%d' % (path, ln))
                    else:
                        # { "name", ADDR }-style tables and registrations: a string that is no name of this function
                        # (a test target, a fixture, a scenario label) is not ours to change
                        rep.left('string next to an address is not a name of that function', tok, '%s:%d' % (path, ln))
            elif tok in N.keys and re.fullmatch(r'[A-Za-z_][\w ()]*', tok) and body == pre + tok:
                if tok in N.chain:
                    r2 = resolve_chain(N, tok, s[line_start:line_end], path)
                    if r2 is None:
                        rep.left('chained name string without an address', tok, '%s:%d' % (path, ln))
                    elif r2['proposed'] != tok:
                        new = '"%s%s"' % (pre, r2['proposed'])
                        rep.did('string', body, pre + r2['proposed'], '%s:%d' % (path, ln))
                else:
                    new = '"%s%s"' % (pre, N.keys[tok]['proposed'])
                    rep.did('string', body, pre + N.keys[tok]['proposed'], '%s:%d' % (path, ln))
            elif body == 'HUD handle release (IPA)' and body in N.keys:
                new = '"%s"' % N.keys[body]['proposed']
                rep.did('string', body, N.keys[body]['proposed'], '%s:%d' % (path, ln))
        else:
            # code: E(name, 0xADDR, ...) registrations (the name is stringified and names bX_<name>)
            new_lines = []
            for i, l in enumerate(seg.split('\n')):
                m = E_RE.match(l)
                if m and (l.strip().startswith('E(')):
                    r = N.row_at(int(m.group(5), 16), path)
                    nm = m.group(3)
                    if r and nm != r['proposed']:
                        rep.did('E-macro', nm, r['proposed'], '%s:%d' % (path, ln + i))
                        E_RENAMES[(path, nm)] = r['proposed']
                        l = l[:m.start(3)] + r['proposed'] + l[m.end(3):]
                new_lines.append(l)
            new = '\n'.join(new_lines)
        out.append(new)
    res = ''.join(out)
    # bX_<name> references of an E() whose name changed
    for (p, old), newn in list(E_RENAMES.items()):
        if p == path:
            res = re.sub(r'\b(hb|hi|bl|bi|bp)_%s\b' % re.escape(old), lambda m: m.group(1) + '_' + newn, res)
    return res


E_RENAMES = {}


def do_c(N, files, rep):
    n = 0
    for f in files:
        if os.path.islink(f):
            continue
        s, enc = read_text(f)
        new = c_transform(N, s, os.path.relpath(f, ROOT), rep)
        if new != s:
            assert new.count('\n') == s.count('\n')
            write_text(f, new, enc)
            n += 1
    return n


def do_lines(N, files, mode, rep, quoted=False):
    n = 0
    for f in files:
        if os.path.islink(f) or not os.path.isfile(f):
            continue
        s, enc = read_text(f)
        if '\0' in s[:4096]:
            continue
        rel = os.path.relpath(f, ROOT)
        lines = s.split('\n')
        out = []
        for i, l in enumerate(lines, 1):
            if quoted and mode == 'text':
                l = rep_quoted(N, l, rel, rep, i)
            out.append(rep_line(N, l, mode, rel, rep, i))
        new = '\n'.join(out)
        if new != s:
            write_text(f, new, enc)
            n += 1
    return n


QUOTED = re.compile(r"""(['"])([A-Za-z_]\w*)\1""")


def rep_quoted(N, line, path, rep, ln):
    """scripts: a name that is a whole quoted string"""
    def sub(m):
        key = m.group(2)
        if any(path.startswith(p) and key in ks for p, ks in LOCAL_TARGETS.items()):
            return m.group(0)
        if key in N.keys and key not in N.chain and not HEX8.search(key):
            new = N.keys[key]['proposed']
            rep.did('quoted', key, new, '%s:%d' % (path, ln))
            return m.group(1) + new + m.group(1)
        return m.group(0)
    return QUOTED.sub(sub, line)


# ---------------------------------------------------------------- rules / files ---------------------------------

def do_rules(N, out):
    with open(out, 'w') as f:
        f.write('# old\tnew\tkind\tscope\n')
        for k, r in sorted(N.keys.items()):
            if not re.fullmatch(r'[A-Za-z_]\w*', k) or (k in N.chain and k not in N.by_cur):
                continue
            for pre in ('pp_', 'pp_info_', 'pp_thunk_'):
                f.write('%s%s\t%s%s\tany\n' % (pre, k, pre, r['proposed']))
            # hand C functions that carry the registry name (ports and adapters defined under it)
            # (fe_attract_anim: in the first pass its new name anim_object_update was a global of race/anim_path.c, the
            # second hand port of the same ROM function, so only its registration name changed; docs/141 removed that
            # port, and the rows file of docs/140 sec. 5 renames the C function too.)
            if re.fullmatch(r'fe_car_[0-9A-F]{8}', k) or (k == 'fe_attract_anim' and N.subset):
                f.write('%s\t%s\tfunction\n' % (k, r['proposed']))
    print('rules: %d rows -> %s' % (len(N.ren), out))


def function_files(N):
    out = []
    for r0, ds, fs in os.walk(os.path.join(ROOT, 'game')):
        ds[:] = [d for d in ds if d != 'fixtures']
        for f in fs:
            if f.endswith('.c') and f[:-2] in N.by_cur and not os.path.islink(os.path.join(r0, f)):
                out.append((os.path.relpath(os.path.join(r0, f), os.path.join(ROOT, 'game')), N.by_cur[f[:-2]]))
    return sorted(out)


def file_plan(N):
    existing = set()
    for r0, ds, fs in os.walk(os.path.join(ROOT, 'game')):
        ds[:] = [d for d in ds if d != 'fixtures']
        for f in fs:
            existing.add(os.path.relpath(os.path.join(r0, f), os.path.join(ROOT, 'game')))
    # the libraries are built from objects named after the source's BASENAME (a second crash_detect.o would drop one of
    # them), so a new file name must be free in the whole tree, not only in its directory
    existing_base = {os.path.basename(x) for x in existing if x.endswith('.c')}
    plan = []
    taken = set()
    for rel, r in function_files(N):
        d = os.path.dirname(rel)
        new = r['proposed']
        np_ = os.path.join(d, new + '.c')
        b = new + '.c'
        if (b in existing_base and b != os.path.basename(rel) and not is_vacated(N, np_)) or b in taken:
            new += '_generated'
            np_ = os.path.join(d, new + '.c')
        taken.add(new + '.c')
        plan.append((rel, np_, r))
    return plan


def is_vacated(N, np_):
    """the target is itself a function file that is renamed away in this pass"""
    b = os.path.basename(np_)[:-2]
    return b in N.by_cur


def do_files(N, dry):
    plan = file_plan(N)
    # two-phase move through temporary names: an exchange of file names must not clobber
    if dry:
        sfx = sorted(r['current'] for rel, new, r in plan if new != os.path.join(os.path.dirname(rel), r['proposed'] + '.c'))
        print('files: %d to rename, %d with a _generated suffix: %s' % (len(plan), len(sfx), sfx))
        return plan
    for rel, new, r in plan:
        subprocess.run(['git', '-C', ROOT, 'mv', 'game/' + rel, 'game/' + rel + '.rename-tmp'], check=True)
    for rel, new, r in plan:
        subprocess.run(['git', '-C', ROOT, 'mv', 'game/' + rel + '.rename-tmp', 'game/' + new], check=True)
    lr = os.path.join(HERE, 'layout_rename.tsv')
    with open(lr, 'a' if N.subset else 'w') as f:
        if not N.subset:
            f.write('# tools/refactor/layout_rename.tsv: phase 1 step 3 (docs/140): game/-relative path before the function rename -> after.\n'
                    '# Second key for old paths: layout_map.tsv gives the path of the checkpoint-1 tree, this file the renamed one (layout.py chains them).\n')
            f.write('old\tnew\tcurrent\tproposed\taddr\n')
        for rel, new, r in plan:
            f.write('%s\t%s\t%s\t%s\t%s\n' % (rel, new, r['current'], r['proposed'], r['addr']))
    print('files: renamed %d' % len(plan))
    return plan


def do_symkeyed(N, rep):
    """tools/port/data files keyed by the DECOMP symbol (docs/059 sec. 14.2; tools/port/rename.py keeps them so): only
    the evidence name they carry follows the rename, never the symbol key. names.tsv: column NAME; functable.json:
    the `name` of each entry. Decided by the address of the row, so a chained name cannot pick the wrong function."""
    def newname(addr, nm):
        rs = N.by_addr.get(addr)
        if not rs or len(rs) != 1:
            return nm
        r = rs[0]
        if nm in (r['current'], r['proposed']) or N.keys.get(nm) is r:
            if nm != r['proposed']:
                rep.did('symkeyed', nm, r['proposed'], 'addr %#x' % addr)
            return r['proposed']
        return nm
    p = os.path.join(ROOT, 'tools/port/data/names.tsv')
    out = []
    for l in open(p).read().split('\n'):
        c = l.split('\t')
        if l.startswith('#') or len(c) < 4:
            out.append(l)
            continue
        c[3] = newname(int(c[1], 16), c[3])
        out.append('\t'.join(c))
    open(p, 'w').write('\n'.join(out))
    # the function inventory (tools/plan/inventory/functions.csv) is the source of the ledger names (levels.tsv, dead.tsv ...):
    # `name` becomes the new name of the (image, address); the old name joins alt_names (the claims keep matching it)
    p = os.path.join(ROOT, 'tools/plan/inventory/functions.csv')
    raw = open(p, newline='').read()
    rd = list(csv.reader(io.StringIO(raw, newline='')))
    hdr = rd[0]
    ci, ca, cn, cl = hdr.index('image'), hdr.index('addr'), hdr.index('name'), hdr.index('alt_names')
    for row in rd[1:]:
        a = int(row[ca], 16)
        for r in N.by_addr.get(a, []):
            if r['image'] != row[ci]:
                continue
            old = row[cn]
            if old != r['proposed']:
                rep.did('inventory', old, r['proposed'], 'addr %s' % row[ca])
                alts = [x for x in re.split(r'[;|]', row[cl]) if x]
                if old not in alts:
                    alts.append(old)
                row[cl] = ';'.join(alts) if len(alts) == 1 or ';' in row[cl] or '|' not in row[cl] else '|'.join(alts)
                row[cn] = r['proposed']
    out = io.StringIO(newline='')
    csv.writer(out).writerows(rd)
    open(p, 'w', newline='').write(out.getvalue())
    p = os.path.join(ROOT, 'tools/port/data/functable.json')
    raw = open(p).read()
    t = json.loads(raw)
    for k, v in t.items():
        if isinstance(v, dict) and 'name' in v and 'addr' in v:
            v['name'] = newname(v['addr'], v['name'])
    open(p, 'w').write(json.dumps(t, indent=1, sort_keys=True) + ('\n' if raw.endswith('\n') else ''))


def load_plan_from_map():
    """after `files` has run: the renamed files from layout_rename.tsv (old basename -> new basename)"""
    p = os.path.join(HERE, 'layout_rename.tsv')
    if os.path.exists(p):
        for l in open(p):
            c = l.rstrip('\n').split('\t')
            if len(c) >= 2 and not l.startswith(('#', 'old\t')):
                PLAN_BASE[os.path.basename(c[0])[:-2]] = os.path.basename(c[1])[:-2]


def write_report(rep, path):
    with open(path, 'w') as f:
        f.write('rule\told\tnew\tcount\texample\n')
        for (rule, old, new), n in sorted(rep.changes.items()):
            f.write('%s\t%s\t%s\t%d\t%s\n' % (rule, old, new, n, rep.example[(rule, old, new)]))
    return path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=['rules', 'c', 'data', 'text', 'files', 'check', 'keys', 'symkeyed'])
    ap.add_argument('args', nargs='*')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--report')
    a = ap.parse_args()
    N = Names()
    rep = Report()
    if a.cmd in ('c', 'data', 'text'):
        # the file renames decide the path tokens of the lists
        for rel, new, r in file_plan(N):
            PLAN_BASE[r['current']] = os.path.basename(new)[:-2]
    if a.cmd == 'rules':
        do_rules(N, a.args[0])
    elif a.cmd == 'keys':
        if 'write-aliases' in a.args:
            N = Names(with_aliases=False)
            N._compute_aliases()
            N.write_alias_cache()
        print('rows %d, keys %d (aliases %d), chained %d: %s' % (len(N.ren), len(N.keys), len(N.aliases), len(N.chain), sorted(N.chain)))
        for k, r in sorted(N.aliases.items()):
            print('alias', k, '->', r['proposed'], r['addr'])
    elif a.cmd == 'c':
        print('c: %d files changed' % do_c(N, a.args, rep))
    elif a.cmd == 'data':
        print('data: %d files changed' % do_lines(N, a.args, 'data', rep))
    elif a.cmd == 'text':
        print('text: %d files changed' % do_lines(N, a.args, 'text', rep, quoted=True))
    elif a.cmd == 'symkeyed':
        do_symkeyed(N, rep)
    elif a.cmd == 'files':
        do_files(N, a.dry_run)
    if a.report and rep.changes:
        write_report(rep, a.report)
    if rep.unresolved:
        print('left as written (%d kinds):' % len(rep.unresolved))
        for (why, tok), n in sorted(rep.unresolved.items()):
            print('  %-50s %-30s x%d  e.g. %s' % (why, tok, n, rep.uex[(why, tok)]))
    # rules the 'text' command used (scripts): mode 'text' behaves like prose + quoted
    return 0


if __name__ == '__main__':
    sys.exit(main())
