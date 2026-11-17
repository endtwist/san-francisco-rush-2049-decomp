"""tools/refactor/rtree.py -- shared helpers for the phase-0 refactor tools (docs/130).

  prod_files(tree)        the production C sources of a game tree (game/): what
                          libgamecore.a + libgamecore_ported.a compile (docs/071, docs/126 sec. 1.1)
  all_files(tree)         every game .c of the tree, tests and validation programs excluded
  subsystem(tree, path)   the subsystem a source belongs to (top dir; audio/musyx; tests/<suite>)
  load_clang()            clang.cindex bound to Homebrew LLVM's libclang (no pip install)

The production list for the ported registry is game/runtime/manifest.tsv (one entry per ROM address,
checked in); its paths start with "game/" and are re-rooted onto the scanned tree.
"""
import glob, os, re, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LLVM = os.environ.get('LLVM_PREFIX', '/opt/homebrew/opt/llvm')


def load_clang():
    for pyd in sorted(glob.glob(os.path.join(LLVM, 'lib', 'python3.*', 'site-packages')), reverse=True):
        if os.path.exists(os.path.join(pyd, 'clang', 'cindex.py')):
            sys.path.insert(0, pyd)
            break
    import clang.cindex as ci
    if not ci.Config.loaded:
        ci.Config.set_library_file(os.path.join(LLVM, 'lib', 'libclang.dylib'))
    return ci


MAIN_RE = re.compile(r'^[ \t]*int[ \t]+main[ \t]*[(]', re.M)


def _has_main(path):
    try:
        return bool(MAIN_RE.search(open(path, errors='replace').read()))
    except OSError:
        return False


def is_new(tree):
    """a game tree (runtime/pp_rt.h; the only layout there is)"""
    return os.path.isfile(os.path.join(tree, 'runtime', 'pp_rt.h'))


def mk_list(path, var):
    txt = open(path).read().replace('\\\n', ' ')
    m = re.search(r'^' + var + r'\s*:?=\s*(.*)$', txt, re.M)
    return m.group(1).split() if m else []


def lib_files(tree):
    """libgamecore.a: the checked-in list lib.mk (LIB_SRCS)"""
    return [os.path.join(tree, f) for f in mk_list(os.path.join(tree, 'lib.mk'), 'LIB_SRCS')]


def merge_manifest(tree, manifest=None):
    """Production port sources (runtime/manifest.tsv), re-rooted onto `tree`."""
    manifest = manifest or os.path.join(tree, 'runtime', 'manifest.tsv')
    out = []
    for line in open(manifest):
        t = line.rstrip('\n').split('\t')
        if len(t) < 7 or t[0] == 'addr':
            continue
        rel = t[6]
        if rel.startswith('game/'):
            rel = rel.split('/', 1)[1]
        out.append(os.path.join(tree, rel))
    return out


def hand_srcs(tree):
    """HAND_SRCS of <sub>/*_adapters.mk (+ race/race.c), expanded."""
    out = [os.path.join(tree, 'race', 'race.c')]
    mks = glob.glob(os.path.join(tree, '*', '*_adapters.mk'))
    for mk in sorted(mks, key=os.path.basename):
        for line in open(mk):
            line = line.split('#')[0].strip()
            if not line.startswith('HAND_SRCS'):
                continue
            rhs = line.split('+=', 1)[1].replace('$(GC)', tree)
            outs = []
            for m in re.finditer(r'\$\(filter-out ([^,]*),\$\(wildcard ([^)]*)\)\)|\$\(wildcard ([^)]*)\)|(\S+)', rhs):
                if m.group(1):
                    drop = [p.replace('%/', '') for p in m.group(1).split()]
                    outs += [f for f in sorted(glob.glob(m.group(2))) if os.path.basename(f) not in drop]
                elif m.group(3):
                    outs += sorted(glob.glob(m.group(3)))
                elif m.group(4) and not m.group(4).startswith('$('):
                    outs.append(m.group(4))
            out += outs
    return out


def ported_rt(tree):
    p = os.path.join(tree, 'runtime')
    fs = [os.path.join(p, 'pp_registry.c'), os.path.join(p, 'pp_fallback_stub.c'),
          os.path.join(p, 'shims', 'shims.c'), os.path.join(p, 'shims', 'pp_shim_fallback.c')]
    fs += sorted(glob.glob(os.path.join(p, 'shims', 'gen', '*.c')))
    fs += sorted(glob.glob(os.path.join(tree, '*', '*_adapters.c')) + [os.path.join(p, 'hand_adapters.c')],
                 key=os.path.basename)
    return [f for f in fs if os.path.exists(f)]


def prod_files(tree, manifest=None):
    seen, out = set(), []
    for f in lib_files(tree) + merge_manifest(tree, manifest) + ported_rt(tree) + hand_srcs(tree):
        f = os.path.normpath(f)
        if f not in seen and os.path.exists(f):
            seen.add(f)
            out.append(f)
    return out


VALIDATION = re.compile(r'(^|/)(test|tests|rftest|fixtures|support)/|/test_[^/]*\.c$|oracle|mipsi|survey|'
                        r'pp_fallback_rom|stubscan|regcheck|/rt/w2_|discover')


def all_files(tree):
    out = []
    for f in sorted(glob.glob(os.path.join(tree, '**', '*.c'), recursive=True)):
        rel = os.path.relpath(f, tree)
        if VALIDATION.search('/' + rel) or _has_main(f):
            continue
        out.append(f)
    return out


def subsystem(tree, path):
    rel = os.path.relpath(path, tree).split(os.sep)
    if rel[:2] == ['audio', 'musyx'] and len(rel) > 2:
        return 'audio/musyx'
    if rel[0] == 'tests' and len(rel) > 2:
        return 'tests/' + rel[1]
    return rel[0] if len(rel) > 1 else '(top)'
