#!/usr/bin/env python3
"""tools/port/regcheck.py DISPATCH.tsv MERGE_SOURCES.mk — static half of the
registry conflict check (docs/071 sec. 4). The runtime half is
game/tests/oracle/test/regcheck.c (duplicate addresses, duplicate hand
registrations, hand-vs-registry signature), which writes DISPATCH.tsv.

Checks, each an ERROR unless allow-listed in tools/port/data/regcheck_allow.txt:
  CALLSIG   a pp_call site whose argument signature differs from the dispatch
            target's (fewer args: the port reads argument slots the caller never
            filled; more args / another kind: the two sides disagree on the ABI)
  CALLRET   a pp_call site that reads a return of another class than the target
            returns (pp_call_f on an int function, pp_call_i on a float one, a
            value read from a void port: the port returns 0 where the ROM leaves a
            register)
  HANDRET   CALLRET in the hand-port lanes (frontend, boot, crash, track, race ...: the HAND_SRCS of
            ported/hand/*_adapters.mk and game/boot/*.c), including calls through a file's own
            wrapper macros (`#define CI(addr, sig, ...) pp_call_i(addr, sig, ...)`): a value read from a
            void port is 0 in production, while the lane's own oracle ran the callee as ROM code and saw
            the ROM's v0 (the engine_rpm_calc bug, docs/135)
  IPAMAP    two IPA register maps (any lane's ipa/argmap/capture map file) give
            the same ROM address different register orders: the lanes disagree on
            the PPArg order of that function (the 0x800B6788 class of bug)
  INLSIG    an inlined copy of a shared ROM routine (port.py emits callees as
            `static /* NAME @ 0xADDR: ... */ RET pp_NAME(PARAMS)` in the caller's
            file) whose parameter list differs from the routine's canonical
            signature: the dispatch target's when the address is registered,
            else the majority of all copies in the production sources. The
            caller's copy then calls with a different ABI than the ROM (the
            0x800CA3B4 heap-free bug, docs/073: a 1-parameter copy of the heap
            free 0x80095FD8, whose ROM takes address+tag in a1/a2, calling the
            block lookup 0x80095EF4 with one argument where the ROM passes three)
  CALLSIG   (also) a pp_call site to an UNREGISTERED address whose signature
            differs from the canonical inlined-copy signature of that address
A CALLSIG with FEWER arguments than the target reads is never allow-listable
(docs/073 sec. 13): the port then reads argument slots the ROM caller filled and
the C caller did not (0 instead of the ROM's register) -- the class of the
0x800CA3B4 heap-free bug, which a baseline allow-list line had hidden. The fix is
always the caller passing what the ROM passes (or the target's signature).
Not errors (docs/073): a call that passes MORE arguments than the target reads,
with the target's signature as prefix, when the target is
  - an overlay address (0x8038A400..0x803BB380): whatever image is resident
    runs, so the caller passes the ROM's full o32 register state (pp_ovl_dispatch);
  - a vararg function listed in tools/port/data/varargs.txt (the variadic words
    follow the fixed signature; the port lays them out as the ROM's o32 slots).
These are counted as OVLARGS / VARARGS lines in the summary.
Allow-list lines:  KIND 0xADDR [CALLER-FILE-BASENAME] reason...
`regcheck.py --selftest`: the heap-free bug shape must be reported (run by make regcheck).
Env REGCHECK_ALLOW: another allow-list file (selftest).
"""
import os, re, sys, glob

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')   # the tree: game (default) | a path to a scratch copy (tools/refactor/tree.sh)
GCN = os.path.basename(os.path.normpath(GCT))
GC = GCT
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout (docs/133)
CALL_RE = re.compile(r'pp_call(?:_([vifdl]))?\(\s*(0x[0-9A-Fa-f]+)u?\s*,\s*"([a-zA-Z]*)"', re.S)
INC_RE = re.compile(r'^\s*#\s*include\s+"([^"]+\.c)"', re.M)


def load_dispatch(path):
    hand, reg = {}, {}
    for line in open(path).read().splitlines()[1:]:
        a, name, sig, ret, origin, tier = line.split('\t')
        (hand if tier == 'hand' else reg)[int(a, 16)] = (name, sig, ret, origin, tier)
    return hand, reg


def sources(mk):
    txt = open(mk).read().replace('\\\n', ' ')
    m = re.search(r'^PP_PROD_SRCS\s*:=\s*(.*)$', txt, re.M)
    srcs = [s if os.path.isabs(s) else os.path.join(GC, s) for s in (m.group(1).split() if m else [])]   # runtime/ports.mk: tree-relative
    srcs += sorted(layout.glob(GC, 'ported/hand/*.c'))
    for d in ('race', 'physics', 'ai'):   # hand-port sources (HAND_SRCS) of the adapter lanes
        srcs += [f for f in sorted(glob.glob(os.path.join(GC, d, '*.c'))) if not os.path.basename(f).startswith('test_')]
    seen, out = set(), []
    while srcs:
        f = os.path.normpath(srcs.pop(0))
        if f in seen or not os.path.exists(f):
            continue
        seen.add(f); out.append(f)
        for inc in INC_RE.findall(open(f, errors='replace').read()):
            srcs.append(os.path.join(os.path.dirname(f), inc))
    return out


CAST_RE = re.compile(r'\(\s*(?:const\s+)?(?:[us](?:8|16|32|64)|f32|f64|void|int|unsigned)\s*\*?\s*\)')


def statement_level(txt, pos):
    """the call at pos is a whole expression statement (its value discarded)."""
    k = max(txt.rfind(';', 0, pos), txt.rfind('{', 0, pos), txt.rfind('}', 0, pos))
    seg = CASE_RE.sub('', txt[k + 1:pos])   # `case N:` / `default:` labels start a statement too
    pre = CAST_RE.sub('', seg).replace('(', '').strip()
    if pre:
        return False
    # the matching close paren, then only ')' up to ';'
    depth, i = 0, txt.index('(', pos)
    while i < len(txt):
        if txt[i] == '(':
            depth += 1
        elif txt[i] == ')':
            depth -= 1
            if depth == 0:
                break
        i += 1
    rest = txt[i + 1:txt.find(';', i) if txt.find(';', i) >= 0 else len(txt)]
    return rest.replace(')', '').strip() == ''


def load_allow():
    allow = []
    p = os.environ.get('REGCHECK_ALLOW') or os.path.join(HERE, 'data', 'regcheck_allow.txt')
    if os.path.exists(p):
        for line in open(p):
            t = line.split()
            if len(t) >= 2 and not t[0].startswith('#'):
                allow.append((t[0], int(t[1], 16), t[2] if len(t) > 2 and not t[2].startswith('#') and '.c' in t[2] else None))
    return allow


USED = set()


def allowed(allow, kind, addr, fname):
    for i, (k, a, f) in enumerate(allow):
        if k == kind and a == addr and (f is None or f == os.path.basename(fname)):
            USED.add(i)
            return True
    return False


def load_varargs():
    va = {}
    p = os.path.join(HERE, 'data', 'varargs.txt')
    if os.path.exists(p):
        for line in open(p):
            t = line.split()
            if t and not t[0].startswith('#'):
                va[int(t[0], 16)] = t[1] if len(t) > 1 else ''
    return va


OVL_LO, OVL_HI = 0x8038A400, 0x803BB380


def ipa_files():
    pats = ['ported/test/ipa_maps.txt', 'ported/test/capture_maps.txt',
            'wave2/*/ipa_maps*.txt', 'wave2/*/test/ipa_maps*.txt',
            'physics/test/ipa_maps*.txt', '*/test/ipa_maps*.txt']
    out = []
    for p in pats:
        out += layout.glob(GCT, p) if p.startswith(('ported/', 'wave2/')) else glob.glob(os.path.join(GCT, p))
    return sorted(set(out))


DEF_RE = re.compile(r'/\*\s*(\w+)\s*@\s*(0x[0-9A-Fa-f]{8}):[^*]*\*/\s*(?:static\s+)?(?:inline\s+)?'
                    r'((?:const\s+)?\w+(?:\s*\*)?)\s+pp_(\w+)\s*\(([^)]*)\)\s*\{')


def ckind(t):
    t = t.replace('const', '').replace('volatile', '').strip()
    if '*' in t:
        return 'i'
    t = t.split()[0] if t.split() else t
    return {'f32': 'f', 'float': 'f', 'f64': 'd', 'double': 'd', 'u64': 'l', 's64': 'l',
            'void': 'v'}.get(t, 'i')


def param_sig(params):
    params = params.strip()
    if params in ('', 'void'):
        return ''
    out = ''
    for p in params.split(','):
        p = p.strip()
        if p == '...':
            continue
        typ = re.sub(r'\w+\s*$', '', p) if re.search(r'\w\s+\**\s*\w+$', p) else p
        out += ckind(typ if typ.strip() else p)
    return out


# An inlined copy without the old `/* NAME @ 0xADDR ... */` marker (the readability rewrite, docs/140,
# replaced those comments with file headers): `static RET pp_NAME(PARAMS) {`, its address found from the
# function's name (every ROM function has a unique reviewed name: the port manifest and the name tables).
STATIC_DEF_RE = re.compile(r'^[ \t]*(?:static\s+)?(?:inline\s+)?((?:const\s+)?\w+(?:\s*\*)?)\s+pp_(\w+)\s*\(([^)]*)\)\s*\{',
                           re.M)
_NAME_ADDR = None


def name_addr():
    """name -> ROM address from game/runtime/manifest.tsv and tools/refactor/function_names*.tsv."""
    global _NAME_ADDR
    if _NAME_ADDR is not None:
        return _NAME_ADDR
    m, amb = {}, set()
    def put(n, a):
        if not n or not a:
            return
        if n in m and m[n] != a:
            amb.add(n)
        m[n] = a
    root = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
    mf = os.path.join(root, 'game', 'runtime', 'manifest.tsv')
    if os.path.exists(mf):
        for l in open(mf, errors='replace'):
            f = l.rstrip('\n').split('\t')
            if len(f) > 1 and f[0].startswith('0x'):
                put(f[1], int(f[0], 16))
    for t in ('function_names.tsv', 'function_names_extra.tsv'):
        fp = os.path.join(root, 'tools', 'refactor', t)
        if not os.path.exists(fp):
            continue
        for l in open(fp, errors='replace'):
            f = l.rstrip('\n').split('\t')
            if len(f) > 3 and f[1].startswith('0x'):
                put(f[3] or f[2], int(f[1], 16))
    lv = os.path.join(root, 'tools', 'coverage', 'data', 'levels.tsv')
    if os.path.exists(lv):
        for l in open(lv, errors='replace'):
            f = l.rstrip('\n').split('\t')
            if len(f) > 2 and f[1].startswith('0x'):
                put(f[2], int(f[1], 16))
    for n in amb:
        m.pop(n, None)
    _NAME_ADDR = m
    return m


def inline_copies(files):
    """[(addr, name, sig, file, line)] of every inlined copy of a ROM routine: the old commented
    port.py form, or a static definition whose name is a ROM function's reviewed name."""
    out = []
    na = name_addr()
    for f in files:
        txt = open(f, errors='replace').read()
        seen = set()
        for m in DEF_RE.finditer(txt):
            seen.add(m.group(4))
            if int(m.group(2), 16) == 0:   # local helper of the decomp source, not a ROM routine
                continue
            out.append((int(m.group(2), 16), m.group(1), param_sig(m.group(5)), f,
                        txt.count('\n', 0, m.start()) + 1))
        for m in STATIC_DEF_RE.finditer(txt):
            n = m.group(2)
            if n in seen or n not in na:
                continue
            out.append((na[n], n, param_sig(m.group(3)), f, txt.count('\n', 0, m.start()) + 1))
    return out


def canonical_sigs(copies, hand, reg):
    """addr -> (sig, origin): dispatch signature, else the strict majority of the copies."""
    canon, votes = {}, {}
    for a, _n, s, _f, _l in copies:
        votes.setdefault(a, {}).setdefault(s, 0)
        votes[a][s] += 1
    for a, v in votes.items():
        t = hand.get(a) or reg.get(a)
        if t:
            canon[a] = (t[1], '%s port' % t[4])
            continue
        best = sorted(v.items(), key=lambda kv: -kv[1])
        if len(best) == 1 or best[0][1] > best[1][1]:
            canon[a] = (best[0][0], 'majority of %d copies' % sum(v.values()))
        else:
            canon[a] = (None, 'copies tie: ' + ', '.join('"%s" x%d' % kv for kv in best))
    return canon


MACRO_RE = re.compile(r'^\s*#\s*define\s+(\w+)\(\s*(\w+)\s*,\s*(\w+)[^)]*\)\s*[(\w\s)]*?pp_call(?:_([vifdl]))?\(\s*\2\s*,\s*\3\b', re.M)
CASE_RE = re.compile(r'^\s*(?:(?:case\b[^:;{}]*|default\s*):\s*)+')


def hand_lane_sources():
    """the hand-port lane sources linked into production: HAND_SRCS of ported/hand/*_adapters.mk (with
    $(wildcard ..) and $(filter-out ..) resolved) and the boot layer (boot/*.c), plus their #includes"""
    out = []
    for mk in layout.glob(GC, 'ported/hand/*_adapters.mk'):
        for line in open(mk).read().replace('\\\n', ' ').splitlines():
            m = re.match(r'\s*HAND_SRCS\s*\+?=\s*(.*)$', line)
            if not m:
                continue
            rhs = m.group(1).replace('$(GC)', GC)
            excl = []
            fo = re.search(r'\$\(filter-out\s+([^,]*),(.*)\)\s*$', rhs)
            if fo:
                excl = [e.replace('%', '*') for e in fo.group(1).split()]
                rhs = rhs[:fo.start()] + ' ' + fo.group(2)
            for tok in re.findall(r'\$\(wildcard\s+([^)]*)\)|(\S+)', rhs):
                for pat in (tok[0] or tok[1]).split():
                    if pat.startswith('$('):
                        continue
                    for f in sorted(glob.glob(pat)):
                        if not any(glob.fnmatch.fnmatch(f, e) for e in excl):
                            out.append(f)
    out += sorted(glob.glob(os.path.join(GC, 'boot', '*.c')))
    seen, res = set(), []
    while out:
        f = os.path.normpath(out.pop(0))
        if f in seen or not os.path.exists(f):
            continue
        seen.add(f); res.append(f)
        for inc in INC_RE.findall(open(f, errors='replace').read()):
            out.append(os.path.join(os.path.dirname(f), inc))
    return res


def call_sites(txt):
    """(kind, addr, sig, pos) of every pp_call site, the direct form and the file's wrapper macros"""
    macros = {m.group(1): m.group(4) or '' for m in MACRO_RE.finditer(txt)}
    for m in CALL_RE.finditer(txt):
        yield m.group(1) or '', int(m.group(2), 16), m.group(3), m.start()
    if macros:
        mre = re.compile(r'(?<![\w#])(%s)\(\s*(0x[0-9A-Fa-f]+)u?\s*,\s*"([a-zA-Z]*)"' % '|'.join(map(re.escape, macros)))
        for m in mre.finditer(txt):
            line0 = txt.rfind('\n', 0, m.start()) + 1
            if txt[line0:m.start()].lstrip().startswith('#'):
                continue   # the #define itself
            yield macros[m.group(1)], int(m.group(2), 16), m.group(3), m.start()


def main():
    disp, mk = sys.argv[1], sys.argv[2]
    hand, reg = load_dispatch(disp)
    allow = load_allow()
    errs, allowed_n = [], 0
    nsites = 0
    varargs = load_varargs()
    extra = {'OVLARGS': 0, 'VARARGS': 0}
    files = sources(mk)
    copies = inline_copies(files)
    canon = canonical_sigs(copies, hand, reg)
    ninl = 0
    for a, n, s, f, line in copies:
        csig, origin = canon[a]
        if a in varargs or (OVL_LO <= a < OVL_HI and csig is not None and s.startswith(csig)):
            continue
        ninl += 1
        if csig == s:
            continue
        where = '%s:%d' % (os.path.relpath(f, ROOT), line)
        if csig is None:
            msg = 'INLSIG 0x%08X %s: copy "%s" at %s, %s' % (a, n, s, where, origin)
        else:
            why = 'fewer params' if len(s) < len(csig) else 'more params' if len(s) > len(csig) else 'param kinds differ'
            msg = 'INLSIG 0x%08X %s: inlined copy "%s" vs %s "%s" (%s) at %s' % (a, n, s, origin, csig, why, where)
        if allowed(allow, 'INLSIG', a, f): allowed_n += 1
        else: errs.append(msg)
    for f in files:
        txt = open(f, errors='replace').read()
        for m in CALL_RE.finditer(txt):
            kind, addr, sig = m.group(1) or '', int(m.group(2), 16), m.group(3)
            t = hand.get(addr) or reg.get(addr)
            if not t:
                c = canon.get(addr)
                if c and c[0] is not None and c[0] != sig and addr not in varargs and \
                        not (OVL_LO <= addr < OVL_HI and sig.startswith(c[0])):
                    nsites += 1
                    why = 'fewer args' if len(sig) < len(c[0]) else 'more args' if len(sig) > len(c[0]) else 'arg kinds differ'
                    where = '%s:%d' % (os.path.relpath(f, ROOT), txt.count('\n', 0, m.start()) + 1)
                    msg = 'CALLSIG 0x%08X: call "%s" vs unregistered routine "%s" (%s; %s) at %s' % (addr, sig, c[0], c[1], why, where)
                    if len(sig) < len(c[0]):
                        errs.append(msg + ' [never allow-listable]')
                    elif allowed(allow, 'CALLSIG', addr, f): allowed_n += 1
                    else: errs.append(msg)
                continue
            nsites += 1
            name, tsig, tret = t[0], t[1], t[2]
            where = '%s:%d' % (os.path.relpath(f, ROOT), txt.count('\n', 0, m.start()) + 1)
            if sig != tsig and len(sig) > len(tsig) and sig.startswith(tsig) and \
                    (OVL_LO <= addr < OVL_HI or addr in varargs):
                extra['OVLARGS' if OVL_LO <= addr < OVL_HI else 'VARARGS'] += 1
            elif sig != tsig:
                why = 'fewer args' if len(sig) < len(tsig) and tsig.startswith(sig) else \
                      'more args' if len(sig) > len(tsig) and sig.startswith(tsig) else 'arg kinds differ'
                msg = 'CALLSIG 0x%08X %s: call "%s" vs %s port "%s" (%s) at %s' % (addr, name, sig, t[4], tsig, why, where)
                if why == 'fewer args' or (len(sig) < len(tsig)):
                    errs.append(msg + ' [never allow-listable]')   # the target reads slots the caller never filled
                elif allowed(allow, 'CALLSIG', addr, f): allowed_n += 1
                else: errs.append(msg)
            rk = kind or 'any'
            bad = (rk == 'f' and tret not in 'f') or (rk == 'd' and tret != 'd') or \
                  (rk == 'i' and tret in 'fdv') or (rk == 'l' and tret not in 'l')
            if bad and statement_level(txt, m.start()):
                bad = False   # `((s32)pp_call_i(...));` -- the value is discarded
            if bad:
                msg = 'CALLRET 0x%08X %s: pp_call_%s reads a %s return at %s' % (addr, name, rk, {'v': 'void', 'f': 'float', 'd': 'double', 'i': 'int', 'l': 'long'}.get(tret, tret), where)
                if allowed(allow, 'CALLRET', addr, f): allowed_n += 1
                else: errs.append(msg)
    # HANDRET: the return class in the hand-port lanes, through their wrapper macros too (docs/135)
    prodset = set(os.path.abspath(f) for f in files)
    nhand = 0
    for f in hand_lane_sources():
        if os.path.abspath(f) in prodset:
            continue
        txt = open(f, errors='replace').read()
        for rk, addr, sig, pos in call_sites(txt):
            t = hand.get(addr) or reg.get(addr)
            if not t:
                continue
            nhand += 1
            tret = t[2]
            rk = rk or 'any'
            bad = (rk == 'f' and tret not in 'f') or (rk == 'd' and tret != 'd') or \
                  (rk == 'i' and tret in 'fdv') or (rk == 'l' and tret not in 'l')
            if bad and statement_level(txt, pos):
                bad = False
            if bad:
                where = '%s:%d' % (os.path.relpath(f, ROOT), txt.count('\n', 0, pos) + 1)
                msg = 'HANDRET 0x%08X %s: a %s call reads a %s return at %s' % (
                    addr, t[0], rk, {'v': 'void', 'f': 'float', 'd': 'double', 'i': 'int', 'l': 'long'}.get(tret, tret), where)
                if allowed(allow, 'HANDRET', addr, f): allowed_n += 1
                else: errs.append(msg)
    # IPA register maps: one order per address across every lane
    maps = {}
    for p in ipa_files():
        for line in open(p):
            t = line.split()
            if len(t) >= 2 and not t[0].startswith('#') and re.fullmatch(r'(0x)?[0-9A-Fa-f]{8}', t[0]):
                maps.setdefault(int(t[0], 16), {}).setdefault(t[1], []).append(os.path.relpath(p, ROOT))
    for a, mm in sorted(maps.items()):
        if len(mm) > 1:
            msg = 'IPAMAP 0x%08X: %s' % (a, '; '.join('%s in %s' % (k, ', '.join(v)) for k, v in mm.items()))
            if allowed(allow, 'IPAMAP', a, ''): allowed_n += 1
            else: errs.append(msg)
    if '--baseline' in sys.argv:
        # write the current disagreements as the allow-list (each line = a tracked
        # worklist item; the check then fails only on NEW ones)
        out, seen = [], set()
        for e in errs:
            if e.endswith('[never allow-listable]'):
                continue
            kind, addr = e.split()[0], e.split()[1]
            m = re.search(r' at (\S+?):\d+$', e)
            f = os.path.basename(m.group(1)) if m else ''
            key = (kind, addr, f)
            if key in seen:
                continue
            seen.add(key)
            why = e.split(': ', 1)[1] if ': ' in e else e
            why = re.sub(r' at \S+$', '', why)
            out.append('%s %s %s # %s' % (kind, addr, f, why) if f else '%s %s # %s' % (kind, addr, why))
        p = os.path.join(HERE, 'data', 'regcheck_allow.txt')
        hdr = open(p).read().split('\n# ---- baseline')[0] if os.path.exists(p) else ''
        open(p, 'w').write(hdr.rstrip('\n') + '\n# ---- baseline (regcheck.py --baseline): open disagreements, each a worklist item\n' + '\n'.join(out) + '\n')
        print('regcheck.py: wrote %d allow-list lines' % len(out))
        return 0
    for i, (k, a, f) in enumerate(allow):
        if i not in USED:   # resolved: the allow-list must shrink with the worklist
            errs.append('STALE allow-list line %s 0x%08X %s: no such disagreement any more (delete it)' % (k, a, f or ''))
    # informational: the same fewer-arguments class in wave-2 files outside production
    # (shadowed candidates, unvalidated/): printed, never an error
    prod = set(files)
    other = sorted(f for f in (layout.glob(GC, 'wave2/*/%s/*.c' % d) for d in ('gen', 'overrides', 'unvalidated'))
                   for f in f if os.path.abspath(f) not in prod)
    nnote = 0
    for f in other:
        txt = open(f, errors='replace').read()
        for m in CALL_RE.finditer(txt):
            addr, sig = int(m.group(2), 16), m.group(3)
            t = hand.get(addr) or reg.get(addr)
            tsig = t[1] if t else (canon.get(addr) or (None,))[0]
            if tsig is not None and len(sig) < len(tsig) :
                nnote += 1
                print('NOTE non-production CALLSIG 0x%08X: call "%s" vs "%s" (fewer args) at %s:%d'
                      % (addr, sig, tsig, os.path.relpath(f, ROOT), txt.count('\n', 0, m.start()) + 1))
    for e in errs:
        print('ERROR ' + e)
    print('regcheck.py: %d pp_call sites to registered ports checked (%d overlay calls with the full register state, '
          '%d vararg calls), %d inlined routine copies checked, %d IPA-mapped addresses, %d allow-listed, %d errors'
          ' (%d non-production wave-2 files scanned, %d notes); %d hand-lane call sites checked for the return class'
          % (nsites, extra['OVLARGS'], extra['VARARGS'], ninl, len(maps), allowed_n, len(errs), len(other), nnote, nhand))
    return 1 if errs else 0


SELFTEST_SRC = r'''#include "pp_rt.h"
static void pp_heap_free(u32 arg1);
static /* audio_reverb_update @ 0x80095FD8: mechanically ported by port.py */
void pp_heap_free(u32 arg1)
{
    u32 h = (u32)(pp_call_i(0x80095F8Cu, "i", "heap_find", 1, pp_ai(arg1)));
    u32 b = (u32)(pp_call_i(0x80095EF4u, "i", "heap_block_find", 1, pp_ai(h)));
    pp_st_u32(b + 12, 0);
}
'''


def selftest():
    """the 0x800CA3B4 heap-free bug shape (docs/073 sec. 13) must be reported, even
    with allow-list lines for both disagreements."""
    import subprocess, tempfile
    d = tempfile.mkdtemp(prefix='regcheck_selftest.')
    src = os.path.join(d, 'regcheck_selftest_caller.c')
    open(src, 'w').write(SELFTEST_SRC)
    open(os.path.join(d, 'dispatch.tsv'), 'w').write(
        'addr\tname\tsig\tret\torigin\ttier\n'
        '0x80095EF4\tfunc_80095EF4\tiii\ti\tg\tregistry\n'
        '0x80095F8C\tfunc_80095F8C\ti\ti\tg\tregistry\n'
        '0x80095FD8\taudio_reverb_update\tii\tv\tg\tregistry\n')
    open(os.path.join(d, 'sources.mk'), 'w').write('PP_PROD_SRCS := %s\n' % src)
    open(os.path.join(d, 'allow.txt'), 'w').write(
        'CALLSIG 0x80095EF4 regcheck_selftest_caller.c # the baseline line that hid the bug\n'
        'INLSIG 0x80095FD8 regcheck_selftest_caller.c # would hide the copy, CALLSIG must still fire\n')
    r = subprocess.run([sys.executable, os.path.abspath(__file__), os.path.join(d, 'dispatch.tsv'),
                        os.path.join(d, 'sources.mk')], capture_output=True, text=True,
                       env=dict(os.environ, REGCHECK_ALLOW=os.path.join(d, 'allow.txt')))
    mine = [l for l in r.stdout.splitlines() if 'regcheck_selftest_caller.c' in l]
    ok = any('CALLSIG 0x80095EF4' in l and 'never allow-listable' in l for l in mine)
    r2 = subprocess.run([sys.executable, os.path.abspath(__file__), os.path.join(d, 'dispatch.tsv'),
                         os.path.join(d, 'sources.mk')], capture_output=True, text=True,
                        env=dict(os.environ, REGCHECK_ALLOW=os.devnull))
    ok2 = any('INLSIG 0x80095FD8' in l and 'fewer params' in l for l in r2.stdout.splitlines())
    print('%s regcheck.py selftest: 1-arg call of the 3-arg block lookup from an inlined heap-free copy '
          'reported despite an allow-list line%s; the 1-parameter copy of the 2-parameter heap free reported (INLSIG)%s'
          % ('PASS' if ok and ok2 else 'FAIL', '' if ok else ' (NOT reported)', '' if ok2 else ' (NOT reported)'))
    return 0 if ok and ok2 else 1


if __name__ == '__main__':
    if '--selftest' in sys.argv:
        sys.exit(selftest())
    sys.exit(main())
