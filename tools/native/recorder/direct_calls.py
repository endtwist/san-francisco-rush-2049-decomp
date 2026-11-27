#!/usr/bin/env python3
"""tools/native/recorder/direct_calls.py -- make the recorder see the calls the reference makes as plain C calls.

  direct_calls.py REFTREE ADDRS_FILE [--out PATCH]

The recorder (PP_CALLREC, game/runtime/pp_registry.c) records a call when it goes through the registry (pp_run_port). The reference also
calls ported functions as C: a file keeps a private static copy of a helper (playgame_state_change.c has its own overlay_b_load, game_load_overlay,
display_enable, ...), or one port calls another by its C name (the deflate helpers of deflate_slow.c, the MusyX helpers of seqInit.c). Those calls
never reach the recorder, and a function the game reaches only that way had no recorded call (NOCASES).

For every ROM address of ADDRS_FILE (one 0xADDR per line) this finds each definition of `pp_<name>` in the reference tree (the file whose header
names the address, and every private copy marked `/* <name> @ 0xADDR */`) whose parameters are scalars (the N64 values of a port: u32, s32, s16,
u16, u8, s8, f32, f64), renames it to `pp_<name>__cr` and puts a wrapper of the original name after it. The wrapper starts a record of the call
through pp_cr_direct_enter (pp_registry.c: a target frame of its own, as pp_run_port's), runs the body and closes the record with its result
(pp_cr_direct_leave). A call through the function's own registry entry is recorded by pp_run_port and not again.

pp_cr_direct_enter records only with PP_CALLREC_DIRECT=1 in the environment (the recording runs of record_calls.py made for these functions), and
only a call that no recorded frame of the thread encloses: a direct call inside a recorded call is part of that call (its words are the caller's,
its registry calls the caller's children), as in the reference runs of diffcheck --perturb, which never set the variable. A call made inside a
recorded one is therefore recorded only where another call site reaches the function outside one.

The output is a patch of the exported reference tree (paths a/game/..., b/game/...) for tools/native/recorder/ (applied in name order after the
other patches): the wrappers and, in pp_registry.c, pp_cr_direct_enter / pp_cr_direct_leave.
"""
import argparse, os, re, subprocess, shutil, sys, tempfile

SCALAR = {'u32': ('i', 0), 's32': ('i', 1), 'int': ('i', 1), 'u16': ('i', 0), 's16': ('i', 1), 'u8': ('i', 0), 's8': ('i', 1),
          'unsigned': ('i', 0), 'f32': ('f', 0), 'f64': ('d', 0)}
RETK = {'void': 'v', 'f32': 'f', 'f64': 'd'}

REGISTRY_ADD = r'''
/* tools/native/recorder/direct_calls.py: a call the reference makes as a plain C call (a private copy of a helper, a port calling another by its
 * C name) recorded as a call of its own. Only with PP_CALLREC_DIRECT=1, only for a selected function (PP_CALLREC_FN), not through its own registry
 * entry (pp_run_port records that one), and only when no recorded frame of the thread is open (a direct call inside a recorded call is part of it:
 * its words are the caller's, its registry calls the caller's children, as in the reference runs of diffcheck --perturb). -1: not recorded. */
int pp_cr_direct_enter(const PPPortInfo *p, const PPArg *args, int nargs)
{
#ifdef PP_CALLREC
    static int on = -1;
    if (on < 0) { const char *e = getenv("PP_CALLREC_DIRECT"); on = e && *e == '1'; }
    if (!on) return -1;
    if (!cr_init) cr_setup();
    if (!cr_on || (pp_cur_port && pp_cur_port->addr == p->addr) || !cr_select(p->addr)) return -1;
    for (int k = 0; k < cr_nf; k++) if (cr_f[k].target) return -1;
    return cr_enter(p->addr, p, args, nargs);
#else
    (void)p; (void)args; (void)nargs;
    return -1;
#endif
}
void pp_cr_direct_leave(int pushed, const PPRet *r)
{
#ifdef PP_CALLREC
    if (pushed >= 0) pp_cr_leave(pushed, r);
#else
    (void)pushed; (void)r;
#endif
}
'''


def body_end(t, i):
    """index after the '}' that closes the '{' at t[i]"""
    d, n = 0, len(t)
    while i < n:
        c = t[i]
        if t.startswith('/*', i):
            i = t.index('*/', i + 2) + 2; continue
        if t.startswith('//', i):
            i = t.index('\n', i); continue
        if c in '"\'':
            j = i + 1
            while t[j] != c:
                j += 2 if t[j] == '\\' else 1
            i = j + 1; continue
        if c == '{': d += 1
        elif c == '}':
            d -= 1
            if d == 0: return i + 1
        i += 1
    raise ValueError('unbalanced')


def decl_prefix(t, i):
    """start of the declaration that ends at the function name at t[i] (after the previous ';', '}' or '#' line), and its tokens without comments"""
    j = i
    while j > 0:
        k = j - 1
        if t[k] in ';}':
            break
        if t[k] == '\n' and t[t.rfind('\n', 0, k) + 1:k].lstrip().startswith('#'):
            break                                   # the line before is a preprocessor line
        if t.startswith('*/', k - 1) and k >= 1:
            s = t.rindex('/*', 0, k - 1)
            j = s; continue
        j = k
    # skip leading whitespace / a line comment run
    pre = t[j:i]
    toks = re.sub(r'/\*.*?\*/', ' ', pre, flags=re.S).split()
    while j < i and t[j] in ' \t\n':
        j += 1
    return j, toks


def params_of(p):
    p = p.strip()
    if p in ('', 'void'):
        return []
    out = []
    for x in p.split(','):
        x = x.strip()
        m = re.fullmatch(r'(?:const\s+)?(\w+)\s+(\w+)', x)
        if not m or m.group(1) not in SCALAR:
            return None
        out.append((m.group(1), m.group(2)))
    return out


def transform(text, name, addr, origin, log):
    n = 0
    pat = re.compile(r'\bpp_%s\s*\(([^()]*)\)\s*\{' % re.escape(name))
    pos = 0
    while True:
        m = pat.search(text, pos)
        if not m:
            break
        j, toks = decl_prefix(text, m.start())
        storage = [x for x in toks if x in ('static', 'inline')]
        rtype = [x for x in toks if x not in ('static', 'inline', 'const', 'extern')]
        ps = params_of(m.group(1))
        if ps is None or len(rtype) != 1 or (rtype[0] not in SCALAR and rtype[0] != 'void'):
            log.append('skip %s 0x%08X: %s %s(%s)' % (name, addr, ' '.join(toks), name, m.group(1)))
            pos = m.end(); continue
        rt = rtype[0]
        end = body_end(text, m.end() - 1)
        st = ' '.join(storage + [rt])
        plist = ', '.join('%s %s' % x for x in ps) or 'void'
        sig = ''.join(SCALAR[t][0] for t, _ in ps)
        rk = RETK.get(rt, 'i')
        fill = ''.join("    cr_a[%d].k = '%s'; cr_a[%d].v.%s = %s;\n" % (
            k, SCALAR[t][0], k, {'i': 'i', 'f': 'f', 'd': 'd'}[SCALAR[t][0]],
            ('(u32)(s32)%s' if SCALAR[t][1] else '(u32)%s') % v if SCALAR[t][0] == 'i' else v) for k, (t, v) in enumerate(ps))
        call = 'pp_%s__cr(%s)' % (name, ', '.join(v for _, v in ps))
        if rt == 'void':
            run, setr, ret = '    %s;\n' % call, '', ''
        else:
            run = '    %s cr_v = %s;\n' % (rt, call)
            setr = {'f': '    cr_r.f = cr_v;\n', 'd': '    cr_r.d = cr_v;\n'}.get(rk, '    cr_r.i = %s;\n' % ('(u32)(s32)cr_v' if SCALAR[rt][1] else '(u32)cr_v'))
            ret = '    return cr_v;\n'
        wrap = ('\n/* the recorded entry of %s (tools/native/recorder/direct_calls.py) */\n%s pp_%s(%s)\n{\n'
                '    static const PPPortInfo cr_info = { "%s", 0x%08Xu, "%s", \'%s\', 0, 0, \'%s\' };\n'
                '    PPArg cr_a[%d];\n    PPRet cr_r;\n%s    int cr_h = pp_cr_direct_enter(&cr_info, cr_a, %d);\n%s'
                '    memset(&cr_r, 0, sizeof cr_r);\n%s    pp_cr_direct_leave(cr_h, &cr_r);\n%s}\n') % (
            name, st, name, plist, name, addr, sig, rk, origin, max(len(ps), 1), fill, len(ps), run, setr, ret)
        proto = ('int pp_cr_direct_enter(const PPPortInfo *p, const PPArg *args, int nargs);\nvoid pp_cr_direct_leave(int pushed, const PPRet *r);\n'
                 '%s pp_%s(%s);\n' % (st, name, plist))
        text = text[:j] + proto + text[j:m.start()] + 'pp_%s__cr' % name + text[m.start() + len('pp_' + name):end] + wrap + text[end:]
        pos = end + len(proto) + len('__cr') + len(wrap)       # past the wrapper
        n += 1
    return text, n


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('reftree'); ap.add_argument('addrs'); ap.add_argument('--out')
    a = ap.parse_args()
    ref = os.path.abspath(a.reftree)            # the exported reference: <root>/game
    want = {int(l.split()[0], 16) for l in open(a.addrs) if l.strip() and not l.startswith('#')}
    man = {}
    for l in open(os.path.join(ref, 'runtime/manifest.tsv')):
        p = l.rstrip('\n').split('\t')
        if p[0].startswith('0x'):
            man[int(p[0], 16)] = (p[1], p[4] if len(p) > 4 and p[4] else 'g')
    work = tempfile.mkdtemp(prefix='direct_calls_')
    changed, log, made = {}, [], {}
    files = []
    for dp, dn, fn in os.walk(ref):
        dn[:] = [d for d in dn if d not in ('test', 'tests', 'fixtures')]
        files += [os.path.join(dp, f) for f in fn if f.endswith('.c')]
    for addr in sorted(want):
        if addr not in man:
            log.append('no registry entry 0x%08X' % addr); continue
        name, origin = man[addr]
        for f in files:
            t = changed.get(f) or open(f, errors='replace').read()
            if 'pp_' + name not in t:
                continue
            nt, n = transform(t, name, addr, origin, log)
            if n:
                changed[f] = nt
                made[addr] = made.get(addr, 0) + n
    reg = os.path.join(ref, 'runtime/pp_registry.c')
    rt = open(reg).read()
    anchor = 'void pp_cr_park_finish(void)'
    if anchor not in rt:
        sys.exit('direct_calls: no %s in %s (the recorder patches go first)' % (anchor, reg))
    k = rt.index('\n}\n', rt.index(anchor)) + 3
    changed[reg] = rt[:k] + REGISTRY_ADD + rt[k:]
    # the patch: a/ = the tree as it is, b/ = with the wrappers
    root = os.path.dirname(ref)
    for f, t in changed.items():
        rel = os.path.relpath(f, root)
        for side, body in (('a', open(f, errors='replace').read()), ('b', t)):
            d = os.path.join(work, side, os.path.dirname(rel))
            os.makedirs(d, exist_ok=True)
            open(os.path.join(work, side, rel), 'w').write(body)
    r = subprocess.run(['diff', '-ruN', 'a', 'b'], cwd=work, capture_output=True, text=True)
    out = a.out or os.path.join(os.path.dirname(os.path.abspath(__file__)), 'zz_zz_direct_calls.patch')
    open(out, 'w').write(r.stdout)
    shutil.rmtree(work)
    for l in log:
        print(l, file=sys.stderr)
    print('direct_calls: %d of %d functions wrapped (%d definitions in %d files) -> %s' % (len(made), len(want), sum(made.values()), len(changed) - 1, out))


if __name__ == '__main__':
    main()
