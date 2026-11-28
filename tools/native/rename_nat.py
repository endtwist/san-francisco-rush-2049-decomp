#!/usr/bin/env python3
"""tools/native/rename_nat.py -- apply the nat_ layer rename map (tools/native/rename_nat.tsv) to the tree.

The map is tab separated: old, new, kind, scope, note. Kinds:
  symbol    an identifier (function, variable, type, macro, enum constant, member-name prefix of a ## paste or a regex prefix)
  module    a file stem: the token in an #include, a build list, a path or prose ("nat_heap.c" -> "heap.c"); a stem that is also a symbol
            with another new name is the module only right before .h / .c / .o / .d / .inc / .a
  stem      a file stem that is also a plain word (nat.h): renamed only right before .h / .c / .o / .d / .inc / .a
  guard     the include guard of a renamed header
  compound  a generated name that carries a renamed symbol after a fixed prefix (dc_info_<sym>, orc_stub_<sym>, _<sym>)
  file      a tracked file: old path -> new path (git mv)
scope is `*` or a path prefix: a scoped row applies only to the files under it and wins over a `*` row of the same old name.

Every tracked text file is rewritten token by token (whole identifiers, `[A-Za-z0-9_]+`; a token right after a backslash, as in a regex
`\\bnat_peek`, is looked up without its first letter), except the map, this tool and *.log files (recorded run output). One pass: a name
is replaced once, so chained renames cannot apply twice.

  rename_nat.py apply     rewrite the files, then git mv the file rows
  rename_nat.py check     list the old names that are still in the tree (exit 1 when any is)
"""
import os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
MAP = os.path.join(HERE, 'rename_nat.tsv')
SKIP = {'tools/native/rename_nat.tsv', 'tools/native/rename_nat.py'}
TOKEN = re.compile(r'[A-Za-z0-9_]+')


STEM_EXT = re.compile(r'\\?\.(?:h|c|o|d|inc|a)\b')
MODULES = {}       # stem -> new stem, for the stems that are also a symbol with another new name (the token before .h / .c / .o)


def load():
    glob, scoped, files = {}, [], []
    for line in open(MAP, encoding='utf-8'):
        if not line.strip() or line.startswith('#'):
            continue
        old, new, kind, scope, _note = (line.rstrip('\n').split('\t') + [''] * 5)[:5]
        if old == 'old':
            continue
        if kind == 'file':
            files.append((old, new))
        elif kind == 'stem' or kind == 'module' and old in glob and glob[old] != new:
            MODULES[old] = new
        elif scope in ('', '*'):
            if old in glob and glob[old] != new:
                sys.exit('rename_nat: %s has two names' % old)
            glob[old] = new
        else:
            scoped.append((scope, old, new))
    return glob, scoped, files


def tracked():
    out = subprocess.check_output(['git', 'ls-files', '-z'], cwd=ROOT).decode()
    return [f for f in out.split('\0') if f]


def text_files():
    for f in tracked():
        p = os.path.join(ROOT, f)
        if f in SKIP or f.endswith('.log') or os.path.islink(p) or not os.path.isfile(p):
            continue
        try:
            yield f, open(p, encoding='utf-8', newline='').read()
        except UnicodeDecodeError:
            continue


def mapper(table):
    def sub(m):
        t = m.group(0)
        s = m.string
        if t in MODULES and STEM_EXT.match(s, m.end()):
            return MODULES[t]
        if t in table:
            return table[t]
        if m.start() > 0 and s[m.start() - 1] == '\\' and len(t) > 1 and t[0].isalpha() and t[1:] in table:
            return t[0] + table[t[1:]]
        return t
    return sub


def apply():
    glob, scoped, files = load()
    changed = 0
    for f, text in text_files():
        table = glob
        local = {o: n for sc, o, n in scoped if f.startswith(sc)}
        if local:
            table = dict(glob)
            table.update(local)
        new = TOKEN.sub(mapper(table), text)
        if new != text:
            with open(os.path.join(ROOT, f), 'w', encoding='utf-8', newline='') as w:
                w.write(new)
            changed += 1
    for old, new in files:
        subprocess.check_call(['git', 'mv', old, new], cwd=ROOT)
    print('rename_nat: %d files rewritten, %d files moved' % (changed, len(files)))


def check():
    glob, scoped, files = load()
    olds = set(glob) | {o for _s, o, _n in scoped}
    left = {}
    for f, text in text_files():
        for m in TOKEN.finditer(text):
            t = m.group(0)
            if t in olds and not any(f.startswith(sc) and o == t and n == t for sc, o, n in scoped):
                left.setdefault(t, set()).add(f)
            elif t in MODULES and t not in olds and STEM_EXT.match(text, m.end()):
                left.setdefault(t + '.*', set()).add(f)
    paths = set(tracked())
    for old, _new in files:
        if old in paths:
            left.setdefault(old, set()).add('(file)')
    for t in sorted(left):
        print('%s\t%s' % (t, ' '.join(sorted(left[t])[:4])))
    print('rename_nat: %d old names left' % len(left))
    return 1 if left else 0


if __name__ == '__main__':
    cmd = sys.argv[1] if len(sys.argv) > 1 else ''
    if cmd == 'apply':
        apply()
    elif cmd == 'check':
        sys.exit(check())
    else:
        sys.exit(__doc__)
