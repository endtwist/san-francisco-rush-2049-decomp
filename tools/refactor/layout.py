#!/usr/bin/env python3
"""tools/refactor/layout.py — where a file of the porting-era layout lives in a given tree (docs/133).

The porting-era layout (ported/, wave2/) is gone; game/ is in the
subsystem layout of phase 1 step 1 (runtime/, tests/, one directory per subsystem). The repo tools that know
the old paths (tools/port, tools/coverage, tools/refactor ...) ask this module instead of joining the old path,
so the same tool works on both:

  import layout
  layout.path(tree, 'ported/rt')             -> <tree>/ported/rt  or  <tree>/runtime
  layout.path(tree, 'wave2/ui/test.sh')      -> <tree>/wave2/ui/test.sh  or  <tree>/tests/oracle_ui/test.sh
  layout.glob(tree, 'ported/gen/*/*.c')      -> the files of that old pattern that exist in the tree (new paths),
                                                in the order of their OLD paths (so lists keep their order)
  layout.old(tree, '<tree>/race/race_init_port.c') -> 'ported/gen/physics/race_init.c' (None if not mapped)
  layout.is_new(tree)                        -> True in the subsystem layout

Shell:  tools/refactor/layout.py path TREE OLD   |   glob TREE PATTERN   |   old TREE NEW   |   is-new TREE
The map is tools/refactor/layout_map.tsv (tree-relative: an old path and the game/ path of the same file; the key for old docs, docs/138).
"""
import fnmatch, glob as _glob, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
MAP = os.path.join(HERE, 'layout_map.tsv')
_rows = None


RENAME_MAP = os.path.join(HERE, 'layout_rename.tsv')


def renames():
    """game/-relative path of a function file before the function rename (docs/140) -> after: the second key. The
    map above says where a porting-era path went at the layout move; this one says what the file was called after
    the names of docs/132 were applied. rows() chains them, so every old path still resolves to a current file."""
    d = {}
    if os.path.exists(RENAME_MAP):
        for l in open(RENAME_MAP):
            p = l.rstrip('\n').split('\t')
            if len(p) >= 2 and not l.startswith(('#', 'old\t')):
                d[p[0]] = p[1]
    return d


def rows():
    global _rows
    if _rows is None:
        _rows = []
        ren = renames()
        for l in open(MAP):
            if l.startswith('#') or l.startswith('old\t'):
                continue
            p = l.rstrip('\n').split('\t')
            new = ren.get(p[1], p[1])
            kept = p[3]
            if p[2] == 'delete' and kept and not kept.startswith('@'):
                kept = ren.get(kept, kept)
            _rows.append(dict(old=p[0], new=new, action=p[2], kept=kept, sub=p[4], why=p[5] if len(p) > 5 else ''))
    return _rows


def is_new(tree):
    """the subsystem layout: no ported/ and a runtime/pp_rt.h"""
    return not os.path.isdir(os.path.join(tree, 'ported')) and os.path.isfile(os.path.join(tree, 'runtime', 'pp_rt.h'))


def _by_old():
    d = getattr(_by_old, 'd', None)
    if d is None:
        d = _by_old.d = {r['old']: r for r in rows() if r['action'] in ('same', 'move', 'delete', 'generated')}
    return d


def _dir_rules():
    return sorted(((r['old'], r['new']) for r in rows() if r['action'] == 'dir'), key=lambda x: -len(x[0]))


def map_rel(old_rel):
    """new tree-relative path of an old tree-relative path (file or directory); None when deleted / unknown"""
    old_rel = old_rel.rstrip('/') if old_rel not in ('', '/') else ''
    r = _by_old().get(old_rel)
    if r:
        return r['new'] or None
    # a directory: every tracked file under it moves with one prefix change -> that prefix
    pre = old_rel + '/'
    news = set()
    for r in rows():
        if r['action'] in ('same', 'move') and r['old'].startswith(pre):
            suffix = r['old'][len(pre):]
            if r['new'].endswith('/' + suffix):
                news.add(r['new'][:-len(suffix) - 1])
            else:
                news.add(None)
    if len(news) == 1 and None not in news:
        return news.pop()
    # untracked data: the directory rules (longest first)
    for o, n in _dir_rules():
        if pre.startswith(o) or (old_rel + '/').startswith(o):
            return n + (old_rel + '/')[len(o):].rstrip('/')
    if not news:
        return old_rel      # not in the map at all (a hand-written subsystem file / dir, unchanged)
    return None


def path(tree, old_rel):
    """absolute path in TREE of a porting-era tree-relative path"""
    if not is_new(tree):
        return os.path.join(tree, old_rel)
    n = map_rel(old_rel)
    return os.path.join(tree, n) if n is not None else None


def glob(tree, old_pattern):
    """the existing files of TREE matching an OLD-layout glob pattern, by old path order"""
    if not is_new(tree):
        return sorted(_glob.glob(os.path.join(tree, old_pattern)))
    out = []
    for r in sorted(rows(), key=lambda r: r['old']):
        if r['action'] in ('same', 'move') and fnmatch.fnmatchcase(r['old'], old_pattern) \
                and r['old'].count('/') == old_pattern.count('/'):
            p = os.path.join(tree, r['new'])
            if os.path.exists(p):
                out.append(p)
    return out


def old(tree, new_path):
    """porting-era tree-relative path of a file of TREE (absolute or tree-relative); None if not mapped"""
    rel = os.path.relpath(os.path.realpath(new_path), os.path.realpath(tree)) if os.path.isabs(new_path) else new_path
    if not is_new(tree):
        return rel
    rev = getattr(old, 'rev', None)
    if rev is None:
        rev = old.rev = {r['new']: r['old'] for r in rows() if r['action'] in ('same', 'move', 'generated') and r['new']}
    return rev.get(rel)


def main(argv):
    if len(argv) < 3:
        sys.exit(__doc__)
    cmd, tree = argv[1], os.path.abspath(argv[2])
    if cmd == 'is-new':
        sys.exit(0 if is_new(tree) else 1)
    if cmd == 'path':
        p = path(tree, argv[3])
        if p is None:
            sys.exit(1)
        print(p)
    elif cmd == 'glob':
        print('\n'.join(glob(tree, argv[3])))
    elif cmd == 'old':
        o = old(tree, argv[3])
        if o is None:
            sys.exit(1)
        print(o)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main(sys.argv)
