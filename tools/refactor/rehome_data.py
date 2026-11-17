#!/usr/bin/env python3
"""tools/refactor/rehome_data.py — put the untracked test data (ROM-derived fixtures) at game/'s paths.

The fixtures, RDRAM excerpts and captures the suites read are gitignored (ROM-derived, never committed). They
were made under gamecore/ in the porting-era layout (ported/coverage/1/fixtures/..., wave2/world/test/fixtures/
..., <subsystem>/fixtures/...). game/ keeps them at the mapped path (tools/refactor/layout_map.tsv; docs/138):
ported/coverage/1/fixtures/x -> game/tests/oracle/coverage/1/fixtures/x, <subsystem>/fixtures/x unchanged.

  tools/refactor/rehome_data.py                 link: every data file found under SRC/gamecore (default SRC =
                                                this checkout) appears at its game/ path as a symlink (relative
                                                inside this checkout, absolute into another one)
  tools/refactor/rehome_data.py --from DIR      SRC = DIR, another checkout (e.g. the main checkout, from a worktree)
  tools/refactor/rehome_data.py --move          move the real files instead (SRC must be this checkout); a link
                                                already at the game/ path that points at the file is replaced by
                                                it; gamecore/ directories left empty are removed. Run once in the
                                                main checkout after gamecore/ left the tracked tree (docs/138).
  tools/refactor/rehome_data.py --dry-run

A dangling link at the game/ path (its data was re-homed in the main checkout) is replaced.
Data file = any file under a fixtures/ directory of SRC/gamecore, or a *.bin / *.bin.gz directly in
ported/test/. A path that already exists at game/ (a tracked file, a link) is left alone. Idempotent.
Also accepts data that already sits at game/ paths in SRC (SRC/game): nothing to do for those.
"""
import argparse, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
import layout

SKIP = ('__pycache__', '.DS_Store')


def is_data(rel, old):
    parts = rel.split('/')
    if 'fixtures' in parts[:-1]:
        return True
    prefix = 'ported/test/' if old else 'tests/oracle/test/'
    return rel.startswith(prefix) and parts[-1].endswith(('.bin', '.bin.gz'))


def find(src_root):
    """[(source file, game/-relative destination)]: data under SRC/gamecore (old paths, mapped) and under
    SRC/game (already at the new paths)"""
    out = []
    for sub, old in (('gamecore', True), ('game', False)):
        base = os.path.join(src_root, sub)
        for d, dns, fns in os.walk(base):
            dns[:] = [x for x in dns if x not in SKIP]
            for f in fns:
                if f in SKIP or f.endswith(('.pyc', '.o', '.a')):
                    continue
                rel = os.path.relpath(os.path.join(d, f), base)
                if is_data(rel, old):
                    out.append((os.path.join(base, rel), (layout.map_rel(rel) or rel) if old else rel))
    return sorted(out, key=lambda t: t[1])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--from', dest='src', default=ROOT, help='checkout whose gamecore/ holds the data')
    ap.add_argument('--move', action='store_true')
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--tree', default='game')
    a = ap.parse_args()
    src_root = os.path.abspath(a.src)
    if a.move and src_root != ROOT:
        sys.exit('--move works on this checkout only (--from would take the files out of another one)')
    tree = os.path.join(ROOT, a.tree)
    if not os.path.isdir(tree):
        sys.exit('no tree %s' % tree)
    nl = nk = nm = nmiss = 0
    seen = set()
    for src, nrel in find(src_root):
        dst = os.path.join(tree, nrel)
        if dst == src or nrel in seen:
            continue
        seen.add(nrel)
        real = os.path.realpath(src)
        if not os.path.exists(real):
            nmiss += 1      # a dangling link in SRC
            continue
        if a.move:
            if os.path.islink(dst):
                if os.path.realpath(dst) != real:
                    nk += 1
                    continue
                if not a.dry_run:
                    os.unlink(dst)
            elif os.path.exists(dst):
                nk += 1
                continue
            if os.path.islink(src):       # gamecore's own entry is a link: re-point the data, not the link
                nk += 1
                continue
            if not a.dry_run:
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                os.rename(src, dst)
            nm += 1
        else:
            if os.path.islink(dst) and not os.path.exists(dst):
                if not a.dry_run:
                    os.unlink(dst)          # a link whose target moved away (the data was re-homed): link it again
            elif os.path.lexists(dst):
                nk += 1
                continue
            if not a.dry_run:
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                tgt = real
                if real.startswith(ROOT + os.sep):
                    tgt = os.path.relpath(real, os.path.dirname(dst))
                os.symlink(tgt, dst)
            nl += 1
    if a.move and not a.dry_run and os.path.isdir(os.path.join(src_root, 'gamecore')):
        base = os.path.join(src_root, 'gamecore')
        for d, dns, fns in os.walk(base, topdown=False):
            junk = [f for f in fns if f in SKIP or f.endswith('.pyc')]
            if len(os.listdir(d)) == len(junk) + (1 if '__pycache__' in dns else 0) and not [x for x in dns if x != '__pycache__']:
                pass
            try:
                for f in junk:
                    os.unlink(os.path.join(d, f))
                os.rmdir(d)
            except OSError:
                pass
    print('rehome_data: %d linked, %d moved, %d already present or skipped, %d dangling in source (%s <- %s)'
          % (nl, nm, nk, nmiss, a.tree, src_root))


if __name__ == '__main__':
    main()
