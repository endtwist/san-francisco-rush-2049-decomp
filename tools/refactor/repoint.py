#!/usr/bin/env python3
"""tools/refactor/repoint.py — rewrite `gamecore/<old path>` to `game/<new path>` in text files (docs/138).

The one-shot migration used when gamecore/ was removed: every path the repo's tools, scripts, data files and
test case files spelled as `gamecore/ported/...`, `gamecore/wave2/...`, `gamecore/<subsystem>/...` becomes the
path of the same file in game/, through tools/refactor/layout_map.tsv (the old -> new map of docs/133).
Kept because it also answers "where did that old path go?" for any text:  repoint.py --stdin < old.txt.

  tools/refactor/repoint.py [--dry-run] [--list-unmapped] FILE_OR_DIR ...
  tools/refactor/repoint.py --stdin                 filter: stdin -> stdout

What is rewritten: the path form `gamecore/<path>` (also after $ROOT/, ${ROOT}/, ../ ...). A path the map knows
(a tracked file, a directory that moved as a whole, untracked fixture data) is replaced; a glob keeps its
pattern (`gamecore/ported/test/cases_gate*.txt` -> `game/tests/oracle/test/cases_gate*.txt`). What is left
alone and listed with --list-unmapped: paths the map has no single answer for (`gamecore/ported/gen/<sub>/X.c`
is a deleted or per-function path), deleted duplicates, placeholders, and the bare word `gamecore` (the library
name `libgamecore`, `gamecore-build` and prose are never touched).
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import layout

_by_old = None
_dirs = None


def _init():
    global _by_old, _dirs
    if _by_old is not None:
        return
    _by_old = {}
    for r in layout.rows():
        if r['action'] in ('same', 'move', 'delete', 'generated'):
            _by_old[r['old']] = r
    _dirs = {}
    for r in layout.rows():
        if r['action'] not in ('same', 'move'):
            continue
        parts = r['old'].split('/')
        nparts = r['new'].split('/')
        for i in range(1, len(parts)):
            d = '/'.join(parts[:i])
            suffix = '/'.join(parts[i:])
            if r['new'].endswith('/' + suffix) or r['new'] == suffix:
                nd = r['new'][:-len(suffix) - 1] if r['new'] != suffix else ''
            else:
                nd = None
            _dirs.setdefault(d, set()).add(nd)


def map_path(rel):
    """new tree-relative path for an old tree-relative path, or (None, why)"""
    _init()
    rel = rel.rstrip('/')
    if rel == '':
        return 'game-root', None
    r = _by_old.get(rel)
    if r:
        if r['action'] == 'delete':
            return None, 'deleted duplicate (kept: %s)' % r['kept']
        if r['action'] == 'generated' or not r['new']:
            return None, 'generated'
        return r['new'], None
    ds = _dirs.get(rel)
    if ds is not None:
        if len(ds) == 1 and None not in ds:
            return next(iter(ds)), None
        if '/' not in rel and rel not in ('ported', 'wave2') and os.path.isdir(os.path.join(layout.ROOT_GAME, rel)):
            return rel, None      # a subsystem directory: still there (ports joined it)
        return None, 'directory whose files went to several places'
    # untracked data (fixtures): the directory rules
    if '/fixtures' in '/' + rel or rel.startswith('ported/test/'):
        for o, n in sorted(((x['old'], x['new']) for x in layout.rows() if x['action'] == 'dir'), key=lambda x: -len(x[0])):
            if (rel + '/').startswith(o):
                return n + (rel + '/')[len(o):].rstrip('/'), None
        return rel, None
    # a tree-relative path no row names: a hand-written subsystem file nothing moved, or something that never existed
    top = rel.split('/')[0]
    if top not in ('ported', 'wave2'):
        return rel, None
    return None, 'not in the layout map'


# gamecore/<path> where <path> runs over path characters (and glob/placeholder characters)
PAT = re.compile(r'(?<![A-Za-z0-9_.-])gamecore(/[A-Za-z0-9_./*?<>{}\[\]+@~-]*)?')
TRAIL = '.,;:)\'"'


def rewrite_text(text, unmapped=None):
    def sub(m):
        tail = m.group(1)
        if tail is None:
            return m.group(0)               # the bare word
        body = tail[1:]
        # trailing sentence punctuation is not part of the path
        end = ''
        while body and body[-1] in TRAIL:
            end = body[-1] + end
            body = body[:-1]
        if body == '':
            return m.group(0)
        # a glob or placeholder: map the directory part, keep the rest
        cut = re.search(r'[*?<>{}\[\]]', body)
        if cut:
            head = body[:cut.start()]
            d, _, rest = head.rpartition('/')
            full_tail = rest + body[cut.start():]
            if d == '':
                new, why = ('', None)
                if unmapped is not None:
                    unmapped.append((m.group(0), 'glob at the root'))
                return m.group(0)
            new, why = map_path(d)
            if new is None or new == 'game-root':
                if unmapped is not None:
                    unmapped.append((m.group(0), why or 'glob'))
                return m.group(0)
            return 'game/' + new + '/' + full_tail + end
        if body.endswith('/'):
            body = body.rstrip('/')
            end = '/' + end
        new, why = map_path(body)
        if new is None:
            if unmapped is not None:
                unmapped.append((m.group(0), why))
            return m.group(0)
        if new == 'game-root':
            return 'game' + end
        return 'game/' + new + end
    return PAT.sub(sub, text)


def main(argv):
    dry = '--dry-run' in argv
    lst = '--list-unmapped' in argv
    if '--stdin' in argv:
        sys.stdout.write(rewrite_text(sys.stdin.read()))
        return
    paths = [a for a in argv[1:] if not a.startswith('--')]
    files = []
    for p in paths:
        if os.path.isdir(p):
            for d, dns, fns in os.walk(p):
                dns[:] = [x for x in dns if x not in ('.git', '__pycache__')]
                files += [os.path.join(d, f) for f in fns]
        else:
            files.append(p)
    nchanged = 0
    allun = {}
    for f in sorted(files):
        if os.path.islink(f):
            continue
        try:
            raw = open(f, 'rb').read()
            if b'\0' in raw[:4096]:
                continue
            text = raw.decode('utf-8')
        except (UnicodeDecodeError, OSError):
            continue
        if 'gamecore' not in text:
            continue
        un = []
        new = rewrite_text(text, un)
        for u in un:
            allun.setdefault(u, []).append(f)
        if new != text:
            nchanged += 1
            if not dry:
                open(f, 'wb').write(new.encode('utf-8'))
    print('repoint: %d files %s' % (nchanged, 'would change' if dry else 'changed'), file=sys.stderr)
    if lst:
        for (s, why), fs in sorted(allun.items()):
            print('%s\t%s\t%d file(s), e.g. %s' % (s, why, len(fs), fs[0]))


if __name__ == '__main__':
    main(sys.argv)
