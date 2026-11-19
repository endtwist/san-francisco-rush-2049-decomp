"""tools/native/u5_xlate.py -- first draft of a native version of an old pp_ unit: `var + OFF` accesses on typed pointer variables become member accesses.

  xlate.py FILE.c STRUCT:var [STRUCT:var ...]      (e.g. VoiceState:state MacroCommand:command)

Reads the member names from tools/native/native_layout.tsv (offset and width per struct), parses the balanced arguments of
pp_ld_* / pp_st_* and rewrites `pp_ld_u32(state + 40 /*..*/)` to `state->age28`, `pp_st_u32(state + 40, v)` to `state->age28 = v`.
Anything it does not understand stays as it was (the compile of the draft shows it). Prints the draft to stdout.
"""
import re, sys

import os
HERE = os.path.dirname(os.path.abspath(__file__))
LAY = os.path.join(HERE, 'native_layout.tsv')


def load_members(struct):
    d = {}
    for l in open(LAY):
        f = l.rstrip('\n').split('\t')
        if f[0] == 'member' and f[1] == struct:
            off = int(f[3], 16); cnt = int(f[6]); es = int(f[7]); w = int(f[5]) if False else None
            d[off] = (f[2], cnt, es, f[9])
    return d


WIDTH = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4}


def balanced(s, i):
    """s[i] == '(' : the index after the matching ')'"""
    depth = 0
    j = i
    instr = False
    while j < len(s):
        c = s[j]
        if instr:
            if c == '\\': j += 1
            elif c == '"': instr = False
        elif c == '"': instr = True
        elif c == '(': depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0: return j + 1
        j += 1
    raise ValueError('unbalanced')


def split_args(a):
    out = []; depth = 0; cur = ''
    for c in a:
        if c in '([{': depth += 1
        elif c in ')]}': depth -= 1
        if c == ',' and depth == 0:
            out.append(cur); cur = ''
        else:
            cur += c
    out.append(cur)
    return [x.strip() for x in out]


ADDR = re.compile(r'^(?:\(u32\))?(\w+)\s*\+\s*(\d+)(?:\s*/\*[^*]*\*/)?(?:\s*\+\s*(\d+)\s*\*\s*(\d+)u?)?(?:\s*/\*[^*]*\*/)?$')


def member_for(structs, var, off, k, stride):
    m = structs.get(var)
    if m is None: return None
    byteoff = off + (k * stride if k is not None else 0)
    if byteoff in m:
        name, cnt, es, kind = m[byteoff]
        return name if cnt == 1 else name + '[0]'
    # inside an array member
    for o, (name, cnt, es, kind) in m.items():
        if cnt > 1 and o <= byteoff < o + cnt * es and (byteoff - o) % es == 0:
            return '%s[%d]' % (name, (byteoff - o) // es)
    return None


def xlate(src, structs):
    pat = re.compile(r'pp_(ld|st)_(u8|s8|u16|s16|u32|s32|f32)\(')
    out = ''
    i = 0
    while True:
        m = pat.search(src, i)
        if not m:
            out += src[i:]
            break
        out += src[i:m.start()]
        p = m.end() - 1
        q = balanced(src, p)
        inner = src[p + 1:q - 1]
        args = split_args(inner)
        kind, w = m.group(1), m.group(2)
        a0 = xlate(args[0], structs) if args else ''
        am = ADDR.match(args[0]) if args else None
        mem = None
        if am and am.group(1) in structs:
            var, off = am.group(1), int(am.group(2))
            k = int(am.group(3)) if am.group(3) else None
            stride = int(am.group(4)) if am.group(4) else 0
            mem = member_for(structs, var, off, k, stride)
            if mem:
                if kind == 'ld':
                    out += '%s->%s' % (var, mem)
                    i = q
                    continue
                elif len(args) == 2:
                    out += '(%s->%s = %s)' % (var, mem, xlate(args[1], structs))
                    i = q
                    continue
        out += src[m.start():p + 1]
        i = p + 1
    return out


def main():
    f = sys.argv[1]
    structs = {}
    for a in sys.argv[2:]:
        st, var = a.split(':')
        structs[var] = load_members(st)
    src = open(f).read()
    # only the code part: from the first function definition to the thunk
    print(xlate(src, structs))


if __name__ == '__main__':
    main()
