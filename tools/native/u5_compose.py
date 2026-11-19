"""tools/native/u5_compose.py game-relative/FILE.c VAR:STRUCT[:obj] ...  -- rewrite an old pp_ unit into native form (first draft; hand edits follow)

Each VAR:STRUCT names a u32 parameter that becomes `STRUCT *VAR`; the thunk makes it with nat_obj_at(NAT_SID_STRUCT, addr) when the
third field is `obj` (a heap record), else (STRUCT *)nat_ptr(addr). A bare use of VAR (not VAR->) in the body is an address value
for a callee: nat_map_n64(VAR).
"""
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import u5_xlate as X

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'game') + '/'


def main():
    path = sys.argv[1]
    specs = []
    for a in sys.argv[2:]:
        f = a.split(':')
        specs.append((f[0], f[1], len(f) > 2 and f[2] == 'obj'))
    s = open(ROOT + path).read()
    inc = s.index('#include')
    head = s[:inc]
    thunk_i = s.index('PPRet pp_thunk_')
    info_i = s.index('const PPPortInfo')
    code = s[inc:thunk_i]
    thunk = s[thunk_i:info_i]
    info = s[info_i:]
    structs = {var: X.load_members(st) for var, st, _ in specs}
    # split includes / rest
    lines = code.split('\n')
    incs = [l for l in lines if l.startswith('#include')]
    rest = '\n'.join(l for l in lines if not l.startswith('#include'))
    rest = X.xlate(rest, structs)
    for var, st, obj in specs:
        # parameter declarations
        rest = re.sub(r'\bu32 %s\b(?=[,)])' % var, '%s *%s' % (st, var), rest)
        # bare uses -> address
        rest = re.sub(r'(?<![\w>.])%s\b(?!\s*->)(?!\s*\*)' % var, lambda m: m.group(0), rest)
    # bare uses of the pointer parameters inside call arguments: after the signature lines only
    sig_end = rest.index('{', rest.index('\n{') ) if '\n{' in rest else 0
    pre, body = rest[:rest.index('\n{')], rest[rest.index('\n{'):]
    for var, st, obj in specs:
        body = re.sub(r'(?<![\w>.])%s\b(?!\s*->)(?![\w])' % var, 'nat_map_n64(%s)' % var, body)
    rest = pre + body
    # thunk: arguments
    m = re.search(r'(r\.i = (?:\([^)]*\))?)?(pp_\w+)\(([^;]*)\);', thunk)
    callargs = split = X.split_args(m.group(3))
    # arguments in order of the parameters: map specs by position of the parameter in the prototype
    proto = re.search(r'\b(pp_\w+)\(([^)]*)\);', rest)
    params = [p.strip() for p in proto.group(2).split(',')]
    newargs = []
    for idx, p in enumerate(params):
        nm = p.split()[-1].lstrip('*')
        spec = [x for x in specs if x[0] == nm]
        if spec:
            _, st, obj = spec[0]
            if obj:
                newargs.append('(%s *)nat_obj_at(NAT_SID_%s, a[%d].v.i)' % (st, st, idx))
            else:
                newargs.append('(%s *)nat_ptr(a[%d].v.i)' % (st, idx))
        else:
            newargs.append(callargs[idx])
    newthunk = thunk[:m.start()] + (m.group(1) or '') + m.group(2) + '(' + ', '.join(newargs) + ');' + thunk[m.end():]
    extra = ''
    for need in ('"native/types.h"', '"native/nat.h"'):
        if '#include %s' % need not in incs:
            incs.append('#include %s' % need)
    out = head + '\n'.join(incs) + '\n' + rest.rstrip('\n') + '\n\n' + newthunk + info
    open(ROOT + path, 'w').write(out)


if __name__ == '__main__':
    main()
