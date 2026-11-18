#!/usr/bin/env python3
"""tools/native/opaque_rules.py -- classify the opaque address expressions of the access scan.

The scan (tools/refactor/scan.py) calls an access `opaque` when it cannot reduce the address to a literal, a pointer variable plus
a linear index, or a word loaded from a literal. The 1,794 opaque rows of the 1,009 units to convert are mostly state-macro
spellings the scan cannot see through (`LD(g_text.bank) + 4`, `LD(g_hw.voice_slots) + i * 104 + 20`: the accessor is a _Generic
selection, so the base looks like an unnamed call), pointer variables whose single assignment is a call (`e = pp_call_i(...)`), and
cursor walks (`*p++`). This tool reads the expression the row is made of from the source line and sorts it:

  mechanical (resolver rules, applied by schedule.py: the row stops being opaque and becomes the pointer check of its base)
    var_index     BASE + const [+ idx * stride [+ const]]      BASE a pointer variable: member of a struct / array index of the
                                                               variable's record type (the `pointer` check then needs that type)
    global_ptr    LD(root.member) + ...                        the base is a pointer loaded from a global word; the word's address
                                                               comes from the state map (compiled with state.h), the `pointer` check
                                                               needs a typed pointer member there
    record_ptr    LD(root, i, f) / LDR(root, i, f) + ...        the base is a pointer field of an element of a known root
    field_ptr     pp_ld_u32(VAR + off) + ...                    the base is a pointer field of VAR's record: typed when VAR's record
                                                               type has a typed pointer member at that offset
    cursor        p++ / ++p / p-- / --p                          a walk over a buffer: `T *` of the access width, no record type
    byte_index    BASE + idxvar (access width 1)                array index of a byte buffer (stride = the width)
  hand rewrite (listed with file:line in tools/native/opaque_hand.tsv)
    anything else: two pointer bases (a difference or a sum of pointers: `b + size` heap links), arithmetic or masks in the address
    (va_list alignment), calls in the address that are not state accessors, conditional addresses.

  python3 tools/native/opaque_rules.py            writes opaque_classes.tsv (every opaque row of a unit to convert) and opaque_hand.tsv
"""
import collections, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
GAME = os.path.join(ROOT, 'game')
sys.path.insert(0, HERE)

ACC = re.compile(r'\b(pp_(?:ld|st)_(?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64)|LD|ST|LDR|STR)\s*\(')
WIDTH = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4, 'u64': 8, 's64': 8, 'f64': 8}
REGNAME = re.compile(r'^(?:[vast]\d+|var_\w+|f\d+|sp|fp|ra|gp)$')


def statement(lines, ln, col):
    """text from (line, col) to the end of the balanced expression it starts"""
    s = lines[ln - 1][col - 1:]
    i = ln
    while (s.count('(') > s.count(')') or s.count('{') > s.count('}')) and i < len(lines):
        s += ' ' + lines[i].strip()
        i += 1
    return s


def strip_noise(t):
    t = re.sub(r'/\*.*?\*/', '', t)
    t = re.sub(r'\((?:u8|s8|u16|s16|u32|s32|u64|s64|f32|f64|int|unsigned|size_t)\)\s*', '', t)
    return re.sub(r'\s+', ' ', t).strip()


def split_args(s):
    """top-level comma split of the text inside a call's parentheses"""
    out, depth, cur = [], 0, ''
    for c in s:
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        if c == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += c
    out.append(cur.strip())
    return out


def balanced(s, j):
    """s[j] == '(': index after the matching ')'"""
    depth = 0
    for k in range(j, len(s)):
        if s[k] == '(':
            depth += 1
        elif s[k] == ')':
            depth -= 1
            if depth == 0:
                return k + 1
    return len(s)


def accessors(text):
    """every accessor call in text: (name, [args], start, end)"""
    out = []
    for m in ACC.finditer(text):
        j = m.end() - 1
        e = balanced(text, j)
        out.append((m.group(1), split_args(text[j + 1:e - 1]), m.start(), e))
    return out


def split_sum(t):
    """top-level '+' split (not inside parentheses / braces)"""
    out, depth, cur = [], 0, ''
    for c in t:
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        if c == '+' and depth == 0 and cur.strip() and not cur.rstrip().endswith('+'):
            out.append(cur.strip())
            cur = ''
        else:
            cur += c
    out.append(cur.strip())
    return [x for x in out if x]


NUM = re.compile(r'^(?:0x[0-9A-Fa-f]+|\d+)u?$')
IDX = re.compile(r'^(?:\(?\w+\)?|\w+\[\w+\])\s*\*\s*(?:0x[0-9A-Fa-f]+|\d+)u?$|^(?:0x[0-9A-Fa-f]+|\d+)u?\s*\*\s*\(?\w+\)?$')
IDENT = re.compile(r'^[A-Za-z_]\w*$')


STRIDE = r'(?:0x[0-9A-Fa-f]+|\d+)u?'


def is_index_expr(x):
    """an index term: a scalar value expression times a constant stride (`(a + pp_ld_u16(..)) * 4`, `pp_ld_s8(..) * 16`), a bare
    parenthesised scalar sum, or the zlib `({ pending++ })` statement expression; no masks, shifts, conditions"""
    if re.search(r'[&|<>?=;]', x.replace('({', '(').replace('})', ')').replace('pp_st_', '').replace(';', '')) and '({' not in x:
        return False
    if '({' in x:
        return re.match(r'^\(?\s*\(\{.*\}\)\s*\)?(?:\s*\*\s*' + STRIDE + ')?$', x) is not None
    if re.match(r'^(?:\(.*\)|(?:pp_ld_\w+|LD)\(.*\)|[A-Za-z_]\w*)\s*\*\s*' + STRIDE + '$', x):
        return True
    if re.match(r'^' + STRIDE + r'\s*\*\s*(?:\(.*\)|(?:pp_ld_\w+|LD)\(.*\))$', x):
        return True
    if re.match(r'^\(.*\)$', x) and balanced(x, 0) == len(x):
        return True
    if re.match(r'^(?:pp_ld_\w+|LD)\(.*\)$', x) and balanced(x, x.index('(')) == len(x):
        return True            # a loaded scalar used as an offset (stride 1)
    return False


def classify_expr(t, width):
    """one address expression -> (mechanical, rule, base) ; base = ('var', name) | ('glob', 'root.member') | ('rec', 'root', field) |
    ('field', var, off) | None"""
    t = strip_noise(t)
    # cursor walks
    m = re.match(r'^(?:(\+\+|--)\s*(\w+)|(\w+)\s*(\+\+|--))$', t)
    if m:
        return True, 'cursor', None
    if re.match(r'^[A-Za-z_]\w*$', t):
        return (False, 'register_name', None) if REGNAME.match(t) else (True, 'var_index', ('var', t))
    terms = split_sum(t)
    bases, idxs, consts, other = [], [], [], []
    for x in terms:
        x = x.strip()
        if NUM.match(x):
            consts.append(x)
        elif IDX.match(x):
            idxs.append(x)
        elif IDENT.match(x):
            bases.append(('var', x))
        elif re.match(r'^(LD|LDR)\s*\(', x):
            args = split_args(x[x.index('(') + 1:x.rindex(')')])
            if len(args) == 1 and re.match(r'^[A-Za-z_]\w*(?:\.[\w.]+)?$', args[0]):
                bases.append(('glob', args[0]))
            elif len(args) in (3, 4) and re.match(r'^[A-Za-z_]\w*$', args[0]):
                bases.append(('rec', args[0], args[2]))
            else:
                other.append(x)
        elif re.match(r'^pp_ld_u32\s*\(', x):
            inner = strip_noise(x[x.index('(') + 1:x.rindex(')')])
            parts = split_sum(inner)
            if len(parts) >= 1 and IDENT.match(parts[0]) and all(NUM.match(p) or IDX.match(p) for p in parts[1:]) and not REGNAME.match(parts[0]):
                off = next((int(p.rstrip('u'), 0) for p in parts[1:] if NUM.match(p)), 0)
                bases.append(('field', parts[0], off))
            else:
                other.append(x)
        elif re.match(r'^\(?\w+\)?\s*\*\s*\(?[^)]*\)?$', x) and not re.search(r'[&|<>?:=]', x):
            idxs.append(x)
        elif is_index_expr(x):
            idxs.append(x)
        else:
            other.append(x)
    if other or re.search(r'[&|<>?:=;{}]', ' '.join(consts + [i for i in idxs if '({' not in i])):
        return False, 'expression', None
    if len(bases) == 1:
        b = bases[0]
        if b[0] == 'var' and REGNAME.match(b[1]):
            return False, 'register_name', None
        return True, {'var': 'var_index', 'glob': 'global_ptr', 'rec': 'record_ptr', 'field': 'field_ptr'}[b[0]], b
    if len(bases) == 2 and width == 1 and bases[0][0] == 'var' and bases[1][0] == 'var' and not any(REGNAME.match(b[1]) for b in bases):
        return True, 'byte_index', bases[0]
    if len(bases) == 0:
        lit = [c for c in consts if int(c.rstrip('u'), 0) >= 0x80000000]
        if len(lit) == 1 and not idxs and False:
            return True, 'literal', None
        if len(lit) == 1:
            return True, 'literal_table', ('abs', '0x%08X' % int(lit[0].rstrip('u'), 0))
        return False, 'no_base', None
    return False, 'two_bases', None


def classify_row(text, kind_name):
    """a row's source text -> (mechanical, rule, base, detail)"""
    accs = accessors(text)
    if not accs:
        return False, 'no_accessor', None, text[:80]
    # the row is the first accessor that starts the text; nested accessors in its address are classified too
    verdicts = []
    for name, args, s, e in accs:
        if name.startswith('pp_st'):
            addr = args[0]
        elif name.startswith('pp_ld'):
            addr = args[0]
        else:                          # LD/ST state macros: the address is the macro's own, literal -> known
            continue
        w = WIDTH.get(name.rsplit('_', 1)[-1], 4)
        verdicts.append((classify_expr(addr, w), addr))
    if not verdicts:
        return True, 'state_macro', None, ''
    for (ok, rule, base), addr in verdicts:
        if not ok:
            return False, rule, None, strip_noise(addr)[:100]
    # all mechanical: report the first non-trivial base
    for (ok, rule, base), addr in verdicts:
        if base:
            return True, rule, base, strip_noise(addr)[:100]
    return True, verdicts[0][0][1], None, strip_noise(verdicts[0][1])[:100]


_lines = {}


def source_lines(f):
    if f not in _lines:
        _lines[f] = open(os.path.join(GAME, f), errors='replace').read().split('\n')
    return _lines[f]


def row_key(r):
    return '%s:%s:%s:%s:%s' % (r['file'], r['line'], r['kind'], r['acc'], r['terms'])


def classify_scan_row(r):
    ln, _, col = str(r['line']).partition(':')
    ln = int(float(ln))
    col = int(float(col)) if col else 1
    text = statement(source_lines(r['file']), ln, col)
    return classify_row(text, r['written'])


def resolve_globals(exprs):
    """expr (`g_text.bank`, `menu_assets.strings`, `route_pts`) -> N64 address of the word, by compiling PP_ADDR(expr)"""
    good = []
    tmp = tempfile.mkdtemp(prefix='opq-')
    cflags = ['cc', '-std=gnu11', '-w', '-I' + os.path.join(GAME, 'runtime'), '-I' + os.path.join(GAME, 'core'), '-I' + GAME]
    head = '#include "pp_rt.h"\n#include "state.h"\n#include <stdio.h>\n#include <stdint.h>\n'
    for e in exprs:
        c = os.path.join(tmp, 'x.c')
        open(c, 'w').write(head + 'void f(void){ (void)PP_ADDR(%s); }\n' % e)
        if subprocess.run(cflags + ['-fsyntax-only', c], capture_output=True).returncode == 0:
            good.append(e)
    c = os.path.join(tmp, 'p.c')
    open(c, 'w').write(head + 'int main(void){\n' + ''.join('printf("%%s %%08X\\n", "%s", PP_ADDR(%s));\n' % (e, e) for e in good) + 'return 0;}\n')
    r = subprocess.run(cflags + [c, '-o', os.path.join(tmp, 'p')], capture_output=True, text=True)
    out = {}
    if r.returncode == 0:
        for l in subprocess.run([os.path.join(tmp, 'p')], capture_output=True, text=True).stdout.split('\n'):
            if l.strip():
                e, a = l.split()
                out[e] = int(a, 16)
    import shutil
    shutil.rmtree(tmp, ignore_errors=True)
    return out


def main():
    import schedule
    C = schedule.analyze()
    rows_of, uf, todo, U = C['rows_of'], C['uf'], C['todo'], C['U']
    out = []
    seen = set()
    for a in todo:
        for k in sorted(uf[a]):
            for r in rows_of.get(k, []):
                if r['kind'] in ('ld', 'st') and r['cls'] == 'opaque':
                    key = row_key(r)
                    ok, rule, base, detail = classify_scan_row(r)
                    out.append((key, U[a]['name'], r['file'], r['line'], r['func'], 'mech' if ok else 'hand', rule,
                                ('%s:%s' % (base[0], ':'.join(str(x) for x in base[1:]))) if base else '', detail))
    with open(os.path.join(HERE, 'opaque_classes.tsv'), 'w') as f:
        f.write('key\tunit\tfile\tline\tfunction\tclass\trule\tbase\texpression\n')
        for r in out:
            f.write('\t'.join(str(x) for x in r) + '\n')
    # the N64 address of every `LD(root.member)` base: compiled against game/runtime/state.h (PP_ADDR of the member)
    exprs = sorted({r[7][5:] for r in out if r[7].startswith('glob:')})
    addrs = resolve_globals(exprs)
    with open(os.path.join(HERE, 'opaque_globals.tsv'), 'w') as f:
        f.write('expr\taddr\n')
        for e in exprs:
            if e in addrs:
                f.write('%s\t0x%08X\n' % (e, addrs[e]))
    hand = [r for r in out if r[5] == 'hand']
    with open(os.path.join(HERE, 'opaque_hand.tsv'), 'w') as f:
        f.write('unit\tfile:line\tfunction\twhy\texpression\n')
        for r in sorted(hand, key=lambda r: (r[1], r[2], str(r[3]))):
            f.write('\t'.join([r[1], '%s:%s' % (r[2], r[3]), r[4], r[6], r[8]]) + '\n')
    cnt = collections.Counter((r[5], r[6]) for r in out)
    for k, v in sorted(cnt.items(), key=lambda kv: -kv[1]):
        print('%-5s %-14s %d rows' % (k[0], k[1], v))
    mech_units = {r[1] for r in out if r[5] == 'mech'}
    hand_units = {r[1] for r in hand}
    print('opaque rows %d in %d units; mechanical rows %d; hand-rewrite rows %d in %d units (units with only mechanical rows: %d)' % (
        len(out), len({r[1] for r in out}), sum(1 for r in out if r[5] == 'mech'), len(hand), len(hand_units),
        len({r[1] for r in out}) - len(hand_units)))


if __name__ == '__main__':
    main()
