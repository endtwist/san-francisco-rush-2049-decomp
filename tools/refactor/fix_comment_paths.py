#!/usr/bin/env python3
"""tools/refactor/fix_comment_paths.py -- old-layout paths in C comments -> the game/ path (docs/121 phase 1).

Comments in game/**/*.[ch] still name the porting-era tree (`gamecore/ported/overrides/f.c`,
`gamecore/wave2/ui/test.sh`, ...). This rewrites those paths to where the file is now, in COMMENTS ONLY: a C
scanner finds the spans of `/* */` and `//` comments (string and character literals and preprocessor lines are
skipped, so code and string literals are never touched) and the path rewriter works on those spans alone. Line
numbers cannot move (the replacement has no newline), so object code is unchanged (G-obj proves it).

  fix_comment_paths.py [--tree DIR] [--dry-run] [--report FILE] [FILE ...]

Resolution of `gamecore/<path>` (the first that applies):
  1. tools/refactor/repoint.py (layout_map.tsv): a tracked file, a directory that moved whole, a glob.
  2. a per-function path (`ported/gen/<g>/f.c`, `ported/overrides/f.c`, `wave2/<b>/gen/f.c`,
     `wave2/<b>/overrides/f.c`, `wave2/<b>/unvalidated/f.c`): the file of that name in the tree (unique basename).
  3. a directory of the porting era that has no single successor (`gamecore/ported`, `.../shims`, `.../rt`):
     the directory the files live in now, from the table DIR_TO below.
  4. otherwise the path has no successor (a file that no longer exists): the closest current path is used when the
     name exists elsewhere in the tree (same basename), else the directory part is mapped and the file name kept;
     what cannot be placed is listed in the report and left as it was.
"""
import argparse, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import layout, repoint  # noqa: E402

REPO = os.path.abspath(os.path.join(HERE, '..', '..'))

# directories of the porting era with no single successor -> where that kind of file lives in game/
DIR_TO = {
    'ported': 'runtime',
    'ported/shims': 'runtime/shims',
    'ported/rt': 'runtime',
    'ported/test': 'tests/oracle/test',
}


def scan_comments(src):
    """[(start, end)] of every comment of C source `src`; strings, chars and #include lines skipped"""
    out = []
    i, n = 0, len(src)
    bol = True
    while i < n:
        c = src[i]
        if c == '\n':
            bol = True
            i += 1
            continue
        if c in ' \t\r':
            i += 1
            continue
        if bol and c == '#':
            j = i
            while j < n and src[j] != '\n':
                if src.startswith('/*', j):
                    k = src.find('*/', j + 2)
                    k = n if k < 0 else k + 2
                    out.append((j, k))
                    j = k
                    continue
                if src.startswith('//', j):
                    k = src.find('\n', j)
                    k = n if k < 0 else k
                    out.append((j, k))
                    j = k
                    continue
                if src[j] == '"':
                    j += 1
                    while j < n and src[j] != '"' and src[j] != '\n':
                        j += 2 if src[j] == '\\' else 1
                if src[j:j + 1] == '\\' and src[j + 1:j + 2] == '\n':
                    j += 2
                    continue
                j += 1
            i = j
            bol = False
            continue
        bol = False
        if src.startswith('/*', i):
            k = src.find('*/', i + 2)
            k = n if k < 0 else k + 2
            out.append((i, k))
            i = k
        elif src.startswith('//', i):
            k = src.find('\n', i)
            k = n if k < 0 else k
            out.append((i, k))
            i = k
        elif c == '"' or c == "'":
            q = c
            i += 1
            while i < n and src[i] != q and src[i] != '\n':
                i += 2 if src[i] == '\\' else 1
            i += 1
        else:
            i += 1
    return out


class Resolver:
    def __init__(self, tree):
        self.tree = tree
        self.base = {}
        for r, ds, fs in os.walk(tree):
            ds[:] = [d for d in ds if d not in ('.git', 'fixtures', '__pycache__')]
            for f in fs:
                self.base.setdefault(f, []).append(os.path.relpath(os.path.join(r, f), tree))
        self.unresolved = {}
        self.stats = {'repoint': 0, 'basename': 0, 'dirmap': 0, 'closest': 0, 'kept': 0}

    def exists(self, rel):
        return os.path.exists(os.path.join(self.tree, rel))

    def pick(self, name):
        c = self.base.get(name, [])
        c = [x for x in c if not x.startswith('tests/')] or c
        return c[0] if len(c) == 1 else None

    def resolve(self, body, curdir=''):
        """body: path after `gamecore/`, no trailing punctuation. -> new path under game/ (without 'game/'), or None"""
        glob = re.search(r'[*?<>{}\[\]]', body)
        new, why = repoint.map_path(body.rstrip('/')) if not glob else (None, 'glob')
        if new and new != 'game-root' and (self.exists(new) or '.' not in os.path.basename(new)):
            self.stats['repoint'] += 1
            return new
        if new == 'game-root':
            return ''
        m = re.match(r'(?:ported/(?:gen/[^/]+|overrides|hand|shims)|wave2/[^/]+/(?:gen|overrides|unvalidated))/([^/]+\.[ch])$', body)
        if m:
            p = self.pick(m.group(1))
            if p:
                self.stats['basename'] += 1
                return p
        d = body.rstrip('/')
        trail = body[len(d):]
        # the porting-era directories that held per-function ports and adapters: those files now sit in their
        # subsystem directory, so the comment's own directory is the closest current place
        if re.match(r'(?:ported/(?:gen(?:/[^/]+)?|overrides|hand)|wave2/[^/]+/(?:gen|overrides|unvalidated))$', d):
            self.stats['dirmap'] += 1
            return curdir + trail
        m = re.match(r'ported/hand/(<key>_adapters\.c)$', body)
        if m:
            self.stats['dirmap'] += 1
            return '<subsystem>/' + m.group(1)
        m = re.match(r'wave2/(<batch>|[a-z]+)$', d)
        if m:
            self.stats['dirmap'] += 1
            return 'tests/oracle_' + m.group(1) + trail
        if d in DIR_TO and DIR_TO[d]:
            self.stats['dirmap'] += 1
            return DIR_TO[d] + body[len(d):]
        if glob:
            head = body[:glob.start()]
            dpart, _, rest = head.rpartition('/')
            if dpart:
                nd, _ = repoint.map_path(dpart)
                if nd and nd != 'game-root':
                    self.stats['dirmap'] += 1
                    return nd + '/' + rest + body[glob.start():]
        bn = os.path.basename(d)
        if '.' in bn:
            p = self.pick(bn)
            if p:
                self.stats['closest'] += 1
                return p
            nd, _ = repoint.map_path(os.path.dirname(d)) if os.path.dirname(d) else (None, None)
            if nd and nd != 'game-root' and os.path.isdir(os.path.join(self.tree, nd)):
                self.stats['closest'] += 1
                return nd + '/' + bn
        self.unresolved[body] = self.unresolved.get(body, 0) + 1
        return None


PAT = repoint.PAT
TRAIL = repoint.TRAIL


def fix_text(text, res, curdir=''):
    def sub(m):
        tail = m.group(1)
        if tail is None:
            return m.group(0)
        body = tail[1:]
        end = ''
        while body and body[-1] in TRAIL:
            end = body[-1] + end
            body = body[:-1]
        if body == '':
            return m.group(0)
        new = res.resolve(body, curdir)
        if new is None:
            res.stats['kept'] += 1
            return m.group(0)
        return 'game' + ('/' + new if new else '') + end
    return PAT.sub(sub, text)


def process(path, res, write):
    raw = open(path, 'rb').read()
    try:
        src = raw.decode('utf-8')
        enc = 'utf-8'
    except UnicodeDecodeError:
        src = raw.decode('latin-1')
        enc = 'latin-1'
    if 'gamecore/' not in src:
        return 0, 0
    spans = scan_comments(src)
    parts, last, npaths = [], 0, 0
    for a, b in spans:
        seg = src[a:b]
        if 'gamecore/' not in seg:
            continue
        new = fix_text(seg, res, os.path.dirname(os.path.relpath(path, res.tree)))
        if new != seg:
            parts.append(src[last:a])
            parts.append(new)
            last = b
            npaths += 1
    if not parts:
        return 0, 0
    parts.append(src[last:])
    out = ''.join(parts)
    assert out.count('\n') == src.count('\n')
    lines = sum(1 for x, y in zip(src.split('\n'), out.split('\n')) if x != y)
    if write:
        open(path, 'wb').write(out.encode(enc))
    return lines, npaths


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default=os.path.join(REPO, 'game'))
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--report')
    ap.add_argument('files', nargs='*')
    a = ap.parse_args()
    tree = os.path.abspath(a.tree)
    layout.ROOT_GAME = tree
    res = Resolver(tree)
    files = a.files or sorted(os.path.join(r, f) for r, ds, fs in os.walk(tree)
                              for f in fs if f.endswith(('.c', '.h')))
    nfiles = nlines = nspans = 0
    for f in files:
        if os.path.islink(f):
            continue
        l, s = process(f, res, not a.dry_run)
        if l:
            nfiles += 1
            nlines += l
            nspans += s
    print('fix_comment_paths: %d files, %d lines, %d comments changed; %s' % (
        nfiles, nlines, nspans, ', '.join('%s %d' % kv for kv in sorted(res.stats.items()))))
    if res.unresolved:
        print('unresolved (left as written):')
        for k, v in sorted(res.unresolved.items()):
            print('  gamecore/%s  x%d' % (k, v))
    if a.report:
        with open(a.report, 'w') as f:
            for k, v in sorted(res.unresolved.items()):
                f.write('gamecore/%s\t%d\n' % (k, v))


if __name__ == '__main__':
    main()
