#!/usr/bin/env python3
"""typed_direct.py FILES...: registry-macro calls of callees that have a native C definition with pointer parameters (the thunk of the
native file builds the typed buffers, so directize.py skips them) become direct calls: an argument `nat_map_n64(E)` of a pointer
parameter becomes the typed pointer E (cast to the parameter type), so the call no longer passes an N64 address word. A site with any other
form of a pointer argument is left alone. The file gets `#undef NAME` and the prototype after its last #include when it has neither."""
import re, sys

TABLE = {
    # name: (return, [(param decl, kind)]); kind 'M' f32 (*)[3] / 'MC' const f32 (*)[3] / 'P' f32 * / 'PC' const f32 * / 'v' value
    'mat3_tilt_x':     ('void', [('f32 angle', 'v'), ('f32 (*uv)[3]', 'M')]),
    'mat3_turn_z':     ('void', [('f32 angle', 'v'), ('f32 (*uv)[3]', 'M')]),
    'mat3_rotate_x':   ('void', [('f32 angle', 'v'), ('f32 (*uv)[3]', 'M')]),
    'mat3_rotate_y':   ('void', [('f32 angle', 'v'), ('f32 (*uv)[3]', 'M')]),
    'mat3_scale':      ('void', [('const f32 (*src)[3]', 'MC'), ('f32 (*dst)[3]', 'M'), ('f32 scale', 'v')]),
    'mat3_scale_rows': ('void', [('const f32 (*src)[3]', 'MC'), ('f32 (*dst)[3]', 'M'), ('f32 sx', 'v'), ('f32 sy', 'v'), ('f32 sz', 'v')]),
    'mat3_copy':       ('void', [('const f32 *src', 'PC'), ('f32 *dst', 'P')]),
}
CAST = {'M': '(f32 (*)[3])', 'MC': '(const f32 (*)[3])', 'P': '', 'PC': ''}


def split_args(s, i):
    depth = 0
    args = []
    cur = i
    j = i
    while j < len(s):
        c = s[j]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            if depth == 0:
                args.append(s[cur:j].strip())
                return args, j + 1
            depth -= 1
        elif c == ',' and depth == 0:
            args.append(s[cur:j].strip())
            cur = j + 1
        j += 1
    return None


def process(path):
    src = open(path).read()
    rx = re.compile(r'(?<![\w.>])(' + '|'.join(TABLE) + r')\(')
    und = set(re.findall(r'^\s*#\s*undef\s+(\w+)', src, re.M))
    out = []
    pos = 0
    used = set()
    n = 0
    while True:
        m = rx.search(src, pos)
        if not m:
            out.append(src[pos:])
            break
        name = m.group(1)
        sp = split_args(src, m.end())
        if sp is None or name in und:
            out.append(src[pos:m.end()])
            pos = m.end()
            continue
        args, end = sp
        ret, params = TABLE[name]
        new = []
        ok = len(args) == len(params)
        if ok:
            for a, (decl, kind) in zip(args, params):
                if kind == 'v':
                    new.append(a)
                    continue
                mm = re.fullmatch(r'nat_map_n64\((.*)\)', a, re.S)
                if not mm:
                    ok = False
                    break
                inner = mm.group(1).strip()
                new.append(CAST[kind] + '(' + inner + ')' if CAST[kind] else inner)
        if not ok:
            out.append(src[pos:end])
            pos = end
            continue
        out.append(src[pos:m.start()])
        out.append('%s(%s)' % (name, ', '.join(new)))
        used.add(name)
        n += 1
        pos = end
    new = ''.join(out)
    if not used:
        return 0
    decl = ''
    for name in sorted(used):
        ret, params = TABLE[name]
        d = '%s %s(%s);' % (ret, name, ', '.join(p for p, _ in params))
        if not re.search(r'^\s*#\s*undef\s+%s\b' % name, new, re.M):
            decl += '#undef %s\n' % name
        if not re.search(r'^void\s+%s\(' % name, new, re.M):
            decl += d + '\n'
    if decl:
        incs = list(re.finditer(r'^#include .*\n', new, re.M))
        at = incs[-1].end() if incs else 0
        new = new[:at] + decl + new[at:]
    open(path, 'w').write(new)
    return n


if __name__ == '__main__':
    tot = 0
    for p in sys.argv[1:]:
        k = process(p)
        if k:
            print(p, k)
        tot += k
    print('total', tot)
