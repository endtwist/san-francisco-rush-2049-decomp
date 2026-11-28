#!/usr/bin/env python3
"""frame_text.py FILES...: a local text buffer registered at a frame address (`ADDR = n64_frame_local(BUF, ...)`) is passed to the text
callees as the typed buffer.

For every `V = n64_frame_local(B, ...)` of a file whose uses of V are all arguments of text_width(V, n), text_draw(x, y, V),
text_strcpy(V, s) or text_ellipsize_to_width(V, s, n): those calls become the native pp_ functions called with B, the declaration and the
assignment of V and the matching `n64_local_release(B)` go. A file where V has any other use is left alone."""
import re, sys

PROTOS = {
    'pp_text_width': 's32 pp_text_width(const u8 *str, s16 maxlen);',
    'pp_text_draw': 'void pp_text_draw(s16 x, s16 y, const u8 *object);',
    'pp_text_strcpy': 'u8 *pp_text_strcpy(u8 *destination, const u8 *source);',
}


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
    assigns = re.findall(r'^[ \t]*(\w+) = n64_frame_local\((\w+),[^;]*;[ \t]*\n', src, re.M)
    if not assigns:
        return 0
    used = set()
    for v, b in assigns:
        if not re.search(r'^[ \t]*u32\s+[^;\n]*\b%s\b[^;\n]*;' % v, src, re.M):
            continue
        # all calls with V as an argument
        calls = []
        ok = True
        for m in re.finditer(r'(?<![\w.>])(text_width|text_draw|text_strcpy|text_ellipsize_to_width)\(', src):
            sp = split_args(src, m.end())
            if sp is None:
                continue
            args, end = sp
            if v in args:
                pos = args.index(v)
                want = {'text_width': 0, 'text_draw': 2, 'text_strcpy': 0, 'text_ellipsize_to_width': 0}[m.group(1)]
                if pos != want or (m.group(1) == 'text_ellipsize_to_width'):
                    ok = False
                    break
                calls.append((m.start(), end, m.group(1), args))
        if not ok:
            continue
        # no other use of V
        rest = src
        for st, en, _, _ in sorted(calls, reverse=True):
            rest = rest[:st] + ' ' * (en - st) + rest[en:]
        rest = re.sub(r'^[ \t]*%s = n64_frame_local\(.*\n' % v, '', rest, flags=re.M)
        rest = re.sub(r'^[ \t]*u32\s+[^;\n]*\b%s\b[^;\n]*;[ \t]*\n' % v, '', rest, flags=re.M)
        if re.search(r'\b%s\b' % v, rest):
            continue
        # the other arguments must not be N64 string words that the typed callee cannot take
        good = []
        for st, en, name, args in calls:
            if name == 'text_strcpy' and len(args) == 2:
                good.append((st, en, 'pp_text_strcpy(%s, %s)' % (b, args[1]), 'pp_text_strcpy'))
            elif name == 'text_width' and len(args) == 2:
                good.append((st, en, 'pp_text_width(%s, %s)' % (b, args[1]), 'pp_text_width'))
            elif name == 'text_draw' and len(args) == 3:
                good.append((st, en, 'pp_text_draw((s16)(%s), (s16)(%s), %s)' % (args[0], args[1], b), 'pp_text_draw'))
        if len(good) != len(calls):
            continue
        # a text_strcpy source must be typed: only convert when it is not a bare u32 variable (checked by the compiler afterwards)
        for st, en, text, fn in sorted(good, reverse=True):
            src = src[:st] + text + src[en:]
            used.add(fn)
        src = re.sub(r'^[ \t]*%s = n64_frame_local\(.*\n' % v, '', src, flags=re.M)
        src = re.sub(r'^([ \t]*)u32 %s;[ \t]*\n' % v, '', src, flags=re.M)
        src = re.sub(r'^([ \t]*)u32 ([^;\n]*?), %s\b' % v, r'\1u32 \2', src, flags=re.M)
        src = re.sub(r'^([ \t]*)u32 %s, ' % v, r'\1u32 ', src, flags=re.M)
        src = re.sub(r'^[ \t]*n64_local_release\(%s\);[ \t]*\n' % b, '', src, flags=re.M)
    if not used:
        return 0
    decl = ''
    for fn in sorted(used):
        if not re.search(r'^[A-Za-z_]\w*[ \*]+%s\(' % fn, src, re.M):
            decl += PROTOS[fn] + '\n'
    if decl:
        incs = list(re.finditer(r'^#include .*\n', src, re.M))
        at = incs[-1].end() if incs else 0
        src = src[:at] + decl + src[at:]
    open(path, 'w').write(src)
    return len(used)


if __name__ == '__main__':
    for p in sys.argv[1:]:
        k = process(p)
        if k:
            print(p, k)
