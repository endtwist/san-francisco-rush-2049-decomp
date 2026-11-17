#!/usr/bin/env python3
"""tools/refactor/scan.py -- RDRAM access inventory of a game tree, on libclang.

Parses every production C source of the tree (rtree.prod_files, or --set all) with Homebrew LLVM's
libclang and records, per function, every access to the RDRAM mirror:

  ld / st   a call of pp_ld_<t> / pp_st_<t> (after macro expansion, so LDF/STW-style local macros
            count), plus gc_be16/gc_be32/gc_bef32/gc_put_be32 on gc_rdram
  ref       an RDRAM constant passed as a call argument (pp_ai(0x8014A250u), memcpy-likes, any
            other callee): the address escapes to the callee, width unknown

The address argument is evaluated symbolically to a linear form  C + sum(k_i * t_i):
  - integer literals, + - * << & | casts, parens, statement expressions, the ?: of two equal forms
  - a local variable is substituted by its initializer when the function never reassigns it; a
    variable whose only other writes are `v += K` / `v++` (a walking pointer) becomes C + K*idx(v)
  - pp_ld_u32/s32(X) inside an address is a pointer loaded from X: term `*[X]`
  - pp_sp / a PP_FRAME frame variable marks the shadow stack
Classes:
  abs      C only, C in RDRAM (0x80000000..0x807FFFFF)
  indexed  C + k*index terms only (arrays: stride k); `anchor` = the RDRAM literal in the
           expression (the array base as written)
  ptrglob  *[X] + off: a pointer field at a known address, dereferenced (+ indexes)
  ptr      param/unknown pointer + off (heap objects, struct pointers; `hint` = the
           /*Struct.field*/ comment the port generator left, when present)
  stack    the shadow stack (pp_sp frames)
  opaque   anything else (non-linear: loaded index tables, masks of variables ...)

Output (TSV, one row per access site): file line func rom kind acc cls addr anchor stride terms hint
  python3 tools/refactor/scan.py [--tree game] [--set prod|all] [--out FILE] [--jobs N]
"""
import argparse, glob, multiprocessing as mp, os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rtree

ci = rtree.load_clang()
K = ci.CursorKind
BO = ci.BinaryOperator
_unop = ci.conf.lib.clang_getCursorUnaryOperatorKind
_unop.argtypes = [ci.Cursor]
_unop.restype = ci.c_uint if hasattr(ci, 'c_uint') else __import__('ctypes').c_uint
# clang UnaryOperatorKind: 1 PostInc 2 PostDec 3 PreInc 4 PreDec 5 AddrOf 6 Deref 7 Plus 8 Minus 9 Not 10 LNot
UO_INC = (1, 3); UO_DEC = (2, 4); UO_ADDR = 5; UO_PLUS = 7; UO_MINUS = 8; UO_NOT = 9

ACC = re.compile(r'^pp_(ld|st)_(u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)$')
GCBE = {'gc_be16': ('ld', 'u16'), 'gc_be32': ('ld', 'u32'), 'gc_bef32': ('ld', 'f32'), 'gc_put_be32': ('st', 'u32')}
GCACC = {'gc_r8': ('ld', 'u8'), 'gc_r16': ('ld', 'u16'), 'gc_r32': ('ld', 'u32'), 'gc_r64': ('ld', 'u64'),
         'gc_rs8': ('ld', 's8'), 'gc_rs16': ('ld', 's16'), 'gc_rs32': ('ld', 's32'), 'gc_rf32': ('ld', 'f32'),
         'gc_rf64': ('ld', 'f64'), 'gc_w8': ('st', 'u8'), 'gc_w16': ('st', 'u16'), 'gc_w32': ('st', 'u32'),
         'gc_w64': ('st', 'u64'), 'gc_wf32': ('st', 'f32'), 'gc_wf64': ('st', 'f64'),
         'gc_read': ('ld', 'blk'), 'gc_write': ('st', 'blk'), 'gc_read_words': ('ld', 'blk'),
         'gc_read_f32s': ('ld', 'blk'),
         # battle code (game/battle/src/bx_mem.h, on the mirror via pp_p in production)
         'BU8': ('ld', 'u8'), 'BS8': ('ld', 's8'), 'BU16': ('ld', 'u16'), 'BS16': ('ld', 's16'), 'BU32': ('ld', 'u32'),
         'BS32': ('ld', 's32'), 'BF32': ('ld', 'f32'), 'WU8': ('st', 'u8'), 'WU16': ('st', 'u16'),
         'WU32': ('st', 'u32'), 'WF32': ('st', 'f32')}


def accessor(name):
    m = ACC.match(name or '')
    if m:
        return m.group(1), m.group(2)
    return GCACC.get(name) or GCBE.get(name) or (None, None)


CALLERS = re.compile(r'^pp_call(_[vifdl])?$')
RDRAM_LO, RDRAM_HI = 0x80000000, 0x80800000
M32 = 0xFFFFFFFF
MACNAME = re.compile(r'^[A-Z][A-Z0-9_]*[A-Z][A-Z0-9_]*$')
HINT = re.compile(r'(0x[0-9A-Fa-f]+|\d+)?[uU]?\s*/\*\s*([A-Za-z_][\w]*)?\.([A-Za-z_]\w*)\s*\*/')


def in_rdram(v):
    return RDRAM_LO <= v < RDRAM_HI


class Lin:
    """C + sum(coef * term); terms: ('idx', name) | ('ptr', name) | ('deref', desc) | ('stack',) |
    ('rdram',) | ('opaque', desc)."""
    __slots__ = ('c', 't', 'anchor')

    def __init__(self, c=0, t=None, anchor=None):
        self.c = c
        self.t = dict(t or {})
        self.anchor = anchor

    def add(self, o, sign=1):
        r = Lin(self.c + sign * o.c, self.t, self.anchor if self.anchor is not None else o.anchor)
        for k, v in o.t.items():
            r.t[k] = r.t.get(k, 0) + sign * v
            if r.t[k] == 0:
                del r.t[k]
        return r

    def scale(self, k):
        return Lin(self.c * k, {a: v * k for a, v in self.t.items() if v * k}, self.anchor)

    @property
    def const(self):
        return not self.t


def opaque(desc):
    return Lin(0, {('opaque', desc): 1})


def strip(c):
    while c.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR, K.CSTYLE_CAST_EXPR) or \
            (c.kind == K.UNEXPOSED_EXPR):
        ch = [x for x in c.get_children() if x.kind.is_expression()]
        if not ch:
            break
        c = ch[-1]
    return c


import ctypes
_L = ci.conf.lib
_ev = _L.clang_Cursor_Evaluate; _ev.argtypes = [ci.Cursor]; _ev.restype = ctypes.c_void_p
_evk = _L.clang_EvalResult_getKind; _evk.argtypes = [ctypes.c_void_p]; _evk.restype = ctypes.c_int
_evu = _L.clang_EvalResult_getAsUnsigned; _evu.argtypes = [ctypes.c_void_p]; _evu.restype = ctypes.c_ulonglong
_evd = _L.clang_EvalResult_dispose; _evd.argtypes = [ctypes.c_void_p]; _evd.restype = None


def const_eval(c):
    r = _ev(c)
    if not r:
        return None
    try:
        if _evk(r) != 1:
            return None
        return _evu(r) & 0xFFFFFFFFFFFFFFFF
    finally:
        _evd(r)


def lit_value(c):
    v = const_eval(c)
    if v is not None:
        return v
    toks = [t.spelling for t in c.get_tokens()]
    if not toks:
        return None
    s = toks[0].rstrip('uUlL')
    try:
        return int(s, 0)
    except ValueError:
        try:
            return int(s, 8)
        except ValueError:
            return None


def callee_name(c):
    r = c.referenced
    if r is not None and r.spelling:
        return r.spelling
    return c.spelling


def cast_width(c):
    """For CSTYLE_CAST_EXPR / implicit casts: bit width of an integer destination type, else None."""
    t = c.type.get_canonical()
    if t.kind in (ci.TypeKind.UCHAR, ci.TypeKind.CHAR_S, ci.TypeKind.SCHAR, ci.TypeKind.CHAR_U):
        return 8
    if t.kind in (ci.TypeKind.USHORT, ci.TypeKind.SHORT):
        return 16
    return None


class Func:
    def __init__(self, cur, src):
        self.cur = cur
        self.src = src
        self.inits = {}      # var key -> init expr cursor
        self.mods = {}       # var key -> list of ('add', Lin-cursor/int) | ('other',)
        self.kinds = {}      # var key -> 'param' | 'local' | 'global'
        self.names = {}
        self.stackvars = set()
        self.memo = {}
        self.busy = set()
        self._index()

    def _index(self):
        for c in self.cur.walk_preorder():
            k = c.kind
            if k == K.PARM_DECL:
                key = self.vkey(c)
                self.kinds[key] = 'param'
                self.names[key] = c.spelling
            elif k == K.VAR_DECL:
                key = self.vkey(c)
                self.kinds[key] = 'local'
                self.names[key] = c.spelling
                ex = [x for x in c.get_children() if x.kind.is_expression()]
                if ex:
                    self.inits[key] = ex[-1]
                    if any(x.kind == K.DECL_REF_EXPR and x.spelling == 'pp_sp' for x in ex[-1].walk_preorder()):
                        self.stackvars.add(key)
            elif k in (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR):
                op = c.binary_operator
                if op in (BO.Assign, BO.AddAssign, BO.SubAssign, BO.MulAssign, BO.DivAssign, BO.RemAssign,
                          BO.ShlAssign, BO.ShrAssign, BO.AndAssign, BO.XorAssign, BO.OrAssign):
                    ch = list(c.get_children())
                    lhs = strip(ch[0])
                    if lhs.kind == K.DECL_REF_EXPR and lhs.referenced is not None:
                        key = self.vkey(lhs.referenced)
                        if op in (BO.AddAssign, BO.SubAssign):
                            self.mods.setdefault(key, []).append(('add', ch[1], -1 if op == BO.SubAssign else 1))
                        else:
                            self.mods.setdefault(key, []).append(('other', ch[1] if op == BO.Assign else None))
            elif k == K.UNARY_OPERATOR:
                uo = _unop(c)
                if uo in UO_INC + UO_DEC + (UO_ADDR,):
                    ch = list(c.get_children())
                    if ch:
                        o = strip(ch[0])
                        if o.kind == K.DECL_REF_EXPR and o.referenced is not None:
                            key = self.vkey(o.referenced)
                            if uo == UO_ADDR:
                                self.mods.setdefault(key, []).append(('other', None))
                            else:
                                self.mods.setdefault(key, []).append(('inc', 1 if uo in UO_INC else -1))

    @staticmethod
    def vkey(decl):
        l = decl.location
        return (l.file.name if l.file else '', l.offset, decl.spelling)

    # ---- symbolic evaluation -------------------------------------------------------------
    def ev(self, c, depth=0):
        if depth > 60:
            return opaque('deep')
        c0 = c
        k = c.kind
        if k == K.INTEGER_LITERAL:
            v = lit_value(c)
            if v is None:
                return opaque('lit')
            return Lin(v, None, v if in_rdram(v) else None)
        if k == K.CHARACTER_LITERAL:
            return opaque('char')
        if k == K.CSTYLE_CAST_EXPR or k == K.UNEXPOSED_EXPR or k == K.PAREN_EXPR:
            ch = [x for x in c.get_children() if x.kind.is_expression()]
            if not ch:
                return opaque('empty')
            r = self.ev(ch[-1], depth + 1)
            w = cast_width(c) if k == K.CSTYLE_CAST_EXPR else None
            if w and r.const:
                return Lin(r.c & ((1 << w) - 1))
            if r.const:
                return Lin(r.c & M32 if r.c >= 0 or k != K.CSTYLE_CAST_EXPR else r.c, None, r.anchor)
            return r
        if k == K.StmtExpr:
            body = [x for x in c.get_children()]
            if body and body[-1].kind == K.COMPOUND_STMT:
                st = list(body[-1].get_children())
                if st and st[-1].kind.is_expression():
                    return self.ev(st[-1], depth + 1)
            return opaque('stmtexpr')
        if k == K.CONDITIONAL_OPERATOR:
            ch = list(c.get_children())
            if len(ch) == 3:
                a, b = self.ev(ch[1], depth + 1), self.ev(ch[2], depth + 1)
                if a.c == b.c and a.t == b.t:
                    return a
            return opaque('cond')
        if k == K.UNARY_OPERATOR:
            uo = _unop(c)
            ch = list(c.get_children())
            if uo == UO_MINUS and ch:
                return self.ev(ch[0], depth + 1).scale(-1)
            if uo == UO_PLUS and ch:
                return self.ev(ch[0], depth + 1)
            if uo == UO_NOT and ch:
                r = self.ev(ch[0], depth + 1)
                return Lin(~r.c & M32) if r.const else opaque('not')
            return opaque('unop')
        if k == K.BINARY_OPERATOR:
            op = c.binary_operator
            ch = list(c.get_children())
            if len(ch) != 2:
                return opaque('bin')
            if op == BO.Comma:
                return self.ev(ch[1], depth + 1)
            a, b = self.ev(ch[0], depth + 1), self.ev(ch[1], depth + 1)
            if op == BO.Add:
                return a.add(b)
            if op == BO.Sub:
                return a.add(b, -1)
            if op == BO.Mul:
                if a.const:
                    return b.scale(a.c)
                if b.const:
                    return a.scale(b.c)
                return opaque('mul')
            if op == BO.Shl and b.const:
                return a.scale(1 << (b.c & 31))
            if a.const and b.const:
                try:
                    v = {BO.And: a.c & b.c, BO.Or: a.c | b.c, BO.Xor: a.c ^ b.c, BO.Shr: (a.c & M32) >> (b.c & 31),
                         BO.Div: a.c // b.c if b.c else None, BO.Rem: a.c % b.c if b.c else None}.get(op)
                except Exception:
                    v = None
                if v is not None:
                    return Lin(v)
            # GC_PHYS-style masks of a KSEG0 base: (a & 0x1FFFFFFF) with a = 0x80xxxxxx + ...
            if op == BO.And and b.const and b.c == 0x1FFFFFFF and in_rdram(a.c):
                return a.add(Lin(0x80000000), -1)
            if op == BO.Or and b.const and b.c == 0x80000000 and ('rdram',) not in a.t:
                return a.add(b)
            return opaque('bin%d' % int(op.value if hasattr(op, 'value') else 0))
        if k == K.DECL_REF_EXPR:
            d = c.referenced
            if d is None:
                return opaque('ref')
            if d.spelling == 'pp_sp':
                return Lin(0, {('stack',): 1})
            if d.spelling == 'gc_rdram':
                return Lin(0, {('rdram',): 1})
            if d.kind == K.ENUM_CONSTANT_DECL:
                return Lin(d.enum_value)
            if d.kind not in (K.VAR_DECL, K.PARM_DECL):
                return opaque('decl')
            key = self.vkey(d)
            if key in self.stackvars:
                return Lin(0, {('stack',): 1})
            if key in self.memo:
                return self.memo[key]
            if key in self.busy:
                return Lin(0, {('idx', d.spelling): 1})
            self.busy.add(key)
            try:
                r = self.var(d, key, depth)
            finally:
                self.busy.discard(key)
            self.memo[key] = r
            return r
        if k == K.CALL_EXPR:
            name = callee_name(c)
            args = [x for x in c.get_children() if x.kind.is_expression()][1:] if False else list(c.get_arguments())
            kd, ac = accessor(name)
            if kd == 'ld' and ac in ('u32', 's32') and args:
                a = self.ev(args[0], depth + 1)
                return Lin(0, {('deref', fmt_lin(a)): 1})
            if kd == 'st' and ac != 'blk' and len(args) == 2:
                return self.ev(args[1], depth + 1)
            r = self.inline_call(c, args, depth)
            if r is not None:
                return r
            return opaque('call:%s' % name)
        if k == K.ARRAY_SUBSCRIPT_EXPR or k == K.MEMBER_REF_EXPR:
            return opaque('host')
        return opaque(str(k).split('.')[-1].lower())

    def inline_call(self, c, args, depth):
        """a helper whose body is `return E;` (race_car(i) ...): E with the parameters bound"""
        d = c.referenced
        if d is None or d.kind != K.FUNCTION_DECL or depth > 40:
            return None
        dd = d.get_definition()
        if dd is None:
            return None
        body = [x for x in dd.get_children() if x.kind == K.COMPOUND_STMT]
        if not body:
            return None
        st = list(body[0].get_children())
        if len(st) != 1 or st[0].kind != K.RETURN_STMT:
            return None
        ex = [x for x in st[0].get_children()]
        if not ex:
            return None
        params = [x for x in dd.get_children() if x.kind == K.PARM_DECL]
        if len(params) != len(args):
            return None
        sub = Func.__new__(Func)
        sub.cur, sub.src = dd, None
        sub.inits, sub.mods, sub.kinds, sub.names = {}, {}, {}, {}
        sub.stackvars, sub.memo, sub.busy = set(), {}, set()
        for p, a in zip(params, args):
            sub.memo[self.vkey(p)] = self.ev(a, depth + 1)
        return sub.ev(ex[0], depth + 1)

    def var(self, d, key, depth):
        mods = self.mods.get(key, [])
        if d.kind == K.PARM_DECL or (self.kinds.get(key) != 'local' and key not in self.inits):
            if not mods:
                return Lin(0, {('ptr', d.spelling): 1})
            return Lin(0, {('idx', d.spelling): 1})
        init = self.inits.get(key)
        base = self.ev(init, depth + 1) if init is not None else None
        if not mods:
            return base if base is not None else Lin(0, {('idx', d.spelling): 1})
        # a walking pointer: init C, then only v += K / v++ (and plain reassignments that re-seed C)
        steps = set()
        seeds = [base] if base is not None else []
        for m in mods:
            if m[0] == 'inc':
                steps.add(m[1])
            elif m[0] == 'add':
                s = self.ev(m[1], depth + 1)
                if not s.const:
                    return Lin(0, {('idx', d.spelling): 1})
                steps.add(s.c * m[2])
            else:
                if m[1] is None:
                    return Lin(0, {('idx', d.spelling): 1})
                s = self.ev(m[1], depth + 1)
                seeds.append(s)
        if len(steps) == 1 and seeds and all(s.const and in_rdram(s.c) for s in seeds) and len({s.c for s in seeds}) == 1:
            st = steps.pop()
            return Lin(seeds[0].c, {('idx', d.spelling): st}, seeds[0].c)
        if not steps and len(seeds) >= 1 and all(s.const for s in seeds) and len({s.c for s in seeds}) == 1:
            return seeds[0]
        if not steps and seeds and all(not s.const for s in seeds):
            # reassigned from expressions: keep it only when every assignment is the same pointer form
            f0 = fmt_lin(seeds[0])
            if all(fmt_lin(s) == f0 for s in seeds):
                return seeds[0]
        return Lin(0, {('idx', d.spelling): 1})


def fmt_term(t):
    if t[0] == 'idx':
        return t[1]
    if t[0] == 'ptr':
        return '%' + t[1]
    if t[0] == 'deref':
        return '*[' + t[1] + ']'
    if t[0] == 'stack':
        return 'sp'
    if t[0] == 'rdram':
        return 'rdram'
    return '?' + t[1]


def fmt_lin(l):
    parts = []
    if l.c or not l.t:
        parts.append('0x%X' % (l.c & M32) if l.c >= 0 else '-0x%X' % -l.c)
    for t, k in sorted(l.t.items(), key=lambda x: fmt_term(x[0])):
        parts.append(('%s*%d' % (fmt_term(t), k)) if k != 1 else fmt_term(t))
    return '+'.join(parts)


def classify(l):
    """-> (cls, addr, anchor, stride, terms)

    A term scaled by a constant other than 1 is an index (whatever it is: loop variable, loaded slot
    number, call result). A coefficient-1 term is an index when the constant part is an RDRAM address
    (a byte table), else it is the base pointer (param/heap: ptr, loaded from a known field: ptrglob)."""
    t = dict(l.t)
    if ('rdram',) in t and t[('rdram',)] == 1:
        del t[('rdram',)]
        l = Lin(l.c + 0x80000000, t, l.anchor)
    kinds = {x[0] for x in t}
    c = l.c & M32 if l.c >= 0 else l.c
    terms = fmt_lin(Lin(0, t)) if t else ''
    if 'stack' in kinds:
        return 'stack', '', '', '', terms
    if not t:
        if 0 <= c and in_rdram(c):
            return 'abs', '0x%08X' % c, '', '', ''
        if 0x80800000 <= c < 0x80900000:
            return 'stack', '0x%08X' % c, '', '', ''
        return 'opaque', '0x%X' % (c & M32), '', '', ''
    if 0 <= c and in_rdram(c):
        stride = ','.join(str(abs(v)) for _, v in sorted(t.items(), key=lambda x: -abs(x[1])))
        anc = l.anchor if (l.anchor is not None and in_rdram(l.anchor)) else None
        return 'indexed', '0x%08X' % c, ('0x%08X' % anc) if anc else '', stride, terms
    base = [x for x, v in t.items() if v == 1]
    if len(base) == 1:
        bk = base[0][0]
        if bk == 'ptr' or bk == 'idx':
            return 'ptr', '%d' % c, '', '', terms
        if bk == 'deref':
            return 'ptrglob', '%d' % c, '', '', terms
    return 'opaque', '', '', '', terms


def set_anchor(l, c):
    """the RDRAM literal written in the expression (array base as the code spells it)"""
    best = None
    for x in c.walk_preorder():
        if x.kind == K.INTEGER_LITERAL:
            v = lit_value(x)
            if v is not None and in_rdram(v) and (best is None or v < best):
                best = v
        if x.kind == K.DECL_REF_EXPR and x.referenced is not None and x.referenced.kind == K.VAR_DECL:
            pass
    if best is not None and l.anchor is None:
        l.anchor = best
    return l


ROMC = re.compile(r'@\s*0x([0-9A-Fa-f]{8})|/\*\s*0x([0-9A-Fa-f]{8})\b|\bROM\s+(?:addr\s*:?\s*)?0x([0-9A-Fa-f]{8})')
FUNCNAME = re.compile(r'func_([0-9A-Fa-f]{8})$')


def rom_of(fn, lines, names):
    n = fn.spelling
    m = FUNCNAME.search(n)
    if m:
        return '0x' + m.group(1).upper()
    base = n[3:] if n.startswith('pp_') else n
    if base in names:
        return names[base]
    ln = fn.extent.start.line
    for i in range(ln - 1, max(ln - 5, 0) - 1, -1):
        if i < len(lines):
            mm = ROMC.search(lines[i] if i != ln - 1 else lines[i].split('{')[0])
            if mm:
                return '0x' + next(g for g in mm.groups() if g).upper()
    return ''


IDENT = re.compile(r'[A-Za-z_]\w*')


def written_as(c, text):
    """the identifier the source spells at the call: the accessor itself, or the macro whose
    expansion produced it (LDF, CV ... or a phase-2 typed accessor LD/ST)"""
    st = c.extent.start
    if not st.file:
        return ''
    tl = text(os.path.abspath(st.file.name))
    if st.line - 1 >= len(tl):
        return ''
    m = IDENT.match(tl[st.line - 1][st.column - 1:])
    return m.group(0) if m else ''


def hint_of(src_text):
    """the port generator's field comments: `K /*Struct.field*/` -> 'K:Struct.field' (K = the offset
    literal the comment labels, '' when none), innermost last"""
    out = []
    for k, s, f in HINT.findall(src_text):
        kv = str(int(k, 0)) if k else ''
        out.append('%s:%s.%s' % (kv, s, f))
    return ','.join(out[-3:])


def scan_file(job):
    path, tree, args, names = job
    idx = ci.Index.create()
    try:
        tu = idx.parse(path, args=args, options=ci.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD * 0)
    except ci.TranslationUnitLoadError as e:
        return path, [], ['parse failed: %s' % e]
    errs = [str(d) for d in tu.diagnostics if d.severity >= ci.Diagnostic.Error][:5]
    rows = []
    cache = {}
    handled = set()

    def text(f):
        if f not in cache:
            try:
                cache[f] = open(f, errors='replace').read().split('\n')
            except OSError:
                cache[f] = []
        return cache[f]

    for fn in tu.cursor.walk_preorder():
        if fn.kind != K.FUNCTION_DECL or not fn.is_definition():
            continue
        loc = fn.location
        if not loc.file or not os.path.abspath(loc.file.name).startswith(tree + os.sep):
            continue
        fpath = os.path.abspath(loc.file.name)
        if fpath.endswith(('/pp_rt.h', '/core/core.h')):
            continue
        lines = text(fpath)
        rom = rom_of(fn, lines, names)
        F = Func(fn, lines)
        params = [x.spelling for x in fn.get_children() if x.kind == K.PARM_DECL]
        rows.append((os.path.relpath(fpath, tree), loc.line, fn.spelling, rom, 'sig', '', '', '', '', '', ','.join(params), ''))
        for c in fn.walk_preorder():
            if c.kind != K.CALL_EXPR:
                continue
            name = callee_name(c) or ''
            kind, acc = accessor(name)
            if CALLERS.match(name):
                rows.append((os.path.relpath(fpath, tree), '%d:%d' % (c.location.line, c.location.column), fn.spelling,
                             rom, 'regcall', '', '', '', '', '', '', '', written_as(c, text)))
            args_ = list(c.get_arguments())
            if kind and args_:
                a = args_[0]
                l = set_anchor(F.ev(a), a)
                cls, addr, anc, stride, terms = classify(l)
                if name in GCBE and cls not in ('abs', 'indexed'):
                    continue
                st, en = a.extent.start, a.extent.end
                hint = ''
                if st.file and en.file and st.file.name == en.file.name:
                    tl = text(os.path.abspath(st.file.name))
                    if st.line == en.line and st.line - 1 < len(tl):
                        hint = hint_of(tl[st.line - 1][st.column - 1:en.column - 1])
                    elif st.line - 1 < len(tl):
                        hint = hint_of('\n'.join(tl[st.line - 1:en.line]))
                line = c.location.line
                macs = []
                if st.file and en.file and st.line == en.line and en.column - st.column < 160:
                    macs = [t.spelling for t in a.get_tokens() if t.kind == ci.TokenKind.IDENTIFIER
                            and MACNAME.match(t.spelling) and not t.spelling.startswith('PP_')][:4]
                if macs:
                    hint = (hint + ' ' if hint else '') + '#' + ','.join(dict.fromkeys(macs))
                rows.append((os.path.relpath(fpath, tree), '%d:%d' % (line, c.location.column), fn.spelling, rom, kind,
                             acc, cls, addr, anc, stride, terms, hint, written_as(c, text)))
                continue
            # call-site arguments, for the parameter resolution of tools/refactor/inventory.py
            if CALLERS.match(name) and len(args_) > 4:
                cv = const_eval(args_[0])
                callee = 'rom:0x%08X' % cv if cv is not None else ''
                cargs = []
                for a in args_[4:]:
                    s_ = strip(a)
                    if s_.kind == K.CALL_EXPR and callee_name(s_) in ('pp_ai', 'pp_al', 'pp_af', 'pp_ad'):
                        inner = list(s_.get_arguments())
                        cargs.append(inner[0] if inner and callee_name(s_) == 'pp_ai' else None)
                    else:
                        cargs.append(None)
            elif c.referenced is not None and c.referenced.kind == K.FUNCTION_DECL and accessor(name)[0] is None \
                    and not re.match(r'^pp_(a[ifdl]|call.*|ld_.*|st_.*|f2i_.*|cv_.*|div_.*|rem_.*|fault|p)$', name):
                callee = 'c:' + name
                cargs = args_
            else:
                callee, cargs = '', []
            if callee:
                for i, a in enumerate(cargs):
                    if a is None:
                        continue
                    l = set_anchor(F.ev(a), a)
                    cls, addr, anc, stride, terms = classify(l)
                    if cls in ('abs', 'indexed', 'ptr', 'ptrglob'):
                        rows.append((os.path.relpath(fpath, tree), c.location.line, fn.spelling, rom, 'arg', str(i),
                                     cls, addr, anc, stride, terms, callee))
            if CALLERS.match(name) or name == 'pp_ai' or not name.startswith('pp_'):
                # address arguments that escape to a callee
                here = (c.extent.start.offset, c.extent.end.offset)
                if name == 'pp_ai' and here in handled:
                    continue
                label = name
                cargs = args_
                if CALLERS.match(name):
                    lt = [t.spelling for t in args_[2].get_tokens()] if len(args_) > 2 else []
                    label = lt[0].strip('"') if lt else name
                    cargs = []
                    for a in args_[4:]:
                        s_ = strip(a)
                        if s_.kind == K.CALL_EXPR and callee_name(s_) in ('pp_ai', 'pp_al'):
                            handled.add((s_.extent.start.offset, s_.extent.end.offset))
                            inner = list(s_.get_arguments())
                            if inner:
                                cargs.append(inner[0])
                        else:
                            cargs.append(a)
                for a in cargs:
                    l = set_anchor(F.ev(a), a)
                    cls, addr, anc, stride, terms = classify(l)
                    if cls not in ('abs', 'indexed') or addr == '0x80000000':
                        continue
                    rows.append((os.path.relpath(fpath, tree), c.location.line, fn.spelling, rom, 'ref',
                                 '', cls, addr, anc, stride, terms, label))
    # Several accesses spelled in the arguments of one typed call wrapper (runtime/rom_calls.h: `text_draw(pp_ld_s16(a),
    # pp_ld_s16(b), ...)`, a macro) all report the position of the macro call, so they would collapse into one row in the
    # cross-file dedupe in main(): a repeat of the same row at a wrapper call gets an ordinal.
    wrappers = wrapper_names(tree)
    cnt = {}
    for k, r in enumerate(rows):
        if len(r) < 11 or not isinstance(r[1], str) or ':' not in r[1]:
            continue
        ln, col = (int(x) for x in r[1].split(':')[:2])
        tl = text(os.path.join(tree, r[0]))
        m = IDENT.match(tl[ln - 1][col - 1:]) if ln - 1 < len(tl) else None
        if not m or m.group(0) not in wrappers:
            continue
        key = (r[0], r[1], r[2], r[4], r[5], r[7], r[10])
        n = cnt.get(key, 0)
        cnt[key] = n + 1
        if n:
            rows[k] = (r[0], '%s.%d' % (r[1], n)) + tuple(r[2:])
    return path, rows, errs


_WRAPPERS = {}


def wrapper_names(tree):
    """the names of the typed call wrappers (function-like macros of <tree>/runtime/rom_calls.h)"""
    if tree not in _WRAPPERS:
        try:
            _WRAPPERS[tree] = set(re.findall(r'^#define\s+(\w+)\(', open(os.path.join(tree, 'runtime', 'rom_calls.h')).read(), re.M))
        except OSError:
            _WRAPPERS[tree] = set()
    return _WRAPPERS[tree]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default=os.path.join(rtree.REPO, 'game'))
    ap.add_argument('--set', default='prod', choices=['prod', 'all'])
    ap.add_argument('--manifest', help='production manifest (default game/runtime/manifest.tsv)')
    ap.add_argument('--out', required=True)
    ap.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 4) - 2))
    ap.add_argument('--files', nargs='*')
    o = ap.parse_args()
    tree = os.path.abspath(o.tree)
    files = o.files or (rtree.prod_files(tree, o.manifest) if o.set == 'prod' else rtree.all_files(tree))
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
                '-I' + os.path.join(tree, 'core'),
                '-I' + tree, '-I' + os.path.join(tree, 'ported'), '-I' + os.path.dirname(f), '-w',
                '-ferror-limit=0', '-DBX_ON_PP'] + sysargs
        jobs.append((os.path.abspath(f), tree, args, names))
    nrows, perr = 0, []
    seen = set()
    with open(o.out, 'w') as out, mp.Pool(o.jobs) as pool:
        out.write('file\tline\tfunc\trom\tkind\tacc\tcls\taddr\tanchor\tstride\tterms\thint\twritten\n')
        for path, rows, errs in pool.imap_unordered(scan_file, jobs, chunksize=4):
            if errs:
                perr.append((os.path.relpath(path, tree), errs))
            for r in rows:
                key = (r[0], r[1], r[2], r[4], r[5], r[7], r[10])
                if key in seen:
                    continue
                seen.add(key)
                out.write('\t'.join(str(x) for x in r) + '\n')
                nrows += 1
    print('scan: %d files, %d access rows, %d files with parse errors' % (len(files), nrows, len(perr)))
    for p, e in perr[:20]:
        print('  parse errors: %s: %s' % (p, e[0]))


if __name__ == '__main__':
    main()
