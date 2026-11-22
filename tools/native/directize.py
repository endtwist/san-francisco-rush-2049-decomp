#!/usr/bin/env python3
"""directize.py FILES...: rewrite calls through the registry call macros of rom_calls.h (pp_call_*) into direct calls of the native
function of the same ROM address, where the unit exists with a typed prototype. Sites that do not compile cleanly are reverted.
  directize.py --list     print the macro -> native function table only"""
import re, os, sys, subprocess, collections
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
os.chdir(ROOT)

# ROM address -> native function (pp_X) and its prototype
info_rx = re.compile(r'const PPPortInfo pp_info_(\w+)\s*=\s*\{\s*"([^"]*)"\s*,\s*0x([0-9A-Fa-f]+)u')
native = {}      # addr -> (cname, retType, params list, file)
for dp, dn, fn in os.walk('game'):
    if '/test' in dp or dp.startswith('game/tests') or 'frontend/test' in dp:
        continue
    for f in fn:
        if not f.endswith('.c'):
            continue
        p = os.path.join(dp, f)
        s = open(p, errors='replace').read()
        for m in info_rx.finditer(s):
            cname, label, addr = m.group(1), m.group(2), int(m.group(3), 16)
            pm = re.search(r'^((?:const\s+)?[A-Za-z_][\w \*]*?)\s*(\*?)\s*(pp_)?%s\(([^)]*)\)\s*;' % re.escape(cname), s, re.M)
            if not pm:
                pm = re.search(r'^((?:const\s+)?[A-Za-z_][\w \*]*?)\s*(\*?)\s*(pp_)?%s\(([^)]*)\)\s*$' % re.escape(cname), s, re.M)
            tm = re.search(r'PPRet pp_thunk_%s\(const PPArg \*a\)\s*\{(.*?)\n\}' % re.escape(cname), s, re.S)
            body = tm.group(1) if tm else None
            banned = re.compile(r'\b(nb_\w+|lk_\w+|nat_cell\w*|nat_local\w*|nt_\w+|nat_view\w*|nat_obj_at|nat_mem\w*|pp_ld_\w+|pp_st_\w+|gc_\w+|rom_\w+|memcpy|for|while|if|nat_str\w*|nat_buf\w*|NatBuf|nat_attach\w*)\b')
            if body is None or banned.search(body) or len([l for l in body.split('\n') if l.strip()]) > 12:
                continue
            if pm:
                ret = (pm.group(1) + (' *' if pm.group(2) else '')).strip()
                params = [x.strip() for x in pm.group(4).split(',')] if pm.group(4).strip() not in ('', 'void') else []
                native.setdefault(addr, ((pm.group(3) or '') + cname, ret, params, p))

macros = {}      # name -> (addr, nargs)
mrx = re.compile(r'^#define (\w+)\(([^)]*)\)\s+.*pp_call_\w\(0x([0-9A-F]+)u,\s*"([^"]*)"')
for l in open('game/runtime/rom_calls.h'):
    m = mrx.match(l)
    if m:
        args = [a.strip() for a in m.group(2).split(',') if a.strip()]
        macros[m.group(1)] = (int(m.group(3), 16), len(args), m.group(4))
table = {}
for name, (addr, n, sig) in macros.items():
    if addr in native:
        fn, ret, params, f = native[addr]
        if len(params) == n:
            table[name] = (fn, ret, params, f)
if '--list' in sys.argv:
    for k, v in sorted(table.items()):
        print(k, '->', v[0], v[1], v[2], v[3])
    print(len(table), 'of', len(macros), 'macros have a native function with the same arity')
    sys.exit(0)

name_rx = re.compile(r'(?<![\w.>])(' + '|'.join(sorted(map(re.escape, table), key=len, reverse=True)) + r')\(')


def split_args(s, i):
    """s[i] is just after '('; returns (args, end index after ')') or None"""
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
                if s[cur:j].strip() or args:
                    args.append(s[cur:j].strip())
                return args, j + 1
            depth -= 1
        elif c == ',' and depth == 0:
            args.append(s[cur:j].strip())
            cur = j + 1
        j += 1
    return None


ALIAS = {}


def build_alias(src):
    ALIAS.clear()
    decls = collections.defaultdict(list)
    for m in re.finditer(r'\b(?:u32|s32|const u32)\s+(\w+)\s*=\s*nat_map_n64\((\w+(?:->\w+|\.\w+|\[\w+\])*)\);', src):
        decls[m.group(1)].append(m.group(2))
    for v, l in decls.items():
        if len(l) == 1 and len(re.findall(r'\b(?:u32|s32|u8|s8|u16|s16|void|char|int)\s*\*?\s*%s\b' % re.escape(v), src)) == 1 and not re.search(r'\b%s\s*[-+*/|&]?=[^=]' % re.escape(v), src.replace('%s = nat_map_n64' % v, '')):
            ALIAS[v] = l[0]


def convert_arg(a, ptype):
    isptr = '*' in ptype
    if isptr and a in ALIAS:
        return ALIAS[a]
    m = re.fullmatch(r'(?:nat_map_n64|MX_ADDR)\((.*)\)', a, re.S)
    if isptr:
        if a in ('0', 'NULL', '0u'):
            return 'NULL'
        if m:
            inner = m.group(1).strip()
            return inner
        return None
    return a


def rewrite(src):
    build_alias(src)
    out = []
    pos = 0
    n = 0
    while True:
        m = name_rx.search(src, pos)
        if not m:
            out.append(src[pos:])
            break
        name = m.group(1)
        sp = split_args(src, m.end())
        if sp is None:
            out.append(src[pos:m.end()])
            pos = m.end()
            continue
        args, end = sp
        fn, ret, params, f = table[name]
        # the line holding the call must not be a harness arm
        ls = src.rfind('\n', 0, m.start()) + 1
        le = src.find('\n', end)
        line = src[ls:le if le >= 0 else len(src)]
        if 'NAT_CALL' in src[max(0, ls - 200):m.start()] and 'NAT_CALL' in line:
            out.append(src[pos:end]); pos = end; continue
        new = []
        ok = len(args) == len(params)
        if ok:
            for a, p in zip(args, params):
                ptype = re.sub(r'\b\w+$', '', p).strip() if re.search(r'\w$', p) and ' ' in p.replace('*', '* ') else p
                c = convert_arg(a, p)
                if c is None:
                    ok = False
                    break
                new.append(c)
        if not ok:
            out.append(src[pos:end]); pos = end; continue
        out.append(src[pos:m.start()])
        out.append('%s(%s)' % (fn, ', '.join(new)))
        n += 1
        pos = end
    return ''.join(out), n


CF = ['-fsyntax-only', '-ferror-limit=0', '-std=gnu11', '-w', '-Werror=int-conversion', '-Werror=incompatible-pointer-types',
      '-Werror=implicit-function-declaration', '-Igame/runtime', '-Igame/core', '-Igame', '-Igame/boot']


def errors(path):
    r = subprocess.run(['cc'] + CF + [path], capture_output=True, text=True)
    return {int(m.group(1)) for m in re.finditer(r'^%s:(\d+):\d+: error' % re.escape(path), r.stderr, re.M)}, r.stderr


def process(path):
    orig = open(path, errors='surrogateescape').read()
    new, n = rewrite(orig)
    if n == 0:
        return 0, 0
    base_err, _ = errors(path)
    # declarations of the direct callees the file does not declare
    decls = []
    for name in sorted({m.group(1) for m in re.finditer(r'\b(pp_\w+)\(', new)}):
        pass
    used = {t[0]: t for t in table.values() if re.search(r'\b%s\(' % t[0], new)}
    miss = []
    for fn, (fn2, ret, params, f) in used.items():
        if fn in macros and not re.search(r'^\s*#\s*undef\s+%s\b' % fn, new, re.M) and f != path:
            miss.append('#undef %s' % fn)      # the native function has the name of the registry macro
        if not re.search(r'^[A-Za-z_]\w*[ \*]+%s\([^)]*\)\s*;' % fn, new, re.M) and f != path:
            miss.append('%s %s(%s);' % (ret, fn, ', '.join(params) if params else 'void'))
    if miss:
        # after the last #include
        incs = list(re.finditer(r'^#include .*$', new, re.M))
        at = incs[-1].end() if incs else 0
        new = new[:at] + '\n' + '\n'.join(miss) + new[at:]
    open(path, 'w', errors='surrogateescape').write(new)
    err, text = errors(path)
    bad = err - base_err
    reverted = 0
    # revert the call sites on error lines: line-wise map between original and new is lost (declarations added), so retry per macro occurrence
    if bad:
        # fall back: apply the rewrite one site at a time, keep the sites that compile
        open(path, 'w', errors='surrogateescape').write(orig)
        cur = orig
        build_alias(cur)
        applied = 0
        pos = 0
        while True:
            m = name_rx.search(cur, pos)
            if not m:
                break
            one = cur[:m.end()]
            sp = split_args(cur, m.end())
            if sp is None:
                pos = m.end(); continue
            args, end = sp
            fn, ret, params, f = table[m.group(1)]
            ls = cur.rfind('\n', 0, m.start()) + 1
            line = cur[ls:cur.find('\n', end) if cur.find('\n', end) >= 0 else len(cur)]
            if 'NAT_CALL' in line or len(args) != len(params):
                pos = end; continue
            conv = [convert_arg(a, p) for a, p in zip(args, params)]
            if any(c is None for c in conv):
                pos = end; continue
            trial = cur[:m.start()] + '%s(%s)' % (fn, ', '.join(conv)) + cur[end:]
            # a declaration of the callee when missing
            if f != path and (not re.search(r'^[A-Za-z_]\w*[ \*]+%s\([^)]*\)\s*;' % fn, trial, re.M) or (fn in macros and not re.search(r'^\s*#\s*undef\s+%s\b' % fn, trial, re.M))):
                incs = list(re.finditer(r'^#include .*$', trial, re.M))
                at = incs[-1].end() if incs else 0
                add = ''
                if fn in macros and not re.search(r'^\s*#\s*undef\s+%s\b' % fn, trial, re.M):
                    add += '\n#undef %s' % fn
                if not re.search(r'^[A-Za-z_]\w*[ \*]+%s\([^)]*\)\s*;' % fn, trial, re.M):
                    add += '\n%s %s(%s);' % (ret, fn, ', '.join(params) if params else 'void')
                trial = trial[:at] + add + trial[at:]
            open(path, 'w', errors='surrogateescape').write(trial)
            e2, _ = errors(path)
            if e2 - base_err:
                reverted += 1
                pos = end
                open(path, 'w', errors='surrogateescape').write(cur)
            else:
                cur = trial
                applied += 1
                pos = m.start() + len(fn)
        open(path, 'w', errors='surrogateescape').write(cur)
        return applied, reverted
    return n, 0


if __name__ == '__main__':
    tot = [0, 0]
    for p in [a for a in sys.argv[1:] if not a.startswith('--')]:
        a, r = process(p)
        tot[0] += a; tot[1] += r
        if a or r:
            print('%s: %d direct, %d kept as registry calls' % (p, a, r))
    print('total', tot)
