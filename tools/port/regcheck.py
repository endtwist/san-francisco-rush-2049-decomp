#!/usr/bin/env python3
"""tools/port/regcheck.py DISPATCH.tsv MERGE_SOURCES.mk — static half of the
registry conflict check (docs/071 sec. 4). The runtime half is
gamecore/ported/test/regcheck.c (duplicate addresses, duplicate hand
registrations, hand-vs-registry signature), which writes DISPATCH.tsv.

Checks, each an ERROR unless allow-listed in tools/port/data/regcheck_allow.txt:
  CALLSIG   a pp_call site whose argument signature differs from the dispatch
            target's (fewer args: the port reads argument slots the caller never
            filled; more args / another kind: the two sides disagree on the ABI)
  CALLRET   a pp_call site that reads a return of another class than the target
            returns (pp_call_f on an int function, pp_call_i on a float one, a
            value read from a void port: the port returns 0 where the ROM leaves a
            register)
  IPAMAP    two IPA register maps (any lane's ipa/argmap/capture map file) give
            the same ROM address different register orders: the lanes disagree on
            the PPArg order of that function (the 0x800B6788 class of bug)
Not errors (docs/073): a call that passes MORE arguments than the target reads,
with the target's signature as prefix, when the target is
  - an overlay address (0x8038A400..0x803BB380): whatever image is resident
    runs, so the caller passes the ROM's full o32 register state (pp_ovl_dispatch);
  - a vararg function listed in tools/port/data/varargs.txt (the variadic words
    follow the fixed signature; the port lays them out as the ROM's o32 slots).
These are counted as OVLARGS / VARARGS lines in the summary.
Allow-list lines:  KIND 0xADDR [CALLER-FILE-BASENAME] reason...
"""
import os, re, sys, glob

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GC = os.path.join(ROOT, 'gamecore')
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
    srcs = m.group(1).split() if m else []
    srcs += sorted(glob.glob(os.path.join(GC, 'ported', 'hand', '*.c')))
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
    pre = CAST_RE.sub('', txt[k + 1:pos]).replace('(', '').strip()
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
    p = os.path.join(HERE, 'data', 'regcheck_allow.txt')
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
    pats = ['gamecore/ported/test/ipa_maps.txt', 'gamecore/ported/test/capture_maps.txt',
            'gamecore/wave2/*/ipa_maps*.txt', 'gamecore/wave2/*/test/ipa_maps*.txt',
            'gamecore/physics/test/ipa_maps*.txt', 'gamecore/*/test/ipa_maps*.txt']
    out = []
    for p in pats:
        out += glob.glob(os.path.join(ROOT, p))
    return sorted(set(out))


def main():
    disp, mk = sys.argv[1], sys.argv[2]
    hand, reg = load_dispatch(disp)
    allow = load_allow()
    errs, allowed_n = [], 0
    nsites = 0
    varargs = load_varargs()
    extra = {'OVLARGS': 0, 'VARARGS': 0}
    for f in sources(mk):
        txt = open(f, errors='replace').read()
        for m in CALL_RE.finditer(txt):
            kind, addr, sig = m.group(1) or '', int(m.group(2), 16), m.group(3)
            t = hand.get(addr) or reg.get(addr)
            if not t:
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
                if allowed(allow, 'CALLSIG', addr, f): allowed_n += 1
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
    for e in errs:
        print('ERROR ' + e)
    print('regcheck.py: %d pp_call sites to registered ports checked (%d overlay calls with the full register state, '
          '%d vararg calls), %d IPA-mapped addresses, %d allow-listed, %d errors'
          % (nsites, extra['OVLARGS'], extra['VARARGS'], len(maps), allowed_n, len(errs)))
    return 1 if errs else 0


if __name__ == '__main__':
    sys.exit(main())
