"""tools/native/dc_thunk.py -- the generated entry of the differential harness for a function that has no registry thunk.

The harness starts the function under test through a registry entry (PPPortInfo: name, ROM address, signature, return kind, rbits and `fn`, a
function taking the recorded PPArg arguments). The converted functions no longer carry one (the cleanup removed the thunks), so tools/native/dc.py
builds the entry from the function's own C definition: this module reads the definition (return type, parameters) and writes

    static PPRet dc_thunk_<sym>(const PPArg *a)       the arguments unpacked by the declared parameter types, the symbol called,
                                                      the result packed
    const PPPortInfo dc_info_<sym> = { ... };

Parameter kinds (tools/native/harness/dc_thunk.h has the runtime half):
  integer / enum / typedef of one    (T)a[i].v.i  (a 64-bit type: v.l)          float: v.f      double: v.d
  T *, T an integer or float type    dc_want / dc_get: the native member where there is one, else a host copy of the words the recorded call
                                     touched, written back when changed
  T *, T a record of the model       dc_arg_struct: nat_obj_at (heap record types) / nat_ptr
  T **                               dc_want / dc_get with the elements as pointers
  T name[N], T (*name)[N]            as T *, with N elements (rows * columns for the second form, rows = columns)
  function pointer                   dc_arg_fn
  void *, an unknown record          dc_arg_struct(-1, ...)
A parameter the generator cannot unpack (a record by value, `...`, a triple pointer) makes the function unsupported: Unsupported is raised with the reason.
The registry signature of the original (callee manifest) is only checked for the number of parameters: a native function whose parameter list differs
from the original's has an interface the harness cannot guess.
"""
import os, re


class Unsupported(Exception):
    pass


INTS = {'u8': (1, False), 's8': (1, True), 'u16': (2, False), 's16': (2, True), 'u32': (4, False), 's32': (4, True), 'u64': (8, False), 's64': (8, True),
        'char': (1, True), 'unsigned char': (1, False), 'signed char': (1, True), 'short': (2, True), 'unsigned short': (2, False),
        'int': (4, True), 'unsigned int': (4, False), 'unsigned': (4, False), 'bool': (1, False), '_Bool': (1, False), 'size_t': (4, False),
        'long long': (8, True), 'unsigned long long': (8, False)}


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S)
    return re.sub(r'//[^\n]*', ' ', s)


def find_definition(text, sym):
    """(return type text, parameter text) of the non-static definition of `sym` in the source, or None"""
    for m in re.finditer(r'(?m)^(?!static|typedef|extern)([A-Za-z_][\w \t\*]*?[ \t\*])%s[ \t]*\(' % re.escape(sym), text):
        i, depth = m.end(), 1
        while i < len(text) and depth:
            depth += (text[i] == '(') - (text[i] == ')')
            i += 1
        rest = text[i:i + 40].lstrip()
        if depth == 0 and rest.startswith('{'):
            return m.group(1).strip(), strip_comments(text[m.end():i - 1])
    return None


def split_top(s):
    out, depth, cur = [], 0, ''
    for c in s:
        if c in '([':
            depth += 1
        elif c in ')]':
            depth -= 1
        if c == ',' and depth == 0:
            out.append(cur.strip()); cur = ''
        else:
            cur += c
    if cur.strip():
        out.append(cur.strip())
    return out


def includes_of(text):
    """the #include lines of a source file, in order (the glue unit sees the same types as the file)"""
    return [l.strip() for l in text.splitlines() if re.match(r'\s*#\s*include\s*[<"]', l)]


def _norm(t):
    t = re.sub(r'\b(const|volatile|register|restrict|__restrict)\b', ' ', t)
    t = re.sub(r'\b(struct|union|enum)\b', ' ', t)
    return re.sub(r'\s+', ' ', t.replace('*', ' * ')).strip()


def classify(typetext):
    """-> dict(kind=int|f32|f64|void|rec, width, signed, base, stars)"""
    t = _norm(typetext)
    stars = t.count('*')
    base = re.sub(r'\s*\*\s*', ' ', t).strip()
    d = dict(stars=stars, base=base)
    if base in ('f32', 'float'):
        d.update(kind='f32', width=4)
    elif base in ('f64', 'double'):
        d.update(kind='f64', width=8)
    elif base == 'void':
        d.update(kind='void')
    elif base in INTS:
        w, sg = INTS[base]
        d.update(kind='int', width=w, signed=sg)
    else:
        d.update(kind='rec')
    return d


def parse_param(decl):
    """-> dict(form=scalar|ptr|array|parray|fn, type=<declaration text without the name>, name, dims=[...])"""
    decl = re.sub(r'\s+', ' ', decl.strip())
    if decl == '...':
        raise Unsupported('a variadic parameter')
    m = re.match(r'^(.*?)\(\s*\*\s*(\w*)\s*\)\s*\((.*)\)$', decl)
    if m:
        return dict(form='fn', type=re.sub(r'\(\s*\*\s*\w*\s*\)', '(*)', decl), name=m.group(2), dims=[])
    m = re.match(r'^(.*?)\(\s*\*\s*(\w+)\s*\)\s*((?:\[[^\]]*\]\s*)+)$', decl)
    if m:
        dims = [_dim(x) for x in re.findall(r'\[([^\]]*)\]', m.group(3))]
        return dict(form='parray', type='%s (*)%s' % (m.group(1).strip(), m.group(3).strip()), elem=m.group(1).strip(), name=m.group(2), dims=dims)
    m = re.match(r'^(.*?)(\w+)\s*((?:\[[^\]]*\]\s*)*)$', decl)
    if not m or not m.group(1).strip() or re.fullmatch(r'(const|volatile|struct|union|enum|unsigned|signed|\s)*', m.group(1)):
        # no declared name: the whole text is the type
        typ, name, dimt = decl, '', ''
        m2 = re.match(r'^(.*?)((?:\[[^\]]*\]\s*)+)$', decl)
        if m2:
            typ, dimt = m2.group(1).strip(), m2.group(2)
    else:
        typ, name, dimt = m.group(1).strip(), m.group(2), m.group(3)
    dims = [_dim(x) for x in re.findall(r'\[([^\]]*)\]', dimt)]
    if dims:
        return dict(form='array', type=(typ + ' *') if len(dims) == 1 else '%s (*)%s' % (typ, ''.join('[%s]' % d for d in dims[1:])), elem=typ, name=name, dims=dims)
    return dict(form='ptr' if '*' in typ else 'scalar', type=typ, name=name, dims=[])


def _dim(x):
    x = x.strip()
    if re.fullmatch(r'0x[0-9A-Fa-f]+|\d+', x):
        return int(x, 0)
    return None


def sid_names(tree):
    """struct names of the serializer tables: NAT_SID_<name> of native/types.h"""
    f = os.path.join(tree, 'native/types.h')
    try:
        return set(re.findall(r'\bNAT_SID_(\w+)\s*=', open(f, errors='replace').read()))
    except OSError:
        return set()


def _count(dims, default, rows_default=None):
    n = 1
    for d in dims:
        n *= d or default
    return n


def gen(name, addr, sym, ret, params_text, sids, sig_len=None, pre_stmts=''):
    """-> (source of the thunk and its PPPortInfo, info symbol, signature string, return kind). Raises Unsupported."""
    params = [] if params_text.strip() in ('', 'void') else [parse_param(p) for p in split_top(params_text)]
    if sig_len is not None and sig_len != len(params):
        raise Unsupported('the native function takes %d parameters, the registry signature of the original has %d' % (len(params), sig_len))
    rc = classify(ret)
    if rc['stars'] > 1:
        raise Unsupported('a return type with several pointer levels')
    pre, args, sigs, nreq = [], [], '', 0
    for i, p in enumerate(params):
        v = 'a[%d].v' % i
        f = p['form']
        if f == 'fn':
            args.append('(%s)dc_arg_fn(%s.i)' % (p['type'], v)); sigs += 'i'; continue
        if f == 'scalar':
            c = classify(p['type'])
            if c['kind'] == 'rec' and c['base'] not in INTS and re.fullmatch(r'[A-Za-z_]\w*', c['base']) and not _is_record(c['base'], sids):
                c['kind'] = 'int'; c['width'] = 4        # a typedef of an integer type or an enum
            if c['kind'] == 'rec':
                raise Unsupported('parameter %d (%s): a record passed by value' % (i, p['type']))
            if c['kind'] == 'void':
                raise Unsupported('parameter %d: void' % i)
            if c['kind'] == 'f32':
                args.append('%s.f' % v); sigs += 'f'
            elif c['kind'] == 'f64':
                args.append('%s.d' % v); sigs += 'd'
            elif c['width'] == 8:
                args.append('(%s)%s.l' % (p['type'], v)); sigs += 'l'
            else:
                args.append('(%s)%s.i' % (p['type'], v)); sigs += 'i'
            continue
        sigs += 'i'
        if f in ('array', 'parray'):
            c = classify(p['elem'])
            if f == 'parray':
                rows = p['dims'][0] or 4
                cnt = _count(p['dims'], 4) if len(p['dims']) > 1 else rows * rows
                if len(p['dims']) == 1:
                    cnt = rows * rows
            else:
                cnt = _count(p['dims'], 16)
            stars = c['stars']
        else:
            c = classify(p['type'])
            stars = c['stars'] - 1
            cnt = None
            c = dict(c, stars=stars)
        if stars == 0 and c['kind'] in ('int', 'f32', 'f64'):
            w = c['width']
            pre.append('dc_want(%s.i, %d, %d, 0, -1);' % (v, w, cnt or 1))
            args.append('(%s)dc_get(%d)' % (p['type'], nreq)); nreq += 1
        elif stars == 0 and c['kind'] in ('void', 'rec'):
            if c['kind'] == 'rec' and _is_record(c['base'], sids):
                args.append('(%s)dc_arg_struct(NAT_SID_%s, %s.i)' % (p['type'], c['base'], v))
            elif c['kind'] == 'rec' and c['base'] not in INTS and re.fullmatch(r'[A-Za-z_]\w*', c['base']) and not _is_record(c['base'], sids) and c['base'] in ('Mtx', 'Gfx', 'Vtx'):
                args.append('(%s)dc_arg_struct(-1, %s.i)' % (p['type'], v))
            else:
                args.append('(%s)dc_arg_struct(-1, %s.i)' % (p['type'], v))
        elif stars == 1:
            sid = 'NAT_SID_%s' % c['base'] if c['kind'] == 'rec' and _is_record(c['base'], sids) else '-1'
            pre.append('dc_want(%s.i, 4, %d, 1, %s);' % (v, cnt or 1, sid))
            args.append('(%s)dc_get(%d)' % (p['type'], nreq)); nreq += 1
        else:
            raise Unsupported('parameter %d (%s): too many pointer levels' % (i, p['type']))
    call = '%s(%s)' % (sym, ', '.join(args))
    prelude = ''.join('    %s\n' % l for l in pre) + ('    dc_commit();\n' if nreq else '')
    if rc['kind'] == 'void' and rc['stars'] == 0:
        body, rk, rbits = '    %s;\n' % call, 'v', 32
    elif rc['stars'] == 1:
        body, rk, rbits = '    r.i = dc_ret_ptr(%s);\n' % call, 'i', 32
    elif rc['kind'] == 'f32':
        body, rk, rbits = '    r.f = %s;\n' % call, 'f', 32
    elif rc['kind'] == 'f64':
        body, rk, rbits = '    r.d = %s;\n' % call, 'd', 32
    elif rc['kind'] == 'int' and rc['width'] == 8:
        body, rk, rbits = '    { u64 v_ = (u64)%s; r.i = (u32)(v_ >> 32); r.i2 = (u32)v_; }\n' % call, 'l', 32
    elif rc['kind'] == 'int' or (rc['kind'] == 'rec' and not _is_record(rc['base'], sids)):
        w = rc.get('width', 4)
        body, rk, rbits = '    r.i = (u32)%s;\n' % call, 'i', (w * 8 if w < 4 else 32)
    else:
        raise Unsupported('return type %s' % ret)
    isym = 'dc_info_' + sym
    src = ('%s %s(%s);\n' % (ret, sym, params_text.strip() or 'void') +
           'static PPRet dc_thunk_%s(const PPArg *a)\n{\n    PPRet r;\n    memset(&r, 0, sizeof r);\n    (void)a;\n    dc_begin();\n%s%s%s    dc_end();\n    return r;\n}\n' % (sym, ''.join('    %s\n' % l for l in pre_stmts.splitlines()), prelude, body) +
           'const PPPortInfo %s = { "%s", 0x%08Xu, "%s", \'%s\', %d, dc_thunk_%s, \'g\' };\n' % (isym, name, addr, sigs, rk, rbits, sym))
    return src, isym, sigs, rk


def _is_record(base, sids):
    return base in sids
