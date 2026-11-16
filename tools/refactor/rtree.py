"""tools/refactor/rtree.py -- shared helpers for the phase-0 refactor tools (docs/130).

  prod_files(tree)        the production C sources of a game tree (gamecore/ or game/): what
                          libgamecore.a + libgamecore_ported.a compile (docs/071, docs/126 sec. 1.1)
  all_files(tree)         every game .c of the tree, tests and validation programs excluded
  subsystem(tree, path)   the subsystem a source belongs to (top dir; ported/gen/<sub>, wave2/<part>)
  load_clang()            clang.cindex bound to Homebrew LLVM's libclang (no pip install)

The production list for the ported registry comes from tools/port/merge.py (one entry per ROM
address); its manifest paths start with "gamecore/" and are re-rooted onto the scanned tree.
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
    """the subsystem layout of docs/133 (runtime/, tests/; no ported/)"""
    return not os.path.isdir(os.path.join(tree, 'ported')) and os.path.isfile(os.path.join(tree, 'runtime', 'pp_rt.h'))


def mk_list(path, var):
    txt = open(path).read().replace('\\\n', ' ')
    m = re.search(r'^' + var + r'\s*:?=\s*(.*)$', txt, re.M)
    return m.group(1).split() if m else []


def lib_files(tree):
    """libgamecore.a: <tree>/<sub>/*.c minus test_*.c and files defining main (gamecore/Makefile); in the
    subsystem layout the checked-in list lib.mk (docs/133)."""
    if is_new(tree):
        return [os.path.join(tree, f) for f in mk_list(os.path.join(tree, 'lib.mk'), 'LIB_SRCS')]
    out = []
    for f in sorted(glob.glob(os.path.join(tree, '*', '*.c'))):
        if os.path.basename(f).startswith('test_') or _has_main(f):
            continue
        out.append(f)
    return out


def merge_manifest(tree, manifest=None, scratch=None):
    """Production port sources (tools/port/merge.py manifest.tsv), re-rooted onto `tree`."""
    if manifest is None and is_new(tree):
        manifest = os.path.join(tree, 'runtime', 'manifest.tsv')   # checked in (docs/133)
    if manifest is None:
        scratch = scratch or os.path.join(os.environ.get('TMPDIR', '/tmp'), 'refactor-merge')
        subprocess.run([sys.executable, os.path.join(REPO, 'tools', 'port', 'merge.py'), '--out', scratch],
                       check=True, stdout=subprocess.DEVNULL)
        manifest = os.path.join(scratch, 'manifest.tsv')
    out = []
    for line in open(manifest):
        t = line.rstrip('\n').split('\t')
        if len(t) < 7 or t[0] == 'addr':
            continue
        rel = t[6]
        if rel.startswith(('gamecore/', 'game/')):
            rel = rel.split('/', 1)[1]
        out.append(os.path.join(tree, rel))
    return out


def hand_srcs(tree):
    """HAND_SRCS of gamecore/ported/hand/*_adapters.mk (+ race/race.c), expanded."""
    out = [os.path.join(tree, 'race', 'race.c')]
    mks = glob.glob(os.path.join(tree, '*', '*_adapters.mk')) if is_new(tree) else \
        glob.glob(os.path.join(tree, 'ported', 'hand', '*_adapters.mk'))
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
    if is_new(tree):
        p = os.path.join(tree, 'runtime')
        fs = [os.path.join(p, 'pp_registry.c'), os.path.join(p, 'pp_fallback_stub.c'),
              os.path.join(p, 'shims', 'shims.c'), os.path.join(p, 'shims', 'pp_shim_fallback.c')]
        fs += sorted(glob.glob(os.path.join(p, 'shims', 'gen', '*.c')))
        fs += sorted(glob.glob(os.path.join(tree, '*', '*_adapters.c')) + [os.path.join(p, 'hand_adapters.c')],
                     key=os.path.basename)
        return [f for f in fs if os.path.exists(f)]
    p = os.path.join(tree, 'ported')
    fs = [os.path.join(p, 'rt', 'pp_registry.c'), os.path.join(p, 'rt', 'pp_fallback_stub.c'),
          os.path.join(p, 'shims', 'shims.c'), os.path.join(p, 'shims', 'pp_shim_fallback.c')]
    fs += sorted(glob.glob(os.path.join(p, 'shims', 'gen', '*.c')))
    fs += sorted(glob.glob(os.path.join(p, 'hand', '*_adapters.c')))
    return [f for f in fs if os.path.exists(f)]


def prod_files(tree, manifest=None, scratch=None):
    seen, out = set(), []
    for f in lib_files(tree) + merge_manifest(tree, manifest, scratch) + ported_rt(tree) + hand_srcs(tree):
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
    if is_new(tree):   # the subsystem layout (docs/133): the top directory (audio/musyx for the MusyX library)
        if rel[:2] == ['audio', 'musyx'] and len(rel) > 2:
            return 'audio/musyx'
        if rel[0] == 'tests' and len(rel) > 2:
            return 'tests/' + rel[1]
        return rel[0] if len(rel) > 1 else '(top)'
    if rel[0] == 'ported' and len(rel) > 2 and rel[1] == 'gen':
        return 'ported/' + rel[2] if len(rel) > 3 else 'ported/registry'
    if rel[0] == 'ported' and len(rel) == 3 and rel[1] == 'overrides':
        hit = glob.glob(os.path.join(tree, 'ported', 'gen', '*', rel[2]))
        return 'ported/' + hit[0].split(os.sep)[-2] if hit else 'ported/overrides'
    if rel[0] == 'ported' and len(rel) > 1:
        return 'ported/' + rel[1]
    if rel[0] == 'wave2' and len(rel) > 1:
        return 'wave2/' + rel[1]
    return rel[0] if len(rel) > 1 else '(top)'
