#!/usr/bin/env python3
"""tools/native/dc.py -- driver of tools/native/diffcheck (the per-function differential harness).

  tools/native/diffcheck [options] TARGET...        TARGET = a function name, a ROM address (0x800C9158) or a C file

Replays every recorded call of the function(s) against the (native) code in the tree and compares state, return value
and calls made (harness/dc_main.c). One command per function or per file; the exit status is 0 only when every function
passed every case.

  --tree DIR      the game tree to take the code from: `game` (default), or a scratch copy of it (a path)
  --cases DIR     recorded calls (tools/native/record_calls.py); default $DC_CASES, else $TMPDIR/native-cases
  --state FILE    native state module (C file, repeatable; dc_iface.h). Default: harness/state_native.c on the switched tree
                  (game/native/n64_ser.c exists); harness/state_identity.c, where the native state is the image itself
                  (runs the existing ports; the baseline of the harness), on a tree from before the switch or with --identity
  --src FILE      compile this file (tree-relative or absolute, repeatable) instead of the one the registry names
  --extra FILE    one more C file to compile in (repeatable), --cflags "..." extra compiler flags, -I DIR
  --lib [PATH]    the production library the code's direct callees run from (default: $DC_LIB, else
                  $GC_BUILD_DIR/ported/libgamecore_ported.a, else <build>/prod/ported/libgamecore_ported.a, built once with
                  make -C <tree>/runtime lib on the switched tree: minutes). --rebuild-lib builds it again.
                  Callees: ONE mechanism. The code under test is compiled with the callees named by the recorded call log
                  renamed to trampolines that log the call by ROM address and run the real callee from this library; the logged
                  sequence is compared with the recorded one (harness/dc_main.c). What else the code needs to link (the kernel
                  game/native/platform.c, game/core/os_shim.c, the pa_* files, shim tables, ...) is found from the undefined
                  symbols of the link and cached per target: no --extra needed.
  --build DIR     build directory (default $DC_BUILD, else $TMPDIR/native-diffcheck-build)
  -j N            check N functions at once (several targets)
  -v              list every case, -x stop at the first failing case, -t SEC the time limit of ONE case (default 20; not a
                  thread count: use -j for parallel functions)
  --json FILE     write the per-function results as JSON

Perturbed cases (the recorded calls alone rarely pin every branch):
  --perturb K     before checking, make K variants of every recorded call (one argument or entry word changed), run the
                  REFERENCE on them (the unconverted port: --ref-tree DIR, or --ref-rev REV, default REFERENCE_REV
                  c6757b7a8) and keep each variant whose callee calls match the recording as a new case under
                  <cases>/perturbed/. The native code is then checked against recorded and perturbed cases alike.
  --recorded-only leave the perturbed cases out
  --skip H,H..    leave out cases by their hash (printed on every CASE line), e.g. a perturbed case outside the function's domain

Mutation (a converted function keeps V3 only if the cases kill its mutants):
  --mutate        mutate the function's own code on executed lines (tools/port/mutate.py operators), rebuild, replay
                  the cases against every mutant; a mutant is killed when any case fails, crashes or times out
  --per N         mutants per function (default 8, as tools/port/mutgate.py)
  --archive       merge the result into tools/port/data/mutation/<part>.json, stamped with the source's sha256
                  (the shape tools/port/report.py reads; entries get "via": "native-diffcheck")
  --archive-dir D with --archive: use D instead of tools/port/data/mutation (for trying it out)
  --out FILE      write the mutation result JSON (default <build>/mutation.json)
"""
import argparse, concurrent.futures as cf, glob, hashlib, json, os, platform, re, shutil, struct, subprocess, sys, threading, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
sys.path.insert(0, os.path.join(ROOT, 'tools/refactor'))
HARN = os.path.join(HERE, 'harness')
sys.path.insert(0, HERE)
import dc_thunk
from callee_map import AddressIndex, callee_symbols, source_definitions, source_rank      # the one mapping of a ROM address to its C symbols (callee_symbols_check.py uses it too)
TMP = os.environ.get('TMPDIR', '/tmp').rstrip('/')
CC = os.environ.get('CC', 'cc')
BASE_FLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w']


def die(msg, rc=2):
    sys.stderr.write('diffcheck: %s\n' % msg)
    sys.exit(rc)


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def tree_path(t):
    t = t or 'game'
    p = t if os.path.isabs(t) else (os.path.join(os.getcwd(), t) if os.path.isdir(os.path.join(os.getcwd(), t, 'runtime')) else os.path.join(ROOT, t))
    p = os.path.realpath(p)
    if not os.path.exists(os.path.join(p, 'runtime/pp_rt.h')):
        die('%s is not a game tree (no runtime/pp_rt.h)' % p)
    return p


# ---- what a target is ---------------------------------------------------------------------------------------------

def native_tree(tree):
    """the switched tree (its functions are native): the typed record codec (native/records.c), or the serializer where it still lived in the tree
    (native/n64_ser.c, a reference tree from before the production split)"""
    return os.path.exists(os.path.join(tree, 'native/records.c')) or os.path.exists(os.path.join(tree, 'native/n64_ser.c'))

class NoSource(Exception):
    pass


def info_def(path, addr, text=None):
    """the registry entry of ROM address `addr` defined in `path` (`[static] [const] PPPortInfo <sym> = { "name", 0xADDR ...`): (symbol, is_static)
    or None. A static entry (an unconverted hand port of the reference tree: static const PPPortInfo e_x in its file) is reached by symbol: the
    harness includes the file into its glue unit."""
    if text is None:
        try:
            text = open(path, errors='replace').read()
        except OSError:
            return None
    m = re.search(r'(static\s+)?(?:const\s+)?PPPortInfo\s+(\w+)\s*=\s*\{\s*"[^"]*"\s*,\s*0x%08X' % addr, text, re.I)
    return (m.group(2), bool(m.group(1))) if m else None


def fn_def(path, name, text=None):
    """True when `path` defines the C function `name` (a non-static definition at the start of a line): the first way a hand-port target or callee is
    resolved. Its registry entry (info_def) is the second, and goes when the function is converted."""
    if text is None:
        try:
            text = open(path, errors='replace').read()
        except OSError:
            return False
    return bool(re.search(r'(?m)^(?!static)[A-Za-z_][\w \t\*]*[ \t\*](?:lib_|pp_)?%s\([^;{}]*\)\s*\{' % re.escape(name), text))


def e_table_entry(tree, addr, files=()):
    """a port of a boot table macro: a file of the boot lane lists it as `E(name, 0xADDR, "sig", 'r', handler)` under
    `#define E(nm, ...) static const PPPortInfo <prefix>##nm = ...` (boot/boot_libultra.c bl_, boot/boot_os.c bi_): (symbol, file) or None.
    The entry is static: the glue unit includes the file and reaches it by symbol."""
    cand = list(files) + sorted(glob.glob(os.path.join(tree, 'boot', '*.c')))
    seen = set()
    for f in cand:
        if f in seen or not os.path.exists(f) or f.endswith('_adapters.c'):
            continue
        seen.add(f)
        try:
            text = open(f, errors='replace').read()
        except OSError:
            continue
        dm = re.search(r'(?m)^#define E\(nm,[^)]*\)\s*static const PPPortInfo (\w*)##nm', text)
        em = re.search(r'(?m)^E\(\s*(\w+)\s*,\s*0x%08X[uU]?\s*,' % addr, text)
        if dm and em:
            return dm.group(1) + em.group(1), f
    return None


def static_unit(path):
    """the file the glue unit includes for a static entry of `path`: `path` itself, or the adapter file of its directory that #includes it into its own unit
    (render/render_adapters.c includes render/rdl_hud.c): including `path` alone would leave the adapter to be linked as well, with every symbol of `path`
    defined twice"""
    d = os.path.dirname(path)
    for f in sorted(glob.glob(os.path.join(d, '*_adapters.c'))):
        try:
            if re.search(r'(?m)^#include\s+"%s"' % re.escape(os.path.basename(path)), open(f, errors='replace').read()):
                return f
        except OSError:
            pass
    return path


_C_WORDS = set('void int char short long unsigned signed float double const volatile struct union enum inline static extern register restrict '
               'u8 u16 u32 u64 s8 s16 s32 s64 f32 f64 PPRet PPArg'.split())


def file_statics(path):
    """the file-scope static identifiers `path` defines or declares (functions, tables, entries): the names of the `static` declarations at column 0"""
    try:
        text = open(path, errors='replace').read()
    except OSError:
        return set()
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    got = set()
    for m in re.finditer(r'(?m)^static\b([^;={(]*?)\b([A-Za-z_]\w*)\s*(?:\(|\[|=|;)', text):
        if m.group(2) not in _C_WORDS:
            got.add(m.group(2))
    return got


def static_renames(units):
    """{unit: {name: renamed}} for the glue unit that #includes the static-entry `units` in this order: a file-scope static of a unit that an earlier unit
    has too is renamed in it (dcu<k>_<name>): one translation unit cannot hold two statics of one name (the reference's frontend files each have their own
    colour / show / text helpers and e_draw / e_text entries)"""
    seen, out, order = set(), {}, []
    for u in units:
        if u not in order:
            order.append(u)
    for k, u in enumerate(order):
        names = file_statics(u)
        clash = sorted(names & seen)
        if clash:
            out[u] = {n: 'dcu%d_%s' % (k, n) for n in clash}
        seen |= names
    return out


def entry_symbol(t):
    """the C symbol the harness starts the function under test from: the registry entry of a target that still has one (`pp_info_<name>`, whose thunk
    takes PPArg arguments: a hand port of an adapter lane, an unconverted port of the reference tree), else the entry generated from the function's own
    C definition (tools/native/dc_thunk.py; `dc_info_<symbol>`), or None. This is the ONLY place that names it: glue() takes the symbol from here
    (tools/native/README.md, "The harness without the registry thunks")."""
    if t.info:
        return t.info
    return t.thunk[1] if t.thunk else None


class Target:
    def __init__(self, addr, name):
        self.addr, self.name = addr, name
        self.src = None          # absolute path of the source holding the port
        self.info = None         # pp_info_<x> symbol (registry ports)
        self.adapter = None      # hand adapter file and key (hand ports)
        self.key = None
        self.origin = None
        self.static_inc = None   # a file whose static registry entry is the target's: included into the glue unit instead of linked
        self.sym = None          # the C symbol of a native function that has no registry entry (the harness generates one: dc_thunk.py)
        self.thunk = None        # (source of the generated entry, its PPPortInfo symbol, signature, return kind)
        self.includes = []       # the #include lines of the source, for the generated entry
        self.gen_args = None     # the arguments of dc_thunk.gen that made the entry (Build.glue makes it again with the types the glue unit cannot see left out)

    def __repr__(self):
        return '%s 0x%08X' % (self.name, self.addr)


class Index(AddressIndex):
    """AddressIndex (tools/native/callee_map.py: name <-> ROM address, the registry manifest, where each address is implemented) plus the
    targets of the harness"""

    @property
    def native(self):
        """the switched tree: its functions are native and have no registry thunk"""
        return native_tree(self.tree)

    def direct_target(self, addr):
        """the Target of a native function that is started by its own C symbol, or None when the address has a registry entry (an adapter lane's table, a
        PPPortInfo row in its file) or no source defining a function for it. The file: the sources whose `ROM:` header names the address, then the
        manifest's; the symbol: the name of the address (manifest, level table, the identifiers after `ROM: 0xADDR`) as it is, `pp_<name>` or `lib_<name>`.
        Raises NoSource when the function is found and the harness cannot marshal its parameters."""
        files = self.rom_index().get(addr, [])
        m = self.manifest.get(addr)
        names = []
        for n in ([m['name']] if m else []) + [x.strip() for x in self.addrs.get(addr, '').split(' / ')] + sorted(self.rom_aliases().get(addr, [])):
            if n and re.fullmatch(r'[A-Za-z_]\w*', n) and n not in names:
                names.append(n)
        hand_entry = any(os.path.exists(os.path.join(HARN, 'entries', sy + '.c')) for n in names for sy in (n, 'pp_' + n, 'lib_' + n))
        if any(f.endswith('_adapters.c') for f in files) and not hand_entry:
            return None         # an adapter lane's table starts the function, unless the harness has a hand entry for it (entries/README)
        adapters = [f for f in files if f.endswith('_adapters.c')]
        files = [f for f in files if not f.endswith('_adapters.c')]
        files = [f for f in files if os.path.exists(f) and '/runtime/shims/' not in f.replace(os.sep, '/') and '/harness/shims/' not in f.replace(os.sep, '/')]   # the registry thunks (runtime/shims of a reference tree, tools/native/harness/shims here) list the addresses of typed routines that live in their own files
        if m:
            f = os.path.join(self.tree, re.sub(r'^game/', '', m['src']))
            if os.path.exists(f) and f not in files:
                files.append(f)
        for f in files:
            try:
                text = open(f, errors='replace').read()
            except OSError:
                continue
            if info_def(f, addr, text) and not any(os.path.exists(os.path.join(HARN, 'entries', sy + '.c')) for n in names for sy in (n, 'pp_' + n, 'lib_' + n)):
                return None         # a registry row starts the function, unless the harness has a hand entry for it (entries/README)
            for n in names:
                for sym in (n, 'pp_' + n, 'lib_' + n):
                    d = dc_thunk.find_definition(text, sym)
                    if not d:
                        continue
                    t = Target(addr, m['name'] if m else names[0])     # the function's own name (an alias of the `ROM:` line only finds its C symbol: osCreateScheduler is bs_create_scheduler)
                    t.src, t.sym, t.origin, t.includes = f, sym, 'n', dc_thunk.includes_of(text)
                    sig = m['sig'] if m else None
                    hand = os.path.join(HARN, 'entries', sym + '.c')
                    if os.path.exists(hand):          # a hand entry: the function's native parameters are not its registry arguments (harness/entries/README)
                        t.thunk = (open(hand).read(), 'dc_info_' + sym, None, None)
                        for ad_ in adapters:        # an adapter file that #includes the source compiles it into its own unit (render_adapters.c: rdl_hud.c): that unit is the code under test
                            if any(os.path.realpath(os.path.join(d_, x_)) == os.path.realpath(f) for x_ in re.findall(r'(?m)^#include\s+"([^"]+\.c)"', open(ad_, errors='replace').read()) for d_ in (self.tree, os.path.dirname(ad_))):
                                t.src = ad_
                        return t
                    d2 = dc_thunk.find_definition(text, sym + '_at')      # a variant that takes the N64 address (the thunk's own helper: thunk_words.h) runs for the entry
                    if d2:
                        sym, d = sym + '_at', d2
                        t.sym = sym
                    try:
                        hd = header_directives(f)       # `dc-pre: STATEMENT` runs before the call, `dc-include: "header.h"` names the header it needs (dc_headers.tsv)
                        pre = '\n'.join(m_.group(1).strip() for m_ in re.finditer(r'dc-pre:\s*([^;\n]*;)', hd))
                        for m_ in re.finditer(r'dc-include:\s*("[^"]*"|<[^>]*>)', hd):
                            inc = '#include %s' % m_.group(1).strip()
                            if inc not in t.includes:
                                t.includes.append(inc)
                        t.gen_args = (t.name, addr, sym, d[0], d[1], dc_thunk.sid_names(self.tree), len(sig) if sig is not None else None, pre, dc_thunk.record_names(self.tree), dc_thunk.fnptr_typedefs(self.tree, text))
                        gen = dc_thunk.gen(*t.gen_args)
                    except dc_thunk.Unsupported as e:
                        raise NoSource('0x%08X (%s): the harness cannot generate the entry of %s (%s): %s' % (addr, t.name, sym, os.path.relpath(f, ROOT), e))
                    t.thunk = gen
                    return t
        return None

    def target(self, addr, origin=None, hand_src=None):
        """origin: which implementation the recording ran ('g'/'o' registry port, 'h' hand port); None = the manifest's"""
        if self.native:
            t = self.direct_target(addr)
            if t:
                return t
        name = self.addrs.get(addr, '0x%08X' % addr)
        t = Target(addr, name)
        m = self.manifest.get(addr)
        files = self.rom_index().get(addr, [])
        if origin == 'h' and hand_src:    # several hand ports of one address exist: the recorded one is named by its registering file
            reg = os.path.join(self.tree, re.sub(r'^game/', '', hand_src))
            if os.path.basename(reg) in ('boot_adapters.c', 'hand_adapters.c') or not re.search(r'hand_\w+_register', open(reg, errors='replace').read() if os.path.exists(reg) else ''):
                # a built-in table: the harness has a registry entry only where the port has been converted (its own file holds
                # pp_info_<name> for this address)
                own = [f for f in files if not f.endswith('_adapters.c') and os.path.exists(f) and (fn_def(f, name) or info_def(f, addr))]
                if not own:
                    # the boot table of the reference tree (game/boot/boot_adapters.c) defines its entries with `E(name, 0xADDR, "sig", 'r', thunk)`:
                    # `static const PPPortInfo hb_<name>`, reached by symbol from the glue unit that includes the table, like any static entry
                    tab = os.path.join(self.tree, re.sub(r'^game/', '', hand_src.split()[0]))
                    em = re.search(r'^E\(\s*(\w+)\s*,\s*0x%08X[uU]?\s*,' % addr, open(tab, errors='replace').read(), re.M) if os.path.exists(tab) else None
                    if em:
                        # the entry's symbol prefix is the table's own (`#define E(nm, ...) static const PPPortInfo hb_##nm`: hb_ boot_adapters.c, bl_
                        # boot_libultra.c, bi_ boot_os.c, bp_ boot_pfs.c, hi_ boot_inflate.c)
                        pm = re.search(r'#define\s+E\([^)]*\)\s+static\s+const\s+PPPortInfo\s+(\w+?)##', open(tab, errors='replace').read())
                        t.origin, t.src, t.info, t.static_inc = 'h', tab, (pm.group(1) if pm else 'hb_') + em.group(1), tab
                        return t
                    raise NoSource('0x%08X (%s): the recording ran the hand port registered by %s, a built-in table, and no source file of %s defines the C function %s or a registry entry (PPPortInfo, static or not) for the address' % (addr, name, hand_src, self.tree, name))
                files = own
            else:
                files = [reg] + [f for f in files if f != reg and not f.endswith('_adapters.c')]
        if origin == 'h' and m:       # production runs the hand port when both exist (hand > registry): that is the one recorded
            ad = [f for f in files if f.endswith('_adapters.c')]
            if not ad:
                raise NoSource('0x%08X (%s): the recording ran a hand port that has no *_adapters.c file in the tree (registered by a built-in table: boot_adapters.c, hand_adapters.c)' % (addr, name))
            m = None
        if m:
            t.name, t.origin = m['name'], m['origin']
            s = m['src']
            s = s[5:] if s.startswith('game/') else s
            t.src = os.path.join(self.tree, s)
            if not os.path.exists(t.src):     # a manifest row whose file was deleted: reported as NOSRC for the address, the rest of the run goes on
                raise NoSource('0x%08X (%s): runtime/manifest.tsv names %s, which does not exist in %s' % (addr, t.name, m['src'], self.tree))
        elif files:
            ad = [f for f in files if f.endswith('_adapters.c')]
            plain = [f for f in files if not f.endswith('_adapters.c')]
            # several files name the address in their `ROM:` lines: the one that holds its registry entry comes first (the reference's pak_dirty_mark
            # 0x800A1DD4 is a C function of modes/pak.c, and the static entry e_dmark of frontend/fe10_ptpak.c is what the game registers and runs)
            plain.sort(key=lambda f: 0 if info_def(f, addr) else 1)
            t.origin = 'h'
            t.src = plain[0] if plain else None
            if ad:
                t.adapter = ad[0]
                t.key = re.sub(r'_adapters\.c$', '', os.path.basename(ad[0]))
        if not t.src and not t.adapter:
            em_ = e_table_entry(self.tree, addr)
            if em_:         # a port of a boot table macro with no ROM header line of its own (boot_os.c: __osSiRawStartDma)
                t.origin, t.src, t.info, t.static_inc = 'h', em_[1], em_[0], em_[1]
                return t
            raise NoSource('no source implements 0x%08X (%s) in %s' % (addr, name, self.tree))
        if t.origin == 'h' and not t.adapter and t.src and os.path.exists(t.src):
            # a converted hand port keeps its registry entry (pp_info_<name>, thunk) in its own file: the adapter table of its
            # lane lists that symbol, or (a port of a built-in table) the entry is the harness's only registry entry for it
            txt = open(t.src, errors='replace').read()
            mm = info_def(t.src, addr, txt)
            if mm and mm[1]:            # a static entry: reached by symbol from the glue unit that includes the file
                t.info, t.static_inc = mm[0], t.src
            elif mm:
                for dp, dn, fn in os.walk(self.tree):
                    dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures')]
                    for f in fn:
                        if f.endswith('_adapters.c') and f not in ('hand_adapters.c', 'boot_adapters.c'):
                            ap = os.path.join(dp, f)
                            body = open(ap, errors='replace').read()
                            if re.search(r'hand_\w+_register', body) and re.search(r'\b%s\b' % mm[0], body):
                                t.adapter, t.key = ap, re.sub(r'_adapters\.c$', '', f)
                if not t.adapter:
                    t.info = mm[0]
        if t.origin == 'h' and not t.adapter and not t.info:
            # a port of a built-in table: the table's file lists it as `H("name", 0xADDR, "sig", 'r', handler)`, which defines `static const PPPortInfo hi_<handler>`
            # (reached by symbol from the glue unit that includes the file, like any static entry). Looked up before the check below: in the reference tree a
            # built-in port's C function is defined in its own file too (race_passed_checkpoint in race/race.c), and the table entry is what starts it
            for tb in ('hand_adapters.c', 'boot_adapters.c'):
                tp = os.path.join(self.tree, 'runtime', tb)
                if os.path.exists(tp):
                    hm = re.search(r'^H\("[^"]*",\s*0x%08X[uU]?\s*,\s*"[^"]*"\s*,\s*\'.\'\s*,\s*(\w+)\)' % addr, open(tp, errors='replace').read(), re.M)
                    if hm:
                        t.info, t.static_inc = 'hi_' + hm.group(1), tp
                        break
        if t.origin == 'h' and not t.adapter and not t.info and t.src and fn_def(t.src, name):
            raise NoSource('0x%08X (%s): %s defines the C function, but its registry entry was removed with the conversion and the harness starts a function through entry_symbol(); see tools/native/README.md, "The harness without the registry thunks"' % (addr, name, os.path.relpath(t.src, ROOT)))
        if t.origin == 'h' and not t.adapter and not t.info:
            em_ = e_table_entry(self.tree, addr, [t.src] if t.src else [])
            if em_:         # a port of a boot table macro (boot_libultra.c `E(osContInit, ...)`)
                t.info, t.static_inc = em_
        if t.origin == 'h' and not t.adapter and not t.info:
            raise NoSource('0x%08X (%s): a hand port with no *_adapters.c file (registered by a built-in table: boot_adapters.c, hand_adapters.c); the harness has no registry entry for it' % (addr, name))
        if t.src and t.origin != 'h':
            txt = open(t.src, errors='replace').read()
            mm = info_def(t.src, addr, txt)
            if mm:
                t.info = mm[0]
                if mm[1]:
                    t.static_inc = t.src
            elif m:
                t.info = 'pp_info_' + m['name']
        return t


def resolve(idx, spec):
    """a spec is a function name, a ROM address or a source file: -> [Target]"""
    if re.fullmatch(r'(0x)?[0-9A-Fa-f]{8}', spec):
        return [idx.target(int(spec, 16))]
    cand = [spec, os.path.join(idx.tree, spec), os.path.join(ROOT, spec), os.path.join(idx.tree, re.sub(r'^game/', '', spec))]
    for c in cand:
        if os.path.isfile(c):
            c = os.path.realpath(c)
            addrs = [a for a, fs in idx.rom_index().items() if any(os.path.realpath(f) == c for f in fs)]
            addrs += [a for a, m in idx.manifest.items()
                      if os.path.realpath(os.path.join(idx.tree, re.sub(r'^game/', '', m['src']))) == c and a not in addrs]
            if not addrs:
                die('%s holds no function with a ROM address (header `ROM: 0x...`)' % spec)
            return [idx.target(a) for a in sorted(addrs)]
    if spec in idx.names:
        return [idx.target(idx.names[spec])]
    for a, m in idx.manifest.items():
        if m['name'] == spec:
            return [idx.target(a)]
    for a, al in sorted(idx.rom_aliases().items()):     # the name a source's `ROM: 0xADDR name` header gives (a native name: pak_error_box_show of pak_error_box)
        if spec in al:
            return [idx.target(a)]
    die('%s: not a function name, ROM address or file' % spec)


# ---- build --------------------------------------------------------------------------------------------------------
class Build:
    def __init__(self, a, tree, targets):
        self.a, self.tree, self.targets = a, tree, targets
        self.root = os.path.abspath(a.build or os.environ.get('DC_BUILD') or os.path.join(TMP, 'native-diffcheck-build'))
        os.makedirs(self.root, exist_ok=True)
        self.flags = BASE_FLAGS + ['-I', os.path.join(tree, 'runtime'), '-I', os.path.join(tree, 'core'), '-I', tree, '-I', HARN]
        for d in a.I:
            self.flags += ['-I', d]
        self.flags += a.cflags.split()
        self.tag = hashlib.sha1((tree + '|' + ' '.join(self.flags)).encode()).hexdigest()[:8]
        self.dir = os.path.join(self.root, self.tag)
        os.makedirs(self.dir, exist_ok=True)
        self.wrap, self.wrap_srcs, self.wrap_flags, self.wrap_obj = {}, set(), [], None   # real callees, traced by symbol (enable_wrap)
        self.same_tu = {}       # source -> {symbol: ROM address}: recorded callees defined in the compiled source itself (enable_wrap, same_tu_source)

    _lock = threading.Lock()
    _plocks = {}
    _syms = None
    _funcs = None

    def sym_src(self, sym):
        """the source of the tree that defines the symbol `sym` (a function, a registry entry `PPPortInfo sym = ...` or a global variable at the start
        of a line), for the link: the files a function under test needs besides the production library are found from the undefined symbols of the
        link, not given by hand. Several definitions: the platform code (game/native) first, then anything but the host core (game/core), then by path."""
        if Build._funcs is None or Build._funcs[0] != self.tree:
            Build._funcs = (self.tree, source_definitions(self.tree))
        c = Build._funcs[1].get(sym, [])
        if not c:
            return None
        return sorted(c, key=source_rank)[0]

    def info_src(self, sym):
        """the source file of the tree that defines the registry entry `sym` (PPPortInfo pp_info_<name> = ...)"""
        if Build._syms is None or Build._syms[0] != self.tree:
            m = {}
            for dp, dn, fn in os.walk(self.tree):
                dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures')]
                for f in fn:
                    if f.endswith('.c') and not f.endswith('_adapters.c'):
                        p = os.path.join(dp, f)
                        try:
                            body = open(p, errors='replace').read()
                        except OSError:
                            continue
                        for mm in re.finditer(r'PPPortInfo\s+(pp_info_\w+)\s*=\s*\{[^}]*,\s*\'h\'\s*\}', body):
                            m[mm.group(1)] = p
            Build._syms = (self.tree, m)
        return Build._syms[1].get(sym)

    def obj(self, src, extra=(), tag=''):
        with Build._lock:
            lk = Build._plocks.setdefault((src, tag), threading.Lock())
        with lk:
            return self._obj(src, extra, tag)

    def _obj(self, src, extra=(), tag=''):
        base = re.sub(r'[^A-Za-z0-9_.]', '_', os.path.relpath(src, '/')) + tag
        fl = self.flags + ['-I', os.path.dirname(src)] + list(extra)
        cc_src = src
        if self.wrap_flags and src in self.wrap_srcs:       # the callees of the function under test are renamed to their trampolines
            own_ = self.same_tu.get(src) or {}
            # a callee this source defines itself is renamed by the copy (same_tu_source), not by the command line: the macro would also rename its
            # declaration in a header (lib.h's lib_guMtxIdentF for gu.c) into a second, conflicting declaration of the trampoline
            wf_ = [f_ for f_ in self.wrap_flags if not any(f_.startswith('-D%s(' % sy) or f_.startswith('-D%s=' % sy) for sy in own_)]
            fl += wf_
            base += '.w' + hashlib.sha1(' '.join(wf_).encode()).hexdigest()[:8]
        if self.same_tu.get(src) and src in self.wrap_srcs:     # callees defined in this source: compiled from a copy whose calls of them go through their trampolines
            cc_src = self.same_tu_source(src, self.same_tu[src])
            base += '.s' + os.path.basename(cc_src)[len('dc_same_'):-2]
        o = os.path.join(self.dir, base + '.o')
        key = hashlib.sha1(' '.join(fl + [cc_src]).encode()).hexdigest()
        kf = o + '.key'
        ok = os.path.exists(o) and os.path.getmtime(o) >= os.path.getmtime(src) and os.path.exists(kf) and open(kf).read() == key
        if ok:                    # headers: rebuild when any header of the tree is newer
            ok = os.path.getmtime(o) >= self.hdr_mtime()
        if not ok:
            r = sh([CC] + fl + ['-c', cc_src, '-o', o])
            if r.returncode:
                die('compile failed: %s\n%s' % (src, r.stderr[-3000:]), 1)
            open(kf, 'w').write(key)
        return o

    _hm = None

    def hdr_mtime(self):
        if Build._hm is None:
            m = 0
            for d in (os.path.join(self.tree, 'runtime'), os.path.join(self.tree, 'core'), self.tree, HARN):
                for f in glob.glob(os.path.join(d, '*.h')):
                    m = max(m, os.path.getmtime(f))
            # every header of the tree's subsystems (native/types.h, native/loaders/*.h, render/*.h, ...) and of the harness entries: a cached object
            # is older than a header it may include
            for f in glob.glob(os.path.join(self.tree, '**', '*.h'), recursive=True) + glob.glob(os.path.join(HARN, '**', '*.h'), recursive=True):
                m = max(m, os.path.getmtime(f))
            for d in self.a.I:
                for f in glob.glob(os.path.join(d, '*.h')):
                    m = max(m, os.path.getmtime(f))
            Build._hm = m
        return Build._hm

    def glue(self, targets):
        """dc_targets.c: the registry entries of the targets (dc_find) and the registry pp_registry.c needs. pp_registry holds the linked entries
        (sorted by address, as pp_lookup's binary search wants): the harness dispatches by dc_find, but code of the reference asks pp_lookup for a
        callee's signature (the battle code's bx_ext_invoke marshals its calls of the main image by it: with an empty registry every call was taken
        as "iiii", so float arguments and the fifth to eighth arguments were lost)"""
        L = ['#include "pp_rt.h"', '#if __has_include("runtime/pp_registry.h")', '#include "runtime/pp_registry.h"', '#endif']   # PPPortInfo (it left pp_rt.h; the reference tree's has it)
        reg, keys, addrs = [], [], {}
        ren = static_renames([static_unit(t.static_inc) for t in targets if t.static_inc])
        for t in targets:
            ent = entry_symbol(t)
            if t.thunk and not t.info:        # the entry generated from the native function's definition (dc_thunk.py): in this unit, with the includes of the source
                for inc in ['#include "native/types.h"'] + t.includes:
                    if inc not in L:
                        L.append(inc)
                if '#include "dc_thunk.h"' not in L:
                    L.append('#include "dc_thunk.h"')
                L.append(self.checked_thunk(t)); reg.append('&%s' % ent); addrs.setdefault(t.addr, '&%s' % ent)
            elif t.static_inc:      # a static entry: the file is part of this unit (exe() does not compile it again), once for all its entries; a built-in
                # table that holds the entries of several targets (hand_adapters.c) is included once. A unit whose file-scope statics have the names of
                # an earlier unit's (the reference's fe10_*.c: colour, show, text, e_draw, ...) is included with them renamed (static_renames), and its
                # entry is the renamed symbol.
                u = static_unit(t.static_inc)
                defs = ren.get(u, {})
                ent = defs.get(ent, ent)
                if '#include "%s"' % u not in L:
                    L.extend('#define %s %s' % kv for kv in sorted(defs.items()))
                    L.append('#include "%s"' % u)
                    L.extend('#undef %s' % k for k in sorted(defs))
                reg.append('&%s' % ent); addrs.setdefault(t.addr, '&%s' % ent)
            elif ent:
                L.append('extern const PPPortInfo %s;' % ent); reg.append('&%s' % ent); addrs.setdefault(t.addr, '&%s' % ent)
            elif t.key and t.key not in keys:
                keys.append(t.key)
        # the callees a target declares `dc-direct:` are linked with it; their registry entries are known too, so a registry call that a direct callee
        # makes into another converted function (not in the target's recorded calls) can run that function for real (dc_main.c: dc_unported_call)
        seen = set(entry_symbol(t) for t in targets if entry_symbol(t))
        for t in targets:
            for f in DIRECT_FILES.get(t.addr, []):
                fp = os.path.join(self.tree, f)
                try:
                    body = open(fp, errors='replace').read()
                except OSError:
                    continue
                for sym, ad in re.findall(r'(?m)^const PPPortInfo (pp_info_\w+)\s*=\s*\{\s*"[^"]*"\s*,\s*(0x[0-9A-Fa-f]+)', body):
                    if sym not in seen:
                        seen.add(sym)
                        L.append('extern const PPPortInfo %s;' % sym)
                        reg.append('&%s' % sym)
                        addrs.setdefault(int(ad.rstrip('uU'), 16), '&%s' % sym)
        srt = [addrs[x] for x in sorted(addrs)]
        L.append('const PPPortInfo *const pp_registry[] = { %s };' % (', '.join(srt) if srt else '0'))
        L.append('const int pp_registry_count = %d;' % len(srt))
        for k in keys:
            L.append('const PPPortInfo *const *hand_%s_register(void);' % k)
        L.append('const PPPortInfo *dc_find(u32 addr) {')
        L.append('    static const PPPortInfo *const reg[] = { %s0 };' % ''.join(r + ', ' for r in reg))
        L.append('    for (int i = 0; reg[i]; i++) if (reg[i]->addr == addr) return reg[i];')
        for k in keys:
            L.append('    { const PPPortInfo *const *h = hand_%s_register(); for (int i = 0; h && h[i]; i++) if (h[i]->addr == addr) return h[i]; }' % k)
        L.append('    return 0;\n}')
        p = os.path.join(self.dir, 'dc_targets_%s.c' % hashlib.sha1('\n'.join(L).encode()).hexdigest()[:10])
        if not os.path.exists(p):
            open(p, 'w').write('\n'.join(L) + '\n')
        return p

    _thunks = {}

    def checked_thunk(self, t):
        """the source of the target's generated entry, made to compile in the glue unit: a type that the unit cannot see (declared inside the source file)
        turns the parameters that use it into `void *` / `s32` and the entry is generated again"""
        if t.gen_args is None:
            return t.thunk[0]
        key = (t.src, t.sym, t.addr)
        if key in Build._thunks:
            return Build._thunks[key]
        opaque = set()
        text = t.thunk[0]
        for _ in range(6):
            try:
                text = dc_thunk.gen(*t.gen_args, opaque=tuple(sorted(opaque)))[0]
            except dc_thunk.Unsupported as e:
                die('0x%08X (%s): %s' % (t.addr, t.name, e), 1)
            unit = '\n'.join(['#include "pp_rt.h"', '#include "native/types.h"'] + t.includes + ['#include "dc_thunk.h"', text])
            p = os.path.join(self.dir, 'dc_unit_%s.c' % hashlib.sha1(unit.encode()).hexdigest()[:12])
            open(p, 'w').write(unit)
            r = sh([CC] + self.flags + ['-I', os.path.dirname(t.src), '-fsyntax-only', p])
            os.unlink(p)
            missing = set(re.findall(r"unknown type name '(\w+)'", r.stderr)) - opaque
            if r.returncode == 0 or not missing:
                break
            opaque |= missing
        Build._thunks[key] = text
        return text

    def native_state(self):
        """1 when the state module is a native one (the tree is the switched tree, or --state names one): the code under test is native code"""
        a = self.a
        return bool(a.state) or (not a.identity and native_tree(self.tree))

    def states(self):
        a = self.a
        if a.state:
            return a.state
        if self.native_state():
            return [os.path.join(HARN, 'state_native.c'), self.ptr_roots_src()]
        return [os.path.join(HARN, 'state_identity.c')]

    def ptr_roots_src(self):
        """dc_ptr_roots.c: the pointer variables of the global state whose target is a record of the model (`T *name;` in native_layout.c with SID_T in
        types.h and a root row of pointer kind), for state_native.c, which makes the heap objects of the touched pointer words (dc_native_prepare)"""
        try:
            lay = open(os.path.join(self.tree, 'native/native_layout.c'), errors='replace').read()
            types = open(os.path.join(self.tree, 'native/types.h'), errors='replace').read()
        except OSError:
            lay = types = ''
        sids = set(re.findall(r'\bSID_(\w+)\s*=', types))
        decl = {m.group(2): m.group(1) for m in re.finditer(r'(?m)^([A-Za-z_]\w*) \*(\w+);', lay)}
        rows = []
        for m in re.finditer(r'\{ "\w+", \(void \*\)&(\w+), 0x([0-9A-Fa-f]+)u, 1, \d+, sizeof\(void \*\), -1, 10, \d+ \}', lay):
            ty = decl.get(m.group(1))
            if ty in sids:
                rows.append('    { "%s", (void **)&%s, 0x%su, SID_%s },' % (m.group(1), m.group(1), m.group(2), ty))
        text = ('/* generated by tools/native/dc.py: pointer variables of the global state that name records of the model */\n#include "native/types.h"\n#include "native/layout.h"\n'
                '#include "dc_iface.h"\nconst DcPtrRoot dc_ptr_roots[] = {\n%s\n    { 0, 0, 0, 0 }\n};\nconst unsigned dc_nptr_roots = %d;\n' % ('\n'.join(rows), len(rows)))
        p = os.path.join(self.dir, 'dc_ptr_roots_%s.c' % hashlib.sha1(text.encode()).hexdigest()[:10])
        if not os.path.exists(p):
            open(p, 'w').write(text)
        return p

    _libs = {}

    def lib_path(self):
        """the production library the code under test links its direct callees from: --lib PATH, $DC_LIB, $GC_BUILD_DIR/ported/libgamecore_ported.a, else
        <build>/prod/ported/libgamecore_ported.a, built once (make -C <tree>/runtime lib, minutes) when the tree is the switched tree. A tree from before
        the switch (the reference) has no library: its callees are registry calls."""
        a = self.a
        if a.lib is False:
            return None
        if a.lib not in (None, True):
            return a.lib
        cand = [os.environ.get('DC_LIB'), os.path.join(os.environ.get('GC_BUILD_DIR', ''), 'ported/libgamecore_ported.a'),
                os.path.join(self.root, 'prod/ported/libgamecore_ported.a')]
        found = next((c for c in cand if c and os.path.exists(c)), None)
        if found and not a.rebuild_lib:
            return found
        if not (a.lib is True or a.rebuild_lib or native_tree(self.tree)):
            return None
        d = os.path.join(self.root, 'prod')
        lib = os.path.join(d, 'ported/libgamecore_ported.a')
        with Build._lock:
            lk = Build._libs.setdefault(lib, threading.Lock())
        with lk:
            if not os.path.exists(lib) or a.rebuild_lib:
                import fcntl
                os.makedirs(d, exist_ok=True)
                with open(os.path.join(d, '.lock'), 'w') as lf:
                    fcntl.flock(lf, fcntl.LOCK_EX)
                    if not os.path.exists(lib) or a.rebuild_lib:
                        sys.stderr.write('diffcheck: building the production library into %s (once; minutes)\n' % d)
                        r = sh(['make', '-s', '-j2', '-C', os.path.join(self.tree, 'runtime'), 'lib', 'GC_BUILD_DIR=' + d])
                        if r.returncode or not os.path.exists(lib):
                            die('the production library build failed:\n%s' % (r.stdout + r.stderr)[-3000:], 1)
                    a.rebuild_lib = False
        return lib

    def same_tu_source(self, src, syms):
        """the copy of `src` the harness compiles when recorded callees of the function under test are defined in `src` itself (a direct call within the
        file, which the original made through the registry, so the recording holds it as one call). A command-line rename cannot reach such a call (it
        would rename the definition as well), so the copy renames, for each such callee `sy`: the name at file scope (the definition, the declarations,
        preprocessor lines) to `dc_real_sy`, the name inside a body (the calls) to its trampoline dc_wrap_sy, cast to the callee's own type. At the end of
        the copy, the global `dc_realg_sy` branches to dc_real_sy for the trampoline, and a callee that is not static keeps its own name the same way (a
        callback table or another file names it). Comments, strings and character constants are left as they are; nothing else changes."""
        arch = platform.machine().lower()
        u = '_' if sys.platform == 'darwin' else ''
        text = open(src, errors='replace').read()
        names = sorted(syms)
        out, i, n, depth, bol = [], 0, len(text), 0, True
        word = re.compile(r'[A-Za-z_]\w*')
        while i < n:
            c = text[i]
            if text.startswith('/*', i):
                j = text.find('*/', i + 2)
                j = n if j < 0 else j + 2
                out.append(text[i:j]); i = j
                continue
            if text.startswith('//', i):
                j = text.find('\n', i)
                j = n if j < 0 else j
                out.append(text[i:j]); i = j
                continue
            if c in '"\'':
                j = i + 1
                while j < n and text[j] != c:
                    j += 2 if text[j] == '\\' else 1
                out.append(text[i:j + 1]); i = j + 1; bol = False
                continue
            if c == '#' and bol:        # a preprocessor line (with its continuations): file scope
                k = i
                while True:
                    k = text.find('\n', k)
                    if k < 0:
                        k = n
                        break
                    if text[k - 1] == '\\':
                        k += 1
                        continue
                    break
                seg = text[i:k]
                for sy in names:
                    seg = re.sub(r'\b%s\b' % re.escape(sy), 'dc_real_' + sy, seg)
                out.append(seg); i = k
                continue
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
            if c.isalpha() or c == '_':
                w = word.match(text, i).group(0)
                if w in syms:
                    out.append('dc_real_' + w if depth == 0 else '((__typeof__(&dc_real_%s))dc_wrap_%s)' % (w, w))
                else:
                    out.append(w)
                i += len(w); bol = False
                continue
            out.append(c)
            bol = c == '\n' or (bol and c in ' \t')
            i += 1
        body = ''.join(out)
        static = set(sy for sy in names if re.search(r'(?m)^[ \t]*static\b[^;{}()]*\bdc_real_%s[ \t]*\(' % re.escape(sy), body))
        head = ''.join('extern void dc_wrap_%s(void);   /* the trampoline of a callee defined in this file (tools/native/dc.py same_tu_source) */\n' % sy for sy in names)
        jump = 'b' if arch in ('arm64', 'aarch64') else 'jmp'
        tail = ['', '/* tools/native/dc.py same_tu_source: the trampolines call the definitions of this file */']
        for sy in names:
            tail.append('__attribute__((used)) static void *const dc_keep_%s = (void *)&dc_real_%s;' % (sy, sy))
            asm = ['.text', '.globl %sdc_realg_%s' % (u, sy), '.p2align 2', '%sdc_realg_%s:' % (u, sy), '%s %sdc_real_%s' % (jump, u, sy)]
            if sy not in static:
                asm += ['.globl %s%s' % (u, sy), '.p2align 2', '%s%s:' % (u, sy), '%s %sdc_real_%s' % (jump, u, sy)]
            tail.append('__asm__(%s);' % ' '.join('"%s\\n"' % l for l in asm))
        text = head + '#line 1 "%s"\n' % src + body + '\n'.join(tail) + '\n'
        p = os.path.join(self.dir, 'dc_same_%s.c' % hashlib.sha1((src + text).encode()).hexdigest()[:10])
        if not os.path.exists(p):
            open(p, 'w').write(text)
        return p

    def enable_wrap(self, srcs, files, idx):
        """the callee mechanism of the harness (see the header of harness/dc_main.c): the direct callees of the function under test run for real,
        from the linked production library, and are logged by their ROM address. Every callee symbol that the recorded call log names (ROM address
        -> C symbol: tools/native/callee_interfaces.tsv, the level table, the manifest, the `ROM:` header line of the defining file) and that the
        compiled source references is renamed, in that source only, to a trampoline (dc_wrap_<symbol>, generated here) that reports the call and runs
        the real callee. Returns the recorded callee addresses nothing was wrapped for (inlined, a macro, or not a direct call): the harness leaves
        those recorded calls out of the comparison."""
        self.wrap, self.wrap_srcs, self.wrap_flags, self.wrap_obj = {}, set(), [], None
        self.same_tu = {}
        addrs = recorded_callees(files)
        # callees the file declares `dc-inline:` are called directly and their recorded calls are left out of the log (harness/dc_main.c --inline): not wrapped
        inl = set()
        for t_ in self.targets:
            hd = HDR.get(t_.addr, [])
            for i_, x_ in enumerate(hd):
                if x_ == '--inline' and i_ + 1 < len(hd):
                    inl |= set(int(h, 16) for h in hd[i_ + 1].split(',') if h)
        addrs = [x_ for x_ in addrs if x_ not in inl]
        if not addrs or not self.native_state():
            return []
        und = set()
        for s_ in srcs:
            und |= obj_undefined(self.obj(s_))
        syms = callee_symbols(idx, addrs)
        wrap = {sy: ad for sy, ad in syms.items() if sy in und}
        # a recorded callee that the compiled source defines itself (a call within the file): wrapped through a copy of the source (same_tu_source)
        own = set(t_.addr for t_ in self.targets)
        for s_ in srcs:
            dfn = obj_defined_text(self.obj(s_))
            try:        # a static callee the compiler inlined has no symbol: its definition in the source counts
                stext = open(s_, errors='replace').read()
            except OSError:
                stext = ''
            dfn |= set(m_.group(1) for m_ in re.finditer(r'(?m)^[A-Za-z_][\w \t\*]*[ \t\*](\w+)\([^;{}]*\)\s*\{', stext))
            got = {}
            for sy, ad in sorted(syms.items()):
                if sy in dfn and ad not in own and ad not in wrap.values() and ad not in got.values():
                    got[sy] = ad
            if got:
                self.same_tu[s_] = got
                wrap.update(got)
        if wrap:
            self.wrap, self.wrap_srcs = wrap, set(srcs)
            # an adapter file that #includes a source under test compiles that source into its own unit (render_adapters.c and rdl_hud.c), and the harness
            # links the adapter's object in place of the source's (exe): the adapter gets the trampoline renames too, so the code it starts is the wrapped one
            real = set(os.path.realpath(x_) for x_ in srcs)
            for t_ in self.targets:
                if t_.adapter and os.path.exists(t_.adapter):
                    for m_ in re.finditer(r'#include\s+"([^"]+\.c)"', open(t_.adapter, errors='replace').read()):
                        if any(os.path.realpath(os.path.join(d_, m_.group(1))) in real for d_ in (self.tree, os.path.dirname(t_.adapter))):
                            self.wrap_srcs.add(t_.adapter)
            # `dc-wrapptr: ADDR,..` (dc_headers.tsv): callees the file also names without a call (the entries of a table of function pointers): the
            # symbol itself is renamed, so the table holds the trampoline and the call through the pointer is logged and compared like a direct call
            ptr = set()
            for s_ in srcs:
                for m_ in re.finditer(r'dc-wrapptr:\s*([0-9A-Fa-fx,\s]+)', header_directives(s_)):
                    ptr |= set(int(x_, 16) for x_ in m_.group(1).replace(' ', '').split(',') if x_)
            # a callee declared with its name in parentheses (battle/src/battle_calls.h: `void (mat3_copy)(...)`, so no function-like macro of the name
            # touches the declaration) keeps its declaration under the trampoline's name only with the object-like rename, as a dc-wrapptr callee
            paren = set()
            for s_ in srcs:
                txt_, todo_, done_ = '', [s_], set()
                while todo_:           # the source and the headers it includes by a path of its own directory, transitively
                    f_ = os.path.realpath(todo_.pop())
                    if f_ in done_ or not os.path.exists(f_):
                        continue
                    done_.add(f_)
                    t_ = open(f_, errors='replace').read()
                    txt_ += t_
                    todo_ += [os.path.join(os.path.dirname(f_), h_) for h_ in re.findall(r'#\s*include\s+"([^"]+\.h)"', t_)]
                paren |= set(sy for sy in wrap if re.search(r'\(\s*%s\s*\)\s*\(' % re.escape(sy), txt_))
            self.wrap_flags = [('-D%s=dc_wrap_%s' if ad_ in ptr or sy in paren else '-D%s(...)=dc_wrap_%s(__VA_ARGS__)') % (sy, sy) for sy, ad_ in sorted(wrap.items())]
            # a callee the source also names without calling it (its address: text_color_set's frame callback pp_text_pulse_update, fe10_carsetup's
            # unlock tests passed to unlock_fix): the function-like rename turns its declaration into the trampoline's, which leaves the bare name
            # undeclared. A pre-included header declares the real function again, its name in parentheses (no function-like macro touches it), so the
            # address stays the function's own (the table or the callee gets the real pointer) and the calls still go through the trampoline
            def _code(t):
                return re.sub(r'/\*.*?\*/|//[^\n]*', ' ', t, flags=re.S)
            addr_taken, protos = set(), []
            for s_ in srcs:
                try:
                    st_ = _code(open(s_, errors='replace').read())
                except OSError:
                    continue
                for sy in wrap:
                    if sy in paren or wrap[sy] in ptr or sy in addr_taken:
                        continue
                    if re.search(r'(?<![\w.>])%s\b(?!\s*\()' % re.escape(sy), st_):
                        pat_ = r'(?m)^[ \t]*(?:extern[ \t]+)?((?:const[ \t]+)?[A-Za-z_]\w*(?:[ \t]*\*)*)[ \t]+\**%s[ \t]*\(([^;{}()]*)\)[ \t]*;' % re.escape(sy)
                        m_ = re.search(pat_, txt_ + '\n' + st_)
                        if not m_:      # declared in a header the source includes by a tree path (frontend/text_native.h): the tree's headers
                            for h_ in glob.glob(os.path.join(self.tree, '**', '*.h'), recursive=True):
                                try:
                                    ht_ = open(h_, errors='replace').read()
                                except OSError:
                                    continue
                                if sy in ht_:
                                    m_ = re.search(pat_, _code(ht_))
                                    if m_:
                                        break
                        if m_:
                            addr_taken.add(sy); protos.append('%s (%s)(%s);' % (m_.group(1), sy, m_.group(2)))
            if protos:
                hp_ = os.path.join(self.dir, 'dc_addr_taken_%s.h' % hashlib.sha1('\n'.join(protos).encode()).hexdigest()[:10])
                if not os.path.exists(hp_):
                    open(hp_, 'w').write('/* tools/native/dc.py: callees the source names without calling them, declared under their own names */\n#include "native/types.h"\n' + '\n'.join(protos) + '\n')
                self.wrap_flags += ['-include', hp_]
            seen = set()
            for s_ in srcs:
                seen |= obj_undefined(self.obj(s_))
            for sy in list(wrap):        # a header that defines the name as a macro after the command line leaves the call unwrapped
                if 'dc_wrap_' + sy not in seen:
                    del wrap[sy]
            same = set(sy for g_ in self.same_tu.values() for sy in g_)
            self.wrap_obj = self.tramp_obj(wrap, same) if wrap else None
        return sorted(set(addrs) - set(wrap.values()))

    _narrow_cache = {}

    def narrow_returns(self, wrap):
        """symbol -> 's8'|'u8'|'s16'|'u16' for the wrapped callees the tree declares with a narrow integer result (all its declarations agree). The compiler
        takes such a result to be extended by the callee, so an answered callee (dc-answer) extends the recorded register the way a real one does."""
        key = (self.tree, tuple(sorted(wrap)))
        if key in Build._narrow_cache:
            return Build._narrow_cache[key]
        out, bad = {}, set()
        if wrap:
            pat = re.compile(r'(?m)^[ \t]*(?:extern[ \t]+|static[ \t]+|inline[ \t]+)*([A-Za-z_]\w*)[ \t]+\**(%s)[ \t]*\(' % '|'.join(re.escape(s) for s in sorted(wrap)))
            for root, dirs, files in os.walk(self.tree):
                dirs[:] = [d for d in dirs if d != 'tests']
                for f in files:
                    if not f.endswith(('.c', '.h')):
                        continue
                    try:
                        text = open(os.path.join(root, f), errors='replace').read()
                    except OSError:
                        continue
                    for m in pat.finditer(text):
                        if m.group(1) in ('return', 'else', 'goto', 'case', 'define', 'if', 'while'):
                            continue
                        if m.group(1) in ('s8', 'u8', 's16', 'u16') and out.get(m.group(2), m.group(1)) == m.group(1):
                            out[m.group(2)] = m.group(1)
                        else:
                            bad.add(m.group(2))
            for sy in bad:
                out.pop(sy, None)
        Build._narrow_cache[key] = out
        return out

    def tramp_obj(self, wrap, same=()):
        """the trampolines: for every wrapped callee, dc_wrap_<callee> saves the argument registers, calls dc_callee_enter(rom address), calls the
        real callee with the same arguments (16 words of the caller's stack arguments are passed on), calls dc_callee_leave() and returns the
        callee's result (integer and float result registers). arm64 and x86-64, Mach-O and ELF."""
        arch = platform.machine().lower()
        u = '_' if sys.platform == 'darwin' else ''
        narrow = self.narrow_returns(wrap)
        L = ['\t".text\\n"']

        def emit(*lines):
            for l in lines:
                L.append('\t"%s\\n"' % l)
        for sy, ad in sorted(wrap.items()):
            w = '%sdc_wrap_%s' % (u, sy)
            if arch in ('arm64', 'aarch64'):
                emit('.p2align 2', '.globl %s' % w, '%s:' % w,
                     'stp x29, x30, [sp, #-16]!', 'mov x29, sp', 'sub sp, sp, #304',
                     'stp x0, x1, [sp, #128]', 'stp x2, x3, [sp, #144]', 'stp x4, x5, [sp, #160]', 'stp x6, x7, [sp, #176]', 'str x8, [sp, #192]',
                     'stp d0, d1, [sp, #208]', 'stp d2, d3, [sp, #224]', 'stp d4, d5, [sp, #240]', 'stp d6, d7, [sp, #256]',
                     'movz w0, #0x%x' % (ad & 0xFFFF), 'movk w0, #0x%x, lsl #16' % (ad >> 16), 'bl %sdc_callee_enter' % u,
                     'cbz w0, 1f', 'add x0, sp, #128', 'add x1, sp, #208', 'bl %sdc_stub_result' % u,
                     *(['ldr x9, [sp, #128]', '%s w9, w9' % {'s8': 'sxtb', 'u8': 'uxtb', 's16': 'sxth', 'u16': 'uxth'}[narrow[sy]], 'str x9, [sp, #128]'] if sy in narrow else []),
                     'b 2f', '1:',      # an answered callee (dc-answer): not run; its recorded result register has the original's upper bits, a narrow result is extended as a callee does
                     'ldp x0, x1, [sp, #128]', 'ldp x2, x3, [sp, #144]', 'ldp x4, x5, [sp, #160]', 'ldp x6, x7, [sp, #176]', 'ldr x8, [sp, #192]',
                     'ldp d0, d1, [sp, #208]', 'ldp d2, d3, [sp, #224]', 'ldp d4, d5, [sp, #240]', 'ldp d6, d7, [sp, #256]')
                for k in range(8):
                    emit('ldp x16, x17, [x29, #%d]' % (16 + 16 * k), 'stp x16, x17, [sp, #%d]' % (16 * k))
                emit('bl %s%s' % (u, ('dc_realg_' + sy) if sy in same else sy),
                     'stp x0, x1, [sp, #128]', 'stp d0, d1, [sp, #208]', 'stp d2, d3, [sp, #224]', 'bl %sdc_callee_result' % u, '2:',
                     'bl %sdc_callee_leave' % u,
                     'ldp x0, x1, [sp, #128]', 'ldp d0, d1, [sp, #208]', 'ldp d2, d3, [sp, #224]',
                     'mov sp, x29', 'ldp x29, x30, [sp], #16', 'ret')
            elif arch in ('x86_64', 'amd64'):
                plt = '' if sys.platform == 'darwin' else '@PLT'
                regs = ['%rdi', '%rsi', '%rdx', '%rcx', '%r8', '%r9', '%rax']
                emit('.globl %s' % w, '%s:' % w, 'pushq %rbp', 'movq %rsp, %rbp', 'subq $320, %rsp')
                emit(*['movq %s, %d(%%rsp)' % (r, 128 + 8 * k) for k, r in enumerate(regs)])
                emit(*['movups %%xmm%d, %d(%%rsp)' % (k, 192 + 16 * k) for k in range(8)])
                emit('movl $%d, %%edi' % ad, 'call %sdc_callee_enter%s' % (u, plt))
                emit('testl %eax, %eax', 'jz 1f', 'leaq 128(%rsp), %rdi', 'leaq 192(%rsp), %rsi', 'call %sdc_stub_result%s' % (u, plt))     # an answered callee (dc-answer): not run
                if sy in narrow:        # its recorded result register has the original's upper bits: a narrow result is extended as a callee does
                    emit({'s8': 'movsbl 128(%rsp), %eax', 'u8': 'movzbl 128(%rsp), %eax', 's16': 'movswl 128(%rsp), %eax', 'u16': 'movzwl 128(%rsp), %eax'}[narrow[sy]], 'movq %rax, 128(%rsp)')
                emit('jmp 2f', '1:')
                emit(*['movq %d(%%rsp), %s' % (128 + 8 * k, r) for k, r in enumerate(regs[:6])])
                emit(*['movups %d(%%rsp), %%xmm%d' % (192 + 16 * k, k) for k in range(8)])
                for k in range(16):
                    emit('movq %d(%%rbp), %%r11' % (16 + 8 * k), 'movq %%r11, %d(%%rsp)' % (8 * k))
                emit('movq 176(%rsp), %rax', 'call %s%s%s' % (u, ('dc_realg_' + sy) if sy in same else sy, plt),
                     'movq %rax, 128(%rsp)', 'movq %rdx, 136(%rsp)', 'movups %xmm0, 192(%rsp)', 'movups %xmm1, 208(%rsp)',
                     'movq %rax, %rdi', 'call %sdc_callee_result%s' % (u, plt), '2:',
                     'call %sdc_callee_leave%s' % (u, plt),
                     'movq 128(%rsp), %rax', 'movq 136(%rsp), %rdx', 'movups 192(%rsp), %xmm0', 'movups 208(%rsp), %xmm1',
                     'leave', 'ret')
            else:
                die('no callee trampoline for the architecture %s' % arch)
        text = '/* generated by tools/native/dc.py: callee trampolines of the harness */\n__asm__(\n' + '\n'.join(L) + ');\n'
        p = os.path.join(self.dir, 'dc_tramp_%s.c' % hashlib.sha1(text.encode()).hexdigest()[:10])
        if not os.path.exists(p):
            open(p, 'w').write(text)
        saved = (self.wrap_flags, self.wrap_srcs)
        self.wrap_flags, self.wrap_srcs = [], set()
        try:
            return self.obj(p)
        finally:
            self.wrap_flags, self.wrap_srcs = saved

    def load_needs(self):
        f = os.path.join(self.dir, 'linkneeds.json')
        try:
            return json.load(open(f)).get(self.need_key(), [])
        except (OSError, ValueError):
            return []

    def save_needs(self, files):
        f = os.path.join(self.dir, 'linkneeds.json')
        try:
            d = json.load(open(f))
        except (OSError, ValueError):
            d = {}
        d[self.need_key()] = sorted(files)
        tmp = '%s.%d.%d' % (f, os.getpid(), threading.get_ident())
        json.dump(d, open(tmp, 'w'), indent=1)
        os.replace(tmp, f)

    def need_key(self):
        return ' '.join('%08X' % t.addr for t in self.targets) + '|' + str(self.lib_path())

    def exe(self, srcs, extra_flags=(), exe_tag='', objs_override=None):
        """link the harness with the native sources `srcs` (absolute paths); objs_override: {src: object path}. What the code needs besides the
        production library (--lib, built once into --build when missing) is found from the undefined symbols of the link: the file of the tree
        that defines each is added and the link repeated; the set is cached per target (linkneeds.json), no flag is given by hand."""
        a = self.a
        objs = [self.obj(os.path.join(HARN, 'dc_main.c'))]
        objs += [self.obj(os.path.abspath(s)) for s in self.states()]
        live = os.path.join(HARN, 'n64_live_view.c')     # the live memory view and the stack cells: the production library does not hold them
        if self.native_state() and os.path.exists(live):
            objs.append(self.obj(live))
        ser = os.path.join(HARN, 'n64_ser.c')         # the serializer and the address map: test and export code since the production split
        if self.native_state() and os.path.exists(ser) and not os.path.exists(os.path.join(self.tree, 'native/n64_ser.c')):
            objs.append(self.obj(ser))
        objs.append(self.obj(os.path.join(self.tree, 'runtime/pp_registry.c'), ['-Dpp_unported_call=dc_unported_call'], '.dc'))
        objs.append(self.obj(os.path.join(self.tree, 'core/core.c')))
        mirror = os.path.join(self.tree, 'core/test/rdram_mirror.c')    # the memory image: core.c's own in a tree from before the mirror split
        if os.path.exists(mirror):
            objs.append(self.obj(mirror))
        statics = [os.path.realpath(static_unit(t.static_inc)) for t in self.targets if t.static_inc]
        objs.append(self.obj(self.glue(self.targets), sum((['-I', os.path.dirname(x)] for x in statics), []) +
                             sum((['-I', os.path.dirname(t.src)] for t in self.targets if t.thunk and not t.info), [])))
        inc = set(statics)           # sources an adapter file #includes into its own unit are compiled as part of it
        for t in self.targets:
            for unit in (t.adapter, static_unit(t.static_inc) if t.static_inc else None):     # a static entry's file can #include sources too (hand_adapters.c: race/sim_step.c)
                if not unit:
                    continue
                for m in re.finditer(r'#include\s+"([^"]+\.c)"', open(unit, errors='replace').read()):
                    for d in (self.tree, os.path.dirname(unit)):
                        f = os.path.realpath(os.path.join(d, m.group(1)))
                        if os.path.exists(f):
                            inc.add(f)
        for s in srcs:
            if os.path.realpath(s) in inc:
                continue
            objs.append((objs_override or {}).get(s) or self.obj(s))
        for s in a.extra:
            objs.append(self.obj(os.path.abspath(s)))
        have = set(os.path.realpath(x) for x in list(srcs) + list(a.extra)) | set(statics) | inc
        # a source that a unity file of the tree compiles as part of its own unit (battle/battle.c #includes battle/src/*.c): the production library
        # holds the whole unit as one member, which defines the function under test again. The other files of the unit are linked as their own objects,
        # so every symbol of the unit is defined before the library and its member is never pulled in.
        for s in list(srcs):
            for f in unity_siblings(self.tree, s):
                if f not in have:
                    have.add(f)
                    objs.append(self.obj(f))
        for t in self.targets:                      # callees declared `dc-direct:` in the header of a target
            for f in DIRECT_FILES.get(t.addr, []):
                fp = os.path.join(self.tree, f)
                if os.path.exists(fp) and os.path.realpath(fp) not in have:
                    have.add(os.path.realpath(fp))
                    objs.append(self.obj(fp))
        for t in self.targets:
            if t.adapter and t.adapter not in srcs and os.path.realpath(t.adapter) not in have:    # several targets of one link can share an adapter file
                have.add(os.path.realpath(t.adapter))
                objs.append(self.obj(t.adapter))
                # the hand-port sources the adapter lane needs (<key>_adapters.mk: HAND_SRCS += $(GC)/<dir>/<file>.c) and race.c
                mk = t.adapter[:-2] + '.mk'
                need = ['race/race.c']
                if os.path.exists(mk):
                    need += re.findall(r'\$\(GC\)/(\S+\.c)', open(mk).read())
                for n in need:
                    f = os.path.join(self.tree, n)
                    if os.path.exists(f) and os.path.realpath(f) not in have:
                        have.add(os.path.realpath(f))
                        objs.append(self.obj(f))
                # converted hand ports listed by their registry symbol (pp_info_<name>, defined in their own file): the table
                # of the adapter file names every one, so every one of them is linked
                for sym in set(re.findall(r'\b(pp_info_\w+)\b', open(t.adapter, errors='replace').read())):
                    f = self.info_src(sym)
                    if f and os.path.realpath(f) not in have:
                        have.add(os.path.realpath(f))
                        objs.append(self.obj(f))
        if self.wrap_obj:
            objs.append(self.wrap_obj)
        if os.environ.get('DC_DEBUG_OBJS'): print('OBJS', [os.path.basename(o)[-40:] for o in objs])
        lib = self.lib_path()
        added = []
        for f in self.load_needs():
            if os.path.exists(f) and os.path.realpath(f) not in have:
                have.add(os.path.realpath(f)); added.append(f); objs.append(self.obj(f))
        name = os.path.join(self.dir, 'dc_%s%s' % (hashlib.sha1((' '.join(objs) + ' '.join('%08X' % t.addr for t in self.targets)).encode()).hexdigest()[:10], exe_tag))
        tmp = '%s.%d.%d' % (name, os.getpid(), threading.get_ident())
        linkcmd = lambda: [CC, '-o', tmp] + list(extra_flags) + objs + ([lib] if lib else []) + ['-lz', '-lm', '-lpthread']
        cmd = linkcmd()
        r = sh(cmd)
        unresolved = []
        for _round in range(12):
            if not r.returncode:
                break
            und = undefined_symbols(r.stderr)
            add = []
            unresolved = []
            for u in und:
                f = self.sym_src(u)
                if os.environ.get('DC_DEBUG_OBJS'): print('UNDEF round %d %s -> %s' % (_round, u, f and os.path.relpath(f, self.tree)))
                if f and os.path.realpath(f) not in have:
                    have.add(os.path.realpath(f)); add.append(f)
                elif not f:
                    unresolved.append(u)
            if not add:
                break
            added += add
            objs += [self.obj(f) for f in add]
            cmd = linkcmd()
            r = sh(cmd)
        if not r.returncode:
            if added and sorted(added) != sorted(self.load_needs()):
                self.save_needs(added)
            os.replace(tmp, name)
        if r.returncode:
            msg = r.stderr
            und = undefined_symbols(msg)
            hint = ''
            if und:
                hint = '\nundefined symbols: %s%s' % (', '.join(und), ('\nno source of the tree defines: %s (a function of the production library? --lib PATH)' % ', '.join(unresolved)) if unresolved else '')
            die('link failed:\n%s%s%s' % (msg[-2500:], hint, ('\nlink command: ' + ' '.join(cmd)) if os.environ.get('DC_VERBOSE') else ''), 1)
        return name


_UNITY = {}


def unity_siblings(tree, src):
    """the other .c files of the unity file that #includes `src` into its own translation unit (battle/battle.c: `#include "src/battle_hud2.c"`), as
    real paths; [] when no unity file includes it. Adapter files (their includes are handled with the adapter) and test directories are not unity
    files. A unity file that defines anything of its own besides its includes is a harness error: its member could not be left out of the link."""
    if tree not in _UNITY:
        m = {}
        for dp, dn, fn in os.walk(tree):
            dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures', 'proof')]
            for f in fn:
                if not f.endswith('.c') or f.endswith('_adapters.c'):
                    continue
                p = os.path.join(dp, f)
                try:
                    body = open(p, errors='replace').read()
                except OSError:
                    continue
                inc = [os.path.realpath(os.path.join(dp, x)) for x in re.findall(r'(?m)^#include\s+"([^"]+\.c)"', body)]
                inc = [x for x in inc if os.path.exists(x)]
                if not inc:
                    continue
                rest = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
                rest = re.sub(r'//[^\n]*', '', rest)
                rest = '\n'.join(l for l in rest.splitlines() if l.strip() and not l.lstrip().startswith('#'))
                for x in inc:
                    m[x] = (p, inc, rest.strip())
        _UNITY[tree] = m
    u = _UNITY[tree].get(os.path.realpath(src))
    if not u:
        return []
    if u[2]:
        die('%s is compiled as part of the unity file %s, which has code of its own besides its #include lines: the harness links the files of a '
            'unity as separate objects and cannot leave that code out' % (src, u[0]), 1)
    return [x for x in u[1] if x != os.path.realpath(src)]


# ---- callees: ROM address -> C symbol, recorded callee log --------------------------------------------------------
def undefined_symbols(text):
    """the symbols a failed link reports as undefined (Mach-O `"_sym", referenced from`, ELF `undefined reference to 'sym'`)"""
    out = set(re.findall(r'"_?(\w+)", referenced from', text)) | set(re.findall(r"undefined reference to [`'](\w+)'", text))
    return sorted(out)


def obj_undefined(path):
    """the symbols an object file references and does not define (nm -u)"""
    r = sh(['nm', '-u', path])
    out = set()
    for l in r.stdout.splitlines():
        w = l.split()
        if w:
            out.add(w[-1][1:] if sys.platform == 'darwin' and w[-1].startswith('_') else w[-1])
    return out


def obj_defined_text(path):
    """the functions an object file defines (nm: text symbols, global and local)"""
    r = sh(['nm', path])
    out = set()
    for l in r.stdout.splitlines():
        w = l.split()
        if len(w) >= 3 and w[-2] in ('T', 't'):
            out.add(w[-1][1:] if sys.platform == 'darwin' and w[-1].startswith('_') else w[-1])
    return out


_REC_CACHE = {}


def recorded_callees(files):
    """the ROM addresses of the callees named by the recorded call logs of `files`, in first-seen order (the record layout of dc_main.c load_file)"""
    seen = []
    for fp in files:
        key = (fp, os.path.getmtime(fp))
        if key not in _REC_CACHE:
            got = []
            with open(fp, 'rb') as f:
                def u32(n=1):
                    b = f.read(4 * n)
                    if len(b) < 4 * n:
                        raise EOFError
                    return struct.unpack('<%dI' % n, b)
                try:
                    while True:
                        h = f.read(20)
                        if len(h) < 20:
                            break
                        magic, addr, seq, sp, nargs = struct.unpack('<5I', h)
                        if magic not in (0x31434344, 0x32434344):     # DCC1, DCC2 (with switch events)
                            break
                        u32(); sl, = u32()
                        f.seek((sl + 3) & ~3, 1)
                        f.seek(12 * nargs + 20, 1)
                        nw, = u32()
                        f.seek(12 * nw, 1)
                        nk, = u32()
                        for _ in range(nk):
                            ca, cn = u32(2)
                            f.seek(12 * cn + 20, 1)
                            nchg, = u32()
                            f.seek(8 * nchg, 1)
                            nin, = u32()
                            f.seek(8 * nin, 1)
                            if ca not in got:
                                got.append(ca)
                        if magic == 0x32434344:
                            nev, = u32()
                            for _ in range(nev):
                                _c, _o, _s, n = u32(4)
                                f.seek(8 * n, 1)
                except EOFError:
                    pass
            _REC_CACHE[key] = got
        for ca in _REC_CACHE[key]:
            if ca not in seen:
                seen.append(ca)
    return seen


_IDX = {}


def get_index(tree):
    if tree not in _IDX:
        _IDX[tree] = Index(tree)
    return _IDX[tree]


# ---- running cases ------------------------------------------------------------------------------------------------
def case_files(cases, addr, perturbed=True, only_perturbed=False):
    fs = sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % addr)) + glob.glob(os.path.join(cases, '%08X.dcc' % addr)))
    isp = lambda f: os.path.basename(os.path.dirname(f)) == 'perturbed'
    return [f for f in fs if (isp(f) if only_perturbed else (perturbed or not isp(f)))]


def case_origin(files):
    """(origin, source): the implementation that ran when the calls were recorded: origin g/o registry port, h hand port, and
    for a hand port the file whose adapter table registered it (record header); (None, None) for an old recording"""
    import struct
    for f in files:
        with open(f, 'rb') as fh:
            h = fh.read(28)
            if len(h) < 28:
                continue
            rk, sl = struct.unpack('<2I', h[20:28])
            o = rk >> 8 & 0xFF
            src = fh.read(sl).decode(errors='replace') if sl and sl <= 256 else ''
            if o:
                return chr(o), (src or None)
    return None, None


_REF_LOCK = threading.Lock()


# The reference build of --perturb: the emulated-memory port before the native conversion (main at c6757b7a8, the commit native/base
# branched from; verified function by function against the ROM). It is named, not the merge base of HEAD and main: main is native now,
# so on main or a branch of it the merge base is native code too. The same commit is gobj.REFERENCE_REV and core_tests.sh's CORE_TESTS_REF.
REFERENCE_REV = 'c6757b7a8cd695aaaae0ede99a3fc3b219c7ab35'


def ref_tree(a):
    """the reference for --perturb: the unconverted ports. --ref-tree DIR, else `game` at --ref-rev (default: REFERENCE_REV), exported once into the build
    directory. The export runs under a lock (the threads of -j and other diffcheck processes on the same build directory): a second caller waits for it and finds it complete."""
    if a.ref_tree:
        return tree_path(a.ref_tree)
    with _REF_LOCK:
        return _ref_tree_locked(a)


def _ref_tree_locked(a):
    rev = a.ref_rev or REFERENCE_REV
    full = sh(['git', '-C', ROOT, 'rev-parse', '--verify', rev]).stdout.strip() or die('unknown revision %s' % rev)
    base = os.path.abspath(a.build or os.environ.get('DC_BUILD') or os.path.join(TMP, 'native-diffcheck-build'))
    d = os.path.join(base, 'ref-' + full[:10])
    stamp = os.path.join(d, 'recorder.applied')
    import fcntl
    os.makedirs(base, exist_ok=True)
    lf = open(os.path.join(base, '.ref-%s.lock' % full[:10]), 'w')
    fcntl.flock(lf, fcntl.LOCK_EX)
    want = 'recorder commits: %s\n%s' % (' '.join(RECORDER_COMMITS), recorder_patches_id())
    if not os.path.exists(os.path.join(d, 'game/runtime/pp_rt.h')) or not os.path.exists(stamp) or open(stamp).read() != want \
            or not os.path.isfile(os.path.join(d, 'tools/playable/run.c')):
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d, exist_ok=True)
        r = subprocess.run('git -C %s archive %s game | tar -x -C %s' % (ROOT, full, d), shell=True, capture_output=True, text=True)
        if r.returncode:
            die('git archive %s failed: %s' % (rev, r.stderr))
        add_recorder(d)
        add_recorder_patches(d)
        # the stand-in root of the reference: HEAD's tools/ with the reference revision's own tools/playable/run and run.c (the runner build is
        # a script of tools/playable: the list of game files it links; HEAD's names boot_pfs_rom.c, platform.c, hw.c that the reference
        # tree lacks), as tools/refactor/gram.py does for its base revision
        for e in os.listdir(ROOT):
            if e not in ('.git', 'game', 'tools', '.claude'):
                os.symlink(os.path.join(ROOT, e), os.path.join(d, e))
        os.symlink(os.path.join(ROOT, 'tools'), os.path.join(d, 'tools'))
        import gram
        gram.base_tools(full, d)
        add_recorder_patches(d, runner=True)
        open(stamp, 'w').write(want)
    runner_callrec(os.path.join(d, 'tools/playable/run'))
    lf.close()
    return os.path.join(d, 'game')


# The runner script (tools/playable/run) compiles game/core/core.c itself, with its own flags (CF), not through game/runtime/Makefile: without
# PP_CALLREC in CF the gc_* hook of e1d1db87 is compiled out, and a hand port that reads RDRAM through gc_r* (race_car_tracked, race_record_init,
# race_car_snapshot) was recorded with no entry words. The runner of a recording build gets the flag when PP_CALLREC is set.
RUNNER_CALLREC = '[ -n "$PP_CALLREC" ] && CF="$CF -DPP_CALLREC=1"   # the recorder build: core.c (compiled here) reports the gc_* accesses too\n'


def runner_callrec(run):
    """put the PP_CALLREC flag line after the CF= line of the runner script `run` (a file of the reference's stand-in root), once"""
    if not os.path.isfile(run) or os.path.islink(run):
        return
    src = open(run).read()
    if RUNNER_CALLREC in src:
        return
    lines = src.splitlines(True)
    for i, l in enumerate(lines):
        if l.startswith('CF="'):
            lines.insert(i + 1, RUNNER_CALLREC)
            open(run, 'w').write(''.join(lines))
            return
    die('runner_callrec: no CF= line in %s' % run)


# The commits that built the PP_CALLREC recorder (game/runtime: pp_registry.c, pp_rt.h, Makefile) and its thread-main park hook. The reference
# (REFERENCE_REV) has no recorder, so an exported reference tree gets these changes applied (the files are the same in the reference as before the first
# commit, and the changes apply without conflicts). --ref-tree DIR names a tree that has a recorder already.
# e1d1db87: the gc_* accessors of game/core/core.c report the words they touch to the recorder (a hand port that reads RDRAM through gc_r* has no other
# record of its entry words: its recorded calls carried none, and a native replay of them read an empty state).
RECORDER_COMMITS = ['e8b04ec7', 'f99c704a', 'e1d1db87']
RECORDER_PATHS = {'e8b04ec7': ['game/runtime'], 'f99c704a': ['game/runtime/pp_registry.c'], 'e1d1db87': ['game/core/core.c']}


# Changes of the recorder made after it was in the reference revision: patches of the exported reference tree (tools/native/recorder/*.patch, applied in name
# order). switch_events.patch: per-thread frame stacks, and the other threads' writes at the switch points as switch events of the record ('DCC2') instead of
# dropping the call (pp_registry.c's comment).
RECORDER_PATCH_DIR = os.path.join(HERE, 'recorder')


def recorder_patches():
    return sorted(glob.glob(os.path.join(RECORDER_PATCH_DIR, '*.patch')))


def recorder_patches_id():
    import hashlib
    return 'recorder patches: %s\n' % ' '.join('%s:%s' % (os.path.basename(f), hashlib.sha256(open(f, 'rb').read()).hexdigest()[:12]) for f in recorder_patches())


def recorder_patch_is_runner(f):
    """a recorder patch of the reference's runner (tools/playable/run.c: a session command the recording needs): it applies to the stand-in root's
    own copy of run.c, which exists once gram.base_tools has made it. `pak P blank` is not one: gram.base_tools gives the base runner that command
    itself (base_runner_pak_blank), so a patch adding it again no longer applies"""
    return any(l.startswith('+++ b/tools/') for l in open(f, errors='replace'))


def add_recorder_patches(d, runner=False):
    for f in recorder_patches():
        if recorder_patch_is_runner(f) != runner:
            continue
        r = subprocess.run(['patch', '-p1', '--no-backup-if-mismatch', '-s', '-i', f], text=True, cwd=d, capture_output=True)
        if r.returncode:
            die('applying recorder patch %s to the reference tree failed:\n%s' % (f, (r.stdout + r.stderr)[-1500:]))


def add_recorder(d):
    """make the exported reference tree at `d` a recording tree; a tree whose pp_registry.c already mentions PP_CALLREC is left as it is"""
    reg = os.path.join(d, 'game/runtime/pp_registry.c')
    if 'PP_CALLREC' in open(reg, errors='replace').read():
        return
    for c in RECORDER_COMMITS:
        if sh(['git', '-C', ROOT, 'cat-file', '-e', c + '^{commit}']).returncode:
            die('the recorder commit %s is not in this repository: the reference tree cannot get a recorder (use --ref-tree with a tree that has one)' % c)
        diff = sh(['git', '-C', ROOT, 'diff', '%s^' % c, c, '--'] + RECORDER_PATHS[c])
        if diff.returncode or not diff.stdout:
            die('git diff of recorder commit %s failed: %s' % (c, diff.stderr))
        r = subprocess.run(['patch', '-p1', '--no-backup-if-mismatch', '-s'], input=diff.stdout, text=True, cwd=d, capture_output=True)
        if r.returncode:
            die('applying recorder commit %s to the reference tree failed:\n%s' % (c, (r.stdout + r.stderr)[-1500:]))


def perturb(a, t, tree):
    """variants of the recorded calls, run on the reference (identity state, PP_CALLREC build), recorded as new cases"""
    import copy
    rt = ref_tree(a)
    ra = copy.copy(a)
    ra.state, ra.src, ra.lib, ra.identity, ra.rebuild_lib = [], [], False, True, False     # the reference is the unconverted code: the identity state, registry calls, no library
    ra.extra = os.environ.get('DC_REF_EXTRA', '').split()      # files the reference build needs besides its own sources (shim objects of a tree without --lib)
    ra.cflags = (a.cflags + ' -DPP_CALLREC=1 -DPP_CALLREC_NOSRC=1').strip()
    files = case_files(a.cases, t.addr, perturbed=False)
    if t.addr in dead_functions():
        return
    if not files:                 # nothing recorded: nothing to vary (the check that follows reports NOCASES for it)
        print('PERT  %-34s 0x%08X  skipped: no recorded calls to vary' % (t.name, t.addr))
        return
    ridx = Index(rt)
    try:
        rtgt = ridx.target(t.addr, *case_origin(files))
    except NoSource as e:
        print('PERT  %-34s 0x%08X  skipped: %s' % (t.name, t.addr, e))
        return
    dts = []                      # callees the converted code calls directly: the reference runs their ports for real
    hd = HDR.get(t.addr, [])
    if '--direct' in hd:
        for x in hd[hd.index('--direct') + 1].split(','):
            try:
                dts.append(ridx.target(int(x, 16)))
            except NoSource as e:
                print('PERT  %-34s 0x%08X  direct callee 0x%s has no reference port: %s' % (t.name, t.addr, x, e))
    itg = []                    # callees the native code calls directly (dc-inline): the reference runs them for real, so it links them
    for i, x in enumerate(hd):
        if x == '--inline' and i + 1 < len(hd):
            for h in hd[i + 1].split(','):
                try:
                    itg.append(ridx.target(int(h, 16)))
                except NoSource as e:
                    print('PERT  %-34s 0x%08X  inline callee 0x%s has no reference port: %s' % (t.name, t.addr, h, e))
    # DC_REF_REAL_CALLEES=1 (tools/native/targeted/seed_cases.py): the reference runs every callee for real (harness/dc_main.c ref_real_call). The port of
    # every callee the cases log is linked; a run that reports a call with no port linked (`REFREAL-MISSING`: a callee the log does not name, or one a
    # real callee makes) gets that port too, and runs again. A callee with no reference port at all is answered from the seed's log (DC_REF_LOG_ANSWER).
    # `dc-ref-real:` in the header of a target does the same for its perturbed variants: a callee the native code runs for real (a sound command the menu
    # sounds post through snd_play) reads the words a variant changes, which an answered callee would not read.
    # The perturbation engine, part (d): the variants of --perturb run the same way: a callee the reference has a port or host shim for runs for real, so its
    # result and writes follow the variant's inputs; only a callee with neither is answered from the seed's log (and then (a) / (b) of dc_main.c apply to it).
    # DC_PERTURB_ANSWERED=1 keeps the earlier engine, where the reference answered every callee from the recording (a `dc-ref-real:` target still runs them).
    real = bool(os.environ.get('DC_REF_REAL_CALLEES')) or t.addr in REF_REAL or not os.environ.get('DC_PERTURB_ANSWERED')
    calls, logans, env = [], [], dict(os.environ)
    if real:
        env['DC_REF_REAL_CALLEES'] = '1'
        # the OS functions the reference game runs as no-ops (the t_nop rows of its boot/boot_os.c table): a real callee's call of one does nothing (dc_main.c DC_REF_NOP)
        try:
            nops = re.findall(r'^E\(\w+,\s*0x([0-9A-Fa-f]{8})u?,[^\n]*t_nop\)', open(os.path.join(rt, 'boot/boot_os.c'), errors='replace').read(), re.M)
        except OSError:
            nops = []
        if nops:
            env['DC_REF_NOP'] = ','.join(nops)
        for x in recorded_callees(files):
            if x in REF_ANSWER.get(t.addr, ()):
                logans.append(x)
                continue
            add_real_callee(ridx, x, rtgt, calls, logans, itg + dts)
    cov = os.environ.get('DC_COV_OUT')
    out = os.path.join(a.cases, 'perturbed')
    for _round in range(16):
        b = Build(ra, rt, [rtgt] + itg + dts + calls)
        srcs = [rtgt.src]
        for x in itg + dts + calls:
            for y in (x.src if isinstance(x.src, (list, tuple)) else [x.src]):
                if y and y not in srcs:
                    srcs.append(y)
        shims = os.path.join(rt, 'runtime/shims/shims.c')
        if real and os.path.exists(shims) and shims not in srcs:      # the host shims of the OS / libultra / libc functions that have no port (dc_main.c ref_real_call)
            srcs.append(shims)
        try:
            if cov and rtgt.src and not rtgt.static_inc:     # DC_COV_OUT: the source under test with clang coverage counters (dc_main.c cov_record)
                ov = {rtgt.src: b.obj(rtgt.src, ['-fprofile-instr-generate', '-fcoverage-mapping'], '.cov')}
                cov_obj = os.path.join(HARN, 'dc_cov.c')
                ov[cov_obj] = b.obj(cov_obj)
                exe = b.exe(srcs + [cov_obj], ['-fprofile-instr-generate'], '.cov', ov)
            else:
                exe = b.exe(srcs)
        except SystemExit:            # the reference of this function does not build: no variants for it, the run goes on
            print('PERT  %-34s 0x%08X  skipped: the reference build failed (see above)' % (t.name, t.addr))
            return
        if logans:
            env['DC_REF_LOG_ANSWER'] = ','.join('%08X' % x for x in logans)
        if cov:
            env['LLVM_PROFILE_FILE'] = os.path.join(b.dir, 'ref_cov_%d.profraw' % os.getpid())
            if os.path.exists(cov):
                os.unlink(cov)
        bdir = a.build or os.environ.get('DC_BUILD') or os.path.join(TMP, 'native-diffcheck-build')
        romc = rom_constants(bdir)
        ovlc = [x for p in overlay_constants(bdir) for x in ('--fill-overlay', p)]
        cmd = [exe, '--fn', '0x%08X' % t.addr, '-t', str(min(a.t, 5)), '--perturb', str(a.perturb), '--perturb-out', out] + (['--fill', romc] if romc else []) + ovlc + HDR.get(t.addr, []) + files
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        if os.environ.get('DC_PERTURB_DEBUG'):
            print((r.stdout + r.stderr)[-3000:])
        missing = sorted(set(int(x, 16) for x in re.findall(r'REFREAL-MISSING 0x([0-9A-F]{8})', r.stdout)))
        shim_ran = sorted(set(re.findall(r'REFREAL-SHIM 0x([0-9A-F]{8}) (\S+)', r.stdout)))
        n0 = len(calls) + len(logans)
        for x in missing:
            add_real_callee(ridx, x, rtgt, calls, logans, itg + dts)
        if not real or not missing or len(calls) + len(logans) == n0:
            break
    if real:
        print('REFREAL %-32s 0x%08X  callees run for real: %s; host shims run: %s; answered from the seed log (no port, no shim): %s' % (
            t.name, t.addr, ' '.join('%08X' % x.addr for x in calls) or '-', ' '.join('%s %s' % x for x in shim_ran) or '-',
            ' '.join('%08X' % x for x in logans if '%08X' % x not in set(y[0] for y in shim_ran)) or '-'), flush=True)
    m = re.search(r'PERTURB \S+ \S+ variants=(\d+) valid=(\d+) from (\d+) cases', r.stdout)
    if not m:
        print('PERT  %-34s 0x%08X  no variants (%s)' % (t.name, t.addr, (r.stdout + r.stderr).strip()[-300:]))
        return
    fpe = re.search(r'fpe_invalid=(\d+)', r.stdout)
    print('PERT  %-34s 0x%08X  %s valid variants of %s tried, from %s recorded cases, %s dropped for an R4300 FP trap (reference: %s)' % (
        t.name, t.addr, m.group(2), m.group(1), m.group(3), fpe.group(1) if fpe else '?', rt), flush=True)


_ROMC = {}


def rom_constants(build):
    """the ROM constants of the image, for the reference of --perturb (harness/dc_main.c --fill): every word of the shipped .data / .rodata segments
    ($RUSH_RESOURCES/data/code/boot/boot_data_*.bin and gamecode/data_*.bin, each named by its load address) that no function writes
    (tools/refactor/data/access_trace.tsv.gz, the accesses of 22 recorded sessions), whether the native model has a member for it or not: the native
    code has the value compiled in, or its model root starts out holding it (c_identity at 0x8011418C, the identity matrix the car slot inits copy). A
    seed holds only the words it read; a variant on another path reads ones it never read, which the replayed image held as 0 while the native code
    uses the constant. Written once per build directory: `ADDR VALUE` lines in address order; None when the
    segments or the trace are missing."""
    if build in _ROMC:
        return _ROMC[build]
    import gzip
    res = os.environ.get('RUSH_RESOURCES') or os.path.join(ROOT, 'Rush2049-Mac', 'Resources')
    code = os.path.join(res, 'data', 'code')
    trace = os.path.join(ROOT, 'tools', 'refactor', 'data', 'access_trace.tsv.gz')
    segs = []
    for f in sorted(glob.glob(os.path.join(code, 'boot', 'boot_data_*.bin')) + glob.glob(os.path.join(code, 'gamecode', 'data_*.bin'))):
        m = re.search(r'_([0-9A-Fa-f]{8})\.bin$', f)
        if m:
            segs.append((int(m.group(1), 16), open(f, 'rb').read()))
    if not segs or not os.path.exists(trace):
        _ROMC[build] = None
        return None
    written = set()
    with gzip.open(trace, 'rt') as g:
        next(g)
        for l in g:
            p = l.split('\t')
            if len(p) > 4 and p[4] == 'W':
                a, w = int(p[1], 16), int(p[2])
                for x in range(a & ~3, a + w, 4):
                    written.add(x)
    out = []
    for base, data in segs:
        for o in range(0, len(data) & ~3, 4):
            a = base + o
            if a & 3 or a in written:
                continue
            out.append('%08X %08X' % (a, int.from_bytes(data[o:o + 4], 'big')))
    out.sort()
    path = os.path.join(build, 'rom_constants.txt')
    os.makedirs(build, exist_ok=True)
    with open(path + '.tmp', 'w') as f:
        f.write('\n'.join(out) + '\n')
    os.replace(path + '.tmp', path)
    _ROMC[build] = path
    return path


HEAP_POISON = 0x80095EC0      # heap_poison (game/memory/heap_poison.c): fills the free heap bytes, the place an overlay is loaded into later


def overlay_constants(build):
    """the constants of the code overlays, for the reference of --perturb (harness/dc_main.c --fill-overlay, a file per overlay): every word of an
    overlay's .data / .rodata ($RUSH_RESOURCES/data/code/ovl_*/data_*.bin, named by its load address) that no function writes in the 22 recorded
    sessions (tools/refactor/data/access_trace.tsv.gz). heap_poison's writes do not count: it fills the free heap before the overlay's load, a
    DMA the trace does not hold, lands over the bytes. The overlays share their load address, so the harness gives a case the words of the overlay
    the case shows loaded. A list of paths, written once per build directory ([] when the segments or the trace are missing)."""
    key = (build, 'ovl')
    if key in _ROMC:
        return _ROMC[key]
    import gzip
    res = os.environ.get('RUSH_RESOURCES') or os.path.join(ROOT, 'Rush2049-Mac', 'Resources')
    trace = os.path.join(ROOT, 'tools', 'refactor', 'data', 'access_trace.tsv.gz')
    segs = []
    for f in sorted(glob.glob(os.path.join(res, 'data', 'code', 'ovl_*', 'data_*.bin'))):
        m = re.search(r'_([0-9A-Fa-f]{8})\.bin$', f)
        if m:
            segs.append((os.path.basename(os.path.dirname(f)), int(m.group(1), 16), open(f, 'rb').read()))
    if not segs or not os.path.exists(trace):
        _ROMC[key] = []
        return []
    written = set()
    with gzip.open(trace, 'rt') as g:
        next(g)
        for l in g:
            p = l.split('\t')
            if len(p) > 4 and p[4] == 'W' and int(p[0], 16) != HEAP_POISON:
                a, w = int(p[1], 16), int(p[2])
                for x in range(a & ~3, a + w, 4):
                    written.add(x)
    paths = []
    os.makedirs(build, exist_ok=True)
    for name, base, data in segs:
        out = ['%08X %08X' % (base + o, int.from_bytes(data[o:o + 4], 'big')) for o in range(0, len(data) & ~3, 4)
               if not (base + o) & 3 and base + o not in written]
        path = os.path.join(build, 'overlay_constants_%s.txt' % name)
        with open(path + '.tmp', 'w') as f:
            f.write('\n'.join(out) + '\n')
        os.replace(path + '.tmp', path)
        paths.append(path)
    _ROMC[key] = paths
    return paths


def add_real_callee(ridx, addr, rtgt, calls, logans, have):
    """the reference port of callee `addr` joins the reference build (calls), or the address joins the callees the seed's log answers (logans) when the
    reference tree has no port of it"""
    if addr == rtgt.addr or addr in logans or any(x.addr == addr for x in calls + have):
        return
    try:
        x = ridx.target(addr)
    except NoSource:
        logans.append(addr)
        return
    if entry_symbol(x) or x.key:
        calls.append(x)
    else:
        logans.append(addr)


HDR = {}
REF_REAL = set()    # `dc-ref-real:` (dc_headers.tsv): the perturbed variants of the target are made with the callees running for real in the reference too
REF_ANSWER = {}     # `dc-ref-answer: ADDR,...` (dc_headers.tsv): target -> callees the reference answers from the seed's log although it has their ports (a port the
                    # reference cannot run in the harness: osCreateViManager's osSetThreadPri(NULL) needs a running thread its boot kernel has only in the game)
UNWRAPPED = {}      # target ROM address -> recorded callee addresses the harness could not wrap (left out of the call comparison)
_OWN = {}


def reference_bugs():
    """tools/native/reference_bugs.tsv: {function address: [(ref_lo, ref_hi, rom_lo, pointer_words)]}, the records the reference puts elsewhere than the ROM"""
    out = {}
    path = os.path.join(HERE, 'reference_bugs.tsv')
    if not os.path.exists(path):
        return out
    for n, line in enumerate(open(path), 1):
        if line.startswith('#') or not line.strip():
            continue
        cols = line.rstrip('\n').split('\t')
        if cols[0] == 'function':
            continue
        if len(cols) != 7 or not all(c.strip() for c in cols):
            die('%s:%d: a reference bug row needs function, address, ref_lo, ref_hi, rom_lo, pointer_words, evidence' % (path, n))
        out.setdefault(int(cols[1], 16), []).append((int(cols[2], 16), int(cols[3], 16), int(cols[4], 16), [int(x, 16) for x in cols[5].split(',')]))
    return out


def hflags(addr):
    """the harness flags of a target: its header lines (hdr_flags), its unwrapped callees and its reference bugs (--relocate)"""
    rel = reference_bugs().get(addr, [])
    relf = ['--relocate', ','.join('%08x:%08x:%08x' % (lo, hi, rom) for lo, hi, rom, _ in rel), '--relocate-ptrs', ','.join(sorted(set('%08x' % w for r in rel for w in r[3])))] if rel else []
    return HDR.get(addr, []) + (['--direct', ','.join('%08x' % x for x in UNWRAPPED[addr])] if UNWRAPPED.get(addr) else []) + relf


def own_srcs(tree, addr):
    """the non-adapter sources of the tree that define the registry entry (PPPortInfo pp_info_<name> = {"name", ADDR ...) of `addr`: where a
    converted function keeps its dc-keep / dc-const / dc-vary lines when the ROM header search names another file for the address"""
    if tree not in _OWN:
        m = {}
        for dp, dn, fn in os.walk(tree):
            dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures')]
            for f in fn:
                if f.endswith('.c') and not f.endswith('_adapters.c'):
                    p = os.path.join(dp, f)
                    try:
                        body = open(p, errors='replace').read()
                    except OSError:
                        continue
                    for mm in re.finditer(r'PPPortInfo\s+pp_info_\w+\s*=\s*\{\s*"[^"]*"\s*,\s*0x([0-9A-Fa-f]{8})', body):
                        m.setdefault(int(mm.group(1), 16), []).append(p)
        _OWN[tree] = m
    return _OWN[tree].get(addr, [])


DIRECT_FILES = {}     # target ROM address -> tree-relative sources of the callees its header declares with `dc-direct:`
_SIDECAR = None


def header_directives(path):
    """the diffcheck directive lines of a source file: `tools/native/dc_headers.tsv` (file<TAB>directive; the tree's own sources no longer carry them)
    keyed by the path from `game/` on, then the directive lines still in the file's header (a reference tree from before the move)"""
    global _SIDECAR
    if _SIDECAR is None:
        _SIDECAR = {}
        try:
            for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'dc_headers.tsv'), errors='replace'):
                if line.startswith('#') or '\t' not in line:
                    continue
                f, d = line.rstrip('\n').split('\t', 1)
                _SIDECAR.setdefault(f, []).append(d)
        except OSError:
            pass
    ap = os.path.abspath(path).replace(os.sep, '/')
    k = ap.rfind('/game/')
    return '\n'.join(' * ' + d for d in sidecar_rows('game/' + ap[k + 6:] if k >= 0 else path))


# the directives a `dc-setup-of: game/FILE.c` row takes from that file: the state its callee needs before the call (dc-pre, the headers of those
# statements, the heap objects it reads). The callee runs for real under the function under test, so what its own diffcheck sets up is set up here
# too; its call-log directives (dc-direct, dc-answer, ...) name calls of its own log, which the caller's cases do not hold, and are not taken.
WITH_KINDS = ('dc-pre:', 'dc-include:', 'dc-objects:')


def sidecar_rows(key, seen=None):
    """the dc_headers.tsv rows of one file, with the rows `dc-setup-of: game/OTHER.c` takes from the files it names (recursively)"""
    seen = set() if seen is None else seen
    if key in seen:
        return []
    seen.add(key)
    rows = []
    for d in _SIDECAR.get(key, []):
        m = re.match(r'dc-setup-of:\s*(game/\S+\.c)', d)
        if m:
            rows += [r for r in sidecar_rows(m.group(1), seen) if r.startswith(WITH_KINDS) and r not in rows]
        elif d not in rows:
            rows.append(d)
    return rows


_NAMEIDX = None


def name_addr(tok, file_):
    """the ROM address (hex digits, lower case, no 0x) a `dc-direct:` / `dc-inline:` token names: an address as it is, or (the cleanup took the addresses out of
    the directives) the name of the callee (level table, manifest, the identifiers after `ROM:`), else the address of the source file it names"""
    if re.fullmatch(r'(0x)?[0-9A-Fa-f]{8}', tok):
        return tok.lower().replace('0x', '')
    idx = _NAMEIDX
    if idx is None:
        return None
    ad = idx.names.get(tok)
    if ad is None:
        ad = next((a for a, m in idx.manifest.items() if m['name'] == tok), None)
    if ad is None:
        ad = next((a for a, names in idx.rom_aliases().items() if tok in names), None)
    if ad is None and file_:
        ad = next((a for a, fs in idx.rom_index().items() if any(f.replace(os.sep, '/').endswith('/' + file_) for f in fs)), None)
    return '%08x' % ad if ad is not None else None


def hdr_flags(srcs, addr=None):
    """`dc-keep: LO-HI,...` and `dc-const: ADDR=VAL,...` in the header of a converted file (the ROM constants it compiled in:
    the variants leave them alone and every case holds them), and `dc-vary: ADDR=VAL,ADDR=VAL;...` (forced variants: boundaries that
    a pair of words has to hit exactly), `dc-inline: ADDR,...` (callees called directly, a converted function in another file: their
    recorded calls are not expected; link the file with --extra) and `dc-direct: ADDR=file.c,...` (the same, with the file named) and `dc-park:` (a thread main that never returns: the case ends at the first blocking osRecvMesg the call log has no answer for): -> harness flags"""
    keep, const, vary, direct, inl, objs, answer, answerp, answerb, cbk, inlq = [], [], [], [], [], [], [], [], [], [], []
    park = False
    for sp in srcs:
        try:
            head = open(sp, errors='replace').read(6000) + '\n' + header_directives(sp)
        except (OSError, TypeError):
            continue
        if re.search(r'dc-park:', head):
            park = True
        for m in re.finditer(r'dc-objects:\s*([A-Za-z0-9_.,  ]+)', head):
            objs += [x.strip() for x in m.group(1).split(',') if x.strip()]
        for m in re.finditer(r'dc-keep:\s*([0-9A-Fa-f,\- ]+)', head):
            keep += [x.strip() for x in m.group(1).split(',') if x.strip()]
        for m in re.finditer(r'dc-const:\s*([0-9A-Fa-f=, ]+)', head):
            const += [x.strip() for x in m.group(1).split(',') if x.strip()]
        for m in re.finditer(r'dc-inline:\s*([0-9A-Fa-fx,  ]+)', head):
            inl += [name_addr(x.strip(), '') for x in m.group(1).split(',') if x.strip() and name_addr(x.strip(), '')]
        # `dc-inline-queue: ADDR,...`: message queues the native code operates on through a native lock (mutexes.c, its own file): the recorded OS queue
        # calls on them (osCreateMesgQueue / osRecvMesg / osSendMesg / osJamMesg with the queue as the first argument) are left out of the call comparison
        for m in re.finditer(r'dc-inline-queue:\s*((?:0x)?[0-9A-Fa-f]{8}(?:\s*,\s*(?:0x)?[0-9A-Fa-f]{8})*)', head):
            inlq += [x.strip().lower().replace('0x', '') for x in m.group(1).split(',') if x.strip()]
        for m in re.finditer(r'dc-answer:\s*((?:0x)?[0-9A-Fa-f]{8}(?:=[A-Za-z0-9_]+)?(?:\s*,\s*(?:0x)?[0-9A-Fa-f]{8}(?:=[A-Za-z0-9_]+)?)*)', head):
            # ADDR or ADDR=Type: the callee returns a pointer to the record type Type (the recorded result word is turned into the native object)
            # ADDR=u32: the callee returns a number (an N64 address the native code keeps as a u32): the recorded result is returned as it is
            for x in m.group(1).split(','):
                x = x.strip()
                ad, _, ty = x.partition('=')
                if ad and name_addr(ad.strip(), ''):
                    answer.append(name_addr(ad.strip(), '') + ('=' + ty if ty else ''))
        # `dc-callback: ADDR,...`: callbacks the state holds as function pointers that run for real: each call is checked against the call log (harness --callback)
        for m in re.finditer(r'dc-callback:\s*((?:0x)?[0-9A-Fa-f]{8}(?:\s*,\s*(?:0x)?[0-9A-Fa-f]{8})*)', head):
            cbk += [name_addr(x.strip(), '') for x in m.group(1).split(',') if x.strip() and name_addr(x.strip(), '')]
        for m in re.finditer(r'dc-answer-ptr:\s*((?:0x)?[0-9A-Fa-f]{8}(?:\s*,\s*(?:0x)?[0-9A-Fa-f]{8})*)', head):
            answerp += [name_addr(x.strip(), '') for x in m.group(1).split(',') if x.strip() and name_addr(x.strip(), '')]
        for m in re.finditer(r'dc-answer-bytes:\s*((?:0x)?[0-9A-Fa-f]{8}(?:\s*,\s*(?:0x)?[0-9A-Fa-f]{8})*)', head):
            answerb += [name_addr(x.strip(), '') for x in m.group(1).split(',') if x.strip() and name_addr(x.strip(), '')]
        for m in re.finditer(r'dc-vary:\s*([0-9A-Fa-f=,; ]+)', head):
            vary.append(m.group(1).strip().replace(' ', ''))
        # `dc-direct: 0xADDR=dir/file.c, ...`: callees the native code calls directly (they are converted, with their own diffcheck;
        # the recorded call of such a callee is not looked for in the call log, and the callee's file is linked in)
        for m in re.finditer(r'dc-direct:\s*([^\n*]+)', head):
            for x in m.group(1).split(','):
                x = x.strip()
                if '=' in x:
                    a_, f_ = x.split('=', 1)
                    a_ = name_addr(a_.strip(), f_.strip())
                    if a_ and a_ not in direct:
                        direct.append(a_)
                    if addr is not None:
                        if f_.strip() not in DIRECT_FILES.setdefault(addr, []):
                            DIRECT_FILES[addr].append(f_.strip())
    return (['--inline', ','.join(inl)] if inl else []) + (['--inline-queue', ','.join(inlq)] if inlq else []) + (['--answer', ','.join(answer)] if answer else []) + (['--answer-ptr', ','.join(answerp)] if answerp else []) + (['--answer-bytes', ','.join(answerb)] if answerb else []) + (['--callback', ','.join(cbk)] if cbk else []) + (['--direct', ','.join(direct)] if direct else []) + (['--keep', ','.join(keep)] if keep else []) + (['--const', ','.join(const)] if const else []) + (['--vary', ';'.join(vary)] if vary else []) + (['--park'] if park else []) + (['--objects', ','.join(objs)] if objs else [])


def run_exe(exe, addr, files, a, extra=()):
    extra = list(extra) + hflags(addr)
    cmd = [exe, '--fn', '0x%08X' % addr, '-t', str(a.t)] + (['-v'] if a.v else []) + (['-x'] if a.x else []) + (['--skip', a.skip] if a.skip else []) + list(extra) + files
    if os.environ.get('DC_SHOWCMD'):          # the harness command of this run, to start the same program by hand (a debugger, DC_NOFORK)
        print('CMD ' + ' '.join(cmd[:12]) + ' ... ' + ' '.join(files[:1]), flush=True)
    if os.environ.get('DC_SHOW_CMD'):      # DC_SHOW_CMD=1: the harness command line (a debugger: DC_NOFORK=<case hash> lldb -- <the command>)
        sys.stderr.write('dc cmd: %s\n' % ' '.join(cmd))
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=int(os.environ.get('DC_RUN_TIMEOUT', max(600, a.t * 200))))
    except subprocess.TimeoutExpired:
        return 124, 'harness timed out'
    return r.returncode, r.stdout + r.stderr


_names = None


def annotate(line):
    """word 0x80144018 -> word 0x80144018 [name+off], names from the state map / function table (tools/refactor/gram.py)"""
    global _names
    def sub(m):
        global _names
        if _names is None:
            try:
                import gram
                _names = gram.Names()
            except Exception:
                _names = False
        a = int(m.group(2), 16)
        return '%s%s [%s]' % (m.group(1), m.group(2) and '0x%08X' % a, _names.name(a)) if _names and a < 0x80800000 else m.group(0)
    return re.sub(r'((?:word|write) )0x([0-9A-Fa-f]{8})', lambda m: sub(type('M', (), {'group': lambda self, i=0: (m.group(0), m.group(1), m.group(2))[i]})()), line)


def retarget(a, tree, t):
    """the Target of the implementation the recording ran (see Index.target)"""
    files = case_files(a.cases, t.addr, False)
    o, src = case_origin(files)
    if o == 'h' and (t.origin != 'h' or src):
        return get_index(tree).target(t.addr, o, src)
    return t


def with_sources(tree, src):
    """`dc-with: dir/file.c, ...` in the directives of a source: files compiled into the same unit set as the function under test, so that the
    registry calls they make are traced like its own (a callee the original called directly, whose registry calls the recording lists as the
    caller's: voice_playing_check under voice_is_playing)"""
    out = []
    for m in re.finditer(r'dc-with:\s*((?:[\w/.]+\.c\s*,?\s*)+)', header_directives(src) if src else ''):
        for x in re.findall(r'[\w/.]+\.c', m.group(1)):
            if os.path.join(tree, x) not in out:
                out.append(os.path.join(tree, x))
    return out


_DEAD = None


def dead_functions():
    """tools/native/dead_functions.tsv: ROM address -> the evidence that the game never calls the function"""
    global _DEAD
    if _DEAD is None:
        _DEAD = {}
        try:
            for l in open(os.path.join(HERE, 'dead_functions.tsv'), errors='replace'):
                p = l.rstrip('\n').split('\t')
                if len(p) >= 3 and not l.startswith('#'):
                    _DEAD[int(p[1], 16)] = p[2]
        except OSError:
            pass
    return _DEAD


def check_one(a, tree, t):
    if t.addr in dead_functions():
        return dict(fn=t.name, addr=t.addr, status='DEAD', msg='unreachable in the game (tools/native/dead_functions.tsv): no case is replayed')
    try:
        t = retarget(a, tree, t)
    except NoSource as e:
        return dict(fn=t.name, addr=t.addr, status='NOSRC', msg=str(e))
    files = case_files(a.cases, t.addr, not a.recorded_only)
    srcs = [os.path.abspath(s) if os.path.isabs(s) else os.path.join(tree, s) for s in a.src] or ([t.src] if t.src else [])
    if not a.src:
        srcs += [w for w in with_sources(tree, t.src) if w not in srcs]
    b = Build(a, tree, [t])
    if not files:
        return dict(fn=t.name, addr=t.addr, status='NOCASES', msg='no recorded calls in %s (tools/native/record_calls.py)' % a.cases)
    try:
        # the callees of the perturbed cases too: a variant the reference ran with its callees real can reach a callee no recorded case reaches
        # (fe_cd_colour past its hidden test: title_pos_calc, UpdateBlit), and an unwrapped callee is neither logged nor compared
        UNWRAPPED[t.addr] = b.enable_wrap(srcs, files, get_index(tree))
        exe = b.exe(srcs)
    except SystemExit as e:
        return dict(fn=t.name, addr=t.addr, status='ERROR', out='build failed (see above)', rc=2)
    rc, out = run_exe(exe, t.addr, files, a)
    summ = re.search(r'SUMMARY \S+ (\S+) cases=(\d+) pass=(\d+) fail=(\d+) dup=(\d+)', out)
    r = dict(fn=t.name, addr=t.addr, rc=rc, status='PASS' if rc == 0 else 'FAIL', out=out)
    if summ:
        r.update(cases=int(summ.group(2)), passed=int(summ.group(3)), failed=int(summ.group(4)), dup=int(summ.group(5)))
    else:
        r['status'] = 'ERROR'
    if rc == 3:
        r['status'] = 'NOCASES'
    return r


def check(a, tree, idx, targets):
    if a.j <= 1 or len(targets) < 2:
        return [check_one(a, tree, t) for t in targets]
    first = check_one(a, tree, targets[0])          # builds the shared objects once
    with cf.ThreadPoolExecutor(a.j) as ex:
        return [first] + list(ex.map(lambda t: check_one(a, tree, t), targets[1:]))


def show(results, a):
    bad = 0
    for r in results:
        st = r['status']
        if st == 'PASS':
            print('PASS  %-34s 0x%08X  %d cases, %d duplicate recordings skipped' % (r['fn'], r['addr'], r['cases'], r['dup']))
        elif st == 'NOSRC':
            bad += 1
            print('NOSRC %-33s 0x%08X  %s' % (r['fn'], r['addr'], r.get('msg', '')))
        elif st == 'DEAD':
            print('DEAD  %-34s 0x%08X  %s' % (r['fn'], r['addr'], r['msg']))
        elif st == 'NOCASES':
            bad += 1
            print('NOCASES %-32s 0x%08X  %s' % (r['fn'], r['addr'], r.get('msg', 'the recordings hold no usable call')))
        else:
            bad += 1
            print('FAIL  %-34s 0x%08X  %s' % (r['fn'], r['addr'], ('%d of %d cases' % (r.get('failed', 0), r.get('cases', 0))) if 'cases' in r else 'harness error'))
            shown = 0
            for l in r['out'].splitlines():
                if l.startswith('CASE') and ' FAIL ' in l:
                    if shown < 5 or a.v:        # -v: every failing case (hashes for --skip)
                        print('    ' + annotate(l.split(' FAIL ', 1)[0].split(' ', 2)[2] + ': ' + l.split(' FAIL ', 1)[1]))
                    shown += 1
                elif not l.startswith(('SUMMARY', 'CASE')) and l.strip():
                    print('    ' + l)
            if shown > 5 and not a.v:
                print('    ... %d more failing cases' % (shown - 5))
            if os.environ.get('DC_ALLFAIL') and shown:   # every failing hash, for --skip (the reason goes in the commit message)
                hs = [m.group(1) for l in r['out'].splitlines() if l.startswith('CASE') and ' FAIL ' in l for m in [re.search(r'hash=([0-9a-f]+)', l)] if m]
                print('    SKIPLIST=' + ','.join(hs))
        if a.v and st == 'PASS':
            for l in r['out'].splitlines():
                if l.startswith('CASE'):
                    print('    ' + l)
    return bad


# ---- mutation -----------------------------------------------------------------------------------------------------
def body_span(src, name):
    """[i, j) of the function's own code: pp_NAME (tools/port/fnbody.py), else NAME, up to the end of its body; a ROM address with
    two names in the level table ("text_printf / music_tempo_adjust") is tried name by name"""
    if ' / ' in name:
        for nm in name.split(' / '):
            sp = body_span(src, nm)
            if sp:
                return sp
        return None
    import fnbody
    sp = fnbody.body_span(src, name)
    if sp:
        return sp
    m = re.search(r'(?m)^[ \t]*(?:[A-Za-z_][\w \t\*]*[ \t\*])?(%s)[ \t]*\([^;{}]*\)[ \t\r\n]*\{' % re.escape(name), src)
    if not m:
        return None
    return m.start(1), fnbody.body_end(src, m.end() - 1)


def executed_lines(b, srcs, t, files, a):
    """lines of the function's source the cases execute (llvm-cov of an instrumented build)"""
    cov = os.path.join(b.dir, 'cov_%08X' % t.addr)
    os.makedirs(cov, exist_ok=True)
    objs = {s: b.obj(s, ['-fprofile-instr-generate', '-fcoverage-mapping'], '.cov') for s in srcs}
    exe = b.exe(srcs, ['-fprofile-instr-generate'], '.cov', objs)
    for f in glob.glob(os.path.join(cov, '*.profraw')):
        os.unlink(f)
    env = dict(os.environ, LLVM_PROFILE_FILE=os.path.join(cov, 'p%p.profraw'), DC_PROFILE='1')
    cmd = [exe, '--fn', '0x%08X' % t.addr, '-t', str(a.t)] + hflags(t.addr) + files      # the header flags: a thread main needs --park here too, or each case runs to its time limit
    subprocess.run(cmd, capture_output=True, text=True, env=env)
    pd = os.path.join(cov, 'cov.profdata')
    raws = glob.glob(os.path.join(cov, '*.profraw'))
    if not raws:
        return None
    sh(['xcrun', 'llvm-profdata', 'merge', '-o', pd] + raws)
    out = sh(['xcrun', 'llvm-cov', 'export', '-format=lcov', '-instr-profile', pd, exe] + srcs).stdout
    res, cur = {}, None
    for l in out.splitlines():
        if l.startswith('SF:'):
            cur = os.path.realpath(l[3:]); res[cur] = {}
        elif l.startswith('DA:') and cur:
            ln, c = l[3:].split(',')[:2]
            res[cur][int(ln)] = int(c)
    return res


def mutate(a, tree, idx, t):
    from mutate import OPS
    try:
        t = retarget(a, tree, t)
    except NoSource as e:
        print('NOSRC %s' % e)
        return None
    files = case_files(a.cases, t.addr, not a.recorded_only)
    if not files:
        print('FAIL  %s: no recorded calls to mutate against; nothing to mutate' % t.name)
        return None
    own = [] if t.sym else own_srcs(tree, t.addr)      # the file of a converted port's registry entry, when the ROM-header search names another file too (a native function found by its own definition, t.sym, is mutated in its own file: the registry thunks of runtime/ name the same address)
    srcs = [os.path.abspath(s) if os.path.isabs(s) else os.path.join(tree, s) for s in a.src] or ([own[0]] if own else [t.src])
    if not a.src:
        srcs += [w for w in with_sources(tree, srcs[0]) if w not in srcs]
    src_path = srcs[0]
    b = Build(a, tree, [t])
    try:
        UNWRAPPED[t.addr] = b.enable_wrap(srcs, case_files(a.cases, t.addr, False), get_index(tree))
        exe = b.exe(srcs)
    except SystemExit:
        print('FAIL  %s: the unmutated code does not build (see above); nothing to mutate' % t.name)
        return None
    rc, out = run_exe(exe, t.addr, files, a)
    skipped = []
    if rc != 0:
        bad = re.findall(r'hash=([0-9a-f]{16}) FAIL', out)
        m0 = re.search(r'cases=(\d+) pass=(\d+)', out)
        if rc != 1 or not bad or not m0 or int(m0.group(2)) == 0:
            print('FAIL  %s: the unmutated code does not pass its cases; nothing to mutate\n%s' % (t.name, out[-800:]))
            return None
        # cases the unmutated native code already fails (perturbed ones outside the function's domain, say) cannot judge a
        # mutant: they are left out of the mutant runs, and said so
        skipped = bad
        a.skip = ','.join(filter(None, [a.skip] + bad))
        print('NOTE  %s: %d of %s cases fail with the unmutated code and are left out of the mutant runs (see diffcheck %s)' % (t.name, len(bad), m0.group(1), t.name))
        rc, out = run_exe(exe, t.addr, files, a)
    ncases = int(re.search(r'cases=(\d+)', out).group(1))
    src = open(src_path).read()
    span = (body_span(src, t.sym) if t.sym else None) or body_span(src, t.name) or body_span(src, 'lib_' + t.name.lstrip('_'))    # a registry thunk's native routine: lib_<name>, leading underscores dropped
    if not span:
        print('FAIL  %s: no definition of pp_%s or %s in %s; nothing to mutate' % (t.name, t.name, t.name, src_path))
        return None
    i, j = span
    lc = executed_lines(b, srcs, t, files, a)
    cf = (lc or {}).get(os.path.realpath(src_path), {})
    la, lb = src[:i].count('\n') + 1, src[:j].count('\n') + 1
    code = {ln: c for ln, c in cf.items() if la <= ln < lb}
    exe_lines = {ln for ln, c in code.items() if c > 0}
    sites = []
    for k, (pat, _) in enumerate(OPS):
        for m in re.finditer(pat, src[i:j]):
            x = i + m.start()
            sites.append((src[:x].count('\n') + 1, k, x, i + m.end()))
    sites.sort(key=lambda s: (s[0], s[2], s[1]))
    ex = [s for s in sites if s[0] in exe_lines]
    bylines = {}
    for s in ex:
        bylines.setdefault(s[0], []).append(s)
    order = sorted(bylines, key=lambda ln: hashlib.md5(('%s:%d' % (t.name, ln)).encode()).hexdigest())
    pick = []
    while len(pick) < a.per and any(bylines[ln] for ln in order):
        for ln in order:
            if bylines[ln] and len(pick) < a.per:
                pick.append(bylines[ln].pop(0))
    res = {'sites_total': len(sites), 'sites_executed': len(ex), 'mutants': 0, 'killed': 0, 'equivalent': 0, 'log': [],
           'code_lines': len(code), 'executed_lines': len(exe_lines)}
    md = os.path.join(b.dir, 'mut_%08X' % t.addr)
    os.makedirs(md, exist_ok=True)
    base = os.path.basename(src_path)
    # same file name for the original and every mutant: the object files are compared byte for byte (equivalent mutants)
    ofile = os.path.join(md, 'orig', base)
    os.makedirs(os.path.dirname(ofile), exist_ok=True)
    open(ofile, 'w').write(src)
    inc = ['-I', os.path.dirname(src_path)]
    orig_o = os.path.join(md, 'orig.o')
    fl = b.flags + b.wrap_flags + inc
    if sh([CC] + fl + ['-c', ofile, '-o', orig_o]).returncode:
        die('cannot compile %s for mutation' % src_path, 1)
    orig = open(orig_o, 'rb').read()
    for ln, k, x, y in pick:
        pat, rep = OPS[k]
        new = re.sub(pat, rep, src[x:y], count=1)
        mfile = os.path.join(md, 'm', base)
        os.makedirs(os.path.dirname(mfile), exist_ok=True)
        open(mfile, 'w').write(src[:x] + new + src[y:])
        mo = os.path.join(md, 'm.o')
        what = '%r -> %r line %d' % (src[x:y], new, ln)
        if sh([CC] + fl + ['-c', mfile, '-o', mo]).returncode:
            res['log'].append(what + ': does not compile')
            continue
        if open(mo, 'rb').read() == orig:
            res['equivalent'] += 1
            res['log'].append(what + ': EQUIVALENT (identical object)')
            continue
        try:
            mexe = b.exe(srcs, (), '.m', {src_path: mo})
        except SystemExit:
            res['log'].append(what + ': LINK ERROR')
            continue
        r2, o2 = run_exe(mexe, t.addr, files, a, ['-x', '-t', str(min(a.t, 5))] if not a.x else [])
        killed = r2 != 0
        why = 'killed' if r2 == 1 else ('killed (rc=%d)' % r2 if killed else 'SURVIVED')
        res['mutants'] += 1
        res['killed'] += int(killed)
        res['log'].append('%s: %s' % (what, why))
    res['src'] = os.path.relpath(src_path, ROOT) if src_path.startswith(ROOT + os.sep) else src_path
    res['src_sha'] = hashlib.sha256(open(src_path, 'rb').read()).hexdigest()
    res['via'] = 'native-diffcheck'
    res['cases'] = ncases
    if skipped:
        res['cases_left_out'] = len(skipped)
    return res


def part_of(name, adir=None):
    for f in sorted(glob.glob(os.path.join(adir or os.path.join(ROOT, 'tools/port/data/mutation'), '*.json'))):
        if f.endswith('equivalent_manual.json'):
            continue
        try:
            d = json.load(open(f))
        except ValueError:
            continue
        if isinstance(d, dict) and name in d:
            return f
    return None


def expand_skip(spec):
    """--skip: hashes, or skip files (tools/native/skips_allowed/*.tsv, a path or a glob): one row per case with the columns function, address, hash,
    case_dir, field, legal_range, case_value, evidence; a row without all eight columns filled in is refused."""
    out = []
    for item in [x.strip() for x in spec.split(',') if x.strip()]:
        if not (os.sep in item or '*' in item or item.endswith('.tsv')):
            out.append(item)
            continue
        files = sorted(glob.glob(item))
        if not files:
            die('--skip %s: no such skip file' % item)
        for f in files:
            for n, line in enumerate(open(f), 1):
                if line.startswith('#') or not line.strip():
                    continue
                cols = line.rstrip('\n').split('\t')
                if n == 1 and cols[0] == 'function':
                    continue
                if len(cols) != 8 or not all(c.strip() for c in cols):
                    die('%s:%d: a skip row needs function, address, hash, case_dir, field, legal_range, case_value, evidence' % (f, n))
                out.append(cols[2])
    return ','.join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('targets', nargs='+')
    ap.add_argument('--tree'); ap.add_argument('--cases', default=os.environ.get('DC_CASES') or os.path.join(TMP, 'native-cases'))
    ap.add_argument('--state', action='append', default=[]); ap.add_argument('--src', action='append', default=[])
    ap.add_argument('--extra', action='append', default=[]); ap.add_argument('--cflags', default=os.environ.get('DC_CFLAGS', ''))
    ap.add_argument('-I', action='append', default=[])
    ap.add_argument('--lib', nargs='?', const=True, default=None)
    ap.add_argument('--rebuild-lib', action='store_true'); ap.add_argument('--identity', action='store_true')
    ap.add_argument('--build'); ap.add_argument('-v', action='store_true'); ap.add_argument('-x', action='store_true')
    ap.add_argument('-t', type=int, default=20); ap.add_argument('--json'); ap.add_argument('-j', type=int, default=1)
    ap.add_argument('--mutate', action='store_true'); ap.add_argument('--per', type=int, default=8)
    ap.add_argument('--archive', action='store_true'); ap.add_argument('--out')
    ap.add_argument('--perturb', type=int, default=0); ap.add_argument('--ref-tree'); ap.add_argument('--ref-rev')
    ap.add_argument('--recorded-only', action='store_true'); ap.add_argument('--skip', default=''); ap.add_argument('--archive-dir')
    a = ap.parse_args()
    a.skip = expand_skip(a.skip)
    a.extra += os.environ.get('DC_EXTRA', '').split()     # files every build of this run links (the shim objects the registry table names)
    a.cases = os.path.abspath(a.cases)
    tree = tree_path(a.tree)
    idx = Index(tree)
    global _NAMEIDX
    _NAMEIDX = idx
    targets, nosrc = [], []
    for s in a.targets:
        try:
            targets += resolve(idx, s)
        except NoSource as e:
            if len(a.targets) == 1:
                die(str(e))
            nosrc.append((s, str(e)))
    if a.src and len(targets) != 1:
        die('--src applies to one function')
    for t in targets:
        HDR[t.addr] = hdr_flags(([t.src] if t.src else []) + own_srcs(tree, t.addr) + [os.path.abspath(x) for x in a.src], t.addr)
        if t.src and 'dc-ref-real:' in header_directives(t.src):
            REF_REAL.add(t.addr)
        for m_ in re.finditer(r'dc-ref-answer:\s*([0-9A-Fa-fx, ]+)', header_directives(t.src) if t.src else ''):
            REF_ANSWER.setdefault(t.addr, set()).update(int(x, 16) for x in re.split(r'[,\s]+', m_.group(1).strip()) if x)
    if a.perturb:
        def perturb_safe(t):
            try:
                perturb(a, t, tree)
            except (SystemExit, Exception) as e:      # a function whose variants cannot be made is reported and left without them; the run goes on
                print('PERT  %-34s 0x%08X  skipped: %s' % (t.name, t.addr, ('exit %s' % e.code) if isinstance(e, SystemExit) else repr(e)), flush=True)
        if a.j > 1 and len(targets) > 1:          # the variants of different functions are independent (one case file each)
            with cf.ThreadPoolExecutor(a.j) as ex:
                list(ex.map(perturb_safe, targets))
        else:
            for t in targets:
                perturb_safe(t)
        if os.environ.get('DC_PERTURB_ONLY'):      # the variants only (tools/native/targeted/seed_cases.py): no check of the code against them
            sys.exit(0)
    if a.mutate:
        rc, allres = 0, {}
        for t in targets:
            r = mutate(a, tree, idx, t)
            if r is None:
                rc = 1
                continue
            allres[t.name] = r
            rate = ('%d/%d killed = %.0f%%' % (r['killed'], r['mutants'], 100.0 * r['killed'] / r['mutants'])) if r['mutants'] else 'no killable mutant'
            print('MUT   %-34s 0x%08X  %s (%d executed sites, %d equivalent, %d cases)' % (t.name, t.addr, rate, r['sites_executed'], r['equivalent'], r['cases']))
            for l in r['log']:
                if 'SURVIVED' in l or 'link' in l.lower():
                    print('      ' + l)
            if r['mutants'] and r['killed'] * 5 < r['mutants'] * 4:
                rc = 1
                print('      below the 80% V3 bar')
        out = a.out or os.path.join(Build(a, tree, targets).root, 'mutation.json')
        json.dump(allres, open(out, 'w'), indent=1, sort_keys=True)
        print('mutation result: %s' % out)
        if a.archive:
            os.makedirs(a.archive_dir or os.path.join(ROOT, 'tools/port/data/mutation'), exist_ok=True)
            for n, r in allres.items():
                f = part_of(n, a.archive_dir)
                if not f:
                    # a hand port that never had a part entry (the unconverted ports of the callees of the schedule units): its
                    # native evidence goes to native-handports.json, in the same layout
                    f = os.path.join(a.archive_dir or os.path.join(ROOT, 'tools/port/data/mutation'), 'native-handports.json')
                    if not os.path.exists(f):
                        open(f, 'w').write('{}\n')
                d = json.load(open(f)); d[n] = r
                json.dump(d, open(f, 'w'), indent=1, sort_keys=True); open(f, 'a').write('\n')
                print('archived %s in %s' % (n, os.path.relpath(f, ROOT) if f.startswith(ROOT) else f))
        sys.exit(rc)
    results = check(a, tree, idx, targets)
    results += [dict(fn=idx.addrs.get(int(sp, 16), sp) if sp.startswith('0x') else sp, addr=int(sp, 16) if sp.startswith('0x') else 0,
                     status='NOSRC', msg=m) for sp, m in nosrc]
    bad = show(results, a)
    if a.json:
        json.dump([{k: v for k, v in r.items() if k != 'out'} for r in results], open(a.json, 'w'), indent=1)
    if len(results) > 1:
        print('%d functions, %d passed' % (len(results), len(results) - bad))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
