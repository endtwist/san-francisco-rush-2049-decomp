#!/usr/bin/env python3
"""registry_prune.py -- drop the registry rows of functions whose `pp_info_<name>` row no longer exists in the sources.

When the thunk and the `pp_info_<name>` row of a function leave its file, the production registry (game/runtime/registry_prod.c) and the
oracle registries (game/tests/**/registry*.c) must stop naming it: each names a function twice, an `extern const PPPortInfo pp_info_<name>;`
line and a `&pp_info_<name>,` entry line. This tool finds the `pp_info_<name>` definitions in the sources of game/ and deletes the two lines
of every name that has none. Run it from anywhere; `--dry-run` only counts. Idempotent, and the way to resolve a merge conflict of those
files between lanes that each removed rows: take either side and run it again.

    tools/native/registry_prune.py [--dry-run]
"""
import glob
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
GAME = os.path.join(ROOT, 'game')


def registries():
    out = [os.path.join(GAME, 'runtime', 'registry_prod.c')]
    out += sorted(glob.glob(os.path.join(GAME, 'tests', '**', 'registry*.c'), recursive=True))
    return out


def defined_rows(skip):
    names = set()
    pat = re.compile(r'^(?:static\s+)?(?:const\s+)?PPPortInfo\s+(?:const\s+)?pp_info_([A-Za-z0-9_]+)\s*=', re.M)
    for dirpath, _dirs, files in os.walk(GAME):
        for f in files:
            if not f.endswith(('.c', '.h')):
                continue
            p = os.path.join(dirpath, f)
            if p in skip:
                continue
            try:
                text = open(p, errors='replace').read()
            except OSError:
                continue
            names.update(pat.findall(text))
    return names


def main():
    dry = '--dry-run' in sys.argv
    regs = registries()
    have = defined_rows(set(regs))
    ext = re.compile(r'^\s*extern const PPPortInfo pp_info_([A-Za-z0-9_]+);\s*$')
    ent = re.compile(r'^\s*&pp_info_([A-Za-z0-9_]+),')
    total = 0
    for path in regs:
        lines = open(path).read().split('\n')
        keep = []
        n = 0
        for ln in lines:
            m = ext.match(ln) or ent.match(ln)
            if m and m.group(1) not in have:
                n += 1
                continue
            keep.append(ln)
        if n:
            print('%s: %d lines' % (os.path.relpath(path, ROOT), n))
            total += n
            if not dry:
                open(path, 'w').write('\n'.join(keep))
    print('%d registry lines %s' % (total, 'would go' if dry else 'removed'))


if __name__ == '__main__':
    main()
