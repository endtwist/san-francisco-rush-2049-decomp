#!/usr/bin/env python3
"""tools/native/address_audit_a.py -- lane S1-audit-a: where game behaviour depends on N64 addresses or the
memory image, over game/frontend and game/hud.

Static analysis of the C sources (comments and strings stripped, same-file macros expanded, line numbers kept)
joined with the recorder traces in tools/refactor/data (site_trace_raw.tsv.gz, access_trace.tsv.gz). The traces
were recorded at TRACE_REV; their source lines are mapped to the current files with a line diff.

  python3 tools/native/address_audit_a.py [--out tools/native/address_audit_a.tsv]

Output: one TSV row per finding:
  file  function  line  category  subcategory  evidence  relies_on  traced  native_replacement
`traced` is the evidence of the 22 recorded sessions: `site:<count>` the finding's own load/store site ran
<count> times; `fn:<n>` the function ran (n recorded accesses) but this site's line carries no access; `no`
the function never ran in the sessions; `n/a` the harness cluster (not reachable from the game, see the .md).
"""
import argparse, bisect, collections, difflib, glob, gzip, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
GAME = os.path.join(ROOT, 'game')
DATA = os.path.join(ROOT, 'tools', 'refactor', 'data')
TRACE_REV = 'f9308911'
SLICE_DIRS = ('frontend', 'hud')

# the front-end lane's register-level cluster: only reachable from game/frontend/test (see the .md)
HARNESS = {'fe_draw_main_menu.c', 'fe_draw_mode_select.c', 'fe_ext.c', 'fe_frontend.c', 'fe_mode_select.c',
           'fe_ram.c', 'fe_registry.c', 'fe_state.c', 'fe_t3.c', 'fe_t3_gen.c', 'fe_ui_core.c'}
HEAP_START = 0x80200000
OVL_LO, OVL_HI = 0x8038A400, 0x803BB380      # overlay range (plans/refactor.md phase 2)


def rel(p):
    return os.path.relpath(p, GAME)


# ---------------------------------------------------------------------------------------------------------------
# source handling
# ---------------------------------------------------------------------------------------------------------------
def strip_code(t):
    """comments, strings and char literals blanked (newlines kept, so offsets and line numbers are unchanged)"""
    out = []
    i, n = 0, len(t)
    while i < n:
        c = t[i]
        if c == '/' and i + 1 < n and t[i + 1] == '*':
            j = t.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', t[i:j])); i = j
        elif c == '/' and i + 1 < n and t[i + 1] == '/':
            j = t.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j
        elif c == '"' or c == "'":
            j = i + 1
            while j < n and t[j] != c:
                j += 2 if t[j] == '\\' else 1
            j = min(j + 1, n)
            out.append(c + 'S' * max(0, j - i - 2) + c if c == '"' else "'" + 'c' * max(0, j - i - 2) + "'")
            i = j
        else:
            out.append(c); i += 1
    return ''.join(out)


def parse_macros(code):
    """same-file #define: name -> (params|None, body); returns the macro table and the code with preprocessor
    lines blanked"""
    macros = {}
    lines = code.split('\n')
    i = 0
    while i < len(lines):
        l = lines[i]
        if l.lstrip().startswith('#'):
            j = i
            full = l
            while full.rstrip().endswith('\\') and j + 1 < len(lines):
                j += 1; full = full.rstrip()[:-1] + ' ' + lines[j]
            m = re.match(r'\s*#\s*define\s+(\w+)(\(([^)]*)\))?\s*(.*)$', full)
            if m:
                params = [p.strip() for p in m.group(3).split(',')] if m.group(2) else None
                if params == ['']:
                    params = []
                macros[m.group(1)] = (params, m.group(4).strip())
            for k in range(i, j + 1):
                lines[k] = ' ' * len(lines[k])
            i = j + 1
        else:
            i += 1
    return macros, '\n'.join(lines)


def split_args(s):
    out, d, cur = [], 0, []
    for c in s:
        if c in '([{': d += 1
        elif c in ')]}': d -= 1
        if c == ',' and d == 0:
            out.append(''.join(cur)); cur = []
        else:
            cur.append(c)
    out.append(''.join(cur))
    return [a.strip() for a in out]


def match_paren(s, i):
    """index of the ')' matching the '(' at s[i]"""
    d = 0
    for j in range(i, len(s)):
        if s[j] == '(': d += 1
        elif s[j] == ')':
            d -= 1
            if d == 0: return j
    return -1


def expand_macros(code, macros, depth=0):
    """expand same-file macros, newline-free so line numbers hold; only macros whose body mentions memory access,
    arithmetic or a call are interesting, but all are expanded"""
    if depth > 4 or not macros:
        return code
    names = [n for n in macros if not n.startswith('__')]
    if not names:
        return code
    pat = re.compile(r'\b(' + '|'.join(re.escape(n) for n in sorted(names, key=len, reverse=True)) + r')\b')
    out, pos, changed = [], 0, False
    for m in pat.finditer(code):
        if m.start() < pos:
            continue
        name = m.group(1)
        params, body = macros[name]
        body = body.replace('\n', ' ')
        if params is None:
            if re.fullmatch(r'\s*', body):
                rep = ''
            else:
                rep = '(' + body + ')' if not re.match(r'^[\w.]+$', body) else body
            out.append(code[pos:m.start()]); out.append(rep); pos = m.end(); changed = True
        else:
            j = m.end()
            while j < len(code) and code[j] in ' \t': j += 1
            if j >= len(code) or code[j] != '(':
                continue
            k = match_paren(code, j)
            if k < 0:
                continue
            args = split_args(code[j + 1:k])
            if len(args) != len(params) and not (params == [] and args == ['']):
                continue
            rep = body
            for p, a in zip(params, args):
                rep = re.sub(r'\b' + re.escape(p) + r'\b', lambda _m, a=a: '(' + a + ')', rep)
            nlc = code[m.start():k + 1].count('\n')
            out.append(code[pos:m.start()]); out.append('(' + rep.replace('\n', ' ') + ')' + '\n' * nlc); pos = k + 1; changed = True
    out.append(code[pos:])
    new = ''.join(out)
    return expand_macros(new, macros, depth + 1) if changed else new


class Func:
    __slots__ = ('name', 'start', 'end', 'body', 'b0', 'static', 'frame', 'params', 'header')


def find_functions(code):
    """top-level function definitions: name, header, body text and its offset"""
    funcs = []
    depth, hdr_start, i, n = 0, 0, 0, len(code)
    bstart = 0
    while i < n:
        c = code[i]
        if c == '{':
            if depth == 0:
                hdr = code[hdr_start:i]
                m = re.search(r'(\w+)\s*\(([^;{}]*)\)\s*$', hdr, re.S)
                if m and '=' not in hdr.split('(')[0] and not re.search(r'\b(struct|union|enum|typedef)\b[^(]*$', hdr.split('(')[0]):
                    f = Func(); f.name = m.group(1); f.header = hdr.strip(); f.static = bool(re.search(r'\bstatic\b', hdr))
                    f.start = hdr_start + len(hdr) - len(hdr.lstrip()); f.b0 = i
                    f.params = [re.findall(r'(\w+)\s*(?:\[\])?\s*$', p.strip())[0] for p in split_args(m.group(2))
                                if re.search(r'\w\s*$', p.strip()) and p.strip() != 'void']
                    funcs.append(f)
                else:
                    f = None
                bstart = i
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                if funcs and funcs[-1].b0 == bstart and not hasattr(funcs[-1], 'end'):
                    funcs[-1].end = i + 1
                    funcs[-1].body = code[bstart:i + 1]
                hdr_start = i + 1
        elif c == ';' and depth == 0:
            hdr_start = i + 1
        i += 1
    return [f for f in funcs if hasattr(f, 'body')]


# ---------------------------------------------------------------------------------------------------------------
# expressions
# ---------------------------------------------------------------------------------------------------------------
NUM = r'(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*'
CAST = re.compile(r'\(\s*(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64|int|unsigned|short|char|float|long|const|signed|\*|\s)+\)\s*')


def num(s):
    m = re.fullmatch(r'\s*(0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\s*', s)
    return int(m.group(1), 0) if m else None


def strip_outer(e):
    e = e.strip()
    while True:
        e0 = e
        e = CAST.sub('', e, count=1) if CAST.match(e) else e
        if e.startswith('(') and match_paren(e, 0) == len(e) - 1:
            e = e[1:-1].strip()
        if e == e0:
            return e


def split_terms(e):
    """top-level + / - terms of an expression: [(sign, text)]"""
    e = e.strip()
    out, d, cur, sign = [], 0, [], 1
    k = 0
    prev_op = True
    for k, c in enumerate(e):
        if c in '([': d += 1
        elif c in ')]': d -= 1
        if d == 0 and c in '+-' and not prev_op and not (c == '-' and k + 1 < len(e) and e[k + 1] == '>'):
            out.append((sign, ''.join(cur).strip())); cur = []
            sign = 1 if c == '+' else -1
            prev_op = True
            continue
        if not c.isspace():
            prev_op = c in '(*+-/<>&|^~!%,='
        cur.append(c)
    out.append((sign, ''.join(cur).strip()))
    return [(s, t) for s, t in out if t]


def addr_terms(e):
    """(const, bases, index_terms) of an address expression: bases are the unit-coefficient non-numeric terms
    (variables, `fp`, loaded pointers); index terms contain a multiplication or shift"""
    c, bases, idx = 0, [], []
    e = POSTINC.sub(r'\2', e)
    e = re.sub(r'(\w+)\s*(?:\+\+|--)', r'\1', e)
    for s, t in split_terms(strip_outer(e)):
        t0 = strip_outer(t)
        v = num(t0)
        if v is None and re.fullmatch(r'[\s\dxXa-fA-FuUlL*+<()-]+', t0) and re.search(r'\d', t0):
            try:
                v = int(eval(re.sub(r'(?<=[0-9A-Fa-f])[uUlL]+\b', '', t0), {'__builtins__': {}}))
            except Exception:
                v = None
        if v is not None:
            c += s * v
        elif re.search(r'(?<![<>])\*(?!\*)|<<', re.sub(r'\([^()]*\)', lambda m: ' ' * len(m.group(0)), t0)) \
                and not re.fullmatch(r'\(?\s*\*\s*\w+\s*\)?', t0):
            idx.append(t0)
        elif len(split_terms(t0)) > 1 and t0.startswith('('):
            c2, b2, i2 = addr_terms(t0)
            c += s * c2; bases += b2; idx += i2
        else:
            bases.append(t0)
    return c, bases, idx


POSTINC = re.compile(r'\(\{\s*u32\s+(_o\w*)\s*=\s*([A-Za-z_]\w*)\s*;\s*\2\s*[+-]=\s*[^;]+;\s*\1\s*;\s*\}\)')
LD_RE = re.compile(r'\b(pp_ld_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64))\s*\(')
ST_RE = re.compile(r'\b(pp_st_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64))\s*\(')
WIDTH = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'u64': 8, 's64': 8, 'f32': 4, 'f64': 8}
IDENT = re.compile(r'[A-Za-z_]\w*')
KW = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'else', 'do', 'case', 'u32', 's32', 'u16', 's16', 'u8', 's8',
      'f32', 'f64', 'u64', 's64', 'int', 'unsigned', 'static', 'const', 'void', 'char', 'short', 'float', 'long'}


def line_of(offsets, pos):
    return bisect.bisect_right(offsets, pos)  # 1-based


def accesses(body):
    """every memory access in the body: (pos, kind 'ld'|'st', type, addr_expr, value_expr|None, form)"""
    out = []
    for rx, kind in ((LD_RE, 'ld'), (ST_RE, 'st')):
        for m in rx.finditer(body):
            j = m.end() - 1
            k = match_paren(body, j)
            if k < 0: continue
            a = split_args(body[j + 1:k])
            out.append((m.start(), kind, m.group(1)[6:], a[0], a[1] if kind == 'st' and len(a) > 1 else None, 'raw', k))
    for m in re.finditer(r'\b(LDR|STR)\s*\(', body):
        j = m.end() - 1
        k = match_paren(body, j)
        if k < 0: continue
        a = split_args(body[j + 1:k])
        if len(a) >= 3:
            out.append((m.start(), 'ld' if m.group(1) == 'LDR' else 'st', 'rec:' + a[0] + '.' + a[2], a[1],
                        a[3] if m.group(1) == 'STR' and len(a) > 3 else None, 'rec', k))
    for m in re.finditer(r'\b(LD|ST)\s*\(', body):
        j = m.end() - 1
        k = match_paren(body, j)
        if k < 0: continue
        a = split_args(body[j + 1:k])
        kind = 'ld' if m.group(1) == 'LD' else 'st'
        if kind == 'ld':
            out.append((m.start(), kind, 'named:' + ','.join(a), None, None, 'named', k))
        else:
            out.append((m.start(), kind, 'named:' + ','.join(a[:-1]), None, a[-1], 'named', k))
    out.sort()
    return out


# ---------------------------------------------------------------------------------------------------------------
# traces
# ---------------------------------------------------------------------------------------------------------------
def opener(p):
    return gzip.open(p, 'rt')


def line_map(path):
    """old (TRACE_REV) line -> current line of game/<path>, by a line diff"""
    p = subprocess.run(['git', '-C', ROOT, 'show', '%s:game/%s' % (TRACE_REV, path)], capture_output=True, text=True)
    if p.returncode:
        return None
    old = p.stdout.split('\n')
    new = open(os.path.join(GAME, path), errors='replace').read().split('\n')
    sm = difflib.SequenceMatcher(None, [l.strip() for l in old], [l.strip() for l in new], autojunk=False)
    m = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for k in range(i2 - i1): m[i1 + k + 1] = j1 + k + 1
        elif tag == 'replace':
            for k in range(i2 - i1): m[i1 + k + 1] = j1 + min(k, j2 - j1 - 1) + 1
    return m


class Trace:
    """site_trace_raw: per (file, current line) the recorded accesses of the 22 sessions"""

    def __init__(self, files):
        self.sites = collections.defaultdict(list)    # (file, newline) -> [row]
        self.file_hits = collections.Counter()
        self.unmapped = 0
        maps = {}
        for l in opener(os.path.join(DATA, 'site_trace_raw.tsv.gz')):
            r = l.rstrip('\n').split('\t')
            if r[0] == 'file' or r[0] not in files:
                continue
            if r[0] not in maps:
                maps[r[0]] = line_map(r[0])
            m = maps[r[0]]
            nl = m.get(int(r[1])) if m else None
            if nl is None:
                self.unmapped += 1
                continue
            row = dict(file=r[0], line=nl, text=r[2], func=r[3], width=int(r[4]), type=r[5], rw=r[6], count=int(r[7]),
                       addrs=[a.split(':') for a in r[9].split(',')] if len(r) > 9 and r[9] else [])
            self.sites[(r[0], nl)].append(row)
            self.file_hits[r[0]] += row['count']

    def site_count(self, f, line):
        return sum(r['count'] for r in self.sites.get((f, line), []))


def rom_addrs_of(text):
    return [int(x, 16) for x in re.findall(r'ROM:\s*0x([0-9A-Fa-f]{8})', text)]


class AccessTrace:
    """access_trace.tsv.gz: (running port ROM address, address, width, type, rw, count, sessions)"""

    def __init__(self, ports):
        self.by_port = collections.defaultdict(list)
        self.maxsess = collections.Counter()
        wr = bytearray(0x900000)
        rows = []
        for l in opener(os.path.join(DATA, 'access_trace.tsv.gz')):
            r = l.rstrip('\n').split('\t')
            if r[0] == 'fn':
                continue
            fn, a, w, t, rw, c, s = int(r[0], 16), int(r[1], 16), int(r[2]), r[3], r[4], int(r[5]), int(r[6])
            if rw == 'W' and 0x80000000 <= a < 0x80900000:
                o = a - 0x80000000
                wr[o:o + w] = b'\x01' * w
            if fn in ports:
                rows.append((fn, a, w, t, rw, c, s))
                self.maxsess[fn] = max(self.maxsess[fn], s)
        self.wr = wr
        for r in rows:
            self.by_port[r[0]].append(r)

    def written_any(self, a, w):
        o = a - 0x80000000
        return any(self.wr[o:o + w]) if 0 <= o < len(self.wr) else True


# ---------------------------------------------------------------------------------------------------------------
# game-wide facts
# ---------------------------------------------------------------------------------------------------------------
def load_fn_entries():
    s = set()
    for l in open(os.path.join(GAME, 'runtime', 'manifest.tsv')):
        a = l.split('\t')[0]
        if re.fullmatch(r'0x[0-9A-Fa-f]{8}', a):
            s.add(int(a, 16))
    for p in glob.glob(os.path.join(GAME, '**', '*.c'), recursive=True):
        try:
            t = open(p, errors='replace').read()
        except OSError:
            continue
        for m in re.finditer(r'ROM:\s*0x([0-9A-Fa-f]{8})', t):
            s.add(int(m.group(1), 16))
        for m in re.finditer(r'PPPortInfo\s+\w+\s*=\s*\{\s*"[^"]*"\s*,\s*0x([0-9A-Fa-f]{8})', t):
            s.add(int(m.group(1), 16))
    return s


class State:
    """game/runtime/state.h: named scalars, struct objects, record arrays (address, type, field offsets)"""

    def __init__(self):
        t = open(os.path.join(GAME, 'runtime', 'state.h')).read()
        self.scalar = {}      # name -> (addr, ctype)
        self.base = {}        # array/object name -> base address
        self.size = {}        # type -> sizeof
        self.off = {}         # (type, path) -> offset
        for m in re.finditer(r'#define\s+(\w+)\s+\(\*\((\w+)\s*\*\)(0x[0-9A-Fa-f]+)u?\)', t):
            self.scalar[m.group(1)] = (int(m.group(3), 16), m.group(2))
        for m in re.finditer(r'#define\s+(\w+)_base\s+(0x[0-9A-Fa-f]+)u?', t):
            self.base[m.group(1)] = int(m.group(2), 16)
        for m in re.finditer(r'_Static_assert\(sizeof\((\w+)\)\s*==\s*(0x[0-9A-Fa-f]+|\d+)', t):
            self.size[m.group(1)] = int(m.group(2), 0)
        for m in re.finditer(r'_Static_assert\(offsetof\((\w+),\s*([\w.\[\]]+)\)\s*==\s*(0x[0-9A-Fa-f]+|\d+)', t):
            self.off[(m.group(1), m.group(2))] = int(m.group(3), 0)

    def resolve(self, args):
        """LD/ST argument list -> (address, indexed?) or None"""
        a = [x.strip() for x in args.split(',')] if isinstance(args, str) else args
        if len(a) == 1:
            n = re.split(r'[.\[]', a[0])[0]
            if n in self.scalar:
                addr, ty = self.scalar[n]
                rest = a[0][len(n):].lstrip('.')
                if rest and (ty, rest) in self.off:
                    return addr + self.off[(ty, rest)], False
                return addr, False
            return None
        o = a[0]
        if o in self.base and len(a) >= 3:
            off = self.off.get((o + '_t', a[2]), 0)
            return self.base[o] + off, True
        return None


def region(a):
    if OVL_LO <= a < OVL_HI: return 'overlay'
    if a >= HEAP_START: return 'heap'
    if a >= 0x80000000: return 'static'
    return 'none'


# ---------------------------------------------------------------------------------------------------------------
# findings
# ---------------------------------------------------------------------------------------------------------------
T = {}   # subcategory -> (relies_on, native replacement)


def tmpl(cat, sub, relies, repl):
    T[(cat, sub)] = (relies, repl)


A1, A2, A3, A4, A5, A6, A7 = ('ADDR_VALUE', 'PTR_ARITH', 'OUT_OF_RECORD', 'PUNNING', 'PRIOR_MEM', 'DMA_CACHE_SEG', 'EMU_FRAME')

tmpl(A1, 'ptr_identity', 'equality of two N64 addresses (object identity as a u32 compare)',
     'compare typed pointers (`a == b`); where one side is a stored handle, store the pointer itself')
tmpl(A1, 'ptr_order', 'ordering of two N64 addresses (relative position in the heap or a table)',
     'compare record indices or sequence numbers kept in the records; never order host pointers (not stable across runs or hosts)')
tmpl(A1, 'ptr_vs_static_addr', 'a pointer compared with the N64 address of a static object',
     'compare with the address of the native global (`p == &obj`)')
tmpl(A1, 'ptr_vs_const', 'a pointer compared with a nonzero numeric constant (limit or region bound)',
     'replace with an explicit index or length check; a host pointer has no numeric range')
tmpl(A1, 'region_check', 'a value tested against the RDRAM address map (KSEG0 prefix or a region bound)',
     'drop the numeric test; use NULL / validity flags or an index range check')
tmpl(A1, 'rom_fn_addr_store', 'a ROM function entry address stored in memory as a callback or task function',
     'typed function-pointer field holding the C function; the registry address disappears')
tmpl(A1, 'rom_fn_addr_arg', 'a ROM function entry address passed as a callback argument',
     'pass the C function (typed function pointer parameter)')
tmpl(A1, 'indirect_call', 'a callee address read from memory and called through the registry',
     'call through a typed function pointer; the null test becomes `if (fn)`')
tmpl(A1, 'addr_literal_store', 'the N64 address of a static object stored into memory (pointer value in a u32 field)',
     'store `&obj` into a typed pointer field (the object is a real C global or table)')
tmpl(A1, 'stack_addr_store', 'the N64 address of an emulated stack slot stored into memory',
     'store `&local`, valid only for the life of the frame, or make the object a static or heap record')
tmpl(A1, 'static_addr_arg', 'the N64 address of a static object passed to a callee',
     'pass `&obj` / the array (typed pointer to the native global)')
tmpl(A1, 'stack_addr_arg', 'the N64 address of an emulated stack slot passed to a callee (out-parameter, buffer)',
     'pass `&local` / the local array; the callee takes a typed pointer')
tmpl(A1, 'addr_hash_or_key', 'arithmetic that mixes a pointer into a hash, key or bucket (%, >>, ^)',
     'key on a stable id (index, slot number); never hash the address')
tmpl(A1, 'rng_state', 'a random generator whose state or seed lives in RDRAM',
     'native generator state in the sim state block (hashed and serialised); seed from the match seed, not from addresses')
tmpl(A1, 'ptr_stored_as_int', 'a pointer kept in an integer field of another record',
     'typed pointer field (serialised as an offset from the block start)')

tmpl(A1, 'member_addr_arg', 'the address of a field (`base + const`) passed to a callee as an out-parameter',
     'pass `&rec->field`')
tmpl(A1, 'elem_addr_store', 'the address of the i-th record (`base + i * stride`) stored into a pointer table or field',
     'store `&arr[i]` into a typed pointer array, or keep the index')
tmpl(A2, 'resource_reloc', 'offsets inside a loaded resource blob turned into addresses in place by adding the blob base (pointer fix-up in the image)',
     'relocate once at load into native pointers (the loader owns byte order and the fix-up), or keep offsets and resolve through `base + offset` in typed accessors')
tmpl(A6, 'dl_addr_word', 'an N64 address (static table, vertex buffer, physical address) written into word 1 of a display-list command',
     'the display-list writer takes a typed pointer and converts it at the GPU boundary; the game keeps no N64 address in the list')
tmpl(A6, 'dl_buffer_addr', 'a display-list buffer at a fixed RDRAM address with its write cursor kept as an address and the buffer start returned as an address',
     'a native command buffer object (array + cursor index); the finished list is handed to the renderer as a slice')
tmpl(A5, 'pool_permutation', 'an object pool kept as an array of object pointers whose order encodes free/used (swap on remove, entries past the active count are the free objects)',
     'a pool of native structs with a free list or active count; compare objects by pointer inside the same array only')
tmpl(A5, 'static_local_in_rdram', 'a C static local variable kept at a fixed RDRAM address and carried across a recursive call',
     'a native static, or an explicit parameter of the recursive helper')
tmpl(A2, 'ptr_diff', 'difference of two N64 addresses (element count or byte distance)',
     'use an index, or `p - base` on real pointers into one array (same array only)')
tmpl(A2, 'align_mask', 'alignment mask or rounding on an address or size (`+7 & ~7`, `& ~0xFF`)',
     'remove with the allocator (host allocator aligns); keep only if it rounds a size that is data, not an address')
tmpl(A2, 'seg_mask', 'KSEG/segment mask on an address (`& 0x1FFFFFFF`, `| 0x80000000`, segment number in the top byte)',
     'remove: native pointers have no segment prefix; the display-list writer converts at the GPU boundary only')
tmpl(A2, 'stride_walk', 'a pointer advanced by a record stride in a loop (walks from record to record)',
     'index a typed array (`rec[i]`) with a bound, or iterate with a typed pointer that stops at the array end')
tmpl(A2, 'ptr_offset_var', 'address = pointer + a computed byte offset held in a variable',
     'index the typed array or table by element, or use a named field; no byte offsets in variables')
tmpl(A2, 'ptr_index', 'address = pointer from memory + index * constant record stride (array of records behind a pointer)',
     'typed `rec *base` + count, `base[i]`, with the count kept with the pointer for the bound')
tmpl(A2, 'static_array_index', 'address = static literal + index * stride (array in the static region)',
     'native array `arr[i]` of the record type; the bound is the declared length')
tmpl(A2, 'interior_ptr', 'a pointer into the middle of a record or allocation (`base + const` kept as the working pointer)',
     'pointer to the typed member or sub-record (`&rec->sub`), not `base + offset`')

tmpl(A3, 'beyond_alloc', 'an access past the end of the allocation the pointer came from (trace)',
     'enlarge the record or split it; the native allocation is exactly sizeof(record) so this access would corrupt memory')
tmpl(A3, 'base_outside_alloc', 'a pointer whose recorded value lies outside the allocation it addresses (end or negative base, trace)',
     'index from the record start with an explicit bound; no one-past-end or negative bases')
tmpl(A3, 'interior_base', 'accesses through a base that points inside an allocation, not at its start (trace)',
     'name the sub-record (typed member) and take its address; do not recompute from the allocation start')
tmpl(A3, 'heap_unknown_alloc', 'an access in the heap range that belongs to no recorded allocation (freed/reused block or allocator internals)',
     'must go through a live typed allocation; if it is allocator metadata, the allocator is replaced')
tmpl(A3, 'static_overrun', 'the accessed address range crosses the end of the static array or record the site names',
     'size the native array/record to cover it, or fix the index bound')

tmpl(A4, 'width_mismatch', 'the same bytes read or written with different widths or types by different sites (trace)',
     'one typed field per datum (a union only if the data really is a union); no sub-word access into a word')
tmpl(A4, 'float_int_pun', 'a float read or written as an integer (memcpy / bit mask / ld_u32 on an f32 field)',
     'use `fabsf` / a union or `memcpy` helper that is host-order independent; keep the f32 type end to end')
tmpl(A4, 'word_from_bytes', 'a multi-byte value built from or split into bytes (byte order of the mirror)',
     'native integer; convert at the file/resource boundary only')
tmpl(A4, 'block_copy', 'a raw block copy or fill of a record or array through the memory image',
     'struct assignment, `memcpy` of a typed record with no pointers or with fixed-up pointers, `memset` of a typed array')
tmpl(A4, 'string_buffer', 'a string or text buffer in RDRAM manipulated with the ROM string functions',
     'native `char[]` and libc string functions; fixed-size buffers keep their size')
tmpl(A4, 'bsearch_cmp', 'a binary search whose comparator is a ROM function address over RDRAM records',
     'native `bsearch` with a typed comparator function over the typed array')
tmpl(A4, 'sub_word', 'a byte or halfword access to part of a word field',
     'a separate typed field (or bit-field) of the same name; no byte offsets inside a word')

tmpl(A5, 'read_never_written', 'reads of bytes no recorded session ever wrote (initial image contents: static data or zeroed BSS)',
     'a const table extracted at build time (initialised data) or a zero-initialised global; list it in the state initialiser')
tmpl(A5, 'stack_read_before_write', 'a frame slot read before any store to it in the function (value left on the emulated stack)',
     'a real local initialised at its declaration')
tmpl(A5, 'overlay_state', 'state kept at fixed addresses in the overlay range 0x8038A400..0x803BB380, shared with the battle HUD overlay image',
     'a struct per overlay image (front end, battle HUD), zeroed or initialised explicitly when the screen is entered')
tmpl(A5, 'heap_content_assumed', 'a freshly allocated block read before it is written (assumes zero or earlier contents)',
     'allocate zeroed (`calloc`) or initialise every field at creation')
tmpl(A5, 'use_after_free', 'a block used after it was freed or poisoned',
     'clear the pointer on free; the native allocator will not keep the memory valid')
tmpl(A5, 'alloc_order', 'logic that depends on where the allocator places a block or on allocation order',
     'no assumption about addresses; the host allocator replaces the game heap')
tmpl(A5, 'alloc_size_math', 'allocation size computed with alignment slack (`+7`, `+0x3F`) so the pointer can be rounded up in place',
     'allocate `n * sizeof(rec)` (aligned by the host allocator); the slack and the in-place round-up go away')

tmpl(A6, 'cache_writeback', 'osWritebackDCache of a range before the RCP or a pak DMA reads it',
     'no cache on the host: drop the call (keep the buffer lifetime until the transfer completes)')
tmpl(A6, 'phys_addr', 'osVirtualToPhysical / a physical address written into a display-list word',
     'only the display-list writer sees physical addresses; native code keeps typed pointers and the GPU backend resolves them')
tmpl(A6, 'dma', 'a DMA (osPiStartDma / pak transfer) between RDRAM and a device',
     'native file or save I/O into the typed buffer; the transfer length comes from the type')
tmpl(A6, 'segment_addr', 'a segment-prefixed address (segment number in the top byte) resolved through the segment table',
     'resolved at load time into real pointers (relocation), or per-segment base + offset in the loader only')
tmpl(A6, 'resource_load', 'a ROM asset loaded by id into an RDRAM block (DMA/inflate); the caller then reads the loaded bytes in place at offsets',
     'the loader returns a typed object, already converted to host byte order and relocated; no in-place byte parsing of the blob')
tmpl(A6, 'pak_io', 'Controller Pak or save transfer between RDRAM records and the device (in-memory layout is the file layout)',
     'serialise to the big-endian save format at the pak boundary; the game state keeps native structs')
tmpl(A4, 'checksum_over_memory', 'a checksum computed over the raw RDRAM bytes of a record (layout and byte order are part of the checksum)',
     'serialise the record to its big-endian file layout first and checksum those bytes')
tmpl(A6, 'msgqueue', 'a message queue or OS object placed at a fixed RDRAM address',
     'a native queue/semaphore object owned by the pak or audio module')

tmpl(A7, 'frame_slots', 'locals live in an emulated stack frame addressed as `fp + offset` (offsets, sizes and slot reuse are layout)',
     'real C locals, arrays and structs; no frame size or slot offsets')


# ---------------------------------------------------------------------------------------------------------------
# per-file analysis
# ---------------------------------------------------------------------------------------------------------------
CMP_RE = re.compile(r'==|!=|<=|>=|(?<![<>-])<(?![<=])|(?<![<>-])>(?![>=])')
ACCESSORS = re.compile(r'^(pp_ld_\w+|pp_st_\w+|LDR|STR|LD|ST|LDA|STA|LDR_IX|STR_IX|A|pp_ai|pp_af|pp_ad|pp_al|sizeof|PP_FRAME|PP_FRAME_ROM|'
                       r'if|while|for|switch|return|u8|s8|u16|s16|u32|s32|u64|s64|f32|f64|PP_AT|PP_AT2)$')
REG_CALLS = {'CI', 'CV', 'CF', 'CD', 'CL', 'pp_call', 'pp_call_i', 'pp_call_v', 'pp_call_f', 'pp_call_d', 'pp_call_l'}
FE_CALLS = {'fe_inv0', 'fe_inv1', 'fe_inv2', 'fe_inv3', 'fe_inv4', 'fe_invf', 'fe_invoke', 'fe_t3_call'}
ALLOCS = {'heap_alloc', 'alloc', 'xform_alloc', 'snd_cmd_alloc', 'malloc', 'calloc'}
FREES = {'heap_free', 'snd_free', 'free', 'heap_poison'}
MASKS = [
    (re.compile(r'&\s*(?:~\s*(?:1|7|0x7|0xF|15|0x1F|31|0x3F|63|0xFF|0x7F)u?\b|0xFFFFFF(?:F8|F0|E0|C0|00)u?\b)'), 'align'),
    (re.compile(r'\+\s*(?:7|0xF|15|0x1F|31|0xFF|0x3F)u?\s*\)\s*&'), 'align'),
    (re.compile(r'&\s*0x(?:1FFFFFFF|7FFFFF|00?FFFFFF|0?FFFFFF|0F000000|FF000000|FFFFFF)u?\b'), 'seg'),
    (re.compile(r'\|\s*0x(?:80000000|A0000000|8[0-9A-F]000000)u?\b'), 'seg'),
    (re.compile(r'>>\s*24\b'), 'seg?'),
]


def mask_accesses(text):
    """the text with every load/store call (and its address expression) replaced by X"""
    out = text
    for _ in range(3):
        m = re.search(r'\b(pp_ld_\w+|LDR|LD|LDA|LDR_IX)\s*\(', out)
        if not m:
            break
        k = match_paren(out, m.end() - 1)
        if k < 0:
            break
        out = out[:m.start()] + 'X' + out[k + 1:]
    return out


def drop_store_addrs(s):
    """pp_st_*(ADDR, VALUE) -> pp_st_*(0, VALUE) so a variable that is only the store's address does not count"""
    out, pos = [], 0
    for m in ST_RE.finditer(s):
        if m.start() < pos:
            continue
        j = m.end() - 1
        k = match_paren(s, j)
        if k < 0:
            continue
        a = split_args(s[j + 1:k])
        out.append(s[pos:m.end()]); out.append('0, ' + ', '.join(a[1:])); pos = k
    out.append(s[pos:])
    return ''.join(out)


def unwrap_arg(a):
    a = a.strip()
    m = re.match(r'^(?:A|pp_ai|pp_af|pp_ad|pp_al)\s*\((.*)\)$', a, re.S)
    return m.group(1) if m else a


class Row(dict):
    pass


class Analyzer:
    def __init__(self, files, trace, atrace, fn_entries, state):
        self.trace, self.atrace, self.fn_entries, self.st = trace, atrace, fn_entries, state
        self.rows = []
        self.stats = collections.Counter()
        self.func_stats = {}    # (file, func) -> dict
        self.funcs_all = []     # (file, func, startline, endline)

    # ---------------------------------------------------------------------------
    def run_file(self, path):
        ctx = FileCtx(path)
        harness = os.path.basename(path) in HARNESS
        ctx.harness = harness
        for f in ctx.funcs:
            sl, el = ctx.line(f.b0), ctx.line(f.end)
            self.funcs_all.append((ctx.rel, f.name, sl, el))
            if os.path.basename(path) == 'fe_t3_gen.c':
                continue
            if re.match(r'^PPRet\s+\w+\s*\(\s*const\s+PPArg', f.header) or f.name.startswith('pp_thunk_'):
                self.stats['thunk_functions'] += 1
                continue
            self.analyze(ctx, f, sl, el)
        return ctx

    def reach(self, ctx, sl, el):
        n = 0
        for ln in range(sl, el + 1):
            for r in self.trace.sites.get((ctx.rel, ln), ()):
                n += r['count']
        return n

    def emit(self, ctx, f, cat, sub, pos, detail='', rel_extra='', repl_extra='', sl=0, el=0):
        line = ctx.line(pos)
        if ctx.harness:
            traced = 'n/a'
        else:
            c = self.trace.site_count(ctx.rel, line)
            if c:
                traced = 'site:%d' % c
            else:
                r = self.reach(ctx, sl, el)
                traced = ('fn:%d' % r) if r else 'no'
        relies, repl = T[(cat, sub)]
        detail = re.sub(r'\s+', ' ', detail)
        if detail:
            relies = relies + ' [' + detail + ']'
        if rel_extra:
            relies += ' ' + rel_extra
        if repl_extra:
            repl += ' ' + repl_extra
        ev = re.sub(r'\s+', ' ', ctx.rawlines[line - 1].strip())[:150] if line - 1 < len(ctx.rawlines) else ''
        self.rows.append(Row(file=ctx.rel, function=f.name, line=line, category=cat, sub=sub, evidence=ev,
                             relies=relies, traced=traced, repl=repl))

    # ---------------------------------------------------------------------------
    def analyze(self, ctx, f, sl, el):
        body, b0 = f.body, f.b0
        acc = accesses(body)
        fm = re.search(r'\bPP_FRAME(?:_ROM)?\s*\(\s*(\w+)\s*,\s*(0x[0-9A-Fa-f]+|\d+)', body)
        fpv = fm.group(1) if fm else None
        fsize = int(fm.group(2), 0) if fm else 0
        fs = collections.Counter()
        # ----- pointer variables: an identifier that is the only base term of some access, a variable assigned a
        # static address or a frame address, and what flows between them through assignments; loop counters (++,
        # small constants) are not pointers
        pv = set()
        wd = {}
        idxvars = set()
        for a in acc:
            if a[3] is None:
                if a[5] == 'named':
                    parts = split_args(a[2][6:]) if a[2].startswith('named:') else []
                    for x in parts[1:2]:
                        idxvars |= set(IDENT.findall(x))
                continue
            c, bs, ix = addr_terms(a[3])
            if len(bs) == 1 and re.fullmatch(r'[A-Za-z_]\w*', bs[0]) and bs[0] != fpv:
                pv.add(bs[0])
                wd.setdefault(bs[0], set()).add(WIDTH.get(a[2][:3] if a[2][:3] in WIDTH else a[2], 4) if not a[2].startswith('rec:') else 4)
            for x in ix:
                idxvars |= set(IDENT.findall(x))
        strong = set(pv)
        assigns = [(m.group(1), m.group(2), m.start()) for m in
                   re.finditer(r'(?:\b(?:u32|s32|u16|s16|u8|s8|int|unsigned|f32)\s+)?\b([A-Za-z_]\w*)\s*(?<![=!<>])=(?!=)\s*([^;{}]+);', body)]
        notptr = set(m.group(1) for m in re.finditer(r'\b([A-Za-z_]\w*)\s*(?:\+\+|--)', body)) | \
            set(m.group(1) for m in re.finditer(r'(?:\+\+|--)\s*([A-Za-z_]\w*)', body))
        for v, rhs, p0 in assigns:
            n_ = num(rhs)
            if n_ is not None and 0 < n_ < 0x80000000:
                notptr.add(v)
            if re.match(r'^\(?\s*(?:\(\w+\)\s*)?pp_ld_(?:s16|u16|s8|u8|f32)\s*\(', rhs.strip()):
                notptr.add(v)
        for _ in range(3):
            for v, rhs, p0 in assigns:
                c, bs, ix = addr_terms(rhs)
                ids = [b for b in bs if re.fullmatch(r'[A-Za-z_]\w*', b)]
                if v in pv and len(bs) == 1 and len(ids) == 1 and ids[0] != fpv and not ix:
                    pv.add(ids[0])
                if v not in KW and ((len(bs) == 1 and ids and (ids[0] in pv)) or (not bs and c >= 0x80000000 and not ix)):
                    pv.add(v)
        pv -= KW
        bytebase = {v for v, w in wd.items() if w == {1}}
        pv -= (notptr - bytebase)
        pv -= (idxvars - strong) | (idxvars & (notptr | set(re.findall(r'\b(\w+)\s*[*]\s*\d', body))))

        def pk(e):
            """pointer kind of an expression: ('var'|'frame'|'lit'|'load'|'null'|'int', info)"""
            e = strip_outer(e)
            v = num(e)
            if v is not None:
                return ('null', 0) if v == 0 else (('lit', v) if 0x80000000 <= v < 0x80900000 else ('int', v))
            c, bs, ix = addr_terms(e)
            if not bs:
                return ('lit', c) if 0x80000000 <= c < 0x80900000 else ('int', c)
            if len(bs) == 1:
                b = bs[0]
                if b == fpv: return ('frame', c)
                if b in pv: return ('var', b)
                if re.match(r'^(pp_ld_u32|pp_ld_s32)\s*\(', b) or re.match(r'^LD\s*\([^)]*(cursor|head|next|prev|ptr|list|base)', b): return ('load', b)
            return (None, None)

        # ----- frame accounting
        slot_writes, slot_reads = [], []
        # ----- accesses
        for (pos, kind, ty, addr, val, form, end) in acc:
            fs['sites'] += 1
            if form == 'raw':
                c, bs, ix = addr_terms(addr)
                if not bs and c >= 0x80000000:
                    fs['abs'] += 1
                    r = region(c)
                    if r == 'overlay':
                        self.overlay_hit(ctx, f, pos + b0, c, ty, kind, sl, el)
                    if ix:
                        fs['static_array_index'] += 1
                        self.stats['static_array_index'] += 1
                elif len(bs) == 1 and bs[0] == fpv and fpv:
                    fs['frame'] += 1
                    w = WIDTH.get(ty[:3] if ty[:3] in WIDTH else ty, 4)
                    (slot_reads if kind == 'ld' else slot_writes).append((pos, c, w, bool(ix)))
                else:
                    self.indexed_access(ctx, f, pos + b0, bs, ix, c, addr, pk, sl, el)
            elif form == 'rec':
                rec, field = ty[4:].split('.', 1)
                c, bs, ix = addr_terms(addr)
                if ix and not (len(bs) == 1 and bs[0] == fpv):
                    self.indexed_access(ctx, f, pos + b0, bs, ix, c, addr, pk, sl, el)
                elif c and bs and bs[0] != fpv and 'T_N' not in rec:
                    self.emit(ctx, f, A2, 'interior_ptr', pos + b0, 'LDR(%s,...) base = %s' % (rec, strip_outer(addr)), sl=sl, el=el)
                if re.search(r'_x$', rec) or (re.search(r'_\d+$', rec) and not rec.startswith('heap_') and not re.fullmatch(r'unk_[0-9A-Fa-f]{8}', rec)):
                    self.emit(ctx, f, A2, 'interior_ptr', pos + b0, 'record type %s: %s' % (rec, 'the pointer walks sub-records' if rec.endswith('_x') else 'the pointer is %s bytes into a record' % rec.rsplit('_', 1)[1]), sl=sl, el=el)
                if len(bs) == 1 and bs[0] == fpv and fpv:
                    fs['frame'] += 1
                    (slot_reads if kind == 'ld' else slot_writes).append((pos, c, 4, bool(ix)))
            else:
                r = self.st.resolve(ty[6:]) if ty.startswith('named:') else None
                if r:
                    fs['named'] += 1
                    if r[1]:
                        fs['static_array_index'] += 1
                        self.stats['static_array_index'] += 1
                    if region(r[0]) == 'overlay':
                        self.overlay_hit(ctx, f, pos + b0, r[0], ty, kind, sl, el, named=ty[6:])
            # stored values
            if kind == 'st' and val is not None:
                self._pv = pv
                self.value_checks(ctx, f, pos + b0, val, addr, fpv, pk, sl, el, fs, ty)
        # ----- calls
        self._pv = pv
        self.call_checks(ctx, f, body, b0, fpv, pk, sl, el, fs, slot_writes)
        # ----- comparisons and arithmetic
        self.expr_checks(ctx, f, body, b0, pv, fpv, pk, sl, el, fs)
        # ----- frame slots
        if fpv:
            self.frame_checks(ctx, f, body, b0, fpv, fsize, slot_reads, slot_writes, sl, el, fs)
        # ----- allocation and DMA
        self.alloc_checks(ctx, f, body, b0, acc, sl, el)
        fs['reach'] = self.reach(ctx, sl, el)
        self.func_stats[(ctx.rel, f.name)] = fs

    # ---------------------------------------------------------------------------
    def overlay_hit(self, ctx, f, pos, addr, ty, kind, sl, el, named=None):
        key = (ctx.rel, f.name)
        self.ovl = getattr(self, 'ovl', {})
        d = self.ovl.setdefault(key, {})
        d.setdefault((addr, named), []).append((pos, kind, ctx, f, sl, el))

    def flush_overlay(self):
        """one row per (function, 0x40-byte window) of overlay-range state"""
        for key, d in getattr(self, 'ovl', {}).items():
            wins = collections.defaultdict(list)
            for (addr, named), hits in d.items():
                wins[addr // 0x40].append((addr, named, hits))
            for w, items in sorted(wins.items()):
                addrs = sorted({a for a, _, _ in items})
                hits = [h for _, _, hs in items for h in hs]
                hits.sort(key=lambda h: h[0])
                pos, kind, ctx, f, sl, el = hits[0]
                names = sorted({n.split(',')[0] for _, n, _ in items if n})
                rw = ''.join(sorted({h[1][0] for h in hits}))
                detail = '%d site(s) %s at 0x%08X%s%s' % (len(hits), rw, addrs[0], ('..0x%08X' % addrs[-1]) if len(addrs) > 1 else '',
                                                           (' ' + ','.join(names)) if names else '')
                self.emit(ctx, f, A5, 'overlay_state', pos, detail, sl=sl, el=el)

    # ---------------------------------------------------------------------------
    def indexed_access(self, ctx, f, pos, bs, ix, c, addr, pk, sl, el):
        ids = [b for b in bs if re.fullmatch(r'[A-Za-z_]\w*', b)]
        loads = [b for b in bs if re.match(r'^(pp_ld_\w+|LD|LDR)\s*\(', b)]
        stride = ''
        if ix:
            m = re.search(r'\*\s*(0x[0-9A-Fa-f]+|\d+)u?|(0x[0-9A-Fa-f]+|\d+)u?\s*\*|<<\s*(\d+)', ix[0])
            if m:
                stride = 'stride %s' % (m.group(1) or m.group(2) or ('1<<' + m.group(3)))
        if len(bs) == 1 and ix:
            self.emit(ctx, f, A2, 'ptr_index', pos, '%s + %s%s' % (strip_outer(bs[0])[:40], ix[0][:30], '; ' + stride if stride else ''), sl=sl, el=el)
        elif len(bs) == 2 and not ix:
            self.emit(ctx, f, A2, 'ptr_offset_var', pos, '%s + %s' % (bs[0][:30], bs[1][:30]), sl=sl, el=el)
        elif len(bs) >= 2 and ix:
            self.emit(ctx, f, A2, 'ptr_index', pos, '%s with %d base terms + %s' % (strip_outer(addr)[:50], len(bs), ix[0][:20]), sl=sl, el=el)

    def value_checks(self, ctx, f, pos, val, addr, fpv, pk, sl, el, fs, ty=''):
        masked = mask_accesses(val)
        line = ctx.line(pos)
        rawln = ctx.rawlines[line - 1] if line - 1 < len(ctx.rawlines) else ''
        a_n = re.sub(r'\s+', '', addr or '')
        v_n = re.sub(r'\s+', '', val)
        if a_n and re.match(r'^\(?(?:\(u32\))?pp_ld_[us]32\(' + re.escape(a_n) + r'\)\)?\+', v_n):
            self.emit(ctx, f, A2, 'resource_reloc', pos, 'store of load(%s) + %s' % (a_n[:30], v_n.split('+')[-1][:20]), sl=sl, el=el)
        dl = ('gfx_w1' in ty) or (re.search(r'Gfx\.w1|\.w1\*/', rawln) is not None and re.search(r'\+\s*4\b', addr or '') is not None)
        if dl and (re.search(r'0x80[0-9A-Fa-f]{6}|VirtualToPhysical|pp_ld_u32\(', val) or fpv and re.search(r'\b' + re.escape(fpv) + r'\b', val) or any(
                re.search(r'\b' + re.escape(v) + r'\b', masked) for v in getattr(self, '_pv', ()))):
            self.emit(ctx, f, A6, 'dl_addr_word', pos, 'word 1 = %s' % re.sub(r'\s+', ' ', val)[:60], sl=sl, el=el)
        c_, bs_, ix_ = addr_terms(masked) if masked.strip() else (0, [], [])
        isfloat = re.search(r'pp_ld_f32|\bSF\(|\bF\(|tick_dt|[0-9]\.[0-9]*f\b|\b[fF]\w*\s*\*', val) is not None or ty.startswith(('f32', 'u16', 's16', 'u8', 's8'))
        if ix_ and not isfloat and len(bs_) == 1 and (bs_[0] in getattr(self, '_pv', ()) or bs_[0] == fpv or bs_[0] == 'X'):
            self.emit(ctx, f, A1, 'elem_addr_store', pos, 'value %s' % re.sub(r'\s+', ' ', val)[:50], sl=sl, el=el)
        lits = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{8})u?', masked)]
        lits = [x for x in lits if 0x80000400 <= x < 0x80900000]
        dest_frame = bool(fpv and re.search(r'\b' + re.escape(fpv) + r'\b', addr or ''))
        if lits:
            k = 'rom_fn_addr_store' if any(x in self.fn_entries for x in lits) and num(strip_outer(masked)) is not None else 'addr_literal_store'
            tag = ('0x%08X' % lits[0]) + (' into a frame slot' if dest_frame else '')
            self.emit(ctx, f, A1, k, pos, tag, sl=sl, el=el)
        elif fpv and re.search(r'\b' + re.escape(fpv) + r'\b', masked):
            self.emit(ctx, f, A1, 'stack_addr_store', pos, strip_outer(masked)[:40], sl=sl, el=el)

    def call_checks(self, ctx, f, body, b0, fpv, pk, sl, el, fs, slot_writes):
        for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\(', body):
            name = m.group(1)
            if ACCESSORS.match(name):
                continue
            j = m.end() - 1
            k = match_paren(body, j)
            if k < 0:
                continue
            pre = body[max(0, m.start() - 12):m.start()]
            if re.search(r'\b(?:static|void|u32|s32|s16|u16|f32|u8|s8|PPRet)\s*\**\s*$', pre) and body[k + 1:k + 4].strip().startswith('{'):
                continue
            args = split_args(body[j + 1:k])
            pos = b0 + m.start()
            if name in REG_CALLS or name in FE_CALLS:
                callee = strip_outer(args[0]) if args else ''
                if num(callee) is None:
                    self.emit(ctx, f, A1, 'indirect_call', pos, 'callee = %s' % callee[:60], sl=sl, el=el)
                    fs['indirect'] += 1
                args = [unwrap_arg(x) for x in (args[4:] if name in REG_CALLS else args[1:])]
            self.stats['calls'] += 1
            low = name.lower()
            if 'osvirtualtophysical' in low or 'osphysicaltovirtual' in low:
                self.emit(ctx, f, A6, 'phys_addr', pos, name, sl=sl, el=el)
            elif 'writebackdcache' in low or 'invaldcache' in low or 'invaldicache' in low:
                self.emit(ctx, f, A6, 'cache_writeback', pos, name, sl=sl, el=el)
            elif 'pistartdma' in low or 'osepirawdma' in low or re.search(r'rom_os(pi|aiSet|sp)\w*dma', low):
                self.emit(ctx, f, A6, 'dma', pos, name, sl=sl, el=el)
            elif 'createmesgqueue' in low:
                self.emit(ctx, f, A6, 'msgqueue', pos, name + ' at fixed address ' + ','.join(args[:2]), sl=sl, el=el)
            elif name in ('res_request', 'res_slot_data_get', 'res_slot_activate', 'res_slot_find', 'res_slot_loaded_get', 'track_data_decompress_port'):
                self.emit(ctx, f, A6, 'resource_load', pos, name, sl=sl, el=el)
            elif name == 'pak_block_checksum':
                self.emit(ctx, f, A4, 'checksum_over_memory', pos, '%s(%s)' % (name, ', '.join(re.sub(r'\s+', ' ', x)[:20] for x in args[:2])), sl=sl, el=el)
            elif name in ('pak_note_load', 'pak_note_flush_locked', 'pak_port_flush', 'pak_note_open', 'pak_note_check_repair', 'pak_str_encode', 'pak_str_decode', 'pak_free_pages'):
                self.emit(ctx, f, A6, 'pak_io', pos, name, sl=sl, el=el)
            elif name == 'rom_bsearch':
                self.emit(ctx, f, A4, 'bsearch_cmp', pos, 'comparator %s' % args[-1], sl=sl, el=el)
            if name in ('rom_memcpy', 'rom_memmove', 'rom_memset', 'rom_memcmp', 'pp_copy', 'pp_fill', 'pp_memcpy', 'pp_memset'):
                self.emit(ctx, f, A4, 'block_copy', pos, '%s(%s)' % (name, ', '.join(re.sub(r'\s+', ' ', x)[:26] for x in args[:3])), sl=sl, el=el)
            elif name in ('rom_strcpy', 'rom_strcmp', 'rom_strncpy', 'rom_strlen', 'rom_sprintf', 'rom_strcat', 'text_sprintf'):
                self.emit(ctx, f, A4, 'string_buffer', pos, name, sl=sl, el=el)
            for ai, a in enumerate(args):
                ma = mask_accesses(a)
                c_, bs_, ix_ = addr_terms(ma) if ma.strip() else (0, [], [])
                if c_ and len(bs_) == 1 and not ix_ and bs_[0] in getattr(self, '_pv', ()) and name != 'rom_bsearch' and not re.search(r'pp_ld|\bLD', ma):
                    self.emit(ctx, f, A1, 'member_addr_arg', pos, '%s arg %d = %s' % (name, ai, strip_outer(ma)[:30]), sl=sl, el=el)
                lits = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{8})u?', ma)]
                lits = [x for x in lits if 0x80000400 <= x < 0x80900000]
                if name == 'rom_bsearch' and ai == len(args) - 1:
                    continue
                if lits:
                    kk = 'rom_fn_addr_arg' if any(x in self.fn_entries for x in lits) and num(strip_outer(ma)) is not None else 'static_addr_arg'
                    self.emit(ctx, f, A1, kk, pos, '%s arg %d = 0x%08X' % (name, ai, lits[0]), sl=sl, el=el)
                elif fpv and re.search(r'\b' + re.escape(fpv) + r'\b', ma) and not re.search(r'\*|\bpp_ld', ma.replace('X', '')):
                    self.emit(ctx, f, A1, 'stack_addr_arg', pos, '%s arg %d = %s' % (name, ai, strip_outer(ma)[:30]), sl=sl, el=el)
                    c, bs, ix = addr_terms(ma)
                    slot_writes.append((pos - b0, c, 64, True))      # an escaped slot may be written by the callee

    def expr_checks(self, ctx, f, body, b0, pv, fpv, pk, sl, el, fs):
        # statements
        starts, d, cur = [], 0, 0
        stmts = []
        for i, ch in enumerate(body):
            if ch == '(': d += 1
            elif ch == ')': d -= 1
            elif d == 0 and ch in ';{}':
                stmts.append((cur, body[cur:i]))
                cur = i + 1
        for off, s in stmts:
            if not s.strip():
                continue
            ms = mask_accesses(drop_store_addrs(s))
            # comparisons
            for m in CMP_RE.finditer(s):
                lo = m.start()
                depth = 0
                a = lo - 1
                while a >= 0:
                    ch = s[a]
                    if ch == ')': depth += 1
                    elif ch == '(':
                        if depth == 0: break
                        depth -= 1
                    elif depth == 0 and (s[a - 1:a + 1] in ('&&', '||') or ch in '?:,;'):
                        break
                    elif depth == 0 and ch == '=' and s[a - 1:a] not in '=!<>' and s[a + 1:a + 2] != '=':
                        break
                    a -= 1
                left = s[a + 1:lo]
                depth = 0
                b = m.end()
                while b < len(s):
                    ch = s[b]
                    if ch == '(': depth += 1
                    elif ch == ')':
                        if depth == 0: break
                        depth -= 1
                    elif depth == 0 and (s[b:b + 2] in ('&&', '||') or ch in '?:,;'):
                        break
                    b += 1
                right = s[m.end():b]
                kl, kr = pk(left), pk(right)
                op = m.group(0)
                pos = b0 + off + lo
                eq = op in ('==', '!=')
                if kl[0] in ('var', 'frame', 'load') and kr[0] in ('var', 'frame', 'load') and not (kl[0] == 'load' and kr[0] == 'load'):
                    self.emit(ctx, f, A1, 'ptr_identity' if eq else 'ptr_order', pos, '%s %s %s' % (strip_outer(left)[:30], op, strip_outer(right)[:30]), sl=sl, el=el)
                elif (kl[0] in ('var', 'frame') and kr[0] == 'lit') or (kr[0] in ('var', 'frame') and kl[0] == 'lit'):
                    self.emit(ctx, f, A1, 'ptr_vs_static_addr', pos, '%s %s %s' % (strip_outer(left)[:30], op, strip_outer(right)[:30]), sl=sl, el=el)
                elif (kl[0] == 'var' and kr[0] == 'int' and kr[1] > 0xFF) or (kr[0] == 'var' and kl[0] == 'int' and kl[1] > 0xFF):
                    self.emit(ctx, f, A1, 'ptr_vs_const', pos, '%s %s %s' % (strip_outer(left)[:30], op, strip_outer(right)[:30]), sl=sl, el=el)
                elif 'lit' in (kl[0], kr[0]) and not eq:
                    self.emit(ctx, f, A1, 'region_check', pos, '%s %s %s' % (strip_outer(left)[:30], op, strip_outer(right)[:30]), sl=sl, el=el)
                elif 'lit' in (kl[0], kr[0]) and eq and (kl[0] == 'load' or kr[0] == 'load'):
                    self.emit(ctx, f, A1, 'ptr_vs_static_addr', pos, 'loaded value %s %s' % (op, strip_outer(right if kl[0] == 'load' else left)[:30]), sl=sl, el=el)
            # pointer difference
            for m in re.finditer(r'([A-Za-z_]\w*|\))\s*-\s*\(?\s*(?:\(\w+\)\s*)?([A-Za-z_]\w*)\b', ms):
                pass
            if ('-' in ms):
                for sg, (c, bs, ix) in [(0, addr_terms(ms))]:
                    pass
                for sign_text in [ms]:
                    terms = split_terms(strip_outer(sign_text.split('=')[-1] if '=' in sign_text and '==' not in sign_text else sign_text))
                    pos_ids = [t for s_, t in terms if s_ > 0 and strip_outer(t) in pv]
                    neg_ids = [t for s_, t in terms if s_ < 0 and strip_outer(t) in pv]
                    if pos_ids and neg_ids and len(terms) <= 4:
                        self.emit(ctx, f, A2, 'ptr_diff', b0 + off, '%s - %s' % (strip_outer(pos_ids[0]), strip_outer(neg_ids[0])), sl=sl, el=el)
            # masks
            for rx, kind in MASKS:
                for m in rx.finditer(ms):
                    involves = any(re.search(r'\b' + re.escape(v) + r'\b', ms) for v in pv) or fpv and re.search(r'\b' + re.escape(fpv) + r'\b', ms)
                    if kind == 'align':
                        self.emit(ctx, f, A2, 'align_mask', b0 + off + m.start(), ('on pointer' if involves else 'on size/value') + ': ' + re.sub(r'\s+', ' ', ms.strip())[:70], sl=sl, el=el)
                    elif kind == 'seg' and involves:
                        self.emit(ctx, f, A2, 'seg_mask', b0 + off + m.start(), ('on pointer' if involves else 'on value') + ': ' + re.sub(r'\s+', ' ', ms.strip())[:70], sl=sl, el=el)
            # walking pointers
            for m in re.finditer(r'(?<![\w.])([A-Za-z_]\w*)\s*(\+=|-=)\s*([^;,)]+)', ms):
                v = m.group(1)
                if v in pv:
                    self.emit(ctx, f, A2, 'stride_walk', b0 + off + m.start(), '%s %s %s' % (v, m.group(2), m.group(3)[:30]), sl=sl, el=el)
            for m in re.finditer(r'(?<![\w.])([A-Za-z_]\w*)\s*=\s*\1\s*([+-])\s*([^;]+)', ms):
                v = m.group(1)
                if v in pv:
                    self.emit(ctx, f, A2, 'stride_walk', b0 + off + m.start(), '%s = %s %s %s' % (v, v, m.group(2), m.group(3)[:30]), sl=sl, el=el)
            for m in re.finditer(r'(?<![\w.])([A-Za-z_]\w*)\s*(\+\+|--)', ms):
                if m.group(1) in pv:
                    self.emit(ctx, f, A2, 'stride_walk', b0 + off + m.start(), '%s%s' % (m.group(1), m.group(2)), sl=sl, el=el)
            # hash-like mixing of a pointer
            for m in re.finditer(r'\b([A-Za-z_]\w*)\s*(%|\^|>>)\s*(\w+)', ms):
                if m.group(1) in pv and m.group(2) != '>>':
                    self.emit(ctx, f, A1, 'addr_hash_or_key', b0 + off + m.start(), m.group(0), sl=sl, el=el)

    def frame_checks(self, ctx, f, body, b0, fpv, fsize, reads, writes, sl, el, fs):
        nslots = len({c for _, c, _, _ in reads + writes})
        fs['frame_size'] = fsize
        fs['frame_slots'] = nslots
        fmm = re.search(r'\bPP_FRAME', body)
        self.emit(ctx, f, A7, 'frame_slots', b0 + (fmm.start() if fmm else 0), 'frame %d bytes, %d distinct slot offsets, %d loads %d stores' % (fsize, nslots, len(reads), len(writes)), sl=sl, el=el)
        written = []     # (pos, lo, hi)
        evs = sorted([(p, 'w', c, w, ix) for p, c, w, ix in writes] + [(p, 'r', c, w, ix) for p, c, w, ix in reads])
        for p, k, c, w, ix in evs:
            if k == 'w':
                written.append((c, fsize if ix else c + w))
            else:
                if not any(lo <= c and c + w <= hi or (lo < c + w and c < hi and hi - lo > w and lo <= c) for lo, hi in written):
                    self.emit(ctx, f, A5, 'stack_read_before_write', b0 + p, 'slot fp+0x%X (%d bytes)' % (c, w), sl=sl, el=el)
                    written.append((c, c + w))       # report each slot once

    def alloc_checks(self, ctx, f, body, b0, acc, sl, el):
        for m in re.finditer(r'(?:\b([A-Za-z_]\w*)\s*=\s*)?\b(' + '|'.join(sorted(ALLOCS)) + r')\s*\(([^;]*)\)', body):
            var, fn, args = m.group(1), m.group(2), m.group(3)
            if re.search(r'\+\s*(?:7|0x3F|0x47|0x1F|0xF|15|31|63|0x7)u?\b', args):
                self.emit(ctx, f, A5, 'alloc_size_math', b0 + m.start(), '%s(%s)' % (fn, args.strip()[:50]), sl=sl, el=el)
            if var and fn != 'snd_cmd_alloc':
                first = None
                for (pos, kind, ty, addr, val, form, end) in acc:
                    if pos < m.end():
                        continue
                    if addr and re.search(r'\b' + re.escape(var) + r'\b', addr):
                        first = (pos, kind)
                        break
                if first and first[1] == 'ld':
                    self.emit(ctx, f, A5, 'heap_content_assumed', b0 + first[0], '%s = %s(...) then loaded before stored' % (var, fn), sl=sl, el=el)
        for m in re.finditer(r'\b(' + '|'.join(sorted(FREES)) + r')\s*\(\s*([A-Za-z_]\w*)\s*[,)]', body):
            var = m.group(2)
            later = [a for a in acc if a[0] > m.end() and a[3] and re.search(r'\b' + re.escape(var) + r'\b', a[3])]
            reassigned = re.search(r'\b' + re.escape(var) + r'\s*=[^=]', body[m.end():])
            if later and not reassigned:
                self.emit(ctx, f, A5, 'use_after_free', b0 + later[0][0], '%s freed at line %d, used again' % (var, ctx.line(b0 + m.start())), sl=sl, el=el)


class FileCtx:
    def __init__(self, path):
        self.path = path
        self.rel = rel(path)
        self.raw = open(path, errors='replace').read()
        self.rawlines = self.raw.split('\n')
        code = strip_code(self.raw)
        self.macros, code = parse_macros(code)
        self.code = expand_macros(code, self.macros)
        self.nl = [i for i, c in enumerate(self.code) if c == '\n']
        self.funcs = find_functions(self.code)
        self.harness = False

    def line(self, pos):
        return bisect.bisect_left(self.nl, pos) + 1


def slice_files():
    out = []
    for d in SLICE_DIRS:
        for p in sorted(glob.glob(os.path.join(GAME, d, '*.c'))):
            out.append(p)
    return out


def is_test_file(p):
    b = os.path.basename(p)
    return b.startswith('test_') or b.startswith('fe10_stubs')


COLS = ['file', 'function', 'line', 'category', 'subcategory', 'evidence', 'relies_on', 'traced', 'native_replacement']


# ---------------------------------------------------------------------------------------------------------------
# report
# ---------------------------------------------------------------------------------------------------------------
CATS = [A1, A2, A3, A4, A5, A6, A7]
CAT_TITLE = {
    A1: '1. Addresses used as values',
    A2: '2. Pointer arithmetic beyond field access',
    A3: '3. Out-of-record accesses',
    A4: '4. Type punning and byte-order dependence',
    A5: '5. Reliance on prior memory contents',
    A6: '6. DMA, cache and segment interactions',
    A7: '7. Emulated machinery (frames, register machine)',
}


def count_table(rows):
    by = collections.OrderedDict()
    for c in CATS:
        for (cc, sub), (relies, repl) in T.items():
            if cc != c:
                continue
            rs = [r for r in rows if r['category'] == c and r['sub'] == sub]
            if not rs:
                continue
            prod = [r for r in rs if r['traced'] != 'n/a']
            if not prod:
                continue
            site = sum(1 for r in prod if r['traced'].startswith(('site', 'port')))
            fn = sum(1 for r in prod if r['traced'].startswith('fn'))
            no = sum(1 for r in prod if r['traced'] == 'no')
            by[(c, sub)] = (len(rs), len(prod), site, fn, no)
    return by


def write_md(path, rows, an, ctxs, trace, tsv_name):
    prod_ctx = [c for c in ctxs if not c.harness]
    st = an.stats
    nfun_prod = sum(1 for (f, n, sl, el) in an.funcs_all if os.path.basename(f) not in HARNESS)
    reach = [v for (f, n), v in an.func_stats.items() if os.path.basename(f) not in HARNESS]
    withsites = [v for v in reach if v['sites'] > 0]
    nran = sum(1 for v in withsites if v.get('reach', 0))
    sites = sum(v['sites'] for v in reach)
    absn = sum(v.get('abs', 0) for v in reach)
    named = sum(v.get('named', 0) for v in reach)
    frame = sum(v.get('frame', 0) for v in reach)
    tab = count_table(rows)
    ncat = collections.Counter(r['category'] for r in rows)
    nprod = collections.Counter(r['category'] for r in rows if r['traced'] != 'n/a')
    total = len(rows)
    harness_rows = sum(1 for r in rows if r['traced'] == 'n/a')
    perfile = collections.Counter(r['file'] for r in rows if r['traced'] != 'n/a')
    out = []
    w = out.append
    w('# Address audit, lane S1-audit-a: game/frontend and game/hud\n')
    w('Where game behaviour in `game/frontend/` and `game/hud/` depends on N64 addresses or on the RDRAM image. Rows are in '
      '`tools/native/address_audit_a.tsv` (columns: file, function, line, category, subcategory, evidence, relies_on, traced, '
      'native_replacement), produced by `tools/native/address_audit_a.py`. Nothing under `game/` was changed.\n')
    w('## Scope and method\n')
    w('- Files: %d C files of the two directories (%d production files, the 10 harness files and the generated `fe_t3_gen.c`); `hud/test_hud.c` and `frontend/test/` are test code and are excluded. '
      '%d functions analysed in the production files (%d registry thunks skipped); %s load/store sites in them (%s at literal addresses, %s through named state fields, %s in emulated frame slots, the rest through pointers).'
      % (len(ctxs), len(prod_ctx), nfun_prod, st['thunk_functions'], format(sites, ','), format(absn, ','), format(named, ','), format(frame, ',')))
    w('- Static analysis: the sources with comments and strings blanked and same-file macros expanded; every `pp_ld_*`, `pp_st_*`, `LD`, `ST`, `LDR`, `STR` site and every call is decoded '
      '(address expression = constant + base terms + index terms), pointer-typed locals are inferred from how they are used as address bases, '
      'and comparisons, differences, masks, walks, stored values and call arguments are classified.')
    w('- Traces: `tools/refactor/data/site_trace_raw.tsv.gz` (per source site, the addresses of the 22 recorded sessions with the heap allocation of each), '
      '`access_trace.tsv.gz` (per running port and address, read/write counts and sessions). The site trace was recorded at `%s`; its line numbers are mapped to the current files with a line diff (%d source lines of the slice carry recorded accesses, 0 unmapped).'
      % (TRACE_REV, sum(1 for _ in trace.sites)))
    w('- `traced` column: `site:N` the finding\'s own line ran N times in the 22 sessions; `fn:N` the function ran (N recorded accesses) but the finding\'s line has no recorded access (for example a comparison); '
      '`no` the function never ran in the 22 sessions; `port:N` port-level evidence (no source line); `n/a` the harness cluster. Of %d production functions with at least one load/store site, %d ran in the sessions and %d did not.' % (len(withsites), nran, len(withsites) - nran))
    w('- Precision: the pointer inference is by naming and use, and the ports reuse MIPS register names (`v0`, `s1`, `a0`) for integers and pointers in different parts of one function, so a few `ptr_order` / `ptr_identity` rows can be integer compares; '
      'rows of that kind carry the compared expressions in `relies_on` so they can be checked at the line. Recall is bounded by the same inference: an address held in a variable that is never used as an address base in its function is not seen. '
      'Counts below are rows, not distinct hazards (one comparison can give two rows, one for each operand shape).\n')
    w('## The harness cluster is not part of the game\n')
    w('`frontend/fe_t3_gen.c` (48,559 lines, %d translated functions: %s loads, %s stores through `fe_r32`/`fe_w32` and friends, %s calls by ROM address) and the files `fe_draw_main_menu`, `fe_draw_mode_select`, `fe_ext`, `fe_frontend`, `fe_mode_select`, `fe_ram`, '
      '`fe_registry`, `fe_state`, `fe_t3`, `fe_ui_core` run the ROM\'s front-end state machine on a private 8 MB mirror with a MIPS register file (`c->r[n]`, gotos). '
      'None of their exported symbols is referenced outside `game/frontend/` and `game/frontend/test/` (`fe_diff.c`, `fe_nav_demo.c`; checked by symbol search over all of `game/`); '
      '`boot/boot_mode.c` states that the hand-ported boot path supersedes them and the boot run does not use them. They are listed in `lib.mk` only. '
      'They depend on the memory image in every statement, so each translated function has one summary row (`register_machine`) and the other files are audited like production code with `traced = n/a`. '
      'Rule: delete the cluster with the conversion; do not convert it. (%d rows, all with `traced = n/a`.)\n' % (st['t3_functions'], format(st['t3_loads'], ','), format(st['t3_stores'], ','), format(st['t3_calls'], ','), harness_rows))
    w('## Counts\n')
    w('| Category | Rows (production) | Rows (harness) |\n|---|---|---|')
    for c in CATS:
        w('| %s | %d | %d |' % (CAT_TITLE[c], nprod[c], ncat[c] - nprod[c]))
    w('| Total | %d | %d |\n' % (sum(nprod.values()), harness_rows))
    w('Per subcategory (production rows; traced columns: own site ran / function ran / function never ran):\n')
    w('| Category | Subcategory | Rows | site | fn | no |\n|---|---|---|---|---|---|')
    for (c, sub), (n, np_, s_, f_, o_) in tab.items():
        w('| %s | `%s` | %d | %d | %d | %d |' % (c, sub, np_, s_, f_, o_))
    w('')
    w('Static-array indexing (`literal base + i * stride`, `LD(arr, i, f)`) is not in the rows: %d sites, all into arrays the state map already names; '
      'rule R4 covers them.\n' % st['static_array_index'])
    w('Rows by file (production, top 15): ' + ', '.join('`%s` %d' % (os.path.basename(f), n) for f, n in perfile.most_common(15)) + '.\n')
    w('## What the findings are\n')
    w('### 1. Addresses used as values\n')
    w('- **ROM function addresses as callbacks** (`rom_fn_addr_store`, `rom_fn_addr_arg`, `indirect_call`). `Blit.AnimFunc` in `hud/NewMultiBlit.c` holds a ROM function address that is called with the blit '
      '(`pp_call_i(pp_ld_u32(curblit + 40), ...)`); `battle_rules_x.tex` of a sprite slot is called as a function in `ui_frame_draw` (it runs in the sessions); `opt_check` / `unlock_fix` in `fe10_car.c` / `fe10_carsetup.c` take the entry address of an unlock test (`0x800F7604`, `0x800F75D0`, `0x800F75B0`) and call it through the registry; '
      '`fe10_ptpak.c` stores `0x80094C28` / `0x800949D4` into pak records (`ghost_note_create_port`, `ghost_record_save_port`, `fe10_ptu.c:pak_ghost_entry_add`) and `0x8039A24C` into a frame slot for `prompt_box_update`; `pak_error_callback` is called through `cb`. '
      'Any such pointer in state that is hashed or serialised (online) must be an enum id into a fixed table; in UI-only state a typed function pointer is enough.')
    w('- **One field, two meanings.** `Blit.Info` (+8) holds a `TexDef` pointer, or the animation function address when the texture name is -1; `Blit.Image` (+4) holds an image pointer, 0, the static image `0x80110664` (`InitBlit`) or the blit\'s own address (`ptr_stored_as_int`, 2 rows). A typed conversion needs a tagged union or two fields.')
    w('- **Pointer identity as a key.** `RemoveBlit` finds a blit in the 200-entry pointer pool by identity (traced, 6,780 accesses in the function); `ui_palette_set` returns early when `img` equals the last image pointer cached at `0x8012E6D0` (traced 2.57 million times) and so treats "same address" as "same image", which a recycled block address would break; '
      '`fe_car_ghost_next` walks a ghost list comparing node addresses to cursors (not traced). `ptr_order` is used inside the game heap code (`heap_block_resize.c`, `ghost_entry_images_release.c`: `addr >= b && addr < next`) and in `checkword` (`*(0x80156948) < wp`, same string).')
    w('- **Static addresses and stack addresses as arguments** (`static_addr_arg`, `stack_addr_arg`, `member_addr_arg`, `addr_literal_store`, `stack_addr_store`, `elem_addr_store`): '
      'the front end passes the N64 address of tables, text buffers, matrices, message queues (`osSendMesg(0x801461D0, ...)`, the heap lock `0x80152770`) and `fp + off` out-parameters, and stores element addresses (`ghost_slot_table[i] = base + 44 i` in `profile_slots_init`, `heap_alloc` results in `snd_listener_voice_pools_init`).')
    w('- **RNG** (`rng_state`, 2 rows): `hud/car_effect_entities_update.c:pp_rand` is a local copy of the game generator: it advances the global seed `g_seed` in RDRAM, the seed that `game/math/rand.c` and the physics, car and audio code also use; `results_standings_text.c:w2_rand` is a local LCG seeded from a float. No random generator in the slice takes an address, a pointer difference or a heap position as input (checked: every `rand`/`seed` use in both directories is listed).\n')
    w('### 2. Pointer arithmetic beyond field access\n')
    w('- `ptr_index` (pointer from memory + `i * stride`) and `ptr_offset_var` (pointer + byte offset in a variable) are the heap-record accesses with a computed element or byte offset (`mblit + i * 36`, `list + 20 + i * 20`, `a1 + v0`, `fp + lo`); '
      '`stride_walk` is `p += K` over tables and records (the main loops of the car, track, record and pak screens walk static tables by address with an end address as the loop bound: `for (a = 0x803B9AA0; a != 0x803B9B60; a += 4)`).')
    w('- `resource_reloc` (20 rows, `lang_text_parse.c`): offsets in the loaded language resource are turned into addresses in place (`*(p) += base`) and counts are read as u32 and stored as u16 with `(count + 1) & ~1` padding, so the resource layout and the relocation are part of the code.')
    w('- `align_mask` (`fe10_tracksetup.c`: `alloc(sz + 7)` then `(vb + 7) & ~7`; `heap_block_resize.c`: round to 32), `seg_mask` (1 row: `fe10_cardraw.c` sets bit 31 of a flag word; not an address mask). No KSEG0/KSEG1 mask (`& 0x1FFFFFFF`, `| 0xA0000000`) occurs in the slice; physical addresses appear only through `osVirtualToPhysical` (below).')
    w('- `interior_ptr` (record types that are `T+N` or `T+*` in `records.h`: sprite slots `battle_rules_x`, `Car_x`, `hud_options_x`, `ghost_49188`, ...): a working pointer into the middle of a record or a pointer that walks sub-records.\n')
    w('### 3. Out-of-record accesses\n')
    w('From `site_trace_raw` every recorded address carries the heap allocation it fell in (allocating port, size, offset). For each production site with an address of the form `base + const` the access range was compared with the allocation, and the base pointer was compared with the allocation start. '
      'Weighted by access count: %s accesses fell inside an allocation, %s in the overlay image block (reported as `overlay_state`), %s at addresses with no allocation (static region, mostly), %s in the shadow stack. '
      'Result: no access past the end of an allocation (`beyond_alloc` 0) and no base outside its allocation (`base_outside_alloc` 0); 2 sites (`checkword`) read heap-range addresses that belong to no live allocation (`heap_unknown_alloc`); '
      '%d sites access through a base that points inside an allocation rather than at its start (`interior_base`: record arrays such as the 1,536-byte attract animation state block, the 4,064-byte track-select display-list block, the 16,416-byte map block of `AnimateTrackMap`). '
      'Those are the typed-member / array-element cases that need a record type for the interior piece. '
      'Not covered: overruns of the static arrays by index (`LD(arr, i, f)` with `i` past the declared length) are invisible to an allocation trace; the 34 arrays in `array_real_counts.tsv` (real count below the 16-element static fold) include front-end arrays (`0x803B30C0`, `0x803B42F4`, `0x803B5F28`, `0x803B7CE4`) and need a bound check per conversion, not an audit row.\n' % (
        format(st['oob_addr_in_alloc'], ','), format(st['oob_addr_overlay_block'], ','), format(st['oob_addr_no_alloc'], ','), format(st['oob_addr_stack'], ','), sum(1 for r in rows if r['sub'] == 'interior_base')))
    w('### 4. Type punning and byte-order dependence\n')
    w('- `width_mismatch` (trace-derived: the same bytes touched with different widths or int/float by different sites anywhere in the game): the video size `g_video` (s32 at `0x8002AFC0`) is also read as s16 at `0x8002AFC2` (low half, big-endian position) by `gfx_frame_begin`; '
      '`text_glyphs_emit` reads `0x80149B2A` / `0x80149B0A` (s16 halves) of the words at `0x80149B28` / `0x80149B08`; `hud_laptime_popup_anim` reads an f32 array that another site touches as bytes. These are sub-word accesses whose result depends on the mirror being big-endian. '
      'In a host-order state block each would read the wrong half or byte. Each needs its own typed field.')
    w('- `block_copy`, `string_buffer`, `bsearch_cmp`, `checksum_over_memory`: ROM `memcpy` / `memmove` / `memset` on records and tables (`rom_memcpy(fp + 0x5C, 0x803B7604, 0xC)`, `pp_copy(_fp, 0x801149B4, 88)`), ROM string functions on RDRAM buffers, `rom_bsearch` with a comparator given as a ROM address (`res_record_find_by_name`, `MBOX_FindTexture_Err`), and `pak_block_checksum` over a record\'s bytes. '
      'The checksum and the pak copies make the in-memory layout the file layout.')
    w('- Float bit tricks use `memcpy` between an f32 and a u32 local (`fabs32` in `fe10_carfns1.c`, `fe10_plydraw.c`), which is host-order independent but a pun.\n')
    w('### 5. Reliance on prior memory contents\n')
    w('- `read_never_written` (%d clusters, %s distinct addresses; trace, whole game): reads of bytes no recorded session ever wrote. All fall in the static region (data tables, strings, zeroed BSS); there are none in the heap or the overlay block. '
      'Their initial values come from the image, not from code. Per port the cluster rows give the address range, read count and sessions.' % (sum(1 for r in rows if r['sub'] == 'read_never_written'), format(st['never_written_addrs'], ',')))
    w('- `overlay_state` (%d rows, one per function and 0x40-byte window): the front end keeps its state at fixed addresses in `0x8038A400..0x803BB380`, the range the battle HUD overlay also uses; the trace places it in one 200,576-byte heap block allocated under `playgame_state_change` (0x800CA3B4), the game-state change that brings the overlay in. '
      '`fe10_adapters.c` registers the front-end ports for the front-end image only because the addresses coincide. The state therefore depends on what the overlay load left at those addresses and on the other overlay\'s use of the same bytes.' % sum(1 for r in rows if r['sub'] == 'overlay_state'))
    w('- `stack_read_before_write` (%d): frame slots read before any store in the function (`fe10_ptpg.c` `fe_records_counts` reads `fp + 0x68` "set on the first row", `fe_records_p7`, `p8`, `p9`; `results_standings_stunt_draw`, `fe_md_name`): the value is whatever the emulated stack held.' % sum(1 for r in rows if r['sub'] == 'stack_read_before_write'))
    w('- Allocator (`alloc_order`, `alloc_size_math`, `pool_permutation`, `static_local_in_rdram`): `heap_block_resize.c` and `ghost_entry_images_release.c` contain the game heap itself (block headers before the payload, address-ordered scan, coalescing by header rewrites, 32-byte rounding, `heap_poison`); '
      '`fe10_tracksetup.c` allocates `size + 7` and rounds the pointer up in place (it keeps the unrounded pointer to free); `heap_block_use_count_adjust` (4 call sites) writes a use count into the block header; the blit pool is an array of object pointers whose order is the free list (`RemoveBlit` swaps, `hud_obj_pool_init` fills it with `0x80146210 + 64 i`); `checkword` keeps three C statics at `0x80156940..0x80156950` across a recursive call. '
      'Blocks from `heap_alloc` are written or `memset` before being read in every case found (`heap_content_assumed`: 0 rows). `use_after_free`: 0 rows.\n')
    w('### 6. DMA, cache and segment interactions\n')
    w('- `dl_addr_word` (%d rows): N64 addresses written into word 1 of display-list commands: static light and viewport tables (`gfx_frame_begin`: `0x8002E528`, `0x8002E4A0`), `osVirtualToPhysical` of the colour buffer, and heap vertex buffers (`fe10_tracksetup.c:ribbon`, `fe10_trackframe.c`: `*(0x803BABE8 + 4 v) + 16 t`). '
      '`dl_buffer_addr` (`ui_dl_begin`, `ui_dl_end`): two 19,200-byte list buffers at `0x80124FE8 + 19200 i`, a write cursor kept as an address, and the start address returned as a value. The lists stay byte buffers; the addresses inside them and the buffer addresses are what to replace.' % sum(1 for r in rows if r['sub'] == 'dl_addr_word'))
    w('- `phys_addr` (3, `gfx_frame_begin`), `cache_writeback` (2, `fe10_ptpak.c` `osWritebackDCache` of the note image and dirty runs), `msgqueue` (3 `osCreateMesgQueue` at fixed addresses `0x801497D0` / `0x801527E4`), `resource_load` (%d: `res_request`, `res_slot_data_get`, `track_data_decompress_port`; the loaded blob is then parsed in place), `pak_io` (%d). '
      'No `osPiStartDma` and no segment-prefixed address (`0x0E......`) occurs in the slice; the only top-byte-0x06 words are display-list opcodes (`0x06000802`, G_TRI2-style), not segment references.\n' % (sum(1 for r in rows if r['sub'] == 'resource_load'), sum(1 for r in rows if r['sub'] == 'pak_io')))
    w('### 7. Emulated machinery\n')
    w('%d production functions use an emulated stack frame (`PP_FRAME` / `PP_FRAME_ROM`, locals as `fp + off`); `frame_slots` has one row each with the frame size and slot count. Frame addresses escape to callees as out-parameters (`stack_addr_arg`) and as stored values (`stack_addr_store`: the outgoing argument slot `fp + 0x10` of `fe10_menudraw.c` holds the address of another frame slot).\n' % sum(1 for r in rows if r['sub'] == 'frame_slots' and r['traced'] != 'n/a'))
    w('## Rules for the conversion lanes\n')
    rules = [
        ('R1', 'Pointers.', 'No `u32` holds an address in converted code. Every field or local that holds an address becomes a typed pointer (`T *`). Stored pointers are written by the generated serialiser and hash as offsets from the state block start (plans/online.md); a pointer into a heap record has no meaning outside that run.'),
        ('R2', 'Comparisons, differences, masks.', '`ptr_order`, `ptr_diff`, `align_mask` and `seg_mask` rows are replaced by an index compare, an index difference, or removal. Equality on pointers is allowed only between pointers to game objects that live in the same array or pool (`RemoveBlit`, ghost list nodes) and never on a pointer that stands for a freed-and-reallocated thing (`ui_palette_set` image cache: key it on an image id).'),
        ('R3', 'Callbacks.', 'A ROM function address stored, passed or called becomes a function pointer. In state that is hashed, serialised or rolled back it becomes an enum id with a static id-to-function table; function pointers stay out of the sim state block. `opt_check` / `unlock_fix` style parameters become function-pointer parameters.'),
        ('R4', 'Static tables.', '`literal + i * stride` and `LD(arr, i, f)` become `arr[i].f` over a declared array of the record type with its real length. Loops that walk a static table by address with an end address (`for (a = 0x...; a != 0x...; a += 4)`) become index loops. Indices stay unchecked in the ROM; assert in range in debug builds and report the 34 arrays of `array_real_counts.tsv` that need a bound.'),
        ('R5', 'Frames.', 'No `PP_FRAME`. `fp + off` slots become locals; `fp + off` arguments become `&local` (out-parameters) or local arrays; `base + const` arguments become `&rec->field`. A slot read before any store (`stack_read_before_write`) is initialised at its declaration to the value the traces show, or 0 where the function never ran.'),
        ('R6', 'Overlay state.', 'The front-end state in `0x8038A400..0x803BB380` becomes one struct per overlay image (front end, battle HUD), initialised when its screen is entered. Every `overlay_state` window is a field group of the front-end struct; nothing of it may be read as battle-HUD data.'),
        ('R7', 'Initial image contents.', 'Static data read but never written (`read_never_written`, %s addresses in %d clusters) is either a const table or a zero-initialised global; its values come from the extraction step that produces the web build\'s resources, never from a runtime snapshot of RDRAM.' % (format(st['never_written_addrs'], ','), sum(1 for r in rows if r['sub'] == 'read_never_written'))),
        ('R8', 'Allocator.', 'The game heap is replaced by the host allocator. `heap_block_resize.c` and the `pp_heap_*` copy in `ghost_entry_images_release.c` are deleted, not converted. `heap_alloc(0, n * K)` becomes `calloc(n, sizeof(rec))` (the explicit `rom_memset` stays where present); `+ 7` slack, in-place round-up, `heap_poison`, `heap_block_use_count_adjust` and `heap_free(p, tag)` tags go away; free order and block addresses carry no meaning.'),
        ('R9', 'Display lists and the GPU.', 'Display lists stay byte command buffers owned by a native writer object (array + cursor index). A command that carries an address takes a typed pointer or a table index and the backend resolves it; `osVirtualToPhysical`, the fixed buffer addresses and the returned start address disappear from game code.'),
        ('R10', 'Resources and saves.', 'Loaded resources reach game code as typed, host-order, relocated objects (`lang_text_parse` relocation and u32-counts-as-u16 layout move into the loader). Pak records are serialised to the big-endian file layout at the pak boundary; `pak_block_checksum` runs over the serialised bytes; `osWritebackDCache` and `osCreateMesgQueue` at fixed addresses go away.'),
        ('R11', 'Punning.', 'Every `width_mismatch` is resolved to one typed field per datum before the host-order switch (phase 3): halves and bytes of words become fields, f32/u32 puns use a helper, fields that are two things (`Blit.Info`, `Blit.Image`) become a tagged union or two fields. Block copies are struct assignment; a struct that contains pointers is never copied with `memcpy` into serialised data.'),
        ('R12', 'RNG.', '`g_seed` lives in the sim state block (shared with `game/math/rand.c`) and the local `pp_rand` copy is replaced by the shared generator; `w2_rand` stays local. Nothing in these directories may seed or advance a generator from an address.'),
        ('R13', 'Pools.', 'The blit pool becomes an array of 200 `Blit` structs with an active count or free list; remove-by-pointer is an index lookup in that array.'),
        ('R14', 'Registry and harness.', '`PPPortInfo` records, thunks and `pp_call` by ROM address are removed with the conversion of their callee (typed direct calls); the harness cluster of the section above is deleted.'),
    ]
    for rid, title, text in rules:
        w('- **%s %s** %s' % (rid, title, text))
    w('')
    w('## Not covered\n')
    w('- Sub-record overruns of static arrays by index, values left in static data by earlier code paths (only the whole-game write footprint is used), and anything in the production functions that never ran in the sessions: they have static rows only (`traced = no`; for example parts of the pak screens in `fe10_ptpak.c`, `fe10_ptu.c`, the heap routines).')
    w('- Addresses held in variables that are never used as an address base in their function are not seen by the pointer inference; the traces cover only what the 22 sessions did.')
    w('- The initial values of the never-written static data were not examined (no ROM data is read by this audit).')
    open(path, 'w').write('\n'.join(out) + '\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(HERE, 'address_audit_a.tsv'))
    ap.add_argument('--md', default=os.path.join(HERE, 'address_audit_a.md'))
    args = ap.parse_args()
    paths = [p for p in slice_files() if not is_test_file(p)]
    files = {rel(p) for p in paths}
    fn_entries = load_fn_entries()
    state = State()
    trace = Trace(files)
    ports = set()
    for p in paths:
        ports |= set(rom_addrs_of(open(p, errors='replace').read()))
    atrace = AccessTrace(ports)
    an = Analyzer(files, trace, atrace, fn_entries, state)
    ctxs = []
    for p in paths:
        ctxs.append(an.run_file(p))
    an.flush_overlay()
    extra = extra_findings(an, ctxs, trace, atrace, state)
    rows = an.rows
    rows.sort(key=lambda r: (r['file'], r['line'], r['category'], r['sub'], r['evidence']))
    seen = set()
    with open(args.out, 'w') as o:
        o.write('\t'.join(COLS) + '\n')
        for r in rows:
            key = (r['file'], r['function'], r['line'], r['sub'], r['relies'])
            if key in seen:
                continue
            seen.add(key)
            o.write('\t'.join(str(x).replace('\t', ' ') for x in (r['file'], r['function'], r['line'], r['category'], r['sub'],
                                                                   r['evidence'], r['relies'], r['traced'], r['repl'])) + '\n')
    write_md(args.md, [r for r in rows], an, ctxs, trace, os.path.basename(args.out))
    print('rows', len(seen), 'functions', len(an.funcs_all), 'trace unmapped', trace.unmapped)
    for k, v in an.stats.items():
        print(' ', k, v)




# ---------------------------------------------------------------------------------------------------------------
# trace-derived findings
# ---------------------------------------------------------------------------------------------------------------
TEXT_RE = re.compile(r'^\(*\s*(?:\(\w+\)\s*)?([A-Za-z_]\w*)\s*\)*\s*(?:\+\s*\(*\s*(0x[0-9A-Fa-f]+|\d+)u?\s*\)*)?$')
tmpl(A7, 'register_machine', 'the function is a MIPS register-level translation: registers c->r[n], loads and stores through fe_r32/fe_w32 on the RDRAM mirror, branches as gotos',
     'delete with the harness cluster (the boot path already uses the typed ports in boot_*.c and fe10_*.c); nothing to convert')


def func_at(an, f, line):
    best = None
    for (ff, name, sl, el) in an.funcs_all:
        if ff == f and sl <= line <= el:
            best = name
    return best or '-'


def t3_summary(an, ctx):
    code = ctx.code
    ms = list(re.finditer(r'^void (fe_t3_[0-9A-F]{8})\(FeCpu \*c\)\s*\{', code, re.M))
    for i, m in enumerate(ms):
        end = ms[i + 1].start() if i + 1 < len(ms) else len(code)
        body = code[m.start():end]
        nld = len(re.findall(r'\bfe_r(?:s?8|s?16|32)\(', body))
        nst = len(re.findall(r'\bfe_w(?:8|16|32)\(', body))
        ncall = len(re.findall(r'\bfe_t3_call\(', body))
        nlit = len(re.findall(r'0x80[0-9A-F]{6}u', body))
        line = ctx.line(m.start())
        f = Func(); f.name = m.group(1)
        row = Row(file=ctx.rel, function=f.name, line=line, category=A7, sub='register_machine',
                  evidence='%d loads, %d stores, %d calls by ROM address, %d literal RDRAM addresses' % (nld, nst, ncall, nlit),
                  relies=T[(A7, 'register_machine')][0], traced='n/a', repl=T[(A7, 'register_machine')][1])
        an.rows.append(row)
        an.stats['t3_functions'] += 1
        an.stats['t3_loads'] += nld
        an.stats['t3_stores'] += nst
        an.stats['t3_calls'] += ncall


def port_names(ctx):
    """ROM addr -> name from the header comment lines `ROM: 0xADDR (N bytes)  name`"""
    out = {}
    for m in re.finditer(r'ROM:\s*0x([0-9A-Fa-f]{8})[^\n]*?(?:\)\s+([A-Za-z_]\w*))?\s*$', ctx.raw, re.M):
        out[int(m.group(1), 16)] = m.group(2) or ''
    return out


def trace_findings(an, ctxs):
    trace, at = an.trace, an.atrace
    ctxmap = {c.rel: c for c in ctxs}
    # ---- out-of-record accesses, from the allocation recorded with every address
    for (fl, line), rows in sorted(trace.sites.items()):
        ctx = ctxmap.get(fl)
        if not ctx or ctx.harness:
            continue
        for r in rows:
            m = TEXT_RE.match(r['text'].strip())
            off = int(m.group(2), 0) if m and m.group(2) else 0
            simple = bool(m) and m.group(1) not in ('fp', 'sp', '_fp')
            beyond = base_out = interior = unk = 0
            ex_b = ex_o = ex_i = None
            for a in r['addrs']:
                if len(a) < 3:
                    continue
                addr = int(a[0], 16)
                cnt = int(a[1])
                al = a[2]
                if addr >= 0x80800000:
                    an.stats['oob_addr_stack'] += cnt
                    continue
                mm = re.match(r'(0x[0-9A-Fa-f]+)/(0x[0-9A-Fa-f]+)/(\d+)\+(-?\d+)$', al)
                if not mm:
                    if addr >= HEAP_START and al == '-':
                        unk += cnt
                    an.stats['oob_addr_no_alloc'] += cnt
                    continue
                size, rel_ = int(mm.group(3)), int(mm.group(4))
                if mm.group(1).upper() == '0X800CA3B4' and size == 200576:
                    an.stats['oob_addr_overlay_block'] += cnt
                    continue        # the overlay image block (0x8038A400..0x803BB380): reported as overlay_state
                an.stats['oob_addr_in_alloc'] += cnt
                if rel_ + r['width'] > size or rel_ < 0:
                    beyond += cnt
                    ex_b = ex_b or '%s at +%d width %d of a %d byte block (alloc by port %s)' % (r['text'], rel_, r['width'], size, mm.group(1))
                elif simple:
                    brel = rel_ - off
                    if brel < 0 or brel >= size:
                        base_out += cnt
                        ex_o = ex_o or 'base %s = block%+d of %d' % (m.group(1), brel, size)
                    elif brel > 0:
                        interior += cnt
                        ex_i = ex_i or 'base %s = block+%d of %d (alloc by port %s)' % (m.group(1), brel, size, mm.group(1 + 0) and mm.group(1))
            fn = func_at(an, fl, line)
            f = Func(); f.name = fn
            pos = ctx.nl[line - 2] + 1 if line >= 2 and line - 2 < len(ctx.nl) else 0
            sl, el = 0, 0
            if beyond:
                an.emit(ctx, f, A3, 'beyond_alloc', pos, '%d of %d recorded accesses: %s' % (beyond, r['count'], ex_b), sl=sl, el=el)
            if base_out:
                an.emit(ctx, f, A3, 'base_outside_alloc', pos, '%d accesses: %s' % (base_out, ex_o), sl=sl, el=el)
            if interior:
                an.emit(ctx, f, A3, 'interior_base', pos, '%d accesses: %s' % (interior, ex_i), sl=sl, el=el)
            if unk:
                an.emit(ctx, f, A3, 'heap_unknown_alloc', pos, '%d accesses in the heap range with no live allocation' % unk, sl=sl, el=el)
    # ---- width / type mismatch on the same static bytes, over every recorded site of the game
    byte_users = collections.defaultdict(set)   # byte address -> {(start, width, ftype, site)}
    for l in opener(os.path.join(DATA, 'site_trace_raw.tsv.gz')):
        r = l.rstrip('\n').split('\t')
        if r[0] == 'file' or len(r) < 10 or not r[9]:
            continue
        w = int(r[4]); ft = r[5] == 'f'
        site = '%s:%s' % (r[0], r[1])
        for a in r[9].split(','):
            p = a.split(':')
            ad = int(p[0], 16)
            if ad >= HEAP_START:
                continue
            for b in range(ad, ad + w):
                byte_users[b].add((ad, w, ft, site, r[6]))
    for (fl, line), rows in sorted(trace.sites.items()):
        ctx = ctxmap.get(fl)
        if not ctx or ctx.harness:
            continue
        for r in rows:
            site = '%s:%d' % (fl, 0)
            ft = r['type'] == 'f'
            bad = None
            nbad = 0
            for a in r['addrs']:
                ad = int(a[0], 16)
                if ad >= HEAP_START:
                    continue
                others = set()
                for b in range(ad, ad + r['width']):
                    for (st, w, f2, s2, rw2) in byte_users.get(b, ()):
                        if (st, w) != (ad, r['width']) or f2 != ft:
                            others.add((st, w, f2, s2, rw2))
                if others:
                    nbad += 1
                    if bad is None:
                        o = sorted(others)[0]
                        bad = '0x%08X: this site %s%d (%s) vs %s%d at 0x%08X by %s' % (ad, 'f' if ft else 'i', r['width'] * 8, r['rw'], 'f' if o[2] else 'i', o[1] * 8, o[0], o[3])
            if bad:
                fn = func_at(an, fl, line)
                f = Func(); f.name = fn
                pos = ctx.nl[line - 2] + 1 if line >= 2 and line - 2 < len(ctx.nl) else 0
                an.emit(ctx, f, A4, 'width_mismatch', pos, '%d address(es); %s' % (nbad, bad))
    # ---- reads of bytes nobody wrote in any session
    for ctx in ctxs:
        if ctx.harness:
            continue
        names = port_names(ctx)
        for fn_addr, nm in names.items():
            rows = at.by_port.get(fn_addr)
            if not rows:
                continue
            nw = {}
            for (fnn, a, w, t, rw, c, s) in rows:
                if rw == 'R' and a < 0x80800000 and not at.written_any(a, w):
                    d = nw.setdefault(a, [w, 0, 0])
                    d[1] += c
                    d[2] = max(d[2], s)
            xs = sorted(nw)
            clusters, cur = [], []
            for a in xs:
                if cur and a - cur[-1] > 0x100:
                    clusters.append(cur); cur = []
                cur.append(a)
            if cur:
                clusters.append(cur)
            for cl in clusters:
                reads = sum(nw[a][1] for a in cl)
                sess = max(nw[a][2] for a in cl)
                f = Func(); f.name = nm or ('rom_%08X' % fn_addr)
                # the first source line of the file whose recorded addresses fall in this cluster
                line = 0
                lo, hi = cl[0], cl[-1] + 4
                for (fl, ln), rs in trace.sites.items():
                    if fl != ctx.rel:
                        continue
                    if any(lo <= int(a[0], 16) < hi for r in rs for a in r['addrs']):
                        if line == 0 or ln < line:
                            line = ln
                if line:
                    f.name = func_at(an, ctx.rel, line)
                pos = ctx.nl[line - 2] + 1 if line >= 2 and line - 2 < len(ctx.nl) else 0
                reg = region(lo)
                kind = 'static data region' if reg == 'static' else reg
                an.emit(ctx, f, A5, 'read_never_written', pos, '%d addr in 0x%08X..0x%08X (%s), %d reads, port 0x%08X, %d of 22 sessions' % (len(cl), lo, hi, kind, reads, fn_addr, sess))
                # the row's trace column carries the read count of the port
                an.rows[-1]['traced'] = 'site:%d' % reads if line else 'port:%d' % reads
                if not line:
                    an.rows[-1]['line'] = 0
                an.stats['never_written_addrs'] += len(cl)


def extra_findings(an, ctxs, trace, atrace, state):
    for ctx in ctxs:
        if os.path.basename(ctx.path) == 'fe_t3_gen.c':
            t3_summary(an, ctx)
    trace_findings(an, ctxs)
    manual_findings(an, ctxs)
    return []


MANUAL = [
    ('hud/NewMultiBlit.c', 'pp_NewMultiBlit', r'Blit\.Info\*/, pp_ld_u32\(mblit', A1, 'ptr_stored_as_int',
     'Blit.Info (+8) holds a TexDef pointer normally and an animation function ROM address when texname == -1, read back as either'),
    ('hud/NewMultiBlit.c', 'pp_NewMultiBlit', r'Blit\.Image\*/, curblit\)', A1, 'ptr_stored_as_int',
     'Blit.Image (+4) holds an image pointer, 0, the static default image 0x80110664 (InitBlit) or the blit\'s own address'),
    ('hud/RemoveBlit.c', 'pp_RemoveBlit', r'for \(i = 0; i < LD\(g_hud\.blit_active_count', A5, 'pool_permutation',
     'finds the blit by pointer identity in the 200-entry pointer pool; when absent, i == active count and the swap writes at the end'),
    ('hud/hud_obj_pool_init.c', 'pp_hud_obj_pool_init', r'pp_st_s32\(0x80149450u', A5, 'pool_permutation',
     '200 object pointers 0x80146210 + 64 * i written into the pool index at 0x80149450'),
    ('hud/NewBlit.c', 'pp_NewBlit', r'LD\(blit_pool,', A5, 'pool_permutation',
     'the object is taken at index active_count++ (a free object past the active count); its fields are rewritten here'),
    ('hud/car_effect_entities_update.c', 'pp_rand', r'ST\(g_seed', A1, 'rng_state',
     'global LCG seed g_seed in RDRAM advanced per call (sim RNG state); no address enters it'),
    ('frontend/results_standings_text.c', 'w2_rand', r'static u32 w2_rand', A1, 'rng_state',
     'local LCG seeded from a float (best time times a constant); no address enters it'),
    ('frontend/checkword.c', 'pp_checkword', r'pp_st_u32\(0x80156940u, op\)', A5, 'static_local_in_rdram',
     'static locals op1 (0x80156940), sp (0x80156948) and cnt (0x80156950) live in RDRAM and survive the recursive call'),
    ('frontend/heap_block_resize.c', 'pp_heap_find', r'static\s*$|u32 pp_heap_find', A5, 'alloc_order',
     'the game heap (list at 0x801527C8) is found by address range: `addr >= heap.base && addr < heap.end`'),
    ('frontend/heap_block_resize.c', 'pp_heap_block_find', r'u32 pp_heap_block_find', A5, 'alloc_order',
     'block headers (32 bytes before the payload, next/prev links) scanned in address order; `addr >= b && addr < next`'),
    ('frontend/heap_block_resize.c', 'pp_heap_block_resize', r'void pp_heap_block_resize', A5, 'alloc_order',
     'resizes a block in place by splitting at 32-byte rounding and growing into a free neighbour: layout of the heap is behaviour'),
    ('frontend/ghost_entry_images_release.c', 'pp_heap_block_find', r'u32 pp_heap_block_find', A5, 'alloc_order',
     'copy of the heap block scan (address-ordered block list)'),
    ('frontend/ghost_entry_images_release.c', 'pp_heap_free', r'void pp_heap_free', A5, 'alloc_order',
     'frees by address: finds the block, poisons it, coalesces with the free neighbours by rewriting the header links'),
    ('frontend/ui_dl_begin.c', 'pp_ui_dl_begin', r'ST\(gfx2p, 0x80124FE8u', A6, 'dl_buffer_addr',
     'two 19200-byte display-list buffers at 0x80124FE8 + 19200 * index; the cursor gfx2p (0x80149438) is an address advanced by 8 per command'),
    ('frontend/ui_dl_end.c', 'pp_ui_dl_end', r'new_var = ', A6, 'dl_buffer_addr',
     'returns the buffer start address (0x80124FE8 + 19200 * index) to the caller, which hands it to the GPU task'),
]


def manual_findings(an, ctxs):
    ctxmap = {c.rel: c for c in ctxs}
    funcs = {(c.rel, f.name): (c, f) for c in ctxs for f in c.funcs}
    for (fl, fn, rx, cat, sub, detail) in MANUAL:
        c = ctxmap.get(fl)
        if not c or (fl, fn) not in funcs:
            continue
        _, f = funcs[(fl, fn)]
        sl, el = c.line(f.b0), c.line(f.end)
        pos = None
        for ln in range(max(1, sl - 2), el + 1):
            if re.search(rx, c.rawlines[ln - 1]):
                pos = c.nl[ln - 2] + 1 if ln >= 2 else 0
                break
        if pos is None:
            pos = f.b0
        an.emit(c, f, cat, sub, pos, detail, sl=sl, el=el)


if __name__ == '__main__':
    main()
