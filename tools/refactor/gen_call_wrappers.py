#!/usr/bin/env python3
"""tools/refactor/gen_call_wrappers.py -- the typed call wrappers of the readability refactor.

A registry call spells the ROM address, an argument format string, a debug label, the argument count and
a pp_a?()-wrapped argument list:

    (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(mq), pp_ai(0), pp_ai(1));

The wrapper of a ROM function is one function-like macro in game/runtime/rom_calls.h that expands to exactly
that expression, so the call site reads

    osRecvMesg(mq, 0, 1);

and still goes through the registry by ROM address (hand port > registry port > ROM fallback), which the ROM-vs-C
test oracles rely on (they intercept pp_call_*). Macros, not static inline functions: an inline function emits its
string literals ("iii", the label) when the wrapper is emitted, not at the call site, which reorders the
__cstring pool of every file that uses it (checked: G-obj reports it as a difference). A macro expands in place,
so the object code is identical.

  gen_call_wrappers.py scan  [--tree game] --out SCAN.tsv        scan every pp_call_* site and the identifiers a
                                                                 wrapper name could clash with (rush-rewrite callscan)
  gen_call_wrappers.py gen   --scan SCAN.tsv [--dispatch DISPATCH.tsv]
                             [--header game/runtime/rom_calls.h]
                             [--table tools/refactor/data/call_wrappers.tsv]
                             [--kept tools/refactor/data/call_wrappers_kept.tsv]
                                                                 decide the wrappers; write the header, the table
                                                                 the rewriter reads and the list of addresses that
                                                                 keep their raw pp_call (with the reason)
  gen_call_wrappers.py all   [same options]                      scan, then gen

Rewriting the call sites is the rewriter's callwrap pass (tools/refactor/run.py --passes callwrap
--callwrap tools/refactor/data/call_wrappers.tsv).

What gets a wrapper (an address, called through pp_call_<kind> at plain source locations):
  * the address has a reviewed ROM name (game/runtime/manifest.tsv, tools/coverage/data/levels.tsv) that is a
    valid C identifier and names one address only;
  * its call sites agree on kind, signature and argument count (the dominant form gets the wrapper, the others
    stay raw pp_call and are listed), and the signature is the registry's when the address is registered. The
    debug label does not have to agree: the wrapper's label is the function's current name, and a site with a stale
    label (func_XXXXXXXX ...) changes it, listed in data/call_label_renames.tsv for gobj.py --string-renames;
  * it is not a vararg function (tools/port/data/varargs.txt) and not in the overlay range. Functions with an
    implicit register interface (the IPA maps) are wrapped too: the macro expands to the identical pp_call, and
    regcheck still checks the IPA maps themselves.
Call sites are plain pp_call_* calls and calls of a file's own pass-through call macro (`#define CI(addr, sig,
lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)`, in the front end and the boot layer).
Names: the ROM name. Where it clashes with a host library or toolchain symbol (the standard headers: sprintf,
strcat, memcpy, sqrtf, rand ...), a macro, or any identifier declared in a translation unit of game/ (a field, a
local, a function the host core defines such as osRecvMesg), the wrapper is `rom_<name>` for every unit: one
scheme, no per-file choice. The port's own definitions are pp_<name>, so the plain name is free otherwise.
"""
import argparse, collections, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'port'))
sys.path.insert(0, HERE)
TOOL = os.path.join(HERE, 'build', 'rush-rewrite')
OVL_LO, OVL_HI = 0x8038A400, 0x803BB380
C_KEYWORDS = set('''auto break case char const continue default do double else enum extern float for goto if inline int
long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while
_Bool _Complex _Imaginary _Alignas _Alignof _Atomic _Generic _Noreturn _Static_assert _Thread_local asm typeof
bool true false NULL main'''.split())
HOST_HEADERS = '''assert.h complex.h ctype.h errno.h fenv.h float.h inttypes.h limits.h locale.h math.h setjmp.h signal.h
stdalign.h stdarg.h stdbool.h stddef.h stdint.h stdio.h stdlib.h string.h tgmath.h time.h wchar.h wctype.h
unistd.h fcntl.h pthread.h dlfcn.h strings.h sys/types.h sys/stat.h sys/time.h sys/mman.h sys/socket.h
netinet/in.h arpa/inet.h dirent.h libgen.h'''.split()

PROBE = ''.join('#include <%s>\n' % h for h in HOST_HEADERS)


# ---------------------------------------------------------------- the names of ROM functions ----------------
def load_names():
    """addr -> name from the port manifest and the coverage level table; (name -> addresses, disagreements)"""
    by_addr, notes = {}, []
    mf = os.path.join(ROOT, 'game', 'runtime', 'manifest.tsv')
    man = {}
    for l in open(mf, errors='replace'):
        f = l.rstrip('\n').split('\t')
        if len(f) > 3 and f[0].startswith('0x'):
            man[int(f[0], 16)] = (f[1], f[2], f[3])
    lv = {}
    for l in open(os.path.join(ROOT, 'tools', 'coverage', 'data', 'levels.tsv'), errors='replace'):
        f = l.rstrip('\n').split('\t')
        if len(f) > 3 and f[1].startswith('0x'):
            a = int(f[1], 16)
            if f[0] in ('static', 'game'):          # the main image; overlay addresses are ambiguous and never wrapped
                lv.setdefault(a, set()).add(f[2])
    for a in sorted(set(man) | set(lv)):
        m = man.get(a, (None,))[0]
        v = sorted(lv.get(a, ()))
        if m and v and m not in v:
            notes.append('0x%08X: manifest name %s, levels name %s (manifest used)' % (a, m, ','.join(v)))
        if m:
            by_addr[a] = m
        elif len(v) == 1:
            by_addr[a] = v[0]
        elif v:
            notes.append('0x%08X: levels names %s disagree: no name' % (a, ','.join(v)))
    return by_addr, man, notes


def load_dispatch(path, man):
    """addr -> (sig, ret) of the registry: a regcheck dispatch table when given, else the production manifest"""
    reg = {}
    if path and os.path.exists(path):
        for l in open(path).read().splitlines()[1:]:
            a, name, sig, ret, origin, tier = l.split('\t')
            reg[int(a, 16)] = (sig, ret)
    else:
        for a, (name, sig, ret) in man.items():
            reg[a] = (sig, ret)
    return reg


def implicit_register_addrs(names_by_addr):
    """addresses whose C-looking parameter list would mislead: the IPA register maps (regcheck.ipa_files) and argmaps.txt"""
    import regcheck
    out = {}
    for p in regcheck.ipa_files():
        for line in open(p):
            t = line.split()
            if len(t) >= 2 and not t[0].startswith('#') and re.fullmatch(r'(0x)?[0-9A-Fa-f]{8}', t[0]):
                out.setdefault(int(t[0], 16), os.path.relpath(p, ROOT))
    name_addr = {n: a for a, n in names_by_addr.items()}
    for line in open(os.path.join(ROOT, 'tools', 'port', 'data', 'argmaps.txt')):
        t = line.split()
        if t and not t[0].startswith('#') and t[0] in name_addr:
            out.setdefault(name_addr[t[0]], 'tools/port/data/argmaps.txt')
    return out


def varargs_addrs():
    out = {}
    for line in open(os.path.join(ROOT, 'tools', 'port', 'data', 'varargs.txt')):
        t = line.split()
        if t and not t[0].startswith('#'):
            out[int(t[0], 16)] = t[1] if len(t) > 1 else ''
    return out


# ---------------------------------------------------------------- scan ------------------------------------------
def run_scan(tree, out, jobs):
    names, _man, _ = load_names()
    allnames = sorted(set(names.values()))
    scratch = tempfile.mkdtemp(prefix='callscan.')
    nf = os.path.join(scratch, 'names.txt')
    with open(nf, 'w') as f:
        for n in allnames:
            f.write(n + '\n')
            f.write('rom_' + n + '\n')
    env = dict(os.environ)
    r = subprocess.run([sys.executable, os.path.join(HERE, 'run.py'), '--tree', os.path.join(ROOT, tree),
                        '--passes', 'callscan', '--callnames', nf, '--callscan', out, '--out', os.path.join(scratch, 'run'),
                        '-j', str(jobs)], capture_output=True, text=True, env=env)
    sys.stderr.write(r.stdout[-400:])
    if r.returncode:
        sys.exit('scan failed: ' + r.stderr[-1500:])
    # the host headers: a probe translation unit
    pr = os.path.join(scratch, 'probe.c')
    open(pr, 'w').write(PROBE)
    envf = dict(l.strip().split('=', 1) for l in open(TOOL + '.env') if '=' in l)
    pout = os.path.join(scratch, 'probe.tsv')
    r = subprocess.run([TOOL, '--passes=callscan', '--callnames=' + nf, '--callscan-out=' + pout,
                        '--resource-dir=' + envf['resource_dir'], '--sysroot=' + envf['sysroot'], '--extra-arg=-std=gnu11', pr],
                       capture_output=True, text=True)
    if r.returncode or not os.path.exists(pout):
        sys.exit('probe scan failed: ' + r.stderr[-800:])
    with open(out, 'a') as f:
        for l in open(pout):
            if l.startswith('clash'):
                f.write(l.replace(pr, 'HOST-HEADERS', 1))
    print('scan: %d rows -> %s' % (sum(1 for _ in open(out)), out))


# ---------------------------------------------------------------- decide ----------------------------------------
class Site:
    __slots__ = ('file', 'line', 'kind', 'addr', 'sig', 'label', 'n', 'shape', 'plain', 'ctx', 'cast', 'args')


def load_scan(path):
    sites, clash = [], collections.defaultdict(lambda: collections.defaultdict(set))
    for l in open(path):
        f = l.rstrip('\n').split('\t')
        if f[0] == 'site' and len(f) >= 13:
            s = Site()
            (s.file, s.line, s.kind, a, s.sig, s.label, s.n, s.shape, s.plain, s.ctx, s.cast, args) = f[1:13]
            s.addr = int(a, 16) if a.startswith('0x') else None
            s.n = int(s.n)
            s.args = args.split(',') if args != '-' else []
            s.plain = s.plain == '1'
            sites.append(s)
        elif f[0] == 'clash' and len(f) >= 4:
            clash[f[2]][f[1]].add(f[3])
    return sites, clash


def ctype_of_ret(kind, ctx_stats):
    """C return type of the wrapper: void | s32 | u32 | f32 | f64 | u64"""
    if kind == 'v':
        return 'void'
    if kind == 'f':
        return 'f32'
    if kind == 'd':
        return 'f64'
    if kind == 'l':
        return 'u64'
    score = ctx_stats['U_int'] - ctx_stats['U_nocast_sens'] - ctx_stats['U_cast_wide']
    if score > 0:
        return 's32'
    if ctx_stats['U'] == 0 and ctx_stats['D_int'] * 2 >= max(1, ctx_stats['D']):
        return 's32'
    return 'u32'


def param_types(sig, sites):
    """u32/s32/f32/f64/u64 per parameter, from the argument types at the call sites (documentation only: the macro
    converts through pp_a?() exactly as the old call did)"""
    out = []
    for i, k in enumerate(sig):
        if k == 'f':
            out.append('f32')
        elif k == 'd':
            out.append('f64')
        elif k == 'l':
            out.append('u64')
        else:
            tags = [s.args[i] for s in sites if i < len(s.args)]
            signed = {'int', 'short', 'signed char', 'long', 'long long'}
            if tags and all(t in signed or t == 'K' for t in tags) and any(t in signed for t in tags):
                out.append('s32')
            else:
                out.append('u32')
    return out


INC_RE = re.compile(r'^\s*#\s*include\s+"([^"]+\.c)"', re.M)


def including_units(site_files, tree):
    """the translation units that will contain rom_calls.h: the files with a wrappable call, and every .c that
    #includes one of them as text (clang reports the identifiers of a unit under its main file)"""
    inc = collections.defaultdict(set)      # file -> the .c files it includes
    for r, _d, fs in os.walk(os.path.join(ROOT, tree)):
        for fn in fs:
            if fn.endswith('.c'):
                p = os.path.join(r, fn)
                for m in INC_RE.findall(open(p, errors='replace').read()):
                    inc[p].add(os.path.normpath(os.path.join(r, m)))
    def closure(p, seen):
        for q in inc.get(p, ()):
            if q not in seen:
                seen.add(q)
                closure(q, seen)
        return seen
    out = set(site_files)
    for p in list(inc):
        if closure(p, set()) & set(site_files):
            out.add(p)
    return out


def decide(sites, clash, names, reg, varargs, implicit, tree='game'):
    by_addr = collections.defaultdict(list)
    for s in sites:
        if s.addr is not None:
            by_addr[s.addr].append(s)
    units = including_units({os.path.normpath(s.file) for s in sites if s.shape == 'ok'}, tree)
    units.add('HOST-HEADERS')

    def kinds(name):
        """how `name` is declared or #defined in a unit that includes the header (empty: it is free)"""
        return sorted({k for f, ks in clash.get(name, {}).items() if os.path.normpath(f) in units or f == 'HOST-HEADERS' for k in ks})
    name_count = collections.Counter(names.values())
    wrappers, kept = {}, {}
    renames = collections.Counter()
    for a in sorted(by_addr):
        ss = by_addr[a]
        nm = names.get(a)
        if OVL_LO <= a < OVL_HI:
            kept[a] = (nm or '', len(ss), 'overlay address: the resident image decides what runs, callers pass the full register state')
            continue
        if a in varargs:
            kept[a] = (nm or '', len(ss), 'vararg function (tools/port/data/varargs.txt)')
            continue
        if not nm:
            kept[a] = ('', len(ss), 'no reviewed ROM name for this address')
            continue
        if not re.fullmatch(r'[A-Za-z_]\w*', nm) or nm in C_KEYWORDS:
            kept[a] = (nm, len(ss), 'the ROM name is not a usable C identifier')
            continue
        if name_count[nm] > 1:
            kept[a] = (nm, len(ss), 'the name belongs to %d addresses' % name_count[nm])
            continue
        # the sites that will convert: plain, or inside a file's own call macros (the rewriter rewrites the macro call, or the
        # macro's body); a site it cannot reach stays a pp_call and is listed by the rewriter's report
        good = [s for s in ss if s.shape == 'ok']
        if not good:
            kept[a] = (nm, len(ss), 'no call site in the plain literal form (%s)' %
                       ', '.join(sorted({s.shape if s.shape != 'ok' else 'macro context' for s in ss})))
            continue
        forms = collections.Counter((s.kind, s.sig, s.n) for s in good)
        regsig = reg.get(a)
        ranked = sorted(forms.items(), key=lambda kv: (-kv[1], regsig is not None and kv[0][1] != regsig[0], kv[0]))
        (kind, sig, n), cnt = ranked[0]
        label = nm      # the wrapper's debug label is the function's current name; a site with another label is a string rename
        if regsig is not None and regsig[0] != sig:
            kept[a] = (nm, len(ss), 'the dominant signature "%s" is not the registry\'s "%s"' % (sig, regsig[0]))
            continue
        # the wrapper name: the ROM name, or rom_<name> where anything declares or #defines it
        wname, why = nm, ''
        if kinds(nm):
            wname, why = 'rom_' + nm, 'clash: ' + '/'.join(kinds(nm))
        if (wname != nm and kinds(wname)) or (wname != nm and wname in names.values()):
            kept[a] = (nm, len(ss), 'both %s and rom_%s are taken' % (nm, nm))
            continue
        dom = [s for s in good if (s.kind, s.sig, s.n) == (kind, sig, n)]
        for s in good:
            if s.sig == sig and s.label != nm:
                renames[(s.label, nm)] += 1
        st = collections.Counter()
        for s in dom:
            if s.ctx == 'D':
                st['D'] += 1
                st['D_int'] += s.cast == 'int'
            else:
                st['U'] += 1
                if s.cast == 'int':
                    st['U_int'] += 1
                elif s.cast == '-':
                    st['U_nocast_sens'] += s.ctx != 'Ub'
                elif s.cast not in ('int', 'unsigned int', 'short', 'unsigned short', 'char', 'signed char', 'unsigned char'):
                    st['U_cast_wide'] += 1
        ret = ctype_of_ret(kind, st)
        wrappers[a] = dict(name=wname, rom=nm, kind=kind, sig=sig, label=label, n=n, ret=ret, why=why,
                           params=param_types(sig, dom), sites=len(dom), other=len(ss) - len(dom))
    return wrappers, kept, by_addr, renames


# ---------------------------------------------------------------- output ----------------------------------------
HEADER_TOP = '''/*
 * rom_calls.h -- typed call wrappers: the ROM functions the game calls through the port registry.
 *
 * GENERATED by tools/refactor/gen_call_wrappers.py (do not edit; regenerate it). One function-like macro per
 * called ROM function. Each expands to exactly the registry call that used to be written out at every call site:
 *
 *     osRecvMesg(mq, msg, flag)  ==  pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(mq), pp_ai(msg), pp_ai(flag))
 *
 * so the call still goes through the registry by ROM address (hand port, then registry port, then the ROM
 * fallback in the test oracles) and the object code is the same as before. The comment after each macro is the
 * signature: return type, then parameters (u32 also covers RDRAM addresses, s32 where every call site passes a
 * signed value; f32 / f64 / u64 follow the pp_af / pp_ad / pp_al classes). Arguments are converted by pp_a?()
 * exactly as before: the macro adds no cast.
 *
 * Why macros and not static inline functions: an inline function emits its string literals (the signature
 * string and the debug label) when the function is emitted, not at the call, which reorders the string pool
 * of every file that uses it. G-obj (tools/refactor/gobj.py) reports that; macros expand in place.
 *
 * Names: the reviewed ROM name of the function (game/runtime/manifest.tsv, tools/coverage/data/levels.tsv).
 * Where that name is also a host library or toolchain symbol, a macro, or an identifier that a unit of game/
 * declares (a struct field, a local, the host core's own osRecvMesg), the wrapper is `rom_<name>`, in every unit.
 * The port's own definitions are pp_<name>, so the plain name is otherwise free.
 *
 * Not wrapped (they stay `pp_call_*` at the call site; tools/refactor/data/call_wrappers_kept.tsv lists each
 * address with the reason): vararg functions, overlay addresses, functions whose call sites disagree on
 * signature or kind, and computed addresses. The debug label of every wrapper is the function's current name.
 */
#ifndef ROM_CALLS_H
#define ROM_CALLS_H
#include "pp_rt.h"

'''


def macro_line(a, w):
    params = ', '.join('a%d' % i for i in range(w['n']))
    args = ''.join(', pp_a%s(a%d)' % (k, i) for i, k in enumerate(w['sig']))
    call = 'pp_call_%s(0x%08Xu, "%s", "%s", %d%s)' % (w['kind'], a, w['sig'], w['label'], w['n'], args)
    if w['ret'] == 's32':
        call = '((s32)%s)' % call
    sig = '%s(%s)' % (w['ret'], ', '.join(w['params'])) if w['n'] else '%s(void)' % w['ret']
    return '#define %s(%s) %s /* 0x%08X %s */' % (w['name'], params, call, a, sig)


def write_outputs(wrappers, kept, by_addr, header, table, keptf, renames=None, renamesf=None):
    if renamesf:
        # cumulative: once the sites are converted a rescan no longer sees their old labels, and the G-obj proof of the
        # rewrite needs every pair, so the pairs already in the file stay
        if os.path.exists(renamesf):
            for l in open(renamesf):
                t = l.rstrip('\n').split('\t')
                if len(t) >= 3 and not l.startswith('#'):
                    renames.setdefault((t[0], t[1]), int(t[2]))
        with open(renamesf, 'w') as f:
            f.write('# generated by tools/refactor/gen_call_wrappers.py: debug labels of registry calls that change to the function\'s\n'
                    '# current name when the call becomes a wrapper call (gobj.py --string-renames). old, new, sites\n')
            for (o, n), c in sorted(renames.items()):
                f.write('%s\t%s\t%d\n' % (o, n, c))
    with open(header, 'w') as f:
        f.write(HEADER_TOP)
        for a in sorted(wrappers):
            w = wrappers[a]
            f.write(macro_line(a, w).replace('(void)', '()') + '\n')
        ren = [(w['rom'], w['name'], w['why']) for a, w in sorted(wrappers.items()) if w['name'] != w['rom']]
        f.write('\n/* wrappers named rom_<name> because the plain name clashes (%d):\n' % len(ren))
        for rom, nm, why in sorted(ren):
            f.write(' *   %-34s %s\n' % (nm, why))
        f.write(' */\n#endif\n')
    with open(table, 'w') as f:
        f.write('# generated by tools/refactor/gen_call_wrappers.py: addr, wrapper, kind, sig, label, ret, nargs, rom name, sites, other forms\n')
        for a in sorted(wrappers):
            w = wrappers[a]
            f.write('0x%08X\t%s\t%s\t%s\t%s\t%s\t%d\t%s\t%d\t%d\n' % (a, w['name'], w['kind'], w['sig'], w['label'], w['ret'],
                                                                    w['n'], w['rom'], w['sites'], w['other']))
    with open(keptf, 'w') as f:
        f.write('# generated by tools/refactor/gen_call_wrappers.py: ROM addresses called through pp_call_* that have no wrapper\n')
        f.write('# addr\tname\tsites\treason\n')
        for a in sorted(kept):
            nm, n, why = kept[a]
            f.write('0x%08X\t%s\t%d\t%s\n' % (a, nm, n, why))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cmd', choices=['scan', 'gen', 'all'])
    ap.add_argument('--tree', default='game')
    ap.add_argument('--out', help='scan: the scan file')
    ap.add_argument('--scan', help='gen: the scan file')
    ap.add_argument('--dispatch', help='gen: a regcheck dispatch table (make -C game/runtime regcheck writes it); default: the manifest')
    ap.add_argument('--header', default=os.path.join(ROOT, 'game', 'runtime', 'rom_calls.h'))
    ap.add_argument('--table', default=os.path.join(HERE, 'data', 'call_wrappers.tsv'))
    ap.add_argument('--kept', default=os.path.join(HERE, 'data', 'call_wrappers_kept.tsv'))
    ap.add_argument('--old-header', help='gen: the previous rom_calls.h: sites already converted under it keep its labels, so a label it '
                    'spells that differs from the new one is a string rename too')
    ap.add_argument('--label-renames', default=os.path.join(HERE, 'data', 'call_label_renames.tsv'))
    ap.add_argument('-j', type=int, default=os.cpu_count() or 4)
    a = ap.parse_args()
    if a.cmd in ('scan', 'all'):
        out = a.out or a.scan or os.path.join(tempfile.mkdtemp(prefix='callscan.'), 'scan.tsv')
        a.scan = out
        if os.path.exists(out):
            os.remove(out)
        run_scan(a.tree, out, a.j)
    if a.cmd in ('gen', 'all'):
        names, man, notes = load_names()
        sites, clash = load_scan(a.scan)
        reg = load_dispatch(a.dispatch, man)
        implicit = implicit_register_addrs(names)
        wrappers, kept, by_addr, renames = decide(sites, clash, names, reg, varargs_addrs(), implicit, a.tree)
        if a.old_header:
            for m in re.finditer(r'^#define\s+\w+\([^)]*\)\s*\(*\s*(?:\(\s*\w+\s*\)\s*)?pp_call_[vifdl]\(\s*0x([0-9A-Fa-f]+)u?\s*,\s*"[a-zA-Z]*"\s*,\s*"([^"]*)"',
                                 open(a.old_header).read(), re.M):
                w = wrappers.get(int(m.group(1), 16))
                if w and w['label'] != m.group(2):
                    renames.setdefault((m.group(2), w['label']), 0)
        os.makedirs(os.path.dirname(a.table), exist_ok=True)
        write_outputs(wrappers, kept, by_addr, a.header, a.table, a.kept, renames, a.label_renames)
        nsite = sum(w['sites'] for w in wrappers.values())
        print('call wrappers: %d scanned sites, %d addresses; %d wrappers (%d renamed rom_*) covering %d sites; '
              '%d addresses without (%d sites)' % (
                  len(sites), len(by_addr), len(wrappers), sum(w['name'] != w['rom'] for w in wrappers.values()), nsite,
                  len(kept), sum(k[1] for k in kept.values())))
        for n in notes:
            print('note:', n)


if __name__ == '__main__':
    main()
