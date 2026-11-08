#!/usr/bin/env python3
"""port.py — mechanical IDO-C89 -> gamecore host-C transform (prototype).

Pipeline (no hand edits):
  1. read a matched decomp source file (READ-ONLY from SFRush2049-decomp),
     name anonymous struct/union tags (text pass), drop IDO pragmas;
  2. parse it with clang for the MIPS o32 target
     (-target mips-unknown-linux-gnu -funsigned-char: 32-bit pointers/long,
     IDO's unsigned plain char) and dump the AST as JSON;
  3. compute N64 struct layouts (o32 natural alignment) from the RecordDecls;
  4. re-emit every function that has a body as host C:
       - every N64 pointer is a u32 (an N64 virtual address);
       - every access to non-register storage (globals, *p, p->f, a[i],
         local arrays/structs, address-taken locals) becomes a typed
         big-endian load/store on the RDRAM mirror (pp_ld_*/pp_st_*);
       - register locals stay host C locals;
       - mem-resident locals live in a shadow stack frame inside the mirror
         (PP_FRAME), so callees can write through &local exactly as on N64;
       - globals resolve to their link address (D_XXXXXXXX names, else
         symbol_addrs.us.txt);
       - calls to functions defined in the same file are direct C calls;
         every other call goes through pp_call(addr, sig, args) which runs a
         registered C port or (validation build) the ROM code in mipsi.
Usage: port.py SRC.c OUT.c [--only NAME,NAME]   (exit 2 + message on failure)
"""
import ast, json, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../..'))
DECOMP = os.path.join(ROOT, 'SFRush2049-decomp')


class Unsupported(Exception):
    pass


# ----------------------------------------------------------------- symbols
def load_symbols():
    syms = {}
    for fn in ('undefined_syms_auto.us.txt', 'symbol_addrs.us.txt'):
        p = os.path.join(DECOMP, fn)
        if not os.path.exists(p):
            continue
        for line in open(p):
            m = re.match(r'\s*([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;', line)
            if m and m.group(1) not in syms:
                syms[m.group(1)] = int(m.group(2), 16)
    ld = os.path.join(DECOMP, 'src/blob/blob.ld')   # game-image link script
    if os.path.exists(ld):
        for m in re.finditer(r'PROVIDE\((\w+) = (0x[0-9A-Fa-f]+)\)', open(ld).read()):
            syms[m.group(1)] = int(m.group(2), 16)
    ft = os.path.join(HERE, '..', 'functable.json')
    if os.path.exists(ft):
        for k, v in json.load(open(ft)).items():
            syms[k] = v['addr']          # authoritative for game functions
    return syms


SYMS = None
IMG_LO, IMG_HI = 0x86A4C, 0x86A4C + 647072   # game image (code+rodata+data) in RDRAM
_IMG = None


def dump_image():
    global _IMG
    if _IMG is None:
        import gzip
        d = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
        _IMG = d[IMG_LO:IMG_HI]
    return _IMG


def sym_addr(name):
    m = re.fullmatch(r'(?:D|func|jtbl)_([0-9A-Fa-f]{8})', name)
    if m:
        a = int(m.group(1), 16)
        if name.startswith('func_') and name in SYMS:
            return SYMS[name]
        return a
    if name in SYMS:
        return SYMS[name]
    raise Unsupported('no address for symbol %s' % name)


# ----------------------------------------------------------------- types
class Ty:
    def __init__(self, kind, **kw):
        self.kind = kind
        self.__dict__.update(kw)

    def __repr__(self):
        return 'Ty(%s)' % self.kind


INT_SPECS = {
    'char': (1, False), 'unsigned char': (1, False), 'signed char': (1, True),
    'short': (2, True), 'short int': (2, True), 'signed short': (2, True),
    'unsigned short': (2, False), 'unsigned short int': (2, False),
    'int': (4, True), 'signed int': (4, True), 'signed': (4, True),
    'unsigned int': (4, False), 'unsigned': (4, False),
    'long': (4, True), 'long int': (4, True), 'signed long': (4, True),
    'unsigned long': (4, False), 'unsigned long int': (4, False),
    'long long': (8, True), 'long long int': (8, True), 'signed long long': (8, True),
    'unsigned long long': (8, False), 'unsigned long long int': (8, False),
    '_Bool': (1, False),
}


class Types:
    def __init__(self):
        self.typedefs = {}       # name -> qualType string
        self.records = {}        # 'struct X' -> RecordDecl json (complete)
        self.layouts = {}        # 'struct X' -> (size, align, {field: (off, Ty)})
        self.cache = {}

    def parse(self, s):
        s = s.strip()
        if s in self.cache:
            return self.cache[s]
        t = self._parse(s)
        self.cache[s] = t
        return t

    def _parse(self, s):
        s = re.sub(r'\b(const|volatile|restrict|__restrict)\b', ' ', s)
        s = re.sub(r'\s+', ' ', s).strip()
        # split base specifier / abstract declarator
        m = re.match(r'((?:struct|union|enum) \w+|(?:unsigned |signed )?(?:long long|long|short|char|int)(?: int)?|unsigned|signed|float|double|void|_Bool|\w+)(?!\w)', s)
        if not m:
            raise Unsupported('type %r' % s)
        base = self.base(m.group(1))
        return self.decl(s[m.end():].strip(), base)

    def base(self, b):
        if b in INT_SPECS:
            sz, sg = INT_SPECS[b]
            return Ty('int', size=sz, signed=sg, align=sz)
        if b == 'float':
            return Ty('float', size=4, align=4)
        if b == 'double':
            return Ty('float', size=8, align=8)
        if b == 'void':
            return Ty('void', size=1, align=1)
        if b.startswith('enum '):
            return Ty('int', size=4, signed=True, align=4)
        if b.startswith('struct ') or b.startswith('union '):
            return Ty('rec', tag=b)
        if b in self.typedefs:
            return self.parse(self.typedefs[b])
        if b == '__builtin_va_list':
            raise Unsupported('va_list')
        raise Unsupported('unknown type name %r' % b)

    def decl(self, d, base):
        d = d.strip()
        if not d:
            return base
        if d.startswith('*'):
            return self.decl(d[1:], Ty('ptr', to=base, size=4, align=4))
        if d.startswith('('):
            depth = 0
            for i, ch in enumerate(d):
                depth += ch == '('
                depth -= ch == ')'
                if depth == 0:
                    break
            inner, rest = d[1:i], d[i + 1:]
            if inner.strip().startswith('*') or inner.strip().startswith('('):
                return self.decl(inner, self.suffixes(rest, base))
            # function parameter list
            return self.suffixes(d, base)
        return self.suffixes(d, base)

    def suffixes(self, d, base):
        d = d.strip()
        if not d:
            return base
        if d.startswith('['):
            j = d.index(']')
            n = d[1:j].strip()
            inner = self.suffixes(d[j + 1:], base)
            cnt = int(n, 0) if n else 0
            return Ty('arr', of=inner, n=cnt)
        if d.startswith('('):
            depth = 0
            for i, ch in enumerate(d):
                depth += ch == '('
                depth -= ch == ')'
                if depth == 0:
                    break
            params = d[1:i]
            ps, variadic = [], False
            if params.strip() and params.strip() != 'void':
                depth, cur = 0, ''
                parts = []
                for ch in params:
                    if ch == ',' and depth == 0:
                        parts.append(cur)
                        cur = ''
                        continue
                    depth += ch in '(['
                    depth -= ch in ')]'
                    cur += ch
                parts.append(cur)
                for p in parts:
                    if p.strip() == '...':
                        variadic = True
                    else:
                        ps.append(self.parse(p))
            return Ty('func', ret=base, params=ps, variadic=variadic,
                      noproto=(params.strip() == ''), size=4, align=4)
        raise Unsupported('declarator %r' % d)

    # -------- layout (MIPS o32, IDO): natural alignment, 8 for double/ll
    def size(self, t):
        if t.kind == 'arr':
            return self.size(t.of) * t.n
        if t.kind == 'rec':
            return self.layout(t.tag)[0]
        if t.kind == 'func':
            raise Unsupported('sizeof function')
        return t.size

    def align(self, t):
        if t.kind == 'arr':
            return self.align(t.of)
        if t.kind == 'rec':
            return self.layout(t.tag)[1]
        return t.align

    def layout(self, tag):
        if tag in self.layouts:
            return self.layouts[tag]
        rd = self.records.get(tag)
        if rd is None:
            raise Unsupported('incomplete record %s' % tag)
        is_union = rd.get('tagUsed') == 'union'
        off, size, align, fields = 0, 0, 1, {}
        for f in rd.get('inner', []):
            if f.get('kind') != 'FieldDecl':
                continue
            if f.get('isBitfield'):
                raise Unsupported('bitfield in %s' % tag)
            ft = self.parse(f['type']['qualType'])
            a, sz = self.align(ft), self.size(ft)
            align = max(align, a)
            if is_union:
                fields[f.get('name', '')] = (0, ft)
                size = max(size, sz)
            else:
                off = (off + a - 1) // a * a
                fields[f.get('name', '')] = (off, ft)
                off += sz
                size = off
        size = (size + align - 1) // align * align
        self.layouts[tag] = (size, align, fields)
        return self.layouts[tag]


def is_scalar(t):
    return t.kind in ('int', 'float', 'ptr')


def host_type(t):
    if t.kind == 'int':
        return ('s' if t.signed else 'u') + str(t.size * 8)
    if t.kind == 'float':
        return 'f32' if t.size == 4 else 'f64'
    if t.kind in ('ptr', 'func'):
        return 'u32'
    if t.kind == 'void':
        return 'void'
    raise Unsupported('no host type for %s' % t.kind)


def ld_name(t):
    return 'pp_ld_' + host_type(t)


def st_name(t):
    return 'pp_st_' + host_type(t)


# ----------------------------------------------------------------- emitter
def strip_parens(n):
    while n.get('kind') in ('ParenExpr',) or (n.get('kind') == 'ImplicitCastExpr' and n.get('castKind') == 'NoOp'):
        n = n['inner'][0]
    return n


class FuncEmitter:
    def __init__(self, tr, fn):
        self.tr = tr
        self.T = tr.T
        self.fn = fn
        self.mem_locals = {}      # decl id -> (frame offset, Ty)
        self.reg_locals = {}      # decl id -> (cname, Ty)
        self.frame = 0
        self.tmp = 0

    # ---- analysis
    def analyse(self, n, params):
        addr_taken = set()

        def walk(x):
            if isinstance(x, dict):
                if x.get('kind') == 'UnaryOperator' and x.get('opcode') == '&':
                    s = strip_parens(x['inner'][0])
                    if s.get('kind') == 'DeclRefExpr':
                        addr_taken.add(s['referencedDecl']['id'])
                for c in x.get('inner', []) or []:
                    walk(c)
        walk(n)
        self.addr_taken = addr_taken

    def place_local(self, d):
        t = self.T.parse(d['type']['qualType'])
        if d.get('storageClass') == 'static':
            raise Unsupported('static local %s (needs its link address)' % d.get('name'))
        if t.kind in ('arr', 'rec') or d['id'] in self.addr_taken:
            a = max(4, self.T.align(t))
            self.frame = (self.frame + a - 1) // a * a
            self.mem_locals[d['id']] = (self.frame, t)
            self.frame += self.T.size(t)
            return True
        self.reg_locals[d['id']] = (d['name'], t)
        return False

    def ty(self, n):
        return self.T.parse(n['type']['qualType'])

    def newtmp(self):
        self.tmp += 1
        return '_t%d' % self.tmp

    # ---- lvalues: ('var', name, Ty) | ('mem', addrcode, Ty)
    def L(self, n):
        k = n['kind']
        if k == 'ParenExpr':
            return self.L(n['inner'][0])
        if k == 'DeclRefExpr':
            d = n['referencedDecl']
            if d['id'] in self.mem_locals:
                off, t = self.mem_locals[d['id']]
                return ('mem', '(_fp + %d)' % off, t)
            if d['id'] in self.reg_locals:
                return ('var', self.reg_locals[d['id']][0], self.reg_locals[d['id']][1])
            if d['kind'] == 'VarDecl':
                return ('mem', '0x%08Xu' % self.tr.global_addr(d), self.ty(n))
            raise Unsupported('lvalue decl kind %s' % d['kind'])
        if k == 'MemberExpr':
            base = n['inner'][0]
            if n.get('isArrow'):
                bt = self.ty(base)
                rec = bt.to
                baddr = self.E(base)
            else:
                lv = self.L(base)
                if lv[0] != 'mem':
                    raise Unsupported('member of register value')
                rec, baddr = lv[2], lv[1]
            if rec.kind != 'rec':
                raise Unsupported('member base not a record')
            fields = self.T.layout(rec.tag)[2]
            name = n['name']
            if name not in fields:
                raise Unsupported('field %s' % name)
            off, ft = fields[name]
            tag = rec.tag.split(' ', 1)[1]
            label = '%s.%s' % ('' if tag.startswith('__anon') else tag, name)
            return ('mem', '(%s + %d /*%s*/)' % (baddr, off, label), ft)
        if k == 'ArraySubscriptExpr':
            a, b = n['inner']
            if self.ty(a).kind == 'ptr':
                p, i = a, b
            else:
                p, i = b, a
            et = self.ty(n)
            sz = self.T.size(et)
            return ('mem', '(%s + (u32)(%s) * %du)' % (self.E(p), self.E(i), sz), et)
        if k == 'UnaryOperator' and n['opcode'] == '*':
            return ('mem', self.E(n['inner'][0]), self.ty(n))
        if k == 'ImplicitCastExpr' and n.get('castKind') == 'NoOp':
            return self.L(n['inner'][0])
        if k == 'StringLiteral':
            return ('mem', '0x%08Xu' % self.tr.string_addr(n), self.ty(n))
        raise Unsupported('lvalue %s' % k)

    def load(self, lv):
        kind, code, t = lv
        if kind == 'var':
            return code
        if t.kind == 'rec':
            return code      # address; consumers (struct copy) know
        return '%s(%s)' % (ld_name(t), code)

    def store(self, lv, val):
        kind, code, t = lv
        if kind == 'var':
            return '(%s = (%s)(%s))' % (code, host_type(t), val)
        if t.kind == 'rec':
            return 'pp_copy(%s, %s, %du)' % (code, val, self.T.size(t))
        return '%s(%s, %s)' % (st_name(t), code, val)

    # ---- rvalues
    def E(self, n):
        k = n['kind']
        m = getattr(self, 'E_' + k, None)
        if m is None:
            raise Unsupported('expr %s' % k)
        return m(n)

    def E_ParenExpr(self, n):
        return '(%s)' % self.E(n['inner'][0])

    def E_ConstantExpr(self, n):
        if 'value' in n and self.ty(n).kind == 'int':
            return '%s' % n['value']
        return self.E(n['inner'][0])

    def E_IntegerLiteral(self, n):
        t = self.ty(n)
        v = int(n['value'])
        suf = ('' if t.signed else 'u') + ('ll' if t.size == 8 else '')
        if v > 0x7FFFFFFF and not suf:
            suf = 'll'
        return '%d%s' % (v, suf)

    def E_CharacterLiteral(self, n):
        return '%d' % int(n['value'])

    def E_FloatingLiteral(self, n):
        t = self.ty(n)
        v = float(n['value'])
        if t.size == 4:
            v = struct.unpack('>f', struct.pack('>f', v))[0]
            return '%sf' % v.hex()
        return '%s' % v.hex()

    def E_StringLiteral(self, n):
        return '0x%08Xu' % self.tr.string_addr(n)

    def E_DeclRefExpr(self, n):
        d = n['referencedDecl']
        if d['kind'] == 'EnumConstantDecl':
            return self.tr.enum_value(d)
        if d['kind'] == 'FunctionDecl':
            return '0x%08Xu' % sym_addr(d['name'])
        return self.load(self.L(n))

    def cast(self, n, sub_code, to, frm):
        ck = n.get('castKind')
        if ck in ('LValueToRValue',):
            raise AssertionError
        if to.kind == 'void':
            return '(void)(%s)' % sub_code
        if ck in ('IntegralToBoolean', 'FloatingToBoolean', 'PointerToBoolean'):
            return '((%s) != 0)' % sub_code
        if ck in ('NoOp', 'BitCast', 'NullToPointer', 'IntegralToPointer',
                  'PointerToIntegral', 'IntegralCast', 'FloatingCast',
                  'IntegralToFloating', 'FloatingToIntegral', 'ToVoid',
                  'FunctionToPointerDecay'):
            if to.kind == 'rec':
                return sub_code
            if ck == 'FloatingToIntegral':
                return 'pp_f2i_%s(%s)' % (host_type(to), sub_code)
            return '((%s)(%s))' % (host_type(to), sub_code)
        raise Unsupported('cast %s' % ck)

    def E_ImplicitCastExpr(self, n):
        ck = n['castKind']
        sub = n['inner'][0]
        if ck == 'LValueToRValue':
            return self.load(self.L(sub))
        if ck == 'ArrayToPointerDecay':
            lv = self.L(sub)
            if lv[0] != 'mem':
                raise Unsupported('decay of register array')
            return lv[1]
        if ck == 'FunctionToPointerDecay':
            return self.E(sub)
        if ck == 'BuiltinFnToFnPtr':
            return self.E(sub)
        return self.cast(n, self.E(sub), self.ty(n), self.ty(sub))

    def E_CStyleCastExpr(self, n):
        sub = n['inner'][0]
        return self.cast(n, self.E(sub), self.ty(n), self.ty(sub))

    def E_UnaryExprOrTypeTraitExpr(self, n):
        if n.get('name') != 'sizeof':
            raise Unsupported('trait %s' % n.get('name'))
        if 'argType' in n:
            t = self.T.parse(n['argType']['qualType'])
        else:
            t = self.ty(n['inner'][0])
        return '%du' % self.T.size(t)

    def ptr_scale(self, t):
        return self.T.size(t.to) if t.to.kind != 'void' else 1

    def E_BinaryOperator(self, n):
        op = n['opcode']
        a, b = n['inner']
        if op == '=':
            lv = self.L(a)
            return self.store(lv, self.E(b))
        if op == ',':
            return '(%s, %s)' % (self.E(a), self.E(b))
        ta, tb, tr = self.ty(a), self.ty(b), self.ty(n)
        ea, eb = self.E(a), self.E(b)
        if op in '+-' and tr.kind == 'ptr':
            if ta.kind == 'ptr':
                return '((u32)(%s) %s (u32)(%s) * %du)' % (ea, op, eb, self.ptr_scale(ta))
            return '((u32)(%s) * %du + (u32)(%s))' % (ea, self.ptr_scale(tb), eb)
        if op == '-' and ta.kind == 'ptr' and tb.kind == 'ptr':
            return '((s32)((u32)(%s) - (u32)(%s)) / %d)' % (ea, eb, self.ptr_scale(ta))
        if op in ('/', '%') and tr.kind == 'int':
            return 'pp_%s_%s(%s, %s)' % ('div' if op == '/' else 'rem', host_type(tr), ea, eb)
        return '(%s %s %s)' % (ea, op, eb)

    def E_CompoundAssignOperator(self, n):
        op = n['opcode'][:-1]
        a, b = n['inner']
        lv = self.L(a)
        t = lv[2]
        eb = self.E(b)
        if t.kind == 'ptr':
            if op not in '+-':
                raise Unsupported('ptr compound %s' % op)
            eb = '(u32)(%s) * %du' % (eb, self.ptr_scale(t))
        ct = self.T.parse(n['computeLHSType']['qualType'])
        if lv[0] == 'var':
            cur = lv[1]
            if t.kind != 'ptr' and op in ('/', '%') and ct.kind == 'int':
                return '(%s = (%s)pp_%s_%s((%s)%s, (%s)(%s)))' % (
                    cur, host_type(t), 'div' if op == '/' else 'rem', host_type(ct),
                    host_type(ct), cur, host_type(ct), eb)
            if t.kind == 'ptr':
                return '(%s %s= %s)' % (cur, op, eb)
            return '(%s = (%s)((%s)%s %s (%s)(%s)))' % (cur, host_type(t), host_type(ct), cur, op, host_type(ct), eb) \
                if op not in ('<<', '>>') else '(%s = (%s)((%s)%s %s (%s)))' % (cur, host_type(t), host_type(ct), cur, op, eb)
        tmp = self.newtmp()
        if t.kind == 'ptr':
            val = '%s(%s) %s %s' % (ld_name(t), tmp, op, eb)
        elif op in ('/', '%') and ct.kind == 'int':
            val = 'pp_%s_%s((%s)%s(%s), (%s)(%s))' % ('div' if op == '/' else 'rem', host_type(ct),
                                                   host_type(ct), ld_name(t), tmp, host_type(ct), eb)
        elif op in ('<<', '>>'):
            val = '(%s)%s(%s) %s (%s)' % (host_type(ct), ld_name(t), tmp, op, eb)
        else:
            val = '(%s)%s(%s) %s (%s)(%s)' % (host_type(ct), ld_name(t), tmp, op, host_type(ct), eb)
        if t.kind == 'float' or t.kind == 'int':
            val = 'pp_cv_%s(%s)' % (host_type(t), val) if (ct.kind == 'float' and t.kind == 'int') else '(%s)(%s)' % (host_type(t), val)
        return '({ u32 %s = %s; %s(%s, %s); })' % (tmp, lv[1], st_name(t), tmp, val)

    def E_UnaryOperator(self, n):
        op = n['opcode']
        sub = n['inner'][0]
        if op == '&':
            s = strip_parens(sub)
            if s['kind'] == 'DeclRefExpr' and s['referencedDecl']['kind'] == 'FunctionDecl':
                return self.E(s)
            lv = self.L(sub)
            if lv[0] != 'mem':
                raise Unsupported('address of register local')
            return lv[1]
        if op == '*':
            return self.load(self.L(n))
        if op in ('++', '--'):
            lv = self.L(sub)
            t = lv[2]
            step = self.ptr_scale(t) if t.kind == 'ptr' else 1
            post = n.get('isPostfix')
            o = '+' if op == '++' else '-'
            if lv[0] == 'var':
                if step == 1:
                    return '(%s%s)' % (lv[1], op) if post else '(%s%s)' % (op, lv[1])
                return '((%s %s= %d) %s %d)' % (lv[1], o, step, '-' if (post and o == '+') else '+' if post else '+', step if post else 0) \
                    if False else ('({ u32 _o = %s; %s %s= %du; %s; })' % (lv[1], lv[1], o, step, '_o' if post else lv[1]))
            tmp = self.newtmp()
            h = host_type(t)
            return '({ u32 %s = %s; %s _o = %s(%s); %s _n = (%s)(_o %s %d); %s(%s, _n); %s; })' % (
                tmp, lv[1], h, ld_name(t), tmp, h, h, o, step, st_name(t), tmp, '_o' if post else '_n')
        if op in ('-', '~', '!', '+'):
            return '(%s%s)' % (op, self.E(sub))
        raise Unsupported('unary %s' % op)

    def E_ConditionalOperator(self, n):
        c, a, b = n['inner']
        return '(%s ? %s : %s)' % (self.E(c), self.E(a), self.E(b))

    def E_CallExpr(self, n):
        callee = n['inner'][0]
        args = n['inner'][1:]
        s = strip_parens(callee)
        while s.get('kind') == 'ImplicitCastExpr':
            s = strip_parens(s['inner'][0])
        name = None
        if s.get('kind') == 'DeclRefExpr' and s['referencedDecl']['kind'] == 'FunctionDecl':
            name = s['referencedDecl']['name']
        rt = self.ty(n)
        eargs = [self.E(a) for a in args]
        if name in ('sqrtf', 'fabsf', 'sqrt', 'fabs', '__builtin_sqrtf', '__builtin_fabsf'):
            return '%s(%s)' % (name.replace('__builtin_', ''), ', '.join(eargs))
        if name in self.tr.defined:
            want = self.tr.nparams.get(name)
            if want is not None and len(eargs) < want:
                # K&R call with too few args: on N64 the callee reads whatever
                # the argument registers held; the port passes 0 (flagged).
                self.tr.notes.append('%s: call to %s with %d of %d args, missing args passed as 0'
                                     % (self.fn['name'], name, len(eargs), want))
                eargs = eargs + ['0'] * (want - len(eargs))
            return 'pp_%s(%s)' % (name, ', '.join(eargs))
        if name is not None:
            target = '0x%08Xu' % sym_addr(name)
            label = name
        else:
            target = '(u32)(%s)' % self.E(callee)
            label = 'indirect'
        sig = ''
        for a in args:
            at = self.ty(a)
            if at.kind == 'rec':
                raise Unsupported('struct passed by value')
            sig += {'f32': 'f', 'f64': 'd', 's64': 'l', 'u64': 'l'}.get(host_type(at), 'i')
        rc = {'void': 'v', 'f32': 'f', 'f64': 'd', 's64': 'l', 'u64': 'l'}.get(host_type(rt), 'i') \
            if rt.kind != 'rec' else None
        if rc is None:
            raise Unsupported('struct returned by value')
        packed = []
        for a, e in zip(args, eargs):
            h = host_type(self.ty(a))
            if h == 'f32':
                packed.append('pp_af(%s)' % e)
            elif h == 'f64':
                packed.append('pp_ad(%s)' % e)
            elif h in ('s64', 'u64'):
                packed.append('pp_al(%s)' % e)
            else:
                packed.append('pp_ai((u32)(%s))' % e)
        call = 'pp_call_%s(%s, "%s", "%s", %d%s)' % (
            rc, target, sig, label, len(args), ''.join(', ' + p for p in packed))
        if rc == 'i' and host_type(rt) != 'u32':
            call = '((%s)%s)' % (host_type(rt), call)
        return call

    def E_InitListExpr(self, n):
        raise Unsupported('init list as expression')

    # ---- statements
    def S(self, n, ind):
        k = n.get('kind')
        if k is None:
            return ind + ';\n'
        m = getattr(self, 'S_' + k, None)
        if m is not None:
            return m(n, ind)
        return ind + self.E(n) + ';\n'

    def S_CompoundStmt(self, n, ind):
        out = ind + '{\n'
        for c in n.get('inner', []):
            out += self.S(c, ind + '    ')
        return out + ind + '}\n'

    def init_store(self, base, t, init):
        """emit stores initialising a mem-resident object from an init expr"""
        k = init.get('kind')
        if k == 'InitListExpr':
            out = []
            items = init.get('inner', [])
            if t.kind == 'arr':
                es = self.T.size(t.of)
                for i, it in enumerate(items):
                    out += self.init_store('(%s + %d)' % (base, i * es), t.of, it)
                if len(items) < t.n:
                    out.append('pp_zero((%s + %d), %du);' % (base, len(items) * es, (t.n - len(items)) * es))
            elif t.kind == 'rec':
                flds = [f for f in self.T.records[t.tag]['inner'] if f.get('kind') == 'FieldDecl']
                lay = self.T.layout(t.tag)[2]
                for f, it in zip(flds, items):
                    off, ft = lay[f['name']]
                    out += self.init_store('(%s + %d)' % (base, off), ft, it)
                if len(items) < len(flds):
                    raise Unsupported('partial struct init')
            else:
                out += self.init_store(base, t, items[0])
            return out
        if k == 'ImplicitValueInitExpr':
            return ['pp_zero(%s, %du);' % (base, self.T.size(t))]
        if t.kind == 'rec':
            return ['pp_copy(%s, %s, %du);' % (base, self.E(init), self.T.size(t))]
        return ['%s(%s, %s);' % (st_name(t), base, self.E(init))]

    def S_DeclStmt(self, n, ind):
        out = ''
        for d in n['inner']:
            if d['kind'] in ('RecordDecl', 'TypedefDecl', 'EnumDecl'):
                continue
            if d['kind'] != 'VarDecl':
                raise Unsupported('decl %s' % d['kind'])
            if d.get('storageClass') == 'extern':
                continue
            if d.get('storageClass') == 'static' and re.fullmatch(r'D_[0-9A-Fa-f]{8}', d.get('name', '')):
                # static local whose name is its link address: it lives in the
                # loaded image (its initializer is already in RDRAM)
                self.tr.notes.append('static local %s mapped to its address' % d['name'])
                continue
            mem = self.place_local(d)
            init = [c for c in d.get('inner', []) if c.get('kind') not in ('FullComment',)]
            if mem:
                if init:
                    off, t = self.mem_locals[d['id']]
                    for s in self.init_store('(_fp + %d)' % off, t, init[0]):
                        out += ind + s + '\n'
            else:
                name, t = self.reg_locals[d['id']]
                if init:
                    out += ind + '%s %s = (%s)(%s);\n' % (host_type(t), name, host_type(t), self.E(init[0]))
                else:
                    out += ind + '%s %s;\n' % (host_type(t), name)
        return out

    def S_IfStmt(self, n, ind):
        inner = n['inner']
        if n.get('hasInit') or n.get('hasVar'):
            raise Unsupported('if with init')
        c, th = inner[0], inner[1]
        out = ind + 'if (%s)\n' % self.E(c) + self.S(th, ind + '    ')
        if n.get('hasElse'):
            out += ind + 'else\n' + self.S(inner[2], ind + '    ')
        return out

    def S_WhileStmt(self, n, ind):
        c, body = n['inner'][-2], n['inner'][-1]
        return ind + 'while (%s)\n' % self.E(c) + self.S(body, ind + '    ')

    def S_DoStmt(self, n, ind):
        body, c = n['inner']
        return ind + 'do\n' + self.S(body, ind + '    ') + ind + 'while (%s);\n' % self.E(c)

    def S_ForStmt(self, n, ind):
        init, _cv, cond, inc, body = n['inner']
        si = ''
        if init.get('kind') == 'DeclStmt':
            raise Unsupported('C99 for-init decl')
        if init.get('kind'):
            si = self.E(init)
        sc = self.E(cond) if cond.get('kind') else ''
        sn = self.E(inc) if inc.get('kind') else ''
        return ind + 'for (%s; %s; %s)\n' % (si, sc, sn) + self.S(body, ind + '    ')

    def S_SwitchStmt(self, n, ind):
        c, body = n['inner'][-2], n['inner'][-1]
        return ind + 'switch (%s)\n' % self.E(c) + self.S(body, ind + '    ')

    def S_CaseStmt(self, n, ind):
        inner = n['inner']
        out = ind + 'case %s:\n' % self.E(inner[0])
        return out + self.S(inner[-1], ind + '    ')

    def S_DefaultStmt(self, n, ind):
        return ind + 'default:\n' + self.S(n['inner'][0], ind + '    ')

    def S_BreakStmt(self, n, ind):
        return ind + 'break;\n'

    def S_ContinueStmt(self, n, ind):
        return ind + 'continue;\n'

    def S_NullStmt(self, n, ind):
        return ind + ';\n'

    def S_ReturnStmt(self, n, ind):
        if n.get('inner'):
            return ind + 'return %s;\n' % self.E(n['inner'][0])
        if self.ret_void:
            return ind + 'return;\n'
        self.tr.notes.append('%s: K&R `return;` in non-void function -> returns 0 (N64 returns stale v0)' % self.fn['name'])
        return ind + 'return 0;\n'

    def S_LabelStmt(self, n, ind):
        return '%s:\n' % n['name'] + self.S(n['inner'][0], ind)

    def S_GotoStmt(self, n, ind):
        return ind + 'goto %s;\n' % self.tr.label_name(n['targetLabelDeclId'], self.fn)

    def emit(self):
        fn = self.fn
        ft = self.T.parse(fn['type']['qualType'])
        if ft.variadic:
            # o32 varargs live in the caller's argument area (a0-a3 homed
            # next to the stack args); `&lastarg + 1` walks it. The shadow-
            # frame model does not reproduce that layout: refuse rather than
            # emit silently wrong code (found by the oracle on fcvt_wrapper).
            raise Unsupported('variadic function definition %s' % fn['name'])
        self.ret_void = ft.ret.kind == 'void'
        params = [c for c in fn.get('inner', []) if c['kind'] == 'ParmVarDecl']
        body = [c for c in fn.get('inner', []) if c['kind'] == 'CompoundStmt'][0]
        self.analyse(body, params)
        pdecl, pre = [], ''
        for p in params:
            t = self.T.parse(p['type']['qualType'])
            if t.kind == 'rec':
                raise Unsupported('struct parameter by value')
            if t.kind == 'arr':
                t = Ty('ptr', to=t.of, size=4, align=4)
            name = p.get('name') or '_p%d' % len(pdecl)
            if p['id'] in self.addr_taken:
                a = max(4, self.T.align(t))
                self.frame = (self.frame + a - 1) // a * a
                self.mem_locals[p['id']] = (self.frame, t)
                pre += '    %s(_fp + %d, _a_%s);\n' % (st_name(t), self.frame, name)
                self.frame += self.T.size(t)
                pdecl.append('%s _a_%s' % (host_type(t), name))
            else:
                self.reg_locals[p['id']] = (name, t)
                pdecl.append('%s %s' % (host_type(t), name))
        self.phost = [d.split(' ')[0] for d in pdecl]
        text = self.S(body, '    ')
        rt = host_type(ft.ret)
        self.rhost = rt
        sig = '%s pp_%s(%s)' % (rt, fn['name'], ', '.join(pdecl) or 'void')
        frame = (self.frame + 7) // 8 * 8
        out = '/* %s @ 0x%08X: mechanically ported by port.py */\n' % (fn['name'], SYMS.get(fn['name'], 0))
        out += sig + '\n{\n'
        if frame:
            out += '    PP_FRAME(_fp, %d);\n' % frame
        out += pre + text + '}\n'
        return sig, out


class Translator:
    def __init__(self, ast):
        self.ast = ast
        self.T = Types()
        self.defined = set()
        self.enum_vals = {}
        self.labels = {}
        self.notes = []
        self.nparams = {}

    def string_addr(self, n):
        # IDO places string literals in the image's .rodata; without a link
        # map, find the (unique) NUL-terminated bytes in a real dump.
        v = n['value']
        try:
            b = ast.literal_eval('b' + v) if v.startswith('"') else None
        except Exception:
            b = None
        if b is None:
            raise Unsupported('string literal %s' % v[:20])
        img = dump_image()
        pat = b + b'\0'
        hits, i = [], img.find(pat)
        while i >= 0 and len(hits) < 3:
            if i % 4 == 0:
                hits.append(i)
            i = img.find(pat, i + 1)
        if len(hits) != 1:
            raise Unsupported('string literal %s found %d times (need link map)' % (v[:24], len(hits)))
        self.notes.append('string %s located in dump at 0x%08X' % (v[:24], 0x80000000 + IMG_LO + hits[0]))
        return 0x80000000 + IMG_LO + hits[0]

    def collect(self):
        for d in self.ast['inner']:
            k = d.get('kind')
            if k == 'TypedefDecl':
                self.T.typedefs[d['name']] = d['type']['qualType']
            elif k == 'RecordDecl':
                self._rec(d)
            elif k == 'EnumDecl':
                self._enum(d)
            elif k == 'FunctionDecl' and any(c.get('kind') == 'CompoundStmt' for c in d.get('inner', [])):
                self.defined.add(d['name'])
                self.nparams[d['name']] = sum(1 for c in d.get('inner', []) if c.get('kind') == 'ParmVarDecl')

    def _rec(self, d):
        if d.get('completeDefinition') and d.get('name'):
            self.T.records['%s %s' % (d.get('tagUsed', 'struct'), d['name'])] = d
        for c in d.get('inner', []):
            if c.get('kind') == 'RecordDecl':
                self._rec(c)
            if c.get('kind') == 'EnumDecl':
                self._enum(c)

    def _enum(self, d):
        v = -1
        for c in d.get('inner', []):
            if c.get('kind') != 'EnumConstantDecl':
                continue
            ex = c.get('inner')
            if ex:
                e = ex[0]
                if 'value' in e:
                    v = int(e['value'])
                else:
                    raise Unsupported('enum init expression')
            else:
                v += 1
            self.enum_vals[c['id']] = v

    def enum_value(self, d):
        if d['id'] not in self.enum_vals:
            raise Unsupported('enum constant %s' % d['name'])
        return '%d' % self.enum_vals[d['id']]

    def global_addr(self, d):
        return sym_addr(d['name'])

    def label_name(self, lid, fn):
        def walk(x):
            if isinstance(x, dict):
                if x.get('kind') == 'LabelStmt' and x.get('declId') == lid:
                    return x['name']
                for c in x.get('inner', []) or []:
                    r = walk(c)
                    if r:
                        return r
        r = walk(fn)
        if not r:
            raise Unsupported('goto target')
        return r


ACLS = {'f32': 'f', 'f64': 'd', 's64': 'l', 'u64': 'l'}


def thunk(name, phost, rhost):
    """PPArg-array entry point + descriptor, used by the oracle and by
    pp_call's port registry."""
    args = []
    for i, h in enumerate(phost):
        c = ACLS.get(h, 'i')
        f = {'i': 'i', 'f': 'f', 'd': 'd', 'l': 'l'}[c]
        args.append('(%s)a[%d].v.%s' % (h, i, f))
    call = 'pp_%s(%s)' % (name, ', '.join(args))
    rc = 'v' if rhost == 'void' else ACLS.get(rhost, 'i')
    if rc == 'v':
        body = '    %s;\n' % call
    elif rc == 'i':
        body = '    r.i = (u32)(s32)%s;\n' % call if rhost in ('s8', 's16', 's32') else '    r.i = (u32)%s;\n' % call
    elif rc == 'f':
        body = '    r.f = %s;\n' % call
    elif rc == 'd':
        body = '    r.d = %s;\n' % call
    else:
        body = '    { u64 v = (u64)%s; r.i = (u32)(v >> 32); r.i2 = (u32)v; }\n' % call
    sig = ''.join(ACLS.get(h, 'i') for h in phost)
    rbits = {'s8': 8, 'u8': 8, 's16': 16, 'u16': 16}.get(rhost, 32)
    return ('PPRet pp_thunk_%s(const PPArg *a)\n{\n    PPRet r; memset(&r, 0, sizeof r); (void)a;\n%s    return r;\n}\n'
            'const PPPortInfo pp_info_%s = { "%s", 0x%08Xu, "%s", \'%s\', %d, pp_thunk_%s };\n'
            % (name, body, name, name, SYMS.get(name, 0), sig, rc, rbits, name))


def preprocess(src):
    n = [0]

    def tag(m):
        n[0] += 1
        return '%s __anon%d {' % (m.group(1), n[0])
    src = re.sub(r'\b(struct|union)\s*\{', tag, src)
    src = re.sub(r'^\s*#\s*pragma\s+intrinsic.*$', '', src, flags=re.M)
    return src


def port(src_path, out_path, only=None, scratch=None):
    global SYMS
    if SYMS is None:
        SYMS = load_symbols()
    src = preprocess(open(src_path).read())
    scratch = scratch or os.environ.get('PP_SCRATCH', '/tmp')
    tmp = os.path.join(scratch, 'pp_' + os.path.basename(src_path))
    open(tmp, 'w').write(src)
    cmd = ['clang', '-target', 'mips-unknown-linux-gnu', '-fsyntax-only', '-funsigned-char',
           '-std=gnu89', '-I', os.path.join(DECOMP, 'include'), '-w',
           '-Wno-error=int-conversion', '-Wno-error=return-mismatch',
           '-Wno-error=implicit-function-declaration', '-Wno-error=incompatible-pointer-types',
           '-Xclang', '-ast-dump=json', tmp]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise Unsupported('clang parse failed: ' + r.stderr[:400])
    ast = json.loads(r.stdout)
    # keep only main-file decls with bodies + all type decls
    tr = Translator(ast)
    tr.collect()
    funcs = []
    for d in ast['inner']:
        if d.get('kind') == 'FunctionDecl' and any(c.get('kind') == 'CompoundStmt' for c in d.get('inner', [])):
            funcs.append(d)
    if only:
        # translate `only` plus every same-file function they (transitively) call
        need, work = set(), list(only)
        byname = {f['name']: f for f in funcs}
        while work:
            nm = work.pop()
            if nm in need or nm not in byname:
                continue
            need.add(nm)
            txt = json.dumps(byname[nm])
            for other in byname:
                if '"name": "%s"' % other in txt:
                    work.append(other)
        funcs = [f for f in funcs if f['name'] in need]
        tr.defined = need
    protos, bodies = [], []
    for f in funcs:
        fe = FuncEmitter(tr, f)
        sig, body = fe.emit()
        static = 'static ' if (f.get('storageClass') == 'static' or (only and f['name'] not in only)) else ''
        protos.append(static + sig + ';')
        bodies.append(static + body)
        if only and f['name'] in only:
            bodies.append(thunk(f['name'], fe.phost, fe.rhost))
    for nt in tr.notes:
        bodies.insert(0, '/* NOTE: %s */\n' % nt)
    out = '/* GENERATED by tools/plan/port_proto/tools/port.py from %s -- do not edit */\n' % os.path.relpath(src_path, ROOT)
    out += '#include "pp_rt.h"\n\n' + '\n'.join(protos) + '\n\n' + '\n'.join(bodies)
    open(out_path, 'w').write(out)
    return [f['name'] for f in funcs]


if __name__ == '__main__':
    args = sys.argv[1:]
    only = None
    if '--only' in args:
        i = args.index('--only')
        only = args[i + 1].split(',')
        del args[i:i + 2]
    try:
        names = port(args[0], args[1], only)
        print('ported:', ' '.join(names))
    except Unsupported as e:
        print('UNSUPPORTED:', e)
        sys.exit(2)
