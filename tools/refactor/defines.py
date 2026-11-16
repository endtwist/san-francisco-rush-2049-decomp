#!/usr/bin/env python3
"""tools/refactor/defines.py -- the address and offset constants our hand-written code already names
(docs/130 sec. 3, name source b).

Walks every .c/.h of the tree with libclang's detailed preprocessing record and keeps each object-like
macro whose body is a single integer literal (optionally parenthesized / cast to u32), with the comment
on its line:
    file  line  name  value  comment
Output TSV on stdout or --out. Values in RDRAM (0x80000000..0x807FFFFF) are addresses; small values
are offsets/strides/counts (used by the state map only when an access proves the arithmetic).
"""
import argparse, glob, multiprocessing as mp, os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rtree

ci = rtree.load_clang()
K = ci.CursorKind
COMMENT = re.compile(r'/\*\s*(.*?)\s*\*/|//\s*(.*)$')


def lit(tok):
    s = tok.rstrip('uUlL')
    try:
        return int(s, 0)
    except ValueError:
        return None


def one(job):
    path, tree, args = job
    idx = ci.Index.create()
    try:
        tu = idx.parse(path, args=args, options=ci.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD |
                       ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES)
    except ci.TranslationUnitLoadError:
        return []
    out = []
    lines = {}
    for c in tu.cursor.get_children():
        if c.kind != K.MACRO_DEFINITION or not c.location.file:
            continue
        f = os.path.abspath(c.location.file.name)
        if not f.startswith(tree + os.sep):
            continue
        toks = [t.spelling for t in c.get_tokens()][1:]
        # NAME 0x...u | NAME (0x...u) | NAME ((u32)0x...u)
        body = [t for t in toks if t not in ('(', ')', 'u32', 's32', 'u16', 's16', 'u8', 's8')]
        if len(body) != 1:
            continue
        v = lit(body[0])
        if v is None:
            continue
        if f not in lines:
            lines[f] = open(f, errors='replace').read().split('\n')
        ln = c.location.line
        text = lines[f][ln - 1] if ln - 1 < len(lines[f]) else ''
        m = COMMENT.search(text)
        cm = (m.group(1) or m.group(2) or '').strip() if m else ''
        out.append((os.path.relpath(f, tree), ln, c.spelling, v, cm.replace('\t', ' ')))
    return out


def collect(tree, jobs=8):
    files = sorted(set(glob.glob(os.path.join(tree, '**', '*.c'), recursive=True) +
                       glob.glob(os.path.join(tree, '**', '*.h'), recursive=True)))
    sysargs = ['-resource-dir', glob.glob(os.path.join(rtree.LLVM, 'lib', 'clang', '*'))[0]]
    sdk = subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True).stdout.strip()
    if sdk:
        sysargs += ['-isysroot', sdk]
    js = []
    for f in files:
        args = ['-x', 'c', '-std=gnu11', '-I' + os.path.join(tree, 'ported', 'rt'), '-I' + os.path.join(tree, 'runtime'),
                '-I' + os.path.join(tree, 'core'),
                '-I' + tree, '-I' + os.path.dirname(f), '-w'] + sysargs
        js.append((os.path.abspath(f), tree, args))
    seen, rows = set(), []
    with mp.Pool(jobs) as pool:
        for r in pool.imap_unordered(one, js, chunksize=8):
            for x in r:
                if (x[0], x[1]) not in seen:
                    seen.add((x[0], x[1]))
                    rows.append(x)
    rows.sort()
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default=os.path.join(rtree.REPO, 'gamecore'))
    ap.add_argument('--out')
    ap.add_argument('--jobs', type=int, default=8)
    o = ap.parse_args()
    rows = collect(os.path.abspath(o.tree), o.jobs)
    out = open(o.out, 'w') if o.out else sys.stdout
    out.write('file\tline\tname\tvalue\tcomment\n')
    for r in rows:
        out.write('%s\t%d\t%s\t0x%X\t%s\n' % r)
    if o.out:
        print('defines: %d integer macros' % len(rows))


if __name__ == '__main__':
    main()
