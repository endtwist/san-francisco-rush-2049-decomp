#!/usr/bin/env python3
"""typed_libc.py FILES...: the registry libc calls on native objects become the C library calls.

  rom_memcpy(nat_map_n64(A), nat_map_n64(B), 36)     -> memcpy(A, B, 36)   (A a float matrix: host and N64 layouts of f32[9] are the same bytes)
  rom_memcpy(nat_map_n64(A), nat_map_n64(&c_identity[0]) | 0x8011418Cu, 36)  -> memcpy(A, identity, sizeof identity)
  mat3_copy(&c_identity[0], D)                       -> mat3_copy(identity, D)

`identity` is the file's constant 3x3 identity (the ROM keeps it at c_identity, 0x8011418C; `static const f32 identity[9]` is added when the
file has none). A site whose operand is a frame slot (NAT_FRAME_SLOT / FRAME_SLOT: the emulated stack) is left alone."""
import re, sys

IDENT = 'static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at 0x8011418C */\n'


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


def unwrap(a):
    m = re.fullmatch(r'nat_map_n64\((.*)\)', a, re.S)
    return m.group(1).strip() if m else None


def is_identity(a):
    return a in ('0x8011418Cu', 'nat_map_n64(&c_identity[0])')


def process(path):
    src = open(path).read()
    rx = re.compile(r'(?<![\w.>])(rom_memcpy|mat3_copy)\(')
    out = []
    pos = 0
    n = 0
    need_ident = False
    while True:
        m = rx.search(src, pos)
        if not m:
            out.append(src[pos:])
            break
        sp = split_args(src, m.end())
        if sp is None:
            out.append(src[pos:m.end()])
            pos = m.end()
            continue
        args, end = sp
        name = m.group(1)
        text = None
        if name == 'rom_memcpy' and len(args) == 3:
            d = unwrap(args[0])
            if d and 'FRAME_SLOT' not in d:
                if is_identity(args[1]) and args[2] == '36':
                    text = 'memcpy(%s, identity, sizeof identity)' % d
                    need_ident = True
                else:
                    s_ = unwrap(args[1])
                    # only float matrices (host and N64 layout of an f32[9] are the same bytes); a struct copy keeps its N64-layout byte count
                    if s_ and 'FRAME_SLOT' not in s_ and 'c_identity' not in s_ and re.search(r'mat\b|mat\[|matrix', d) and args[2] == '36':
                        text = 'memcpy(%s, %s, %s)' % (d, s_, args[2])
        elif name == 'mat3_copy' and len(args) == 2 and args[0] == '&c_identity[0]':
            text = 'mat3_copy(identity, %s)' % args[1]
            need_ident = True
        if text is None:
            out.append(src[pos:end])
            pos = end
            continue
        out.append(src[pos:m.start()])
        out.append(text)
        n += 1
        pos = end
    if not n:
        return 0
    new = ''.join(out)
    if need_ident and not re.search(r'(static|const)[^;\n]*\bidentity\s*\[', new):
        incs = list(re.finditer(r'^#include .*\n', new, re.M))
        at = incs[-1].end() if incs else 0
        # after the prototypes that follow the includes: put it after the first blank line past the includes
        k = new.find('\n\n', at)
        at = k + 2 if k >= 0 else at
        new = new[:at] + IDENT + new[at:]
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
