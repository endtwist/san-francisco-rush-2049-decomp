#!/usr/bin/env python3
"""tools/native/callgraph.py -- static call edges of the production C sources of game/, on libclang (the setup of
tools/refactor/scan.py).

One row per (caller function, kind, callee):
  rom   a call through the registry, pp_call_*(ADDR, ...): the callee is a ROM address (typed wrappers of runtime/rom_calls.h
        expand to it); an address argument that is not a constant is kind `ind` (callee `?`)
  c     a direct C call of a function defined in game/ (a helper in the same file or a function of another file)
  ind   a call through a function pointer or a computed address
Columns: caller (the C function name), file, rom (the ROM address of the registry entry of that file when it has one),
kind, callee, sites.
  python3 tools/native/callgraph.py [--tree game] [--out tools/native/callgraph_static.tsv] [--jobs N]
"""
import argparse, collections, glob, multiprocessing as mp, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import rtree  # noqa: E402

ci = rtree.load_clang()
K = ci.CursorKind
CALLERS = re.compile(r'^pp_call(_[vifdl])?$')
RUNTIME = re.compile(r'^(pp_(a[ifdl]|call.*|ld_.*|st_.*|f2i_.*|cv_.*|div_.*|rem_.*|fault|p|copy|zero)|gc_.*|mem(cpy|set|move)|str.*|abs|fabs.*|sqrt.*|sin.*|cos.*|atan.*)$')
INFO = re.compile(r'PPPortInfo\s+pp_info_(\w+)\s*=\s*\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]+)u?')


def callee_name(c):
    r = c.referenced
    if r is not None and r.spelling:
        return r.spelling
    return c.spelling


ROMMAC = {}
for _l in open(os.path.join(ROOT, 'game', 'runtime', 'rom_calls.h'), errors='replace'):
    _m = re.match(r'#define (\w+)\([^)]*\)\s+\(*(?:\(\w+\))?pp_call_\w\((0x[0-9A-Fa-f]+)u?', _l)
    if _m:
        ROMMAC[_m.group(1)] = int(_m.group(2), 16)


def const_value(c, call=None):
    """The constant first argument of a registry call. The address inside the body of a wrapper macro (runtime/rom_calls.h)
    has no tokens of its own (libclang gives the whole invocation), so it is read from the wrapper table."""
    # only an argument that IS the literal (through parentheses and casts) is constant: a computed address that contains a literal
    # (pp_ld_u32(0x80117518u + i * 4u), LD(g_cb_frame)) is `?`
    x = c
    while x.kind != K.INTEGER_LITERAL:
        ch = [y for y in x.get_children() if y.kind != K.TYPE_REF]
        if len(ch) != 1 or x.kind not in (K.UNEXPOSED_EXPR, K.PAREN_EXPR, K.CSTYLE_CAST_EXPR):
            return None
        x = ch[0]
    for x in [x]:
        if x.kind == K.INTEGER_LITERAL:
            toks = [t.spelling for t in x.get_tokens()]
            if toks:
                try:
                    return int(toks[0].rstrip('uUlL'), 0)
                except ValueError:
                    if toks[0] in ROMMAC:
                        return ROMMAC[toks[0]]
                    f = x.location.file
                    if f:
                        return local_macro(open(f.name, errors='replace').read().split('\n'), toks[0])
                    return None
    return None


def local_macro(src, name, depth=0):
    """a file-local #define whose body is (or wraps) a wrapper macro of rom_calls.h: the address of the first one in the expansion"""
    if depth > 4:
        return None
    for l in src:
        m = re.match(r'#define\s+%s\b(?:\([^)]*\))?\s+(.*)' % re.escape(name), l)
        if m:
            for t in re.findall(r'\w+', m.group(1)):
                if t in ROMMAC:
                    return ROMMAC[t]
                v = local_macro(src, t, depth + 1) if t != name else None
                if v:
                    return v
    return None


def scan_file(job):
    path, tree, args = job
    idx = ci.Index.create()
    try:
        tu = idx.parse(path, args=args)
    except ci.TranslationUnitLoadError:
        return path, [], 'parse failed'
    rows = collections.Counter()
    for fn in tu.cursor.walk_preorder():
        if fn.kind != K.FUNCTION_DECL or not fn.is_definition():
            continue
        loc = fn.location
        if not loc.file or not os.path.abspath(loc.file.name).startswith(tree + os.sep):
            continue
        fpath = os.path.relpath(os.path.abspath(loc.file.name), tree)
        if fpath.endswith(('pp_rt.h', 'core.h')) or fpath.startswith('runtime/'):
            continue
        for c in fn.walk_preorder():
            if c.kind != K.CALL_EXPR:
                continue
            name = callee_name(c)
            if CALLERS.match(name):
                a = list(c.get_arguments())
                v = const_value(a[0]) if a else None
                rows[(fn.spelling, fpath, 'rom', '0x%08X' % v if v else '?')] += 1
                continue
            r = c.referenced
            if r is not None and r.kind == K.FUNCTION_DECL:
                if RUNTIME.match(name) or name.startswith('__'):
                    continue
                if 'call' in name:
                    # a local wrapper of the registry call (fe_t3_call(0x800D2128u, ...)): the first argument is the ROM address
                    a = list(c.get_arguments())
                    v = const_value(a[0]) if a else None
                    if v is not None and 0x80000400 <= v < 0x80800000:
                        rows[(fn.spelling, fpath, 'rom', '0x%08X' % v)] += 1
                        continue
                dl = r.location.file
                if dl and os.path.abspath(dl.name).startswith(tree + os.sep) and not os.path.abspath(dl.name).startswith(os.path.join(tree, 'runtime')):
                    rows[(fn.spelling, fpath, 'c', name)] += 1
                continue
            if r is None or r.kind in (K.VAR_DECL, K.PARM_DECL, K.FIELD_DECL):
                if name and not name.startswith('pp_'):
                    rows[(fn.spelling, fpath, 'ind', name or '?')] += 1
    return path, [k + (n,) for k, n in rows.items()], ''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default=os.path.join(ROOT, 'game'))
    ap.add_argument('--out', default=os.path.join(HERE, 'callgraph_static.tsv'))
    ap.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 4) - 2))
    o = ap.parse_args()
    tree = os.path.abspath(o.tree)
    files = rtree.prod_files(tree, None)
    sysargs = ['-resource-dir', glob.glob(os.path.join(rtree.LLVM, 'lib', 'clang', '*'))[0]]
    sdk = subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True).stdout.strip()
    if sdk:
        sysargs += ['-isysroot', sdk]
    jobs = []
    for f in files:
        args = ['-std=gnu11', '-I' + os.path.join(tree, 'ported', 'rt'), '-I' + os.path.join(tree, 'runtime'), '-I' + os.path.join(tree, 'core'),
                '-I' + tree, '-I' + os.path.join(tree, 'ported'), '-I' + os.path.dirname(f), '-w', '-ferror-limit=0', '-DBX_ON_PP'] + sysargs
        jobs.append((os.path.abspath(f), tree, args))
    allrows = []
    fails = 0
    with mp.Pool(o.jobs) as pool:
        for path, rows, err in pool.imap_unordered(scan_file, jobs, chunksize=4):
            fails += bool(err)
            allrows.extend(rows)
    allrows.sort()
    with open(o.out, 'w') as out:
        out.write('caller\tfile\tkind\tcallee\tsites\n')
        for r in allrows:
            out.write('\t'.join(str(x) for x in r) + '\n')
    print('callgraph: %d files (%d parse failures), %d edges' % (len(files), fails, len(allrows)))


if __name__ == '__main__':
    main()
