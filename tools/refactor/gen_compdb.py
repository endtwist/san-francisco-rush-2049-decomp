#!/usr/bin/env python3
"""tools/refactor/gen_compdb.py -- compile_commands.json for gamecore's C (docs/131).

The database is taken from the build itself, not re-typed: every Makefile that
compiles gamecore C is dry-run (`make -n -B`) and each `cc ... -c X.c -o Y.o`
line becomes one entry. Priority (first one wins for a file):

  1. production   gamecore/Makefile `lib` with the Mac app's CSTD
                  (Rush2049-Mac/scripts/build_gamecore.sh), gamecore/ported `lib`
                  (the merged production registry, docs/071)
  2. validation   gamecore/ported `oracle stubscan shimcheck shimoracle regcheck`,
                  every gamecore/wave2/<batch> `lib oracle`
  3. fallback     any other .c under gamecore (test drivers, tools, files no
                  Makefile compiles): the flags of its tree (PP_CFLAGS for
                  ported/ and wave2/, the library flags elsewhere), marked so.

Each entry carries "x_source": production | validation | fallback and the make
goal it came from. Paths are absolute. Usage:

  gen_compdb.py [--gamecore DIR] [--rebase NEWDIR] -o compile_commands.json

--rebase rewrites the gamecore root in files and flags (a scratch copy of the
tree gets a database with the same flags at its own path).
"""
import argparse, json, os, re, shlex, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))


def dry_run(cwd, goals, extra, env):
    cmd = ['make', '-n', '-B', '-C', cwd] + extra + goals
    p = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if p.returncode != 0:
        sys.stderr.write('warning: %s failed (%d): %s\n' % (' '.join(goals), p.returncode, p.stderr[-400:]))
    return p.stdout.splitlines()


def parse_compiles(lines):
    out = []
    for ln in lines:
        ln = ln.strip()
        if ' -c ' not in ln:
            continue
        try:
            argv = shlex.split(ln)
        except ValueError:
            continue
        if not argv or os.path.basename(argv[0]) not in ('cc', 'clang', 'gcc', 'c99'):
            continue
        srcs = [a for a in argv if a.endswith('.c') and not a.startswith('-')]
        if len(srcs) != 1:
            continue
        out.append((os.path.abspath(srcs[0]), argv))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--gamecore', default=os.path.join(REPO, 'gamecore'))
    ap.add_argument('--rebase', default=None)
    ap.add_argument('-o', '--out', required=True)
    a = ap.parse_args()
    gc = os.path.abspath(a.gamecore)
    env = dict(os.environ)
    tmp = tempfile.mkdtemp(prefix='compdb-')
    env['GC_BUILD_DIR'] = tmp
    env.pop('MAKEFLAGS', None)

    runs = [
        ('production', gc, ['lib'], ['BUILD=' + tmp + '/lib',
                                     'CSTD=-std=gnu11 -I%s/ported/rt -I%s/ported' % (gc, gc)]),
        ('production', gc + '/ported', ['lib'], []),
        ('validation', gc + '/ported', ['oracle'], []),
        ('validation', gc + '/ported', ['stubscan', 'shimcheck', 'shimoracle', 'regcheck'], []),
    ]
    for b in sorted(os.listdir(gc + '/wave2')):
        if os.path.exists(os.path.join(gc, 'wave2', b, 'Makefile')):
            runs.append(('validation', os.path.join(gc, 'wave2', b), ['lib', 'oracle'], []))

    db, seen = [], set()
    for kind, cwd, goals, extra in runs:
        for src, argv in parse_compiles(dry_run(cwd, goals, extra, env)):
            if not src.startswith(gc + '/') or src in seen:
                continue
            seen.add(src)
            db.append({'directory': cwd, 'file': src, 'arguments': argv,
                       'x_source': kind, 'x_goal': os.path.relpath(cwd, gc) + ':' + '+'.join(goals)})

    pp = ['cc', '-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I%s/ported/rt' % gc, '-I%s/core' % gc, '-I%s' % gc]
    lib = ['cc', '-O2', '-Wall', '-Wextra', '-Wno-unused-parameter', '-Wno-unused-but-set-variable',
           '-std=gnu11', '-I%s/ported/rt' % gc, '-I%s/ported' % gc, '-ffp-contract=off', '-I%s' % gc, '-I%s/core' % gc]
    for root, dirs, files in os.walk(gc):
        dirs.sort()
        for f in sorted(files):
            p = os.path.join(root, f)
            if not f.endswith('.c') or p in seen:
                continue
            rel = os.path.relpath(p, gc)
            base = pp if rel.startswith(('ported/', 'wave2/')) else lib
            # the file's own directory and its parents up to the gamecore root
            # (test drivers include "../x.h" or a sibling subsystem's header)
            inc, d = [], root
            while d.startswith(gc):
                inc.append('-I' + d)
                d = os.path.dirname(d)
            argv = base + inc + ['-c', p, '-o', os.path.join(tmp, 'fb', rel[:-2] + '.o')]
            db.append({'directory': root, 'file': p, 'arguments': argv,
                       'x_source': 'fallback', 'x_goal': 'fallback'})
            seen.add(p)

    db.sort(key=lambda e: e['file'])
    if a.rebase:
        nb = os.path.abspath(a.rebase)
        s = json.dumps(db).replace(gc + '/', nb + '/').replace('"' + gc + '"', '"' + nb + '"')
        s = s.replace('-I' + gc + '"', '-I' + nb + '"')
        db = json.loads(s)
    with open(a.out, 'w') as fh:
        json.dump(db, fh, indent=1)
    n = {}
    for e in db:
        n[e['x_source']] = n.get(e['x_source'], 0) + 1
    print('compdb: %d entries %s -> %s' % (len(db), json.dumps(n, sort_keys=True), a.out))


if __name__ == '__main__':
    main()
