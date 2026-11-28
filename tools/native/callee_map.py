"""tools/native/callee_map.py -- the one mapping of a ROM callee address to the C symbols that implement it.

Used by tools/native/dc.py (the diffcheck driver: which callee symbols of the code under test are renamed to trampolines) and by
tools/native/callee_symbols_check.py (the static check of the same mapping against the production library). Both call callee_symbols();
nothing else maps an address to a symbol.

Sources of a name: the level table (tools/coverage/data/levels.tsv), the registry manifest of the tree (runtime/manifest.tsv),
tools/native/callee_interfaces.tsv (the function name and the symbol after the colon of `implemented_in`), and the identifiers after
`ROM: 0xADDR` in the header of a source file of the tree. Each name gives three symbols: itself, its native routine (native_form) and pp_<name>.
"""
import os, re, threading

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))

_NATIVE = None


def _native_forms():
    """ROM name -> the C symbol of its native routine: the routines that were named nat_<ROM name> before the rename of the nat_ layer
    (tools/native/rename_nat.tsv: lib_<name> for the boot segment's C library, libm and gu, a role name for the rest)"""
    global _NATIVE
    if _NATIVE is None:
        m = {}
        for l in open(os.path.join(HERE, 'rename_nat.tsv'), encoding='utf-8'):
            t = l.rstrip('\n').split('\t')
            if len(t) >= 4 and t[2] == 'symbol' and t[3] == '*' and t[0].startswith('nat_') and len(t[0]) > 4:
                m[t[0][4:]] = t[1]
        _NATIVE = m
    return _NATIVE


def native_form(name):
    """the C symbol of the native routine of ROM function `name` (lib_<name> when the map names none)"""
    return _native_forms().get(name, 'lib_' + name)


def rom_name_of(sym):
    """the ROM name a native routine or pp_ symbol stands for (the inverse of native_form; pp_<name> -> name)"""
    inv = {v: k for k, v in _native_forms().items()}
    if sym in inv:
        return inv[sym]
    return re.sub(r'^(lib_|pp_)', '', sym)

_ROM_LOCK = threading.Lock()     # the harness resolves targets in threads (-j)


class AddressIndex:
    """name <-> ROM address (levels.tsv), the registry manifest of the tree, and where each ROM address is implemented (a `ROM: 0xADDR` header
    line of a source file)"""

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
                    self.manifest[int(t[0], 16)] = dict(name=t[1], origin=t[4], src=t[6], sig=t[2], ret=t[3])
        self._rom = None
        self._alias = {}

    def rom_aliases(self):
        """ROM address -> identifiers that follow `ROM: 0xADDR` in a source header (the function's name, an alias)"""
        self.rom_index()
        return self._alias

    def rom_index(self):
        """ROM address -> source files whose header names it"""
        if self._rom is None:
            with _ROM_LOCK:     # published only when complete: a thread that saw a half-built index found no file for an address (NOSRC)
                if self._rom is None:
                    self._build_rom_index()
        return self._rom

    def _build_rom_index(self):
        rom, alias = {}, dict(self._alias)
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
                for m in re.finditer(r'ROM:\s*0x([0-9A-Fa-f]{8})([^\n]*)', head):
                    rom.setdefault(int(m.group(1), 16), []).append(p)
                    for ident in re.findall(r'\b([A-Za-z_]\w{3,})\b', m.group(2)):
                        if ident not in ('bytes', 'none', 'size', 'alias', 'ROM'):
                            alias.setdefault(int(m.group(1), 16), set()).add(ident)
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
                            if p not in rom.setdefault(a, []):
                                rom[a].append(p)
        self._alias = alias
        self._rom = rom


_CI = None


def callee_iface_symbols():
    """ROM address -> C symbols named by tools/native/callee_interfaces.tsv (the function name and the symbol of `implemented_in`, file:symbol)"""
    global _CI
    if _CI is None:
        _CI = {}
        f = os.path.join(HERE, 'callee_interfaces.tsv')
        if os.path.exists(f):
            for l in open(f):
                t = l.rstrip('\n').split('\t')
                if len(t) > 2 and t[0].startswith('0x'):
                    names = [t[2]]
                    if len(t) > 7 and ':' in t[7]:
                        names.append(t[7].rsplit(':', 1)[1].strip())
                    _CI.setdefault(int(t[0], 16), []).extend(n for n in names if re.fullmatch(r'\w+', n))
    return _CI


def callee_symbols(idx, addrs):
    """C symbol -> ROM address for the callee addresses `addrs`: the names of an address (level table, manifest, callee_interfaces.tsv, the identifiers
    after `ROM: 0xADDR` in the header of the file that defines it) and their native routine / pp_ forms"""
    ci = callee_iface_symbols()
    al = idx.rom_aliases()
    m = {}
    for ad in addrs:
        names = [n.strip() for n in idx.addrs.get(ad, '').split(' / ') if n.strip()]
        if ad in idx.manifest:
            names.append(idx.manifest[ad]['name'])
        names += ci.get(ad, []) + sorted(al.get(ad, []))
        for n in names:
            if not re.fullmatch(r'[A-Za-z_]\w*', n):
                continue
            for c in (n, native_form(n), 'pp_' + n):
                m.setdefault(c, ad)
    return m


def source_definitions(tree):
    """{symbol: [source files of the tree that define it]}: a function (a non-static definition at the start of a line), a registry entry
    (`PPPortInfo sym = ...`) or a global variable (a function-pointer variable among them). dc.py links the file that defines each undefined symbol of the code under test; the static
    check counts these files as the answer for a callee the production library does not hold (the platform code of game/native, the boot code)."""
    m = {}
    fdef = re.compile(r'(?m)^(?!static)[A-Za-z_][\w \t\*]*[ \t\*](\w+)\([^;{}]*\)\s*(?:/\*[^{};]*?\*/\s*)*\{')   # a comment may sit between `)` and `{`
    idef = re.compile(r'(?m)^(?:const\s+)?PPPortInfo\s+(\w+)\s*=')
    gdef = re.compile(r'(?m)^(?!static|extern|typedef|return|else|#)(?:const\s+|volatile\s+)*[A-Za-z_][\w \t\*]*?[ \t\*](\w+)(?:\[[^\]]*\])*\s*(?:=|;)')
    # a function-pointer variable (`void (*race_load_spin_hook)(void);`, `s32 (*hooks[4])(s32) = {...};`): gdef stops at its parentheses
    pdef = re.compile(r'(?m)^(?!static|extern|typedef|return|else|#)(?:const\s+|volatile\s+)*[A-Za-z_][\w \t\*]*?\(\s*\*\s*(?:const\s+)?(\w+)(?:\[[^\]]*\])*\s*\)\s*\([^;{}()]*\)\s*(?:=|;)')
    # the host shim table (pp_shim_lookup: the OS / libultra / libc functions without a port) left game/runtime for the harness (tools/native/harness/shims)
    # (a reference tree from before the move keeps its own table in runtime/shims/gen: its stand-in root's tools/ is this checkout's, whose shims are not its)
    roots = [tree] + [d for d in (os.path.join(os.path.dirname(os.path.abspath(tree)), 'tools', 'native', 'harness', 'shims'),)
                      if os.path.isdir(d) and not os.path.isdir(os.path.join(tree, 'runtime', 'shims', 'gen'))]
    for dp, dn, fn in (w for r in roots for w in os.walk(r)):
        dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures', 'proof')]
        for f in fn:
            if f.endswith('.c'):
                p = os.path.join(dp, f)
                try:
                    body = open(p, errors='replace').read()
                except OSError:
                    continue
                for rx in (fdef, idef, gdef, pdef):
                    for mm in rx.finditer(body):
                        if p not in m.setdefault(mm.group(1), []):
                            m[mm.group(1)].append(p)
    return m


def source_rank(path):
    """several definitions of a symbol: the platform code (game/native) first, then anything but the host core (game/core), then by path"""
    if path.endswith('/native/cont.c'):      # the platform test's copy of the Controller Pak layer: production links the boot lane's (boot_libultra.c, boot_pfs*.c) under the same names
        return (3, path)
    return (0 if '/native/' in path else (2 if '/core/' in path else 1), path)
