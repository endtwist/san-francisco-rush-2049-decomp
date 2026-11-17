#!/usr/bin/env python3
"""tools/refactor/layout.py — where the oracle test suites and the hand-port adapters live in game/.

Older tools of tools/port and tools/coverage name a few places with short keys (`ported/rt`, `ported/hand/*_adapters.c`,
`wave2/ui/registry.c` ...). This module resolves a key to the path in a game/ tree:

  import layout
  layout.path(tree, 'ported/rt')               -> <tree>/runtime
  layout.path(tree, 'wave2/ui/registry.c')     -> <tree>/tests/oracle_ui/registry.c
  layout.glob(tree, 'ported/hand/*_adapters.c')-> the adapter registries <tree>/<subsystem>/*_adapters.c
  layout.is_new(tree)                          -> True for a game/ tree (a runtime/pp_rt.h exists)

Keys:
  ported/rt, ported/Makefile      the runtime: <tree>/runtime, <tree>/runtime/Makefile
  ported/hand/<name>              the hand-port adapter files, spread over the subsystem directories
  ported/<x>                      the first oracle suite: <tree>/tests/oracle/<x>
  wave2/<b>/<x>                   the oracle suite of batch <b> (loop, musyx, ui, vehicle, world): <tree>/tests/oracle_<b>/<x>

Shell:  tools/refactor/layout.py path TREE KEY   |   glob TREE PATTERN   |   is-new TREE
"""
import glob as _glob, os, re, sys


def is_new(tree):
    return os.path.isfile(os.path.join(tree, 'runtime', 'pp_rt.h'))


def _hand(tree, name):
    """<tree>/<subsystem>/<name> candidates of a ported/hand/<name> key: the adapter registries and their makefiles
    (boot/ and tests/ hold no hand-port adapters; runtime/ holds hand_adapters.c)"""
    if name == '*.c':
        name = '*_adapters.c'
    return sorted(f for f in _glob.glob(os.path.join(tree, '*', name))
                  if os.path.relpath(f, tree).split(os.sep)[0] not in ('boot', 'tests'))


def path(tree, key):
    """absolute path in TREE of a key (see the module docstring); for ported/hand/<file> the existing file"""
    key = key.rstrip('/')
    if key == 'ported/rt' or key.startswith('ported/rt/'):
        return os.path.join(tree, 'runtime', key[len('ported/rt/'):] if key != 'ported/rt' else '').rstrip('/')
    if key == 'ported/Makefile':
        return os.path.join(tree, 'runtime', 'Makefile')
    if key.startswith('ported/hand/'):
        hits = _hand(tree, key[len('ported/hand/'):])
        return hits[0] if hits else None
    m = re.match(r'wave2/(\w+)(?:/(.*))?$', key)
    if m:
        return os.path.join(tree, 'tests', 'oracle_' + m.group(1), m.group(2) or '').rstrip('/')
    if key == 'ported':
        return os.path.join(tree, 'tests', 'oracle') + '/'
    if key.startswith('ported/gen/') and '/' not in key[len('ported/gen/'):]:
        return os.path.join(tree, 'tests', 'oracle', key[len('ported/gen/'):])     # gen/manifest.json, gen/registry.c
    if key.startswith('ported/'):
        return os.path.join(tree, 'tests', 'oracle', key[len('ported/'):])
    return os.path.join(tree, key)


def glob(tree, pattern):
    """the existing files of TREE matching a key pattern, sorted"""
    if pattern.startswith('ported/hand/'):
        return _hand(tree, pattern[len('ported/hand/'):])
    if re.match(r'wave2/[^/]*/(gen|overrides|unvalidated)/', pattern) or pattern.startswith(('ported/gen/', 'ported/overrides/')):
        return []     # the generated / override port sources are ordinary files of the subsystem directories now
    m = re.match(r'wave2/([^/]*)/(.*)$', pattern)
    if m:
        out = []
        for d in sorted(_glob.glob(os.path.join(tree, 'tests', 'oracle_' + m.group(1)))):
            out += _glob.glob(os.path.join(d, m.group(2)))
        return sorted(out)
    return sorted(_glob.glob(path(tree, pattern)))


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
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main(sys.argv)
