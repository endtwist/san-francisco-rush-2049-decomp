#!/usr/bin/env python3
"""tools/native/callee_symbols_check.py -- which recorded callees can the diffcheck trampolines answer? (static: nothing is run, nothing is compiled
but the production library)

Takes every callee address of tools/native/callgraph_dynamic.tsv (from-function, to-callee, calls: what the recorded sessions called), maps it to its
C symbols with the SAME function dc.py uses (tools/native/callee_map.py: callee_symbols: the level table, the manifest, callee_interfaces.tsv, the
`ROM: 0xADDR` headers of the tree, and the native routine / pp_ forms), and looks the symbols up with `nm` in the production library
(make -C game/runtime lib; --lib PATH names a built one). Every callee is one of

  resolved    one of its symbols is defined in the library exactly once: dc.py wraps it with a trampoline and the real callee runs
  source      not in the library, but a source file of the tree defines it (the platform code of game/native, the boot code): the link of
              dc.py adds that file (Build.sym_src, the same source_definitions() index), and the trampoline runs it
  thunk-only  no C symbol is defined, but a registry thunk (pp_thunk_<name> / pp_info_<name>) is: the callee is reachable only through the
              registry, the trampoline has nothing to call
  duplicate   a candidate symbol is defined by two members of the library (or twice): the link takes one of them, which one is not decided
  missing     no symbol of the address is defined: the recorded call cannot be answered (an inlined function, a macro, an unconverted ROM
              function, a name the mapping does not know)

and it prints, per recorded function, the callees that are not `resolved`. The Test phase reads this before running any case: a function whose
list is empty has every recorded callee answerable; the others are the early_recheck "link failures" and "no replayed callee" candidates.

  tools/native/callee_symbols_check.py [--tree game] [--lib LIB] [--build DIR] [--graph TSV] [--function NAME|ADDR]... [--summary] [--json FILE]

Exit status 0 always (it is a report); 1 only when the library or the inputs cannot be read.
"""
import argparse, collections, json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, HERE)
from callee_map import AddressIndex, callee_symbols, rom_name_of, source_definitions, source_rank        # the mapping dc.py uses

TMP = os.environ.get('TMPDIR', '/tmp').rstrip('/')
THUNK_PREFIXES = ('pp_thunk_', 'pp_info_')
DEF_TYPES = set('TDBSRCVGAI')         # strong definitions (nm letters); W/V/w are weak and counted apart


def die(msg):
    sys.stderr.write('callee_symbols_check: %s\n' % msg)
    sys.exit(1)


def build_lib(tree, build):
    d = os.path.abspath(build or os.path.join(TMP, 'native-callee-symbols-build'))
    lib = os.path.join(d, 'libgamecore_ported.a')
    if not os.path.exists(lib):
        sys.stderr.write('callee_symbols_check: building the production library into %s (make -j2)\n' % d)
        r = subprocess.run(['make', '-s', '-j2', '-C', os.path.join(tree, 'runtime'), 'lib', 'BUILD=' + d], capture_output=True, text=True)
        if r.returncode or not os.path.exists(lib):
            die('the production library build failed:\n%s' % (r.stdout + r.stderr)[-3000:])
    return lib


def library_symbols(lib):
    """{symbol: [(member, nm letter), ...]} of the definitions in the archive `lib` (nm -A: archive(member): value type name)"""
    r = subprocess.run(['nm', '-A', '-g', '--defined-only', lib], capture_output=True, text=True)
    if r.returncode and not r.stdout:
        die('nm failed on %s: %s' % (lib, r.stderr[-500:]))
    out = collections.defaultdict(list)
    for l in r.stdout.splitlines():
        m = re.match(r'^(.*?):\s*[0-9a-fA-F]*\s+(\w)\s+(\S+)$', l)
        if not m:
            continue
        member, typ, name = m.groups()
        if sys.platform == 'darwin' and name.startswith('_'):
            name = name[1:]
        out[name].append((member.rsplit('(', 1)[-1].rstrip(')') if '(' in member else member, typ))
    return out


def classify(idx, syms, addr, srcs=None):
    """(class, detail) of one callee address; srcs: source_definitions(tree), the files dc.py links for a symbol the library lacks"""
    cand = list(callee_symbols(idx, [addr]))
    if not cand:
        return 'missing', 'no name for the address (not in the level table, the manifest, callee_interfaces.tsv or a ROM: header)'
    defined = {c: syms[c] for c in cand if c in syms}
    dup = {c: v for c, v in defined.items() if len(v) > 1}
    if dup:
        return 'duplicate', '; '.join('%s in %s' % (c, ', '.join(sorted(m for m, _ in v))) for c, v in sorted(dup.items()))
    if any(t in DEF_TYPES for v in defined.values() for _, t in v):
        return 'resolved', ', '.join(sorted(c for c, v in defined.items() if any(t in DEF_TYPES for _, t in v)))
    if defined:
        return 'resolved',', '.join(sorted(defined)) + ' (weak)'
    own = sorted(set(os.path.relpath(sorted(srcs[c], key=source_rank)[0], ROOT) for c in cand if srcs and c in srcs))
    if own:
        return 'source', 'not in the library; dc.py links ' + ', '.join(own)
    bases = sorted(set(rom_name_of(c) for c in cand))
    th = [p + b for b in bases for p in THUNK_PREFIXES if p + b in syms]
    if th:
        return 'thunk-only', ', '.join(th)
    return 'missing', 'none of %s is defined in the library' % ', '.join(cand[:6])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tree', default='game')
    ap.add_argument('--lib', help='the production library (default: built once into --build)')
    ap.add_argument('--build', help='build directory of the library (default $TMPDIR/native-callee-symbols-build)')
    ap.add_argument('--graph', default=os.path.join(HERE, 'callgraph_dynamic.tsv'))
    ap.add_argument('--function', action='append', default=[], help='only this recorded function (name or ROM address), repeatable')
    ap.add_argument('--summary', action='store_true', help='counts only, no per-function lists')
    ap.add_argument('--json', help='write the result as JSON')
    a = ap.parse_args()
    tree = a.tree if os.path.isabs(a.tree) else os.path.join(ROOT, a.tree)
    if not os.path.isdir(os.path.join(tree, 'runtime')):
        die('%s is not a game tree' % tree)
    lib = a.lib or build_lib(tree, a.build)
    if not os.path.exists(lib):
        die('no library at %s' % lib)
    syms = library_symbols(lib)
    idx = AddressIndex(tree)
    srcs = source_definitions(tree)
    calls = collections.OrderedDict()               # from -> [(to, count)]
    try:
        for l in open(a.graph):
            t = l.rstrip('\n').split('\t')
            if len(t) >= 3 and t[0].startswith('0x') and t[1].startswith('0x'):
                calls.setdefault(int(t[0], 16), []).append((int(t[1], 16), int(t[2])))
    except OSError as e:
        die('cannot read %s: %s' % (a.graph, e))
    want = None
    if a.function:
        want = set()
        for f in a.function:
            ad = int(f, 16) if re.fullmatch(r'(0x)?[0-9A-Fa-f]{8}', f) else idx.names.get(f)
            if ad is None:
                die('%s: not a function name or ROM address' % f)
            want.add(ad)
    cache = {}
    bad = collections.OrderedDict()                 # from -> [(to, class, detail, count)]
    total = collections.Counter()                   # class -> distinct callee addresses
    pairs = collections.Counter()                   # class -> (from, to) pairs
    for frm, lst in calls.items():
        if want is not None and frm not in want:
            continue
        for to, n in lst:
            if to not in cache:
                cache[to] = classify(idx, syms, to, srcs)
                total[cache[to][0]] += 1
            c, d = cache[to]
            pairs[c] += 1
            if c not in ('resolved', 'source'):
                bad.setdefault(frm, []).append((to, c, d, n))
    nm = lambda ad: idx.addrs.get(ad, '?').split(' / ')[0]
    if not a.summary:
        for frm, lst in bad.items():
            print('0x%08X %s' % (frm, nm(frm)))
            for to, c, d, n in lst:
                print('    %-10s 0x%08X %s  x%d  %s' % (c, to, nm(to), n, d))
    nfrom = len([f for f in calls if want is None or f in want])
    print('SUMMARY lib=%s recorded_functions=%d callee_addresses=%d  resolved=%d (in the library %d, in a source dc.py links %d) thunk-only=%d duplicate=%d missing=%d' % (
        os.path.relpath(lib, ROOT) if lib.startswith(ROOT) else lib, nfrom, len(cache),
        total['resolved'] + total['source'], total['resolved'], total['source'], total['thunk-only'], total['duplicate'], total['missing']))
    print('SUMMARY pairs (recorded function, callee): %s   functions with a callee that is not resolved: %d of %d' % (
        ' '.join('%s=%d' % (k, pairs[k]) for k in ('resolved', 'source', 'thunk-only', 'duplicate', 'missing')), len(bad), nfrom))
    if a.json:
        json.dump({'functions': {'0x%08X' % f: [{'callee': '0x%08X' % t, 'class': c, 'detail': d, 'calls': n} for t, c, d, n in l] for f, l in bad.items()},
                   'callees': {'0x%08X' % t: {'class': c, 'detail': d} for t, (c, d) in sorted(cache.items())}}, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
