#!/usr/bin/env python3
"""tools/native/dc.py -- driver of tools/native/diffcheck (the per-function differential harness).

  tools/native/diffcheck [options] TARGET...        TARGET = a function name, a ROM address (0x800C9158) or a C file

Replays every recorded call of the function(s) against the (native) code in the tree and compares state, return value
and calls made (harness/dc_main.c). One command per function or per file; the exit status is 0 only when every function
passed every case.

  --tree DIR      the game tree to take the code from: `game` (default), or a scratch copy of it (a path)
  --cases DIR     recorded calls (tools/native/record_calls.py); default $DC_CASES, else $TMPDIR/native-cases
  --state FILE    native state module (C file, repeatable; dc_iface.h). Default: harness/state_identity.c, where the
                  native state is the image itself (runs the existing ports; the baseline of the harness)
  --src FILE      compile this file (tree-relative or absolute, repeatable) instead of the one the registry names
  --extra FILE    one more C file to compile in (repeatable), --cflags "..." extra compiler flags, -I DIR
  --lib [PATH]    link the production library after everything else for helpers the code calls directly
                  (default: $DC_LIB, else $GC_BUILD_DIR/ported/libgamecore_ported.a when it exists)
  --build DIR     build directory (default $DC_BUILD, else $TMPDIR/native-diffcheck-build)
  -j N            check N functions at once (several targets)
  -v              list every case, -x stop at the first failing case, -t SEC per-case time limit (default 20)
  --json FILE     write the per-function results as JSON

Perturbed cases (the recorded calls alone rarely pin every branch):
  --perturb K     before checking, make K variants of every recorded call (one argument or entry word changed), run the
                  REFERENCE on them (the unconverted port: --ref-tree DIR, or --ref-rev REV, default the merge base of
                  HEAD and main) and keep each variant whose callee calls match the recording as a new case under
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
import argparse, concurrent.futures as cf, glob, hashlib, json, os, re, subprocess, sys, threading, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
sys.path.insert(0, os.path.join(ROOT, 'tools/refactor'))
HARN = os.path.join(HERE, 'harness')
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
class NoSource(Exception):
    pass


class Target:
    def __init__(self, addr, name):
        self.addr, self.name = addr, name
        self.src = None          # absolute path of the source holding the port
        self.info = None         # pp_info_<x> symbol (registry ports)
        self.adapter = None      # hand adapter file and key (hand ports)
        self.key = None
        self.origin = None

    def __repr__(self):
        return '%s 0x%08X' % (self.name, self.addr)


class Index:
    """name <-> ROM address (tools/coverage/data/levels.tsv), the registry manifest of the tree, and where each ROM
    address is implemented (a `ROM: 0xADDR` header line of a source file)"""

    def __init__(self, tree):
        self.tree = tree
        self.names, self.addrs = {}, {}
        for l in open(os.path.join(ROOT, 'tools/coverage/data/levels.tsv')):
            t = l.rstrip('\n').split('\t')
            if len(t) > 3 and t[1].startswith('0x'):
                self.names.setdefault(t[2], int(t[1], 16)); self.addrs.setdefault(int(t[1], 16), t[2])
        self.manifest = {}
        mf = os.path.join(tree, 'runtime/manifest.tsv')
        if os.path.exists(mf):
            for l in open(mf):
                t = l.rstrip('\n').split('\t')
                if len(t) >= 7 and t[0].startswith('0x'):
                    self.manifest[int(t[0], 16)] = dict(name=t[1], origin=t[4], src=t[6])
        self._rom = None

    def rom_index(self):
        """ROM address -> source files whose header names it"""
        if self._rom is None:
            self._rom = {}
            for dp, dn, fn in os.walk(self.tree):
                dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures')]
                for f in fn:
                    if not f.endswith('.c'):
                        continue
                    p = os.path.join(dp, f)
                    try:
                        head = open(p, errors='replace').read(6000)
                    except OSError:
                        continue
                    for m in re.finditer(r'ROM:\s*0x([0-9A-Fa-f]{8})', head):
                        self._rom.setdefault(int(m.group(1), 16), []).append(p)
                    # an adapter lane file (hand_<key>_register) holds the addresses it registers in its PPPortInfo rows, not
                    # always in a `ROM:` header line (crash10_adapters.c: `ROM: none`)
                    if f.endswith('_adapters.c') and f not in ('hand_adapters.c', 'boot_adapters.c'):
                        try:
                            body = open(p, errors='replace').read()
                        except OSError:
                            body = ''
                        if re.search(r'hand_\w+_register', body):
                            for m in re.finditer(r'\{\s*"[^"]*"\s*,\s*0x([0-9A-Fa-f]{8})u?\s*,|\bH[IC]?\(\w+,\s*"[^"]*",\s*0x([0-9A-Fa-f]{8})u?', body):
                                a = int(m.group(1) or m.group(2), 16)
                                if p not in self._rom.setdefault(a, []):
                                    self._rom[a].append(p)
        return self._rom

    def target(self, addr, origin=None, hand_src=None):
        """origin: which implementation the recording ran ('g'/'o' registry port, 'h' hand port); None = the manifest's"""
        name = self.addrs.get(addr, '0x%08X' % addr)
        t = Target(addr, name)
        m = self.manifest.get(addr)
        files = self.rom_index().get(addr, [])
        if origin == 'h' and hand_src:    # several hand ports of one address exist: the recorded one is named by its registering file
            reg = os.path.join(self.tree, re.sub(r'^game/', '', hand_src))
            if os.path.basename(reg) in ('boot_adapters.c', 'hand_adapters.c') or not re.search(r'hand_\w+_register', open(reg, errors='replace').read() if os.path.exists(reg) else ''):
                # a built-in table: the harness has a registry entry only where the port has been converted (its own file holds
                # pp_info_<name> for this address)
                own = [f for f in files if not f.endswith('_adapters.c') and os.path.exists(f)
                       and re.search(r'PPPortInfo\s+pp_info_\w+\s*=\s*\{\s*"[^"]*"\s*,\s*0x%08X' % addr, open(f, errors='replace').read(), re.I)]
                if not own:
                    raise NoSource('0x%08X (%s): the recording ran the hand port registered by %s, a built-in table; the harness has no registry entry for it' % (addr, name, hand_src))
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
        elif files:
            ad = [f for f in files if f.endswith('_adapters.c')]
            plain = [f for f in files if not f.endswith('_adapters.c')]
            t.origin = 'h'
            t.src = plain[0] if plain else None
            if ad:
                t.adapter = ad[0]
                t.key = re.sub(r'_adapters\.c$', '', os.path.basename(ad[0]))
        if not t.src and not t.adapter:
            raise NoSource('no source implements 0x%08X (%s) in %s' % (addr, name, self.tree))
        if t.origin == 'h' and not t.adapter and t.src and os.path.exists(t.src):
            # a converted hand port keeps its registry entry (pp_info_<name>, thunk) in its own file: the adapter table of its
            # lane lists that symbol, or (a port of a built-in table) the entry is the harness's only registry entry for it
            txt = open(t.src, errors='replace').read()
            mm = re.search(r'PPPortInfo\s+(pp_info_\w+)\s*=\s*\{\s*"[^"]*"\s*,\s*0x%08X' % addr, txt, re.I)
            if mm:
                for dp, dn, fn in os.walk(self.tree):
                    dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures')]
                    for f in fn:
                        if f.endswith('_adapters.c') and f not in ('hand_adapters.c', 'boot_adapters.c'):
                            ap = os.path.join(dp, f)
                            body = open(ap, errors='replace').read()
                            if re.search(r'hand_\w+_register', body) and re.search(r'\b%s\b' % mm.group(1), body):
                                t.adapter, t.key = ap, re.sub(r'_adapters\.c$', '', f)
                if not t.adapter:
                    t.info = mm.group(1)
        if t.origin == 'h' and not t.adapter and not t.info:
            raise NoSource('0x%08X (%s): a hand port with no *_adapters.c file (registered by a built-in table: boot_adapters.c, hand_adapters.c); the harness has no registry entry for it' % (addr, name))
        if t.src and t.origin != 'h':
            txt = open(t.src, errors='replace').read()
            mm = re.search(r'PPPortInfo\s+(pp_info_\w+)\s*=\s*\{\s*"[^"]*"\s*,\s*0x%08X' % addr, txt, re.I)
            if mm:
                t.info = mm.group(1)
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

    _lock = threading.Lock()
    _plocks = {}
    _syms = None
    _funcs = None

    def func_src(self, name):
        """the one non-test source of the tree that defines the function `name` at the start of a line"""
        if Build._funcs is None or Build._funcs[0] != self.tree:
            m = {}
            for dp, dn, fn in os.walk(self.tree):
                dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures', 'native')]
                for f in fn:
                    if f.endswith('.c'):
                        p = os.path.join(dp, f)
                        try:
                            body = open(p, errors='replace').read()
                        except OSError:
                            continue
                        for mm in re.finditer(r'(?m)^(?!static)[A-Za-z_][\w \t\*]*[ \t\*](\w+)\([^;{}]*\)\s*\{', body):
                            m.setdefault(mm.group(1), []).append(p)
            Build._funcs = (self.tree, m)
        c = Build._funcs[1].get(name, [])
        return c[0] if len(c) == 1 else None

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
        o = os.path.join(self.dir, base + '.o')
        fl = self.flags + ['-I', os.path.dirname(src)] + list(extra)
        key = hashlib.sha1(' '.join(fl).encode()).hexdigest()
        kf = o + '.key'
        ok = os.path.exists(o) and os.path.getmtime(o) >= os.path.getmtime(src) and os.path.exists(kf) and open(kf).read() == key
        if ok:                    # headers: rebuild when any header of the tree is newer
            ok = os.path.getmtime(o) >= self.hdr_mtime()
        if not ok:
            r = sh([CC] + fl + ['-c', src, '-o', o])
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
            for d in self.a.I:
                for f in glob.glob(os.path.join(d, '*.h')):
                    m = max(m, os.path.getmtime(f))
            Build._hm = m
        return Build._hm

    def glue(self, targets):
        """dc_targets.c: the registry entries of the targets (dc_find) and the empty registry pp_registry.c needs"""
        L = ['#include "pp_rt.h"', 'const PPPortInfo *const pp_registry[] = { 0 };', 'const int pp_registry_count = 0;']
        reg, keys = [], []
        for t in targets:
            if t.info:
                L.append('extern const PPPortInfo %s;' % t.info); reg.append('&%s' % t.info)
            elif t.key and t.key not in keys:
                keys.append(t.key)
        # the callees a target declares `dc-direct:` are linked with it; their registry entries are known too, so a registry call that a direct callee
        # makes into another converted function (not in the target's recorded calls) can run that function for real (dc_main.c: dc_unported_call)
        seen = set(t.info for t in targets if t.info)
        for t in targets:
            for f in DIRECT_FILES.get(t.addr, []):
                fp = os.path.join(self.tree, f)
                try:
                    body = open(fp, errors='replace').read()
                except OSError:
                    continue
                for sym in re.findall(r'(?m)^const PPPortInfo (pp_info_\w+)\s*=', body):
                    if sym not in seen:
                        seen.add(sym)
                        L.append('extern const PPPortInfo %s;' % sym)
                        reg.append('&%s' % sym)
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

    def exe(self, srcs, extra_flags=(), exe_tag='', objs_override=None):
        """link the harness with the native sources `srcs` (absolute paths); objs_override: {src: object path}"""
        a = self.a
        objs = [self.obj(os.path.join(HARN, 'dc_main.c'))]
        states = a.state or [os.path.join(HARN, 'state_identity.c')]
        objs += [self.obj(os.path.abspath(s)) for s in states]
        objs.append(self.obj(os.path.join(self.tree, 'runtime/pp_registry.c'), ['-Dpp_unported_call=dc_unported_call'], '.dc'))
        objs.append(self.obj(os.path.join(self.tree, 'core/core.c')))
        objs.append(self.obj(self.glue(self.targets)))
        inc = set()                  # sources an adapter file #includes into its own unit are compiled as part of it
        for t in self.targets:
            if t.adapter:
                for m in re.finditer(r'#include\s+"([^"]+\.c)"', open(t.adapter, errors='replace').read()):
                    for d in (self.tree, os.path.dirname(t.adapter)):
                        f = os.path.realpath(os.path.join(d, m.group(1)))
                        if os.path.exists(f):
                            inc.add(f)
        for s in srcs:
            if os.path.realpath(s) in inc:
                continue
            objs.append((objs_override or {}).get(s) or self.obj(s))
        for s in a.extra:
            objs.append(self.obj(os.path.abspath(s)))
        for t in self.targets:                      # callees declared `dc-direct:` in the header of a target
            for f in DIRECT_FILES.get(t.addr, []):
                fp = os.path.join(self.tree, f)
                if os.path.exists(fp) and os.path.realpath(fp) not in set(os.path.realpath(x) for x in srcs):
                    objs.append(self.obj(fp))
        have = set(srcs) | set(os.path.abspath(x) for x in a.extra)
        for t in self.targets:
            if t.adapter and t.adapter not in srcs:
                objs.append(self.obj(t.adapter))
                # the hand-port sources the adapter lane needs (<key>_adapters.mk: HAND_SRCS += $(GC)/<dir>/<file>.c) and race.c
                mk = t.adapter[:-2] + '.mk'
                need = ['race/race.c']
                if os.path.exists(mk):
                    need += re.findall(r'\$\(GC\)/(\S+\.c)', open(mk).read())
                for n in need:
                    f = os.path.join(self.tree, n)
                    if os.path.exists(f) and f not in have:
                        have.add(f)
                        objs.append(self.obj(f))
                # converted hand ports listed by their registry symbol (pp_info_<name>, defined in their own file): the table
                # of the adapter file names every one, so every one of them is linked
                for sym in set(re.findall(r'\b(pp_info_\w+)\b', open(t.adapter, errors='replace').read())):
                    f = self.info_src(sym)
                    if f and f not in have:
                        have.add(f)
                        objs.append(self.obj(f))
        if os.environ.get('DC_DEBUG_OBJS'): print('OBJS', [os.path.basename(o)[-40:] for o in objs])
        lib = a.lib if a.lib not in (None, True) else None
        if a.lib is True or a.lib is None:
            cand = [os.environ.get('DC_LIB'), os.path.join(os.environ.get('GC_BUILD_DIR', ''), 'ported/libgamecore_ported.a')]
            lib = next((c for c in cand if c and os.path.exists(c)), None)
        name = os.path.join(self.dir, 'dc_%s%s' % (hashlib.sha1((' '.join(objs) + ' '.join('%08X' % t.addr for t in self.targets)).encode()).hexdigest()[:10], exe_tag))
        tmp = '%s.%d.%d' % (name, os.getpid(), threading.get_ident())
        cmd = [CC, '-o', tmp] + list(extra_flags) + objs + ([lib] if lib else []) + ['-lz', '-lm', '-lpthread']
        r = sh(cmd)
        # a hand-port lane links more sources than its .mk lists (the Makefile's SHIM_DEPS carry some): a function the adapter
        # table needs and no linked object defines is looked up in the tree's own sources
        for _round in range(3):
            if not r.returncode or not any(t.adapter for t in self.targets):
                break
            und = sorted(set(re.findall(r'"_?(\w+)", referenced from', r.stderr)))
            add = []
            for u in und:
                f = self.func_src(u)
                if f and f not in have:
                    have.add(f)
                    add.append(f)
            if not add:
                break
            objs += [self.obj(f) for f in add]
            cmd = [CC, '-o', tmp] + list(extra_flags) + objs + ([lib] if lib else []) + ['-lz', '-lm', '-lpthread']
            r = sh(cmd)
        if not r.returncode:
            os.replace(tmp, name)
        if r.returncode:
            msg = r.stderr
            und = sorted(set(re.findall(r'"(_?\w+)", referenced from', msg)))
            hint = ''
            if und:
                hint = '\nundefined symbols: %s\nThe native code calls these directly. Call them through the registry (pp_call_*), pass --lib to link the ' \
                       'production library, or add the file that defines them with --extra.' % ', '.join(und)
            die('link failed:\n%s%s%s' % (msg[-2500:], hint, ('\nlink command: ' + ' '.join(cmd)) if os.environ.get('DC_VERBOSE') else ''), 1)
        return name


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


def ref_tree(a):
    """the reference for --perturb: the unconverted ports. --ref-tree DIR, else `game` at --ref-rev (default: the merge base
    of HEAD and main), exported once into the build directory"""
    if a.ref_tree:
        return tree_path(a.ref_tree)
    rev = a.ref_rev
    if not rev:
        r = sh(['git', '-C', ROOT, 'merge-base', 'HEAD', 'main'])
        rev = r.stdout.strip() if r.returncode == 0 and r.stdout.strip() else 'HEAD'
    full = sh(['git', '-C', ROOT, 'rev-parse', '--verify', rev]).stdout.strip() or die('unknown revision %s' % rev)
    base = os.path.abspath(a.build or os.environ.get('DC_BUILD') or os.path.join(TMP, 'native-diffcheck-build'))
    d = os.path.join(base, 'ref-' + full[:10])
    if not os.path.exists(os.path.join(d, 'game/runtime/pp_rt.h')):
        os.makedirs(d, exist_ok=True)
        r = subprocess.run('git -C %s archive %s game | tar -x -C %s' % (ROOT, full, d), shell=True, capture_output=True, text=True)
        if r.returncode:
            die('git archive %s failed: %s' % (rev, r.stderr))
    return os.path.join(d, 'game')


def perturb(a, t, tree):
    """variants of the recorded calls, run on the reference (identity state, PP_CALLREC build), recorded as new cases"""
    import copy
    rt = ref_tree(a)
    ra = copy.copy(a)
    ra.state, ra.src, ra.lib = [], [], None
    ra.extra = os.environ.get('DC_REF_EXTRA', '').split()      # files the reference build needs besides its own sources (shim objects of a tree without --lib)
    ra.cflags = (a.cflags + ' -DPP_CALLREC=1 -DPP_CALLREC_NOSRC=1').strip()
    ridx = Index(rt)
    files = case_files(a.cases, t.addr, perturbed=False)
    try:
        rtgt = ridx.target(t.addr, *case_origin(files))
    except NoSource as e:
        print('PERT  %-34s 0x%08X  skipped: %s' % (t.name, t.addr, e))
        return
    if not files:
        die('%s: no recorded calls to vary' % t.name, 1)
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
            itg += [ridx.target(int(h, 16)) for h in hd[i + 1].split(',')]
    b = Build(ra, rt, [rtgt] + itg + dts)
    srcs = [rtgt.src]
    for x in itg + dts:
        for y in (x.src if isinstance(x.src, (list, tuple)) else [x.src]):
            if y and y not in srcs:
                srcs.append(y)
    exe = b.exe(srcs)
    out = os.path.join(a.cases, 'perturbed')
    cmd = [exe, '--fn', '0x%08X' % t.addr, '-t', str(min(a.t, 5)), '--perturb', str(a.perturb), '--perturb-out', out] + HDR.get(t.addr, []) + files
    r = subprocess.run(cmd, capture_output=True, text=True)
    if os.environ.get('DC_PERTURB_DEBUG'):
        print((r.stdout + r.stderr)[-3000:])
    m = re.search(r'PERTURB \S+ \S+ variants=(\d+) valid=(\d+) from (\d+) cases', r.stdout)
    if not m:
        print('PERT  %-34s 0x%08X  no variants (%s)' % (t.name, t.addr, (r.stdout + r.stderr).strip()[-300:]))
        return
    print('PERT  %-34s 0x%08X  %s valid variants of %s tried, from %s recorded cases (reference: %s)' % (t.name, t.addr, m.group(2), m.group(1), m.group(3), rt))


HDR = {}
_OWN = {}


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


def hdr_flags(srcs, addr=None):
    """`dc-keep: LO-HI,...` and `dc-const: ADDR=VAL,...` in the header of a converted file (the ROM constants it compiled in:
    the variants leave them alone and every case holds them), and `dc-vary: ADDR=VAL,ADDR=VAL;...` (forced variants: boundaries that
    a pair of words has to hit exactly), `dc-inline: ADDR,...` (callees called directly, a converted function in another file: their
    recorded calls are not expected; link the file with --extra) and `dc-direct: ADDR=file.c,...` (the same, with the file named) and `dc-park:` (a thread main that never returns: the case ends at the first blocking osRecvMesg the call log has no answer for): -> harness flags"""
    keep, const, vary, direct, inl = [], [], [], [], []
    park = False
    for sp in srcs:
        try:
            head = open(sp, errors='replace').read(6000)
        except (OSError, TypeError):
            continue
        if re.search(r'dc-park:', head):
            park = True
        for m in re.finditer(r'dc-keep:\s*([0-9A-Fa-f,\- ]+)', head):
            keep += [x.strip() for x in m.group(1).split(',') if x.strip()]
        for m in re.finditer(r'dc-const:\s*([0-9A-Fa-f=, ]+)', head):
            const += [x.strip() for x in m.group(1).split(',') if x.strip()]
        for m in re.finditer(r'dc-inline:\s*([0-9A-Fa-fx,  ]+)', head):
            inl += [x.strip().replace('0x', '') for x in m.group(1).split(',') if x.strip()]
        for m in re.finditer(r'dc-vary:\s*([0-9A-Fa-f=,; ]+)', head):
            vary.append(m.group(1).strip().replace(' ', ''))
        # `dc-direct: 0xADDR=dir/file.c, ...`: callees the native code calls directly (they are converted, with their own diffcheck;
        # the recorded call of such a callee is not looked for in the call log, and the callee's file is linked in)
        for m in re.finditer(r'dc-direct:\s*([^\n*]+)', head):
            for x in m.group(1).split(','):
                x = x.strip()
                if '=' in x:
                    a_, f_ = x.split('=', 1)
                    if a_.strip().lower().replace('0x', '') not in direct:
                        direct.append(a_.strip().lower().replace('0x', ''))
                    if addr is not None:
                        if f_.strip() not in DIRECT_FILES.setdefault(addr, []):
                            DIRECT_FILES[addr].append(f_.strip())
    return (['--inline', ','.join(inl)] if inl else []) + (['--direct', ','.join(direct)] if direct else []) + (['--keep', ','.join(keep)] if keep else []) + (['--const', ','.join(const)] if const else []) + (['--vary', ';'.join(vary)] if vary else []) + (['--park'] if park else [])


def run_exe(exe, addr, files, a, extra=()):
    extra = list(extra) + HDR.get(addr, [])
    cmd = [exe, '--fn', '0x%08X' % addr, '-t', str(a.t)] + (['-v'] if a.v else []) + (['-x'] if a.x else []) + (['--skip', a.skip] if a.skip else []) + list(extra) + files
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=max(600, a.t * 200))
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
        return Index(tree).target(t.addr, o, src)
    return t


def check_one(a, tree, t):
    try:
        t = retarget(a, tree, t)
    except NoSource as e:
        return dict(fn=t.name, addr=t.addr, status='NOSRC', msg=str(e))
    files = case_files(a.cases, t.addr, not a.recorded_only)
    srcs = [os.path.abspath(s) if os.path.isabs(s) else os.path.join(tree, s) for s in a.src] or ([t.src] if t.src else [])
    b = Build(a, tree, [t])
    if not files:
        return dict(fn=t.name, addr=t.addr, status='NOCASES', msg='no recorded calls in %s (tools/native/record_calls.py)' % a.cases)
    try:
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
    cmd = [exe, '--fn', '0x%08X' % t.addr, '-t', str(a.t)] + HDR.get(t.addr, []) + files      # the header flags: a thread main needs --park here too, or each case runs to its time limit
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
        die('%s: no recorded calls to mutate against' % t.name, 1)
    own = own_srcs(tree, t.addr)      # the file of a converted port's registry entry, when the ROM-header search names another file too
    srcs = [os.path.abspath(s) if os.path.isabs(s) else os.path.join(tree, s) for s in a.src] or ([own[0]] if own else [t.src])
    src_path = srcs[0]
    b = Build(a, tree, [t])
    exe = b.exe(srcs)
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
    span = body_span(src, t.name)
    if not span:
        die('no definition of pp_%s or %s in %s' % (t.name, t.name, src_path), 1)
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
    fl = b.flags + inc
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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('targets', nargs='+')
    ap.add_argument('--tree'); ap.add_argument('--cases', default=os.environ.get('DC_CASES') or os.path.join(TMP, 'native-cases'))
    ap.add_argument('--state', action='append', default=[]); ap.add_argument('--src', action='append', default=[])
    ap.add_argument('--extra', action='append', default=[]); ap.add_argument('--cflags', default=os.environ.get('DC_CFLAGS', ''))
    ap.add_argument('-I', action='append', default=[])
    ap.add_argument('--lib', nargs='?', const=True, default=None)
    ap.add_argument('--build'); ap.add_argument('-v', action='store_true'); ap.add_argument('-x', action='store_true')
    ap.add_argument('-t', type=int, default=20); ap.add_argument('--json'); ap.add_argument('-j', type=int, default=1)
    ap.add_argument('--mutate', action='store_true'); ap.add_argument('--per', type=int, default=8)
    ap.add_argument('--archive', action='store_true'); ap.add_argument('--out')
    ap.add_argument('--perturb', type=int, default=0); ap.add_argument('--ref-tree'); ap.add_argument('--ref-rev')
    ap.add_argument('--recorded-only', action='store_true'); ap.add_argument('--skip', default=''); ap.add_argument('--archive-dir')
    a = ap.parse_args()
    a.extra += os.environ.get('DC_EXTRA', '').split()       # files every build of this run links (the shim objects the registry table names)
    a.cases = os.path.abspath(a.cases)
    tree = tree_path(a.tree)
    idx = Index(tree)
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
    if a.perturb:
        for t in targets:
            perturb(a, t, tree)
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
