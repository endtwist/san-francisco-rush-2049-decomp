#!/usr/bin/env python3
"""typed_mbox.py FILES...: registry calls MBOX_FindTexture_Err(name, out, lo, hi, err) become pp_MBOX_FindTexture_Err (hud/MBOX_FindTexture_Err.c) with a
typed name and a temporary for the id halfword (no caller reads it); the result stays the N64 address of the entry (nat_map_n64), the form
pp_scene_node_tex_set takes."""
import re, sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from typed_libc import split_args
PROTO = 'void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);\n'
def process(path):
    src = open(path).read()
    rx = re.compile(r'(?<![\w.>])MBOX_FindTexture_Err\(')
    out = []; pos = 0; n = 0
    und = bool(re.search(r'^\s*#\s*undef\s+MBOX_FindTexture_Err\b', src, re.M))
    while True:
        m = rx.search(src, pos)
        if not m or und:
            out.append(src[pos:]); break
        sp = split_args(src, m.end())
        if sp is None:
            out.append(src[pos:m.end()]); pos = m.end(); continue
        args, end = sp
        if len(args) != 5:
            out.append(src[pos:end]); pos = end; continue
        a = args[0]
        mm = re.fullmatch(r'nat_map_n64\((.*)\)', a, re.S)
        if mm: name = '(const char *)(%s)' % mm.group(1).strip()
        elif re.fullmatch(r'0x[0-9A-Fa-f]+u|[A-Z_0-9]+', a): name = '(const char *)nat_map_host(%s)' % a
        elif re.fullmatch(r'arr_\w+\[\w+\]', a): name = '(const char *)nat_map_host(%s)' % a
        else:
            out.append(src[pos:end]); pos = end; continue
        out.append(src[pos:m.start()])
        out.append('nat_map_n64(pp_MBOX_FindTexture_Err(%s, &(s16){0}, %s, %s, %s))' % (name, args[2], args[3], args[4]))
        n += 1; pos = end
    if not n: return 0
    new = ''.join(out)
    if not re.search(r'^[\w\* ]*pp_MBOX_FindTexture_Err\([^)]*\)\s*;', new, re.M):
        incs = list(re.finditer(r'^#include .*\n', new, re.M)); at = incs[-1].end() if incs else 0
        new = new[:at] + PROTO + new[at:]
    open(path, 'w').write(new); return n
tot = 0
for p in sys.argv[1:]:
    k = process(p)
    if k: print(p, k)
    tot += k
print('total', tot)
