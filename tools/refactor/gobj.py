#!/usr/bin/env python3
"""tools/refactor/gobj.py — G-obj: identical object code (docs/121 sec. 4, docs/129 sec. 3).

Compiles every C translation unit a change can reach, in a BASE and a HEAD version of the game tree, with the
production flags of each build that compiles it, and compares the object code. Exit 0 when every object is
identical, 1 on a difference (with a per-function report), 2 on a usage / build error, 3 when some changed
file could not be checked (see UNCHECKED below; --allow-unchecked turns that into 0).

  tools/refactor/gobj.py                          base = game/ at the merge base of HEAD and main, head = game/ (default)
  tools/refactor/gobj.py --base-rev REV           base = game/ at that git revision
  tools/refactor/gobj.py --base DIR --head DIR    any two trees (directories; relative to the repo root)
  tools/refactor/gobj.py ... FILE...              only these files (tree-relative, e.g. input/input.c), plus
                                                  every unit that includes them
  -j N  parallel compiles (default 5); -v list every unit compared; --keep DIR keep the objects

Builds and flags (the compile command database, read from the build itself, not re-typed here):
  ported   `make -n -B -C <tree>/ported lib`: PP_CFLAGS (gen/, overrides/, wave2/ ports, the merged registry),
           HAND_CFLAGS (hand adapters and the hand-port sources they list), HOST_CFLAGS (core, physics hosts,
           shims). Generated units (merge/registry_prod.c, gen_hand/hand_discovered.c) are compared too.
  lib      `make -n -B -C <tree> lib CSTD=...` with the CSTD the Mac / Windows app builds pass
           (Rush2049-Mac/scripts/build_gamecore.sh): libgamecore.a, the hand ports the apps link.
  runner   tools/playable/run: its CF and source list (boot/*.c, core, physics hosts).
A unit compiled by several builds is compared once per distinct flag set. A changed .c/.h that no production
unit compiles or includes (a test driver, a tool) is compiled with FALLBACK flags (the PP_CFLAGS set plus the
file's own directory); if that does not compile in both versions it is UNCHECKED.

Which units: every file whose bytes differ between the trees (or the FILE list) and every unit whose
#include closure (by file name, over-approximated) reaches one of them.

Comparison (Mach-O objects, the host's `cc`): every section except debug info (__DWARF) is compared byte for
byte, with its relocations (offset, type, pc-rel, length, and the target symbol name or section). Paths are
mapped away (-ffile-prefix-map: the tree root, the build dir and the repo root all become fixed tokens), so
__FILE__ strings and the location of the trees do not matter; symbol-table order and string-table layout are
not compared. Function code is reported per function: each __text symbol's bytes + relocations, paired by
name. A renamed function (phase 1 naming) can be paired with --renames TSV (old<TAB>new per line).
"""
import argparse, concurrent.futures as cf, hashlib, os, re, shlex, shutil, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
SRC_EXT = ('.c', '.h', '.inc')


def die(msg, rc=2):
    print('gobj: ' + msg, file=sys.stderr)
    sys.exit(rc)


# ---------------------------------------------------------------- trees ------------------------------------
def shadow_root(tmp, tree_name, src_tree):
    """a stand-in repo root: every top-level entry of the repo symlinked, except the tree, which is src_tree
    (so the tree's ../ paths into tools/ resolve)."""
    os.makedirs(tmp, exist_ok=True)
    for e in os.listdir(ROOT):
        if e in ('.git', tree_name):
            continue
        os.symlink(os.path.join(ROOT, e), os.path.join(tmp, e))
    dst = os.path.join(tmp, tree_name)
    if os.path.abspath(src_tree) != dst:      # moved, not linked: make -C resolves symlinks, so <tree>/.. must be tmp
        shutil.move(src_tree, dst)
    return dst


def merge_base(ref='main'):
    """the revision a lane's changes are measured against: the merge base of HEAD and main"""
    r = subprocess.run(['git', '-C', ROOT, 'merge-base', 'HEAD', ref], capture_output=True, text=True)
    if r.returncode:
        die('no merge base of HEAD and %s (use --base-rev REV): %s' % (ref, r.stderr.strip()))
    return r.stdout.strip()


def export_rev(rev, tree, tmp):
    """git archive REV TREE into a shadow root; untracked fixture links are irrelevant for compiling."""
    x = os.path.join(tmp, 'x')
    os.makedirs(x)
    a = subprocess.run(['git', '-C', ROOT, 'archive', rev, tree], capture_output=True)
    if a.returncode:
        die('git archive %s %s: %s' % (rev, tree, a.stderr.decode().strip()))
    subprocess.run(['tar', '-x', '-C', x], input=a.stdout, check=True)
    return shadow_root(os.path.join(tmp, 'root'), tree, os.path.join(x, tree))


# ---------------------------------------------------------------- compile database -------------------------
def cc_segments(line):
    """compile commands in one shell line of make -n output"""
    out = []
    for seg in re.split(r'&&|;|\|\|', line):
        seg = seg.strip().lstrip('{(').strip()
        if not seg:
            continue
        try:
            argv = shlex.split(seg)
        except ValueError:
            continue
        if not argv or os.path.basename(argv[0]) not in ('cc', 'clang', 'gcc') or '-c' not in argv:
            continue
        out.append(argv)
    return out


def norm_flags(argv, tree, build):
    """(source, flags) of one compile command: -c/-o/source dropped, paths kept (rewritten per tree later)"""
    src, flags, i = None, [], 1
    while i < len(argv):
        a = argv[i]
        if a == '-o':
            i += 2
            continue
        if a == '-c':
            i += 1
            continue
        if a.endswith('.c') and not a.startswith('-'):
            src = a
        elif a.startswith(('-MF', '-MT', '-MQ')) or a in ('-MD', '-MMD'):
            if a in ('-MF', '-MT', '-MQ'):
                i += 1
        else:
            flags.append(a)
        i += 1
    return src, flags


def tree_key(path, tree, build):
    p = os.path.realpath(path)
    if p.startswith(tree + '/'):
        return p[len(tree) + 1:]
    if p.startswith(build + '/'):
        return 'build:' + p[len(build) + 1:]
    return None


def make_db(tree, build, env):
    """{key: {flagset tuple: build name}} ; key = tree-relative source or build:<generated source>"""
    db = {}

    def add(kind, argv, cwd):
        src, flags = norm_flags(argv, tree, build)
        if not src:
            return
        if not os.path.isabs(src):
            src = os.path.join(cwd, src)
        k = tree_key(src, tree, build)
        if k is None:
            return
        flags = tuple(f.replace(tree, '@TREE@').replace(build, '@BUILD@') for f in flags)
        db.setdefault(k, {}).setdefault(flags, kind)

    # the tree's layout (docs/133): porting-era ported/Makefile, or the subsystem layout's runtime/Makefile; the
    # lib build gets the runtime -I flags the app builds pass (tools/refactor/tree.sh GC_RT_IFLAGS)
    prod = os.path.join(tree, 'ported') if os.path.isdir(os.path.join(tree, 'ported')) else os.path.join(tree, 'runtime')
    rt_i = ('-I%s/ported/rt -I%s/ported' % (tree, tree)) if prod.endswith('/ported') else ('-I%s/runtime' % tree)
    runs = [('ported', ['make', '-n', '-B', '-C', prod, 'lib', 'GC_BUILD_DIR=' + build], prod),
            ('lib', ['make', '-n', '-B', '-C', tree, 'lib', 'BUILD=' + build + '/lib', 'CSTD=-std=gnu11 ' + rt_i], tree)]
    for kind, cmd, cwd in runs:
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        if r.returncode:
            die('%s: %s failed:\n%s' % (kind, ' '.join(cmd), (r.stderr or r.stdout)[-3000:]))
        for line in r.stdout.splitlines():
            for argv in cc_segments(line):
                add(kind, argv, cwd)
    # the headless runner: CF and SRCS of tools/playable/run (evaluated by the shell, GC = this tree)
    run = os.path.join(ROOT, 'tools/playable/run')
    txt = open(run).read()
    cf_m = re.search(r'^CF="([^"]*)"', txt, re.M)
    srcs_m = re.search(r'^SRCS="([^"]*)"', txt, re.M)
    link_m = re.search(r'cc \$CF -o "\$OUT/run_bin" \$SRCS (.*?) -lz', txt, re.S)
    if not (cf_m and srcs_m and link_m):
        die('cannot read CF / SRCS / the run_bin link line of tools/playable/run')
    sh = 'GC_TREE=%s; ROOT=%s; . "$ROOT/tools/refactor/tree.sh"; HERE=%s; GCB=%s; printf "%%s\\n" "%s"; printf "%%s\\n" %s %s' % (
        shlex.quote(tree), shlex.quote(ROOT), shlex.quote(os.path.join(ROOT, 'tools/playable')), shlex.quote(build),
        cf_m.group(1), srcs_m.group(1), link_m.group(1).replace('\\\n', ' '))
    r = subprocess.run(['sh', '-c', sh], capture_output=True, text=True)
    lines = r.stdout.splitlines()
    cflags = shlex.split(lines[0])
    for s in lines[1:]:
        if s.endswith('.c'):
            add('runner', ['cc'] + cflags + ['-c', s], tree)
    return db


# ---------------------------------------------------------------- include closure --------------------------
INC = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)


def includes_of(path):
    try:
        return [os.path.basename(x) for x in INC.findall(open(path, errors='replace').read())]
    except OSError:
        return []


def affected_units(tree, build, db_keys, changed):
    """units whose include closure reaches a changed file (matched by basename: over-approximation)"""
    changed_names = {os.path.basename(c) for c in changed}
    memo = {}
    by_name = {}
    for dp, dn, fn in os.walk(tree):
        for f in fn:
            if f.endswith(SRC_EXT):
                by_name.setdefault(f, []).append(os.path.join(dp, f))

    def reaches(name, seen):
        if name in changed_names:
            return True
        if name in memo:
            return memo[name]
        if name in seen:
            return False
        seen.add(name)
        hit = any(reaches(i, seen) for p in by_name.get(name, []) for i in includes_of(p))
        memo[name] = hit
        return hit

    out = set()
    for k in db_keys:
        p = os.path.join(build, k[6:]) if k.startswith('build:') else os.path.join(tree, k)
        if k in changed or any(reaches(i, set()) for i in includes_of(p)):
            out.add(k)
    return out


def tree_files(tree):
    out = {}
    for dp, dn, fn in os.walk(tree):
        for f in fn:
            if f.endswith(SRC_EXT):
                p = os.path.join(dp, f)
                if os.path.islink(p) and not os.path.exists(p):
                    continue
                out[os.path.relpath(p, tree)] = p
    return out


def digest(p):
    return hashlib.sha1(open(p, 'rb').read()).hexdigest()


# ---------------------------------------------------------------- Mach-O -----------------------------------
def read_macho(path):
    b = open(path, 'rb').read()
    magic, cpu, sub, ftype, ncmds, sizecmds, flags, _ = struct.unpack_from('<IiiIIIII', b, 0)
    if magic != 0xFEEDFACF:
        raise ValueError('%s: not a 64-bit Mach-O object (magic %08X)' % (path, magic))
    off = 32
    sects, symtab = [], None
    for _ in range(ncmds):
        cmd, size = struct.unpack_from('<II', b, off)
        if cmd == 0x19:  # LC_SEGMENT_64
            nsects = struct.unpack_from('<I', b, off + 64)[0]
            so = off + 72
            for _ in range(nsects):
                sn, sg = b[so:so + 16].rstrip(b'\0').decode(), b[so + 16:so + 32].rstrip(b'\0').decode()
                addr, sz, foff, align, reloff, nreloc, fl = struct.unpack_from('<QQIIIII', b, so + 32)
                sects.append(dict(seg=sg, name=sn, addr=addr, size=sz, off=foff, reloff=reloff, nreloc=nreloc, flags=fl))
                so += 80
        elif cmd == 0x2:  # LC_SYMTAB
            symtab = struct.unpack_from('<IIII', b, off + 8)
        off += size
    syms = []
    if symtab:
        symoff, nsyms, stroff, strsize = symtab
        for i in range(nsyms):
            nstrx, ntype, nsect, ndesc, nvalue = struct.unpack_from('<IBBHQ', b, symoff + 16 * i)
            e = b.index(b'\0', stroff + nstrx)
            syms.append(dict(name=b[stroff + nstrx:e].decode(errors='replace'), type=ntype, sect=nsect, value=nvalue))
    for s in sects:
        zerofill = (s['flags'] & 0xFF) in (0x1, 0xC, 0x12)
        s['data'] = b'\0' * s['size'] if zerofill else b[s['off']:s['off'] + s['size']]
        rel = []
        for i in range(s['nreloc']):
            addr, info = struct.unpack_from('<iI', b, s['reloff'] + 8 * i)
            symnum, pcrel, length, ext, rtype = info & 0xFFFFFF, (info >> 24) & 1, (info >> 25) & 3, (info >> 27) & 1, info >> 28
            if ext and symnum < len(syms):
                tgt = syms[symnum]['name']
            elif ext:
                tgt = '#%d' % symnum
            else:
                tgt = ('sect:' + sects[symnum - 1]['seg'] + ',' + sects[symnum - 1]['name']) if 0 < symnum <= len(sects) else 'abs:%d' % symnum
            rel.append((addr, rtype, pcrel, length, ext, tgt))
        s['rel'] = sorted(rel)
    return sects, syms


DECOR = re.compile(r'^(l_switch\.table\.|l_\.|L_\.|)(.*?)((?:\.[A-Za-z_]\w*)?(?:\.\d+)?)$')
STRPAIRS = None     # set of (old, new) C string literals that the function rename may change (--string-renames)


def cstring_equal_modulo(da, db, pairs):
    """__cstring: the pool is deduplicated, so renaming can merge two strings: every head string is a base string or
    the new side of a recorded pair of a base string, and every base string is still there or has a recorded pair
    whose new side is. Each reference is compared on its own, by content, through the relocations."""
    sa = {x.decode('latin-1') for x in da.split(b'\0')}
    sb = {x.decode('latin-1') for x in db.split(b'\0')}
    new_of = {}
    for o, n in pairs:
        new_of.setdefault(o, set()).add(n)
    if not all(y in sa or any(y in new_of.get(x, ()) for x in sa) for y in sb):
        return False
    return all(x in sb or any(y in sb for y in new_of.get(x, ())) for x in sa)


def compare_objects(pa, pb, renames, strpairs=None):
    """[] when identical, else a list of difference lines (per function for code). With strpairs, the
    __TEXT,__cstring section may differ in the recorded (old, new) string renames only."""
    try:
        sa, ya = read_macho(pa)
        sb, yb = read_macho(pb)
    except ValueError as e:
        return [str(e)]
    def rn(n):
        # an exact symbol, or one the compiler derived from it (l_switch.table.<name>, <name>.cold.1, <name>.flag_off)
        if n in renames:
            return renames[n]
        m = DECOR.match(n)
        if m and m.group(2) in renames:
            return m.group(1) + renames[m.group(2)] + m.group(3)
        return n
    # a relocation against a string literal is compared by the string's CONTENT (the local symbols l_.str.N are numbered
    # by first use, so renaming strings that merge or split moves the numbers without changing what is referenced)
    def strsyms(sects, syms):
        out = {}
        for y in syms:
            if (y['type'] & 0x0E) == 0x0E and 0 < y['sect'] <= len(sects) and sects[y['sect'] - 1]['name'] == '__cstring':
                sc = sects[y['sect'] - 1]
                o = y['value'] - sc['addr']
                e = sc['data'].find(b'\0', o)
                out[y['name']] = ('S', sc['data'][o:e if e >= 0 else len(sc['data'])].decode('latin-1'))
        return out
    sya, syb = strsyms(sa, ya), strsyms(sb, yb)
    tn = lambda m: (lambda n: m.get(n) or rn(n))
    rels_eq = lambda ra, rb: len(ra) == len(rb) and all(
        x[:5] == y[:5] and (x[5] == y[5] or (strpairs is not None and isinstance(x[5], tuple) and isinstance(y[5], tuple)
                                              and (x[5][1], y[5][1]) in strpairs)) for x, y in zip(ra, rb))
    da = {(s['seg'], s['name']): s for s in sa if s['seg'] != '__DWARF'}
    db = {(s['seg'], s['name']): s for s in sb if s['seg'] != '__DWARF'}
    diffs = []
    for k in sorted(set(da) | set(db)):
        if k not in da or k not in db:
            diffs.append('section %s,%s only in %s' % (k[0], k[1], 'head' if k in db else 'base'))
            continue
        a, b = da[k], db[k]
        rel_a = [r[:5] + (tn(sya)(r[5]),) for r in a['rel']]
        rel_b = [r[:5] + ((syb.get(r[5]) or r[5]),) for r in b['rel']]     # the head side is never renamed (chains)
        if a['data'] == b['data'] and rels_eq(rel_a, rel_b):
            continue
        if strpairs and k == ('__TEXT', '__cstring') and rels_eq(rel_a, rel_b) and cstring_equal_modulo(a['data'], b['data'], strpairs):
            continue
        idx_a = sa.index(a) + 1
        idx_b = sb.index(b) + 1
        fa = sym_ranges(ya, idx_a, a)
        fb = sym_ranges(yb, idx_b, b)
        reported = False
        if fa and fb:
            ma = {rn(n): (lo, hi) for n, lo, hi in fa}
            mb = {n: (lo, hi) for n, lo, hi in fb}
            for n in sorted(set(ma) | set(mb)):
                if n not in ma or n not in mb:
                    diffs.append('%s,%s: symbol %s only in %s' % (k[0], k[1], n, 'head' if n in mb else 'base'))
                    reported = True
                    continue
                (la, ha), (lb, hb) = ma[n], mb[n]
                ca, cb = a['data'][la - a['addr']:ha - a['addr']], b['data'][lb - b['addr']:hb - b['addr']]
                ra = [(r[0] - (la - a['addr']),) + r[1:] for r in rel_a if la - a['addr'] <= r[0] < ha - a['addr']]
                rb = [(r[0] - (lb - b['addr']),) + r[1:] for r in rel_b if lb - b['addr'] <= r[0] < hb - b['addr']]
                if ca != cb or not rels_eq(ra, rb):
                    what = []
                    if len(ca) != len(cb):
                        what.append('size %d -> %d' % (len(ca), len(cb)))
                    elif ca != cb:
                        first = next(i for i in range(len(ca)) if ca[i] != cb[i])
                        what.append('%d bytes differ, first at +0x%X' % (sum(x != y for x, y in zip(ca, cb)), first))
                    if not rels_eq(ra, rb):
                        bad = next(((x, y) for x, y in zip(ra, rb) if not rels_eq([x], [y])), None)
                        what.append('relocations differ (%d vs %d)%s' % (len(ra), len(rb), (': %s -> %s' % (bad[0][5], bad[1][5])) if bad else ''))
                    diffs.append('%s,%s: %s: %s' % (k[0], k[1], n, '; '.join(what)))
                    reported = True
        if not reported:
            what = 'size %d -> %d' % (a['size'], b['size']) if a['size'] != b['size'] else 'contents/relocations differ'
            diffs.append('%s,%s: %s' % (k[0], k[1], what))
    return diffs


def sym_ranges(syms, sect_index, s):
    """[(name, lo, hi)] of the defined symbols of one section, by address"""
    pts = sorted({(y['value'], y['name']) for y in syms if (y['type'] & 0x0E) == 0x0E and y['sect'] == sect_index
                  and not y['name'].startswith(('ltmp', 'l_', 'L'))})
    out = []
    for i, (v, n) in enumerate(pts):
        hi = pts[i + 1][0] if i + 1 < len(pts) else s['addr'] + s['size']
        out.append((n, v, hi))
    return out


# ---------------------------------------------------------------- compile ----------------------------------
FALLBACK = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
            '-I@TREE@/ported/rt', '-I@TREE@/ported', '-I@TREE@/core', '-I@TREE@/boot', '-I@TREE@']


STRICT_LINES = False


def compile_one(src, flags, tree, build, out, unit_token=False):
    f = [x.replace('@TREE@', tree).replace('@BUILD@', build) for x in flags]
    if not STRICT_LINES:   # __LINE__ only feeds the stub/check reports (GC_STUB, GC_CHECK): a moved line is no change
        f += ['-Wno-builtin-macro-redefined', '-D__LINE__=0']
    pm = ['-ffile-prefix-map=%s=/TREE' % tree, '-ffile-prefix-map=%s=/BUILD' % build,
          '-ffile-prefix-map=%s=/ROOT' % ROOT, '-fdebug-prefix-map=%s=/TREE' % tree]
    if unit_token:   # a moved file (--layout): its own path (the __FILE__ of GC_STUB / gc_stub_note) is one token in
        pm.append('-ffile-prefix-map=%s=/UNIT' % src)   # both trees (the longer, more specific prefix map wins)
    r = subprocess.run(['cc'] + f + pm + ['-c', src, '-o', out], capture_output=True, text=True, cwd=tree)
    return r.returncode, r.stderr


def main():
    ap = argparse.ArgumentParser(description='G-obj: identical object code between two versions of a game tree')
    ap.add_argument('files', nargs='*')
    ap.add_argument('--base', default=None, help='base tree: a directory (relative to the repo root), instead of a revision')
    ap.add_argument('--head', default='game')
    ap.add_argument('--base-rev', help='base = the head tree (default game) at this git revision (default: the merge base of HEAD and main)')
    ap.add_argument('--renames', help='TSV old<TAB>new: function renames to pair in the report')
    ap.add_argument('-j', type=int, default=5)
    ap.add_argument('-v', action='store_true')
    ap.add_argument('--keep', help='keep the work dir (objects) here')
    ap.add_argument('--allow-unchecked', action='store_true')
    ap.add_argument('--all', action='store_true', help='compare every production unit, changed or not')
    ap.add_argument('--strict-lines', action='store_true', help='keep __LINE__ (a moved GC_STUB line is a difference)')
    ap.add_argument('--layout', help='old->new path map of a layout move (default tools/refactor/layout_map.tsv, used '
                                     'automatically when base is in the porting-era layout and head in the subsystem one)')
    ap.add_argument('--path-renames', help='TSV old<TAB>new (game/-relative): source files renamed between the trees; '
                                           'units are paired through it')
    ap.add_argument('--string-renames', help='TSV old<TAB>new: C string literals that may differ (function names); '
                                             'the __cstring section must be equal modulo exactly these pairs')
    ap.add_argument('--json', help='write every compared unit (unit, flags kind, result, differences) and the base/head revisions here')
    ap.add_argument('--selftest', action='store_true', help='prove the gate on scratch copies of the head tree')
    a = ap.parse_args()
    global STRICT_LINES, STRPAIRS
    STRICT_LINES = a.strict_lines
    if a.string_renames:
        STRPAIRS = set()
        for l in open(a.string_renames):
            p = l.rstrip('\n').split('\t')
            if len(p) >= 2 and not l.startswith('#'):
                STRPAIRS.add((p[0], p[1]))
    if a.selftest:
        sys.exit(selftest(a))

    tmp = os.path.abspath(a.keep) if a.keep else tempfile.mkdtemp(prefix='gobj.')
    os.makedirs(tmp, exist_ok=True)
    try:
        head = os.path.abspath(os.path.join(ROOT, a.head))
        if a.base:
            base = os.path.abspath(os.path.join(ROOT, a.base))
        else:
            rev = a.base_rev or merge_base()
            a.rev_resolved = subprocess.run(['git', '-C', ROOT, 'rev-parse', rev], capture_output=True, text=True).stdout.strip() or rev
            print('G-obj: base = %s at %s' % (os.path.relpath(head, ROOT), rev), file=sys.stderr)
            base = export_rev(rev, os.path.relpath(head, ROOT), os.path.join(tmp, 'base'))
        layout_of = lambda t: 'old' if os.path.isdir(os.path.join(t, 'ported')) else (
            'new' if os.path.isfile(os.path.join(t, 'runtime', 'pp_rt.h')) else None)
        for t in (base, head):
            if not layout_of(t):
                die('no game tree at %s' % t)
        if layout_of(base) != layout_of(head):
            if layout_of(base) != 'old':
                die('a layout move goes from the porting-era layout (base) to the subsystem layout (head)')
            a.layout = a.layout or os.path.join(HERE, 'layout_map.tsv')
        elif a.layout:
            die('--layout: base and head are in the same layout')
        renames = {}
        if a.renames:
            for l in open(a.renames):
                p = l.rstrip('\n').split('\t')
                if len(p) >= 2 and not l.startswith('#'):
                    renames[p[0]] = p[1]
        rc = run(a, base, head, tmp, renames)
    finally:
        if not a.keep:
            shutil.rmtree(tmp, ignore_errors=True)
    sys.exit(rc)


def show(p):
    r = os.path.realpath(ROOT)
    return os.path.relpath(p, r) if p.startswith(r + '/') else p


def run(a, base, head, tmp, renames):
    base, head, tmp = os.path.realpath(base), os.path.realpath(head), os.path.realpath(tmp)   # make prints real paths
    bb, hb = os.path.join(tmp, 'build-base'), os.path.join(tmp, 'build-head')
    env_b = dict(os.environ, GC_TREE=base)
    env_h = dict(os.environ, GC_TREE=head)
    with cf.ThreadPoolExecutor(2) as ex:
        fdb_b, fdb_h = ex.submit(make_db, base, bb, env_b), ex.submit(make_db, head, hb, env_h)
        dbb, dbh = fdb_b.result(), fdb_h.result()
    if a.layout:
        return run_layout(a, base, head, tmp, renames, bb, hb, dbb, dbh)
    fb, fh = tree_files(base), tree_files(head)
    # files renamed between the trees (the function rename of docs/140): base paths are re-keyed to their head paths, so a
    # renamed unit is compared with itself; the base source is still read from its old path
    to_base = {}
    if getattr(a, 'path_renames', None):
        pr = {}
        for l in open(a.path_renames):
            p = l.rstrip('\n').split('\t')
            if len(p) >= 2 and not l.startswith(('#', 'old\t')):
                pr[p[0]] = p[1]
        to_base = {v: k for k, v in pr.items()}
        dbb = {pr.get(k, k): v for k, v in dbb.items()}
        fb = {pr.get(k, k): v for k, v in fb.items()}
    if a.files:
        changed = set(x[len(os.path.basename(head)) + 1:] if x.startswith(os.path.basename(head) + '/') else x for x in a.files)
    else:
        changed = {k for k in set(fb) | set(fh) if k not in fb or k not in fh or digest(fb[k]) != digest(fh[k])}
    only = sorted(k for k in changed if (k in fb) != (k in fh))
    # the build itself: a unit compiled with other flags (a Makefile edit) is a difference on its own
    flagdiff = sorted(k for k in set(dbb) & set(dbh) if set(dbb[k]) != set(dbh[k]))
    unitonly = sorted(k for k in set(dbb) ^ set(dbh))
    # generated units: compared whenever their text differs
    for k in set(dbb) | set(dbh):
        if k.startswith('build:'):
            pa, pb = os.path.join(bb, k[6:]), os.path.join(hb, k[6:])
            if os.path.exists(pa) and os.path.exists(pb) and digest(pa) != digest(pb):
                changed.add(k)
    if a.all:
        units = set(dbb) | set(dbh)
    else:
        units = affected_units(head, hb, set(dbh), changed) | affected_units(base, bb, set(dbb), changed)
    # changed sources outside every production unit: fallback flags
    fallback = sorted(k for k in changed if k.endswith('.c') and k not in dbh and k not in dbb and k in fb and k in fh)
    jobs = []
    for k in sorted(units):
        fl = dict(dbb.get(k, {}))
        fl.update(dbh.get(k, {}))
        for flags, kind in sorted(fl.items()):
            jobs.append((k, flags, kind))
    for k in fallback:
        jobs.append((k, tuple(FALLBACK + ['-I@TREE@/' + os.path.dirname(k)]), 'fallback'))
    print('G-obj: production units: base %d, head %d (%s)' % (len(dbb), len(dbh), ', '.join(
        '%s %d' % (kd, sum(1 for v in dbh.values() if kd in v.values())) for kd in ('ported', 'lib', 'runner'))))
    print('G-obj: base %s, head %s: %d changed file(s), %d unit(s) to compare, %d compile pair(s)%s' % (
        show(base), show(head),
        len(changed), len(units) + len(fallback), len(jobs), (', files only in one tree: ' + ', '.join(only)) if only else ''))
    for k in only:
        print('DIFF      %s: only in %s' % (k, 'head' if k in fh else 'base'))
    for k in flagdiff:
        print('DIFF      %s: compiled with other flags: base %s / head %s' % (k, sorted(dbb[k].items()), sorted(dbh[k].items())))
    for k in unitonly:
        print('DIFF      %s: a production unit only in the %s build' % (k, 'head' if k in dbh else 'base'))
    only = only + flagdiff + unitonly

    def src_of(k, tree, build):
        if k.startswith('build:'):
            return os.path.join(build, k[6:])
        return os.path.join(tree, to_base.get(k, k) if tree == base else k)

    def one(i_job):
        i, (k, flags, kind) = i_job
        oa, ob = os.path.join(tmp, 'o', '%d.base.o' % i), os.path.join(tmp, 'o', '%d.head.o' % i)
        sa, sb = src_of(k, base, bb), src_of(k, head, hb)
        if not os.path.exists(sa) or not os.path.exists(sb):
            return (k, kind, 'DIFF', ['unit only in %s' % ('head' if os.path.exists(sb) else 'base')])
        ra, ea = compile_one(sa, flags, base, bb, oa)
        rb, eb = compile_one(sb, flags, head, hb, ob)
        if ra or rb:
            if kind == 'fallback':
                return (k, kind, 'UNCHECKED', ['does not compile alone with the fallback flags'])
            return (k, kind, 'ERROR', ['compile failed: base rc=%d head rc=%d' % (ra, rb), (ea or eb)[-800:]])
        d = compare_objects(oa, ob, renames, STRPAIRS)
        return (k, kind, 'DIFF' if d else 'SAME', d)

    os.makedirs(os.path.join(tmp, 'o'), exist_ok=True)
    res = []
    with cf.ThreadPoolExecutor(max(1, a.j)) as ex:
        for r in ex.map(one, enumerate(jobs)):
            res.append(r)
            if a.v or r[2] != 'SAME':
                print('%-9s %-8s %s' % (r[2], r[1], r[0]))
                for d in r[3]:
                    print('          ' + d)
    n = {s: sum(1 for r in res if r[2] == s) for s in ('SAME', 'DIFF', 'ERROR', 'UNCHECKED')}
    ndiff = n['DIFF'] + len(only)
    if getattr(a, 'json', None):
        import json
        with open(a.json, 'w') as f:
            json.dump({'base': show(base), 'head': show(head), 'base_rev': getattr(a, 'rev_resolved', None), 'renames': sorted(renames.items()),
                       'changed_files': sorted(changed), 'files_only_in_one_tree': only,
                       'units': [{'unit': r[0], 'kind': r[1], 'result': r[2], 'diffs': r[3]} for r in res]},
                      f, indent=1, sort_keys=True)
    verdict = 'FAIL' if ndiff or n['ERROR'] else ('UNCHECKED' if n['UNCHECKED'] and not a.allow_unchecked else 'PASS')
    print('%s G-obj: %d identical, %d different, %d compile errors, %d unchecked' % (
        verdict, n['SAME'], ndiff, n['ERROR'], n['UNCHECKED']))
    return {'PASS': 0, 'FAIL': 1, 'UNCHECKED': 3}[verdict] if not n['ERROR'] or ndiff else 2


def norm_iflags(flags):
    """a flag set without its include directories: the layout move changes -I by design (ported/rt -> runtime);
    what an include resolves to is proven by the object code itself"""
    return tuple(f for f in flags if not f.startswith('-I'))


def load_layout(path):
    """old tree-relative key -> new key, for the rows that keep a file (move, same) and the generated build files
    (@build/<p> -> build:<p> on the base side)"""
    mp, dele = {}, {}
    for l in open(path):
        if l.startswith('#') or l.startswith('old\t'):
            continue
        p = l.rstrip('\n').split('\t')
        if p[2] in ('move', 'same'):
            mp[p[0]] = p[1]
        elif p[2] == 'generated':   # the base build writes them under its port-library build dir (build:ported/...)
            mp['build:' + p[0][len('@build/'):]] = p[1]
            mp['build:ported/' + p[0][len('@build/'):]] = p[1]
        elif p[2] == 'delete':
            dele[p[0]] = p[3]
    return mp, dele


def run_layout(a, base, head, tmp, renames, bb, hb, dbb, dbh):
    """G-obj across a layout move (docs/133): every production unit of BASE (old layout) is paired with the unit of
    HEAD at its mapped path (tools/refactor/layout_map.tsv) and compared with each tree's own flags (equal up to
    include directories). Every unit is compared (the move touches every path). Also compiled and compared: the
    non-production .c files whose text changed (include-path edits of test drivers), with fallback flags."""
    mp, dele = load_layout(a.layout)
    to_new = lambda k: mp.get(k)
    # base: new key -> (base key, {normflags: flags}); head: new key -> {normflags: flags}
    B, H = {}, {}
    unmapped = []
    for k, fl in dbb.items():
        n = to_new(k)
        if n is None:
            unmapped.append(k)
            continue
        B.setdefault(n, (k, {}))
        for flags, kind in fl.items():
            B[n][1][norm_iflags(flags)] = (flags, kind)
    for k, fl in dbh.items():
        H.setdefault(k, {})
        for flags, kind in fl.items():
            H[k][norm_iflags(flags)] = (flags, kind)
    flagdiff = sorted(n for n in set(B) & set(H) if set(B[n][1]) != set(H[n]))
    unitonly = sorted(set(B) ^ set(H))
    jobs = []
    for n in sorted(set(B) & set(H)):
        k, bf = B[n]
        for nf in sorted(set(bf) & set(H[n])):
            jobs.append((n, k, bf[nf][0], H[n][nf][0], bf[nf][1]))
    nprod = len(jobs)
    npairs_base = sum(len(v) for v in dbb.values())
    # changed non-production C files (test drivers with include edits): fallback flags of each layout
    fb, fh = tree_files(base), tree_files(head)
    fallback = []
    for k, p in sorted(fb.items()):
        n = mp.get(k)
        if not k.endswith('.c') or n is None or n not in fh or k in dbb or n in dbh:
            continue
        if digest(p) != digest(fh[n]):
            fb_flags = tuple(FALLBACK + ['-I@TREE@/' + os.path.dirname(k)])
            fh_flags = tuple([f for f in FALLBACK if f not in ('-I@TREE@/ported/rt', '-I@TREE@/ported')] +
                             ['-I@TREE@/runtime', '-I@TREE@/' + os.path.dirname(n)])
            fallback.append((n, k, fb_flags, fh_flags, 'fallback'))
    jobs += fallback
    print('G-obj: layout move (%s): production units: base %d, head %d; compile pairs: base %d, paired %d; '
          '%d changed non-production C files (fallback flags)' % (
              show(a.layout), len(dbb), len(dbh), npairs_base, nprod, len(fallback)))
    for k in unmapped:
        print('DIFF      %s: a base production unit the layout map does not keep (%s)' % (
            k, 'deleted, kept: ' + dele[k] if k in dele else 'no row'))
    for n in flagdiff:
        print('DIFF      %s: compiled with other flags: base %s / head %s' % (n, sorted(B[n][1]), sorted(H[n])))
    for n in unitonly:
        print('DIFF      %s: a production unit only in the %s build' % (n, 'head' if n in H else 'base'))
    only = unmapped + flagdiff + unitonly

    def src_of(k, tree, build):
        return os.path.join(build, k[6:]) if k.startswith('build:') else os.path.join(tree, k)

    def one(i_job):
        i, (n, k, fl_b, fl_h, kind) = i_job
        oa, ob = os.path.join(tmp, 'o', '%d.base.o' % i), os.path.join(tmp, 'o', '%d.head.o' % i)
        sa, sb = src_of(k, base, bb), src_of(n, head, hb)
        ra, ea = compile_one(sa, fl_b, base, bb, oa, unit_token=True)
        rb, eb = compile_one(sb, fl_h, head, hb, ob, unit_token=True)
        if ra or rb:
            if kind == 'fallback':
                return (n, kind, 'UNCHECKED', ['does not compile alone with the fallback flags'])
            return (n, kind, 'ERROR', ['compile failed: base rc=%d head rc=%d' % (ra, rb), (ea or eb)[-800:]])
        d = compare_objects(oa, ob, renames)
        label = n if n == k else '%s (was %s)' % (n, k)
        if d and kind == 'fallback' and registry_drop_only(sa, sb):
            return (label, kind, 'DROPPED', ['a validation registry: only the entries of deleted duplicate ports went (and its count)'])
        return (label, kind, 'DIFF' if d else 'SAME', d)

    def registry_drop_only(sa, sb):
        """the head text is the base text without the lines naming the pp_info symbol of a deleted port, and with
        pp_registry_count lowered by as many entries"""
        defs = lambda p: re.findall(r'^const PPPortInfo (pp_info_\w+) =', open(p, errors='replace').read(), re.M)
        syms = set()
        for f in dele:
            p = os.path.join(base, f)
            if os.path.exists(p):
                syms.update(defs(p))
        # a deleted copy's symbol that a kept copy still defines stays registered
        syms -= {s for k, p in fh.items() if k.endswith('.c') for s in defs(p)}
        ta = [l for l in open(sa).read().split('\n') if not any(re.search(r'\b%s\b' % s, l) for s in syms)]
        tb = open(sb).read().split('\n')
        strip = lambda ls: [l for l in ls if 'pp_registry_count' not in l]
        return len(ta) < len(open(sa).read().split('\n')) and strip(ta) == strip(tb)

    os.makedirs(os.path.join(tmp, 'o'), exist_ok=True)
    res = []
    with cf.ThreadPoolExecutor(max(1, a.j)) as ex:
        for r in ex.map(one, enumerate(jobs)):
            res.append(r)
            if a.v or r[2] != 'SAME':
                print('%-9s %-8s %s' % (r[2], r[1], r[0]))
                for d in r[3]:
                    print('          ' + d)
    n = {s: sum(1 for r in res if r[2] == s) for s in ('SAME', 'DIFF', 'ERROR', 'UNCHECKED', 'DROPPED')}
    nsame_prod = sum(1 for r in res if r[2] == 'SAME' and r[1] != 'fallback')
    ndiff = n['DIFF'] + len(only)
    verdict = 'FAIL' if ndiff or n['ERROR'] or nprod != npairs_base else (
        'UNCHECKED' if n['UNCHECKED'] and not a.allow_unchecked else 'PASS')
    print('G-obj: production compile pairs identical: %d of %d (base had %d)' % (nsame_prod, nprod, npairs_base))
    print('%s G-obj: %d identical, %d different, %d compile errors, %d unchecked, %d validation registries that only '
          'lost the entries of deleted duplicates' % (verdict, n['SAME'], ndiff, n['ERROR'], n['UNCHECKED'], n['DROPPED']))
    return {'PASS': 0, 'FAIL': 1, 'UNCHECKED': 3}[verdict] if not n['ERROR'] or ndiff else 2


def selftest(a):
    """three scratch copies of the head tree (default game/) against the head tree itself, on input/input.c:
    identical copy -> PASS; comment / blank-line / whitespace / redundant-parenthesis edit -> PASS;
    one constant changed (the remap loop bound 19 -> 18) -> FAIL naming in_read_pads' function."""
    head = os.path.abspath(os.path.join(ROOT, a.head))
    name = os.path.basename(head)
    f = 'input/input.c'
    src = open(os.path.join(head, f)).read()
    edits = [
        ('identity', src, 0),
        ('cosmetic', '/* gobj selftest: a comment,\n   blank lines and spaces */\n\n\n' +
         src.replace('    return v;\n}', '    return (v);   /* redundant parentheses */\n}', 1)
            .replace('f32 neg = -scale;', 'f32  neg  =  (-(scale));', 1)
            .replace('for (u32 b = 0; b < 19; b++) {', 'for (u32 b = 0;  (b < 19);  b++)\n        {', 1), 0),
        ('semantic', src.replace('for (u32 b = 0; b < 19; b++) {', 'for (u32 b = 0; b < 18; b++) {', 1), 1),
    ]
    ok = True
    for label, text, want in edits:
        if label != 'identity' and text == src:
            print('selftest %s: the edit did not apply' % label)
            return 2
        tmp = tempfile.mkdtemp(prefix='gobj-selftest.')
        try:
            copy = os.path.join(tmp, 'tree')
            shutil.copytree(head, copy, symlinks=True)
            open(os.path.join(copy, f), 'w').write(text)
            troot = shadow_root(os.path.join(tmp, 'root'), name, copy)
            cmd = [sys.executable, os.path.abspath(__file__), '--base', a.base or a.head, '--head', troot, f]
            r = subprocess.run(cmd, capture_output=True, text=True)
            out = r.stdout + r.stderr
            got = r.returncode
            good = got == want and (want == 0 or re.search(r'__TEXT,__text: _\w+: ', out))
            ok = ok and bool(good)
            print('selftest %-9s expect rc %d, got %d: %s' % (label, want, got, 'ok' if good else 'WRONG'))
            for l in out.splitlines():
                if l.startswith(('DIFF', 'PASS', 'FAIL', '  ')) or 'G-obj:' in l:
                    print('    ' + l)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    print('%s G-obj selftest' % ('PASS' if ok else 'FAIL'))
    return 0 if ok else 1


if __name__ == '__main__':
    main()
