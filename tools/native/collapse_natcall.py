#!/usr/bin/env python3
"""collapse_natcall.py FILES...: N64_CALL(replay, direct, results...) is `direct` at the switch (N64_HARNESS() is 0): rewrite every use."""
import re, sys, os


def split_args(s, i):
    depth = 0
    args = []
    cur = i
    j = i
    instr = None
    while j < len(s):
        c = s[j]
        if instr:
            if c == '\\':
                j += 1
            elif c == instr:
                instr = None
        elif c in '"\'':
            instr = c
        elif c in '([{':
            depth += 1
        elif c in ')]}':
            if depth == 0:
                args.append(s[cur:j])
                return args, j + 1
            depth -= 1
        elif c == ',' and depth == 0:
            args.append(s[cur:j])
            cur = j + 1
        j += 1
    return None


def process(path):
    s = open(path, errors='surrogateescape').read()
    if 'N64_CALL(' not in s:
        return 0
    out = []
    pos = 0
    n = 0
    while True:
        m = re.search(r'(?<![\w#])N64_CALL\(', s[pos:])
        if not m:
            out.append(s[pos:])
            break
        a = pos + m.start()
        # not in a #define line
        ls = s.rfind('\n', 0, a) + 1
        if s[ls:a].lstrip().startswith('#define'):
            out.append(s[pos:a + 9]); pos = a + 9; continue
        sp = split_args(s, a + 9)
        if sp is None or len(sp[0]) < 2:
            out.append(s[pos:a + 9]); pos = a + 9; continue
        args, end = sp
        direct = args[1].strip()
        out.append(s[pos:a])
        out.append(direct)
        pos = end
        n += 1
    open(path, 'w', errors='surrogateescape').write(''.join(out))
    return n


tot = 0
for p in sys.argv[1:]:
    n = process(p)
    if n:
        print(p, n)
    tot += n
print('total', tot)
