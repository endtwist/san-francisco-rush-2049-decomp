#!/usr/bin/env python3
"""game/boot/test/gen_oracle_stubs.py -- the C side of the oracle's stubs (oracle_boot.c `stub=` / `stop=`).

The ROM side of oracle_boot replaces each callee a case lists in `stub=` with a hook in mipsi that logs the call (CALLLOG), stores @PADDR and
returns V0 (or the next value of a `|` sequence); `stop=ADDR:N` halts at the N-th arrival at ADDR. The native C of the boot ports calls its
callees directly, so this script gives the C side the same stubs:

  * every stub / stop address of the case file is mapped to its C symbols (tools/native/callee_map.py callee_symbols(), the mapping dc.py uses,
    plus the C function the oracle's own target table runs for each target address);
  * each source under test is copied with every call (every use inside a function body or a macro body) of such a symbol renamed to
    orc_stub_<symbol>, cast to the callee's own type (the copy is what the oracle compiles; the source and the library keep their names);
  * orc_stubs_gen.c defines orc_stub_<symbol> from the callee's prototype (clang's AST of the source): it hands the call, its argument words
    as the ROM logs them (pointers as N64 addresses, floats as their bits, o32 word layout, or the implicit interface of the oracle's target
    table / IPA maps), to orc_stub_enter (oracle_boot.c), which logs, stores, returns V0 or halts at the stop when the case stubs that address,
    and otherwise calls the real callee with the same arguments.

Usage: gen_oracle_stubs.py OUTDIR CASES ORACLE_C ORACLE_SPINE_C -- CFLAGS.. -- SRC..
Prints the copies to compile (one per source, in order) on stdout.
"""
import os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/native'))
from callee_map import AddressIndex, callee_symbols   # noqa: E402

out, cases, oracle_c, spine_c = sys.argv[1:5]
rest = sys.argv[5:]
assert rest[0] == '--'
k = rest.index('--', 1)
cflags, srcs = rest[1:k], rest[k + 1:]
os.makedirs(out, exist_ok=True)


def die(msg):
    sys.stderr.write('gen_oracle_stubs: %s\n' % msg)
    sys.exit(1)


# ---- the addresses the cases stub or stop at
addrs = set()
for l in open(cases):
    t = l.split('#')[0].split()
    for w in t[2:]:
        if w.startswith('stub='):
            for s in w[5:].split(','):
                addrs.add(int(re.match(r'[0-9A-Fa-f]+', s).group(0), 16) | 0x80000000)
        elif w.startswith('stop='):
            addrs.add(int(re.match(r'[0-9A-Fa-f]+', w[5:]).group(0), 16) | 0x80000000)

# ---- the oracle's target table: target -> ROM address, its C function and where each C parameter is in the ROM's call (a word a0.. / sp+16..
# of the o32 call, or a register / outgoing stack word of an implicit interface: argregs, the IPA maps)
otext = open(oracle_c).read()
tgt = {}            # target name -> (addr, ipa, argregs)
for m in re.finditer(r'\{\s*"(\w+)",\s*0x([0-9A-Fa-f]+)u,\s*0x[0-9A-Fa-f]+u,\s*run_\w+,\s*(NULL|"[^"]*")\s*,\s*\d+\s*(?:,\s*"([^"]*)")?\s*\}', otext):
    tgt[m.group(1)] = (int(m.group(2), 16), None if m.group(3) == 'NULL' else m.group(3)[1:-1], m.group(4))
fn_of = {}          # C function -> (addr, [loc of param i])


def split_top(s):
    parts, d, cur = [], 0, ''
    for c in s:
        if c in '([':
            d += 1
        elif c in ')]':
            d -= 1
        if c == ',' and d == 0:
            parts.append(cur)
            cur = ''
        else:
            cur += c
    if cur.strip():
        parts.append(cur)
    return [p.strip() for p in parts]


def locs_of(args, argregs):
    regs = argregs.split(',') if argregs else None
    locs = []
    for a in args:
        m = re.search(r'\ba\[(\d+)\]', a)
        if not m:
            locs.append(None)
            continue
        i = int(m.group(1))
        locs.append(regs[i] if regs and i < len(regs) else ('w', i))
    return locs


for m in re.finditer(r'(?m)^R\((\w+),\s*(.*)\)\s*$', otext):
    name, body = m.group(1), m.group(2)
    if name not in tgt:
        continue
    c = re.search(r'\b((?!return\b|HOST\b|N64\b|F\b)[A-Za-z_]\w*)\((.*)\)', body)
    if not c:
        continue
    inner = c.group(2)
    # the call's own argument list: up to its matching parenthesis
    d, e = 0, 0
    for e, ch in enumerate(inner):
        if ch == '(':
            d += 1
        elif ch == ')':
            if d == 0:
                break
            d -= 1
    else:
        e = len(inner)
    fn_of[c.group(1)] = (tgt[name][0], locs_of(split_top(inner[:e]) if inner[:e].strip() else [], tgt[name][2]))
stext = open(spine_c).read()
which = dict((w, n) for n, w in re.findall(r'R_SPINE\((\w+),\s*(\w+)\)', otext))
for w, fn, args in re.findall(r'case (ORC_\w+):(?:\s*return\s*(?:\(u32\))?)?\s*(\w+)\(((?:[^()]|\([^()]*\))*)\)\s*;', stext):
    if which.get(w) in tgt:
        fn_of[fn] = (tgt[which[w]][0], locs_of(['a[0]'] if args.strip() and args.strip() != 'NULL' else [], tgt[which[w]][2]))
ipa = {}            # callee address -> [loc of param i] (an IPA map "ADDR=reg,..")
for t in tgt.values():
    for s in (t[1] or '').split(';'):
        if '=' in s:
            a, regs = s.split('=')
            ipa[int(a, 16) | 0x80000000] = regs.split(',')

# the C endpoints of two ROM callees whose name differs (boot_spine.c: the decompressors end in the host resource endpoints, `ROM: 0x80006814
# inflate_rom` and the LZSS decoder 0x80004AFC, with the ROM's arguments)
# boot_libultra.c's __osSetTimerIntr and the virtual-to-physical step of the oracle's osAiSetNextBuffer port (test/audio_adapters.c) are named too
# the native locks (game/native/nat_locks.c): a take / give is the ROM's osRecvMesg / osSendMesg on the lock's queue; their stubs are written by hand
# (oracle_boot.c orc_stub_nat_lock_*: the lock id is the queue) and not generated here
# and text_printf, whose conversions are an argument list natively (render/rdl_text.h RdlArg), the ROM's words after the format
CUSTOM = {'nat_lock_take': 0x80007270, 'nat_lock_give': 0x800075E0, 'nat_lock_create': 0x80006A00, 'pp_text_printf': 0x800BE9E8, 'pp_text_sprintf': 0x800B4360,
          'nat_heap_alloc_records': 0x80097470}   # heap_alloc (heap, bytes) with the records made where it returns (native/nat_heap.c)
EXTRA = {'inflate_rom_to': 0x80006814, 'lzss_decode_to': 0x80004AFC, 'bl_set_timer_intr': 0x8000C294, 'ai_virtual_to_physical': 0x8000D5C0}
idx = AddressIndex(os.path.join(ROOT, 'game'))
ROM_ALIAS = {}       # identifier after `ROM: 0xADDR` in a source header -> ADDR (frontend/pak_error_box.c: pak_error_box_show)
for a_, ids_ in idx.rom_aliases().items():
    for i_ in ids_:
        ROM_ALIAS.setdefault(i_, a_)
names = callee_symbols(idx, sorted(addrs))
for fn, a in list(EXTRA.items()) + list(CUSTOM.items()):
    names.setdefault(fn, a)
for fn, (a, _) in fn_of.items():
    if a in addrs:
        names.setdefault(fn, a)


# ---- the prototypes: clang's AST of each source
def ast(src):
    r = subprocess.run(['cc'] + cflags + ['-w', '-fsyntax-only', '-Xclang', '-ast-dump', '-fno-color-diagnostics', src], capture_output=True, text=True, errors='replace')
    if r.returncode:
        die('AST of %s failed:\n%s' % (src, r.stderr[-2000:]))
    fns, tds = {}, {}
    for l in r.stdout.splitlines():
        if l.startswith(('|-FunctionDecl', '`-FunctionDecl')):
            m = re.search(r" (\w+) '([^']*)'(?::'([^']*)')?( .*)?$", l)
            if m:
                f = fns.setdefault(m.group(1), dict(type=m.group(3) or m.group(2), static=False, used=False))
                f['static'] |= ' static' in (m.group(4) or '')
                f['used'] |= ' used ' in l or ' referenced ' in l
        elif l.startswith(('|-TypedefDecl', '`-TypedefDecl')):
            m = re.search(r" (\w+) '([^']*)'(?::'([^']*)')?", l)
            if m:
                tds[m.group(1)] = m.group(3) or m.group(2)
    return fns, tds


def base(t, tds):
    t = re.sub(r'\b(const|volatile|restrict|__restrict)\b', '', t).strip()
    for _ in range(20):
        if t in tds:
            t = re.sub(r'\b(const|volatile)\b', '', tds[t]).strip()
        else:
            break
    return re.sub(r'\s+', ' ', t)


def kind(t, tds):
    """(C type of the stub, kind): kind p pointer, f float, d double, q 64-bit integer, i other integer, v void, s a struct by value"""
    b = base(t, tds)
    if '*' in b or '[' in b or '(' in b:
        return 'void *', 'p'
    if b == 'void':
        return 'void', 'v'
    if b == 'float':
        return 'float', 'f'
    if b in ('double', 'long double'):
        return 'double', 'd'
    if b in ('long long', 'unsigned long long', 'long long int', 'unsigned long long int'):
        return b, 'q'
    if b in ('long', 'unsigned long'):      # a host long (size_t) is the ROM's 32-bit word
        return b, 'i'
    if b.startswith('enum '):
        return 'int', 'i'
    if b.startswith(('struct ', 'union ')):
        return b, 's'
    return b, 'i'


def proto(t, tds):
    """ret, [params], variadic of a function type string `R (A, B)`"""
    t = t.strip()
    assert t.endswith(')'), t
    d = 0
    for i in range(len(t) - 1, -1, -1):
        if t[i] == ')':
            d += 1
        elif t[i] == '(':
            d -= 1
            if d == 0:
                break
    ret, ps = t[:i].strip(), split_top(t[i + 1:-1])
    var = bool(ps) and ps[-1] == '...'
    if var:
        ps = ps[:-1]
    if ps == ['void']:
        ps = []
    return kind(ret, tds), [kind(p, tds) for p in ps], var


# ---- the copies
word = re.compile(r'[A-Za-z_]\w*')


def rewrite(text, wrapped):
    """every use of a wrapped symbol inside a function body (brace depth > 0) or a macro body: its stub, cast to the callee's type"""
    out, i, n, depth, bol, prev = [], 0, len(text), 0, True, ''
    fn = [None, None]       # the function whose body this is (a call's caller), the last identifier before a '(' at file scope

    def sub(w):
        if fn[0] and not stubs[wrapped[w]]['var']:      # the stub of this caller's calls (orc_caller names it: ORC_STACK_ARGS by caller)
            sites.add((wrapped[w], fn[0])); cur_sites.add((wrapped[w], fn[0]))
            return '((__typeof__(&%s))orc_stub_%s__%s)' % (w, wrapped[w], fn[0])
        return '((__typeof__(&%s))orc_stub_%s)' % (w, wrapped[w])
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
            out.append(text[i:j + 1]); i = j + 1; bol = False; prev = '"'
            continue
        if c == '#' and bol:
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
            m = re.match(r'#\s*define\s+(\w+)(\([^)]*\))?', seg)
            if m:       # a macro body that calls a wrapped symbol
                body = seg[m.end():]
                body = re.sub(r'(?<![.\w>])\b(%s)\b(?=\s*\()' % '|'.join(map(re.escape, wrapped)), lambda mm: sub(mm.group(1)), body) if wrapped else body
                seg = seg[:m.end()] + body
            out.append(seg); i = k
            continue
        if c == '{':
            if depth == 0:
                fn[0] = fn[1]
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                fn[0] = None
        if c.isalpha() or c == '_':
            w = word.match(text, i).group(0)
            if depth == 0 and re.match(r'\s*\(', text[i + len(w):]):
                fn[1] = w
            member = prev in ('.', '->')
            out.append(sub(w) if w in wrapped and depth > 0 and not member else w)
            i += len(w); bol = False; prev = 'w'
            continue
        out.append(c)
        if not c.isspace():
            prev = '->' if (c == '>' and out[-2:-1] == ['-']) else c
        bol = c == '\n' or (bol and c in ' \t')
        i += 1
    return ''.join(out)


def strip_comments(t):
    return re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', t, flags=re.S))


def absinc(text, d):
    """the copy lives in OUTDIR: an #include "x" that names a file next to the source names it by its absolute path"""
    def f(m):
        p = os.path.normpath(os.path.join(d, m.group(2)))
        return '%s"%s"' % (m.group(1), p) if os.path.exists(p) else m.group(0)
    return re.sub(r'(?m)^(\s*#\s*include\s+)"([^"]+)"', f, text)


# function words: a function the C passes as a pointer argument (a thread's entry) is logged as the ROM function's address. The functions of the sources
# that have one: the names above, the oracle's targets, and the C wrapper the scheduler thread starts (boot_sched.c scheduler_entry runs __scMain)
FN_WORDS = dict((fn, a) for fn, (a, _) in fn_of.items())
FN_WORDS.update(EXTRA)
FN_WORDS.update({'scheduler_entry': 0x8000063C})
fn_tables = []
stubs = {}          # stub key -> dict(name, addr, ret, params, var, static, src)
sites = set()       # (stub key, the C function that calls it)
cur_sites = set()   # the same, of the source being copied
copies = []
for src in srcs:
    src = os.path.abspath(src)
    fns, tds = ast(src)
    text = open(src, errors='replace').read()
    files = [(src, text)]
    m = re.search(r'(?m)^#include\s+"([^"]+\.c)"\s*$', text)
    inc = os.path.normpath(os.path.join(os.path.dirname(src), m.group(1))) if m else None
    if inc:         # a unit that includes a .c file (oracle_spine.c): the included file is the code under test, the includer's own text is not
        files = [(inc, open(inc, errors='replace').read())]
    wrapped = {}
    for nm, ad in names.items():
        f = fns.get(nm)
        if not f or not any(re.search(r'\b%s\b' % re.escape(nm), t) for _, t in files):
            continue
        r, ps, var = proto(f['type'], tds)
        if r[1] == 's' or any(p[1] == 's' for p in ps):
            die('%s (0x%08X): a struct by value' % (nm, ad))
        key = ('%s_%s' % (re.sub(r'\W', '_', os.path.splitext(os.path.basename(src))[0]), nm)) if f['static'] else nm
        wrapped[nm] = key
        if key in stubs and (stubs[key]['ret'], stubs[key]['params']) != (r, ps):
            die('%s: two prototypes (%s / %s)' % (nm, stubs[key]['params'], ps))
        stubs[key] = dict(name=nm, addr=ad, ret=r, params=ps, var=var, static=f['static'], src=src)
    cur_sites.clear()
    body_ = rewrite(files[0][1], wrapped)
    new_sites = set(cur_sites)
    head = ''.join('extern void orc_stub_%s(void);   /* game/boot/test/gen_oracle_stubs.py: the oracle stub of 0x%08X */\n' % (k_, names[n_]) for n_, k_ in sorted(wrapped.items()))
    head += ''.join('extern void orc_stub_%s__%s(void);\n' % st for st in sorted(new_sites))
    tail = ''.join('\n__attribute__((used)) void *const orc_real_%s = (void *)&%s;   /* the stub calls the static callee through it */' % (k_, n_)
                   for n_, k_ in sorted(wrapped.items()) if stubs[k_]['static'])
    base_ = os.path.basename(src)
    defs = []
    for nm, ad in sorted(list(FN_WORDS.items()) + list(names.items())):
        if nm in fns and any(re.search(r'(?m)^[A-Za-z_][\w \t\*]*[ \t\*]%s\s*\([^;{}]*\)\s*(?:/\*[^{};]*?\*/\s*)*\{' % re.escape(nm), t) for _, t in files) \
                and nm not in [d[0] for d in defs]:
            defs.append((nm, ad))
    for nm, f in sorted(fns.items()):     # a function the source names without calling it (a callback argument), with a ROM address of its name
        ad = idx.names.get(nm) or next((a for a, mm in idx.manifest.items() if mm['name'] == nm), None) or ROM_ALIAS.get(nm)
        if ad is None or nm in [d[0] for d in defs] or f['static']:
            continue
        if any(re.search(r'(?<![\w.>])%s\b(?!\s*\()' % re.escape(nm), strip_comments(t)) for _, t in files):
            defs.append((nm, ad))
    if defs:
        tn = 'orc_fns_' + re.sub(r'\W', '_', os.path.splitext(base_)[0])
        tail += '\n/* the functions of this file with a ROM address (a function pointer argument is logged as it) */\nconst struct { const void *fn; unsigned addr; } %s[] = {\n%s    { 0, 0 } };' % (
            tn, ''.join('    { (const void *)&%s, 0x%08Xu },\n' % d for d in defs) +
            ''.join('    { (const void *)orc_stub_%s, 0x%08Xu },\n' % (wrapped[d[0]], d[1]) for d in defs if d[0] in wrapped))   # the name in a body is its stub
        fn_tables.append(tn)
    dst = os.path.join(out, 'orc_' + base_)
    if inc:
        idst = os.path.join(out, 'orc_inc_' + os.path.basename(inc))
        open(idst, 'w').write(absinc(head + '#line 1 "%s"\n' % inc + body_ + tail + '\n', os.path.dirname(inc)))
        open(dst, 'w').write('#line 1 "%s"\n' % src + text.replace(m.group(0), '#include "%s"' % idst) + '\n')
    else:
        open(dst, 'w').write(head + '#line 1 "%s"\n' % src + body_ + tail + '\n')
    copies.append(dst)


for p in copies:
    t = open(p).read()
    src = re.search(r'#line 1 "([^"]+)"', t).group(1)
    open(p, 'w').write(absinc(t, os.path.dirname(src)))


# ---- the stubs
def o32(params, locs):
    """C parameter i -> its place in the ROM's call: ('w', k) word a0.. / sp+16.., 'f12' / 'f14', or a register of an implicit interface"""
    if locs is not None:
        return locs
    res, w = [], 0
    fp_first = bool(params) and params[0][1] in 'fd'
    for i, (_, kd) in enumerate(params):
        if kd in 'dq' and w & 1:
            w += 1
        if fp_first and i < 2 and kd in 'fd' and (i == 0 or params[0][1] in 'fd'):
            res.append(('fpr', 12 + 2 * i, w))
        else:
            res.append(('w', w))
        w += 2 if kd in 'dq' else 1
    return res


# a native interface that passes a different pointer than the ROM's: the word the ROM's call holds is the native pointer's address plus an offset.
# osSpTaskLoad / osSpTaskStartGo / osSpTaskYielded take the scheduler task natively (game/native/nat_hw.h); the ROM passes its embedded OSTask (+0x10)
ADJ = {0x8000794C: {0: 0x10}, 0x80007AB4: {0: 0x10}, 0x80007730: {0: 0x10}}
SREG = {'s0': 's0', 's1': 's1', 's3': 's3', 'sp+0': 'sp0', 'fp': 'fp', 's4': 's4'}
L = ['/* generated by game/boot/test/gen_oracle_stubs.py: the oracle\'s C stubs (see its header). Do not edit. */',
     '#include <stdarg.h>', '#include <stdint.h>', '#include <string.h>',
     'typedef struct { uint32_t addr, nw; uint32_t w[8]; uint32_t f12, f14; uint32_t s0, s1, s3, s4, sp0, fp; } OrcCall;',
     'int orc_stub_enter(const OrcCall *c, uint32_t *v0);   /* oracle_boot.c: 1 when the case stubs c->addr (v0: its result) */',
     'uint32_t orc_n64(const void *p);                      /* oracle_boot.c: a pointer as the ROM logs it */',
     'uint32_t orc_arg_n64(const void *p, uint32_t callee, int arg, uint32_t w0);   /* oracle_boot.c: pointer argument `arg` of the callee (a local of the C run: the ROM\'s stack cell) */',
     'void *nat_map_host(uint32_t n64);',
     'static uint32_t orc_fbits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }',
     'static uint64_t orc_dbits(double f) { uint64_t u; memcpy(&u, &f, 8); return u; }', '']
for key, s in sorted(stubs.items()):
    if key in CUSTOM:
        continue
    ad, (rt, rk), ps = s['addr'], s['ret'], s['params']
    locs = fn_of.get(s['name'], (None, None))[1] if fn_of.get(s['name'], (0,))[0] == ad else None
    if locs is None and ad in ipa:
        locs = ipa[ad]
    if locs is not None and len(locs) < len(ps):
        locs = list(locs) + [None] * (len(ps) - len(locs))
    pl = o32(ps, locs)
    decl = ', '.join('%s p%d' % (t, i) for i, (t, _) in enumerate(ps)) + (', ...' if s['var'] else '')
    L.append('/* 0x%08X %s (%s) */' % (ad, s['name'], os.path.relpath(s['src'], ROOT)))
    if s['static']:
        L.append('extern void *const orc_real_%s;' % key)
        real = 'orc_real_%s' % key
    else:
        L.append('extern char orc_sym_%s[] __asm__("%s%s");' % (key, '_' if sys.platform == 'darwin' else '', s['name']))
        real = '(void *)orc_sym_%s' % key
    L.append('%s orc_stub_%s(%s)' % (rt, key, decl or 'void'))
    L.append('{')
    L.append('    OrcCall c; uint32_t v0; memset(&c, 0, sizeof c); c.addr = 0x%08Xu;' % ad)
    if s['var']:
        L.append('    va_list va; va_start(va, p%d); long x[8]; for (int i = 0; i < 8; i++) x[i] = va_arg(va, long); va_end(va);' % (len(ps) - 1))
    for i, ((t, kd), loc) in enumerate(zip(ps, pl)):
        val = {'p': 'orc_arg_n64(p%d, 0x%08Xu, %d, c.w[0])' % (i, ad, i), 'f': 'orc_fbits(p%d)' % i, 'i': '(uint32_t)p%d' % i}.get(kd)
        if kd == 'p' and i in ADJ.get(ad, {}):
            val = '(p%d ? orc_arg_n64(p%d, 0x%08Xu, %d, c.w[0]) + 0x%Xu : 0u)' % (i, i, ad, i, ADJ[ad][i])
        if loc is None:
            continue
        if isinstance(loc, tuple) and loc[0] == 'fpr':
            L.append('    c.%s = %s;' % ('f12' if loc[1] == 12 else 'f14', 'orc_fbits(p%d)' % i if kd == 'f' else '(uint32_t)orc_dbits(p%d)' % i))
        elif isinstance(loc, tuple):
            w = loc[1]
            if kd in 'dq':
                v = 'orc_dbits(p%d)' % i if kd == 'd' else '(uint64_t)p%d' % i
                L.append('    if (%d < 8) c.w[%d] = (uint32_t)(%s >> 32); if (%d < 8) c.w[%d] = (uint32_t)%s;' % (w, w, v, w + 1, w + 1, v))
            elif w < 8:
                L.append('    c.w[%d] = %s;' % (w, val))
        elif loc in SREG:
            L.append('    c.%s = %s;' % (SREG[loc], val if kd in 'pfi' else '(uint32_t)p%d' % i))
        else:
            die('%s: unknown place %s' % (s['name'], loc))
    if s['var']:
        w0 = (pl[-1][1] + 1) if pl and isinstance(pl[-1], tuple) and pl[-1][0] == 'w' else len(ps)
        L.append('    for (int i = 0; i < 8 && %d + i < 8; i++) c.w[%d + i] = (unsigned long)x[i] > 0xFFFFFFFFul ? orc_n64((void *)x[i]) : (uint32_t)x[i];' % (w0, w0))
    ret = {'v': 'return;', 'p': 'return nat_map_host(v0);', 'q': 'return (%s)((uint64_t)v0 << 32);' % rt,
           'f': 'return 0.0f;   /* the ROM stub leaves f0 */', 'd': 'return 0.0;', 'i': 'return (%s)(int32_t)v0;' % rt}[rk]
    L.append('    if (orc_stub_enter(&c, &v0)) { %s }' % ret)
    fty = '%s (*)(%s)' % (rt, ', '.join(t for t, _ in ps) + (', ...' if s['var'] else '') if ps or s['var'] else 'void')
    args = ', '.join(['p%d' % i for i in range(len(ps))] + (['x[%d]' % i for i in range(8)] if s['var'] else []))
    L.append('    %s((%s)%s)(%s);' % ('' if rk == 'v' else 'return ', fty, real, args))
    L.append('}')
    L.append('')
L.append('extern const char *orc_caller;   /* oracle_boot.c: the C function of the current stubbed call */')
for key, caller in sorted(sites):
    st = stubs[key]
    (rt, rk), ps = st['ret'], st['params']
    decl = ', '.join('%s p%d' % (t, i) for i, (t, _) in enumerate(ps)) or 'void'
    args = ', '.join('p%d' % i for i in range(len(ps)))
    L.append('%s orc_stub_%s(%s);' % (rt, key, decl) if key in CUSTOM else '')
    L.append('%s orc_stub_%s__%s(%s) { orc_caller = "%s"; %sorc_stub_%s(%s); }' % (rt, key, caller, decl, caller, '' if rk == 'v' else 'return ', key, args))
L.append('typedef struct { const void *fn; unsigned addr; } OrcFnWord;')
L += ['extern const OrcFnWord %s[];' % t for t in fn_tables]
L.append('const OrcFnWord *const orc_fn_tables[] = { %s };' % ', '.join(fn_tables + ['0']))
open(os.path.join(out, 'orc_stubs_gen.c'), 'w').write('\n'.join(L) + '\n')
# the addresses no symbol of the sources was wrapped for (the C has no direct call of them, or the call is in code not compiled here)
got = set(s['addr'] for s in stubs.values())
open(os.path.join(out, 'orc_stubs_unwrapped.txt'), 'w').write(''.join('%08X\n' % a for a in sorted(addrs - got)))
# an address no call of the C reaches must be a call the port drops by design (oracle_boot.c ORC_DROPPED, each with where it is dropped)
dropped = set(int(x, 16) for x in re.findall(r'\{\s*0x([0-9A-Fa-f]{8})u,\s*"', otext[otext.index('ORC_DROPPED[]'):]))
if addrs - got - dropped:
    die('stub / stop addresses that no C call reaches and ORC_DROPPED does not name: %s' % ' '.join('%08X' % a for a in sorted(addrs - got - dropped)))
print(' '.join(copies + [os.path.join(out, 'orc_stubs_gen.c')]))
