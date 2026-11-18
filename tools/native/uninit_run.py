#!/usr/bin/env python3
"""tools/native/uninit_run.py -- first-touch ("never written / stale / use-after-free") recorder over the 22 G-ram sessions.

Lane S1-audit-d. game/ is not changed: the tool copies game/ to a scratch tree, patches the copy (the PP_TRACE hooks call
tools/native/uninit_track.inc, PP_FRAME and pp_copy / pp_zero / the heap free paths report to it), builds the headless runner
with PP_TRACE=1 from the copy and plays the sessions of tools/refactor/gram.py (modes, playthru, pak) with it.

  python3 tools/native/uninit_run.py [-j N] [--work DIR] [--only a,b] [--keep]
Env: RUSH_RESOURCES = the extracted resources folder (default: the main checkout's Rush2049-Mac/Resources).
Writes: DIR/out/<session>.ut.tsv per session and the merged tools/native/data/uninit_trace.tsv.gz
        (kind file line text func port reads sessions cls count nonzero addr value alloc)."""
import argparse, concurrent.futures as cf, collections, gzip, os, re, shutil, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/refactor'))
import gram


def sub1(path, pat, rep, flags=0, count=1):
    t = open(path).read()
    n, k = re.subn(pat, rep, t, count=count, flags=flags)
    if k == 0:
        sys.exit('patch failed: %s: %s' % (path, pat))
    open(path, 'w').write(n)


def matching(s, i):
    d = 0
    while i < len(s):
        d += (s[i] == '(') - (s[i] == ')')
        if d == 0:
            return i
        i += 1
    raise ValueError(s)


def split_top(s):
    out, d, cur = [], 0, ''
    for ch in s:
        d += (ch in '([') - (ch in ')]')
        if ch == ',' and d == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    out.append(cur)
    return out


def make_tree(work):
    tree = os.path.join(work, 'tree')
    g = os.path.join(tree, 'game')
    if os.path.exists(tree):
        shutil.rmtree(tree)
    os.makedirs(tree)
    shutil.copytree(os.path.join(ROOT, 'game'), g, symlinks=True, ignore=shutil.ignore_patterns('fixtures', '*.bin', '*.gz', '.git'))
    # runtime hooks
    rt = g + '/runtime/pp_registry.c'
    sub1(rt, r'#ifdef PP_TRACE\n/\* memory-access recorder', '#ifdef PP_TRACE\nvoid ut_rec(u32 a, unsigned wk);\nvoid ut_site(u32 a, unsigned wk, const char *file, unsigned line, const char *txt, const char *fn);\n'
         'void ut_alloc(u32 payload);\nvoid ut_dump(void);\n/* memory-access recorder')
    sub1(rt, r'void pp_trace_rec\(u32 a, unsigned wk\)\n\{\n', 'void pp_trace_rec(u32 a, unsigned wk)\n{\n    ut_rec(a, wk);\n')
    sub1(rt, r'(void pp_trace_site\(u32 a, unsigned wk, const char \*file, unsigned line, const char \*txt, const char \*fn\)\n\{\n)', r'\1    ut_subst(&file, &line, &txt, &fn);\n    ut_site(a, wk, file, line, txt, fn);\n')
    sub1(rt, r'void ut_dump\(void\);\n', 'void ut_dump(void);\nvoid ut_subst(const char **file, unsigned *line, const char **txt, const char **fn);\n')
    sub1(rt, r'(    al_n\+\+;\n\}\n)', r'    al_n++;\n    ut_alloc(payload);\n}\n')
    sub1(rt, r'    pp_trace_dump_site\(\);\n', '    pp_trace_dump_site();\n    ut_dump();\n')
    t = open(rt).read()
    i = t.rstrip().rfind('#endif')
    inc = open(os.path.join(HERE, 'uninit_track.inc')).read()
    inc += '\nvoid ut_free_blk(u32 block)\n{\n    u32 ph = block & 0x1FFFFFFFu;\n    if (ph + 32 >= GC_RDRAM_SIZE) return;\n    u8 *hb = gc_rdram + ph + 12;\n' \
           '    u32 size = (u32)hb[0] << 24 | (u32)hb[1] << 16 | (u32)hb[2] << 8 | hb[3];\n    ut_free(block + 32u, size);\n}\n'
    open(rt, 'w').write(t[:i] + inc + '\n' + t[i:])
    h = g + '/runtime/pp_rt.h'
    sub1(h, r'static inline u8 \*pp_p\(u32 a, u32 n\)\n\{\n', 'void ut_hostp(u32 a, u32 n);\nstatic inline u8 *pp_p(u32 a, u32 n)\n{\n#ifdef PP_TRACE\n    ut_hostp(a, n);\n#endif\n')
    sub1(h, r'static inline u32 pp_copy\(u32 d, u32 s, u32 n\)\n\{', 'void ut_host_write(u32 a, u32 n); void ut_skip(int k); u32 ut_frame_(u32 fp, u32 size); void ut_free_blk(u32 block);\n'
         'static inline u32 pp_copy(u32 d, u32 s, u32 n)\n{\n#ifdef PP_TRACE\n    ut_host_write(d, n); ut_skip(2);\n#endif')
    sub1(h, r'static inline void pp_zero\(u32 d, u32 n\) \{', 'static inline void pp_zero(u32 d, u32 n) {\n#ifdef PP_TRACE\n    ut_host_write(d, n); ut_skip(1);\n#endif\n   ')
    sub1(h, r'u32 fp = \(pp_frame_top = pp_sp, pp_frame_rom_sp = 0, pp_sp = \(pp_sp - \(u32\)\(size\)\) & ~7u\)',
         'u32 fp = UT_FRAME((pp_frame_top = pp_sp, pp_frame_rom_sp = 0, pp_sp = (pp_sp - (u32)(size)) & ~7u), size)')
    sub1(h, r'u32 fp = \(pp_frame_top = pp_sp, pp_sp = \(pp_sp - \(u32\)\(size\)\) & ~7u, pp_frame_rom_sp = pp_sp\)',
         'u32 fp = UT_FRAME((pp_frame_top = pp_sp, pp_sp = (pp_sp - (u32)(size)) & ~7u, pp_frame_rom_sp = pp_sp), size)')
    sub1(h, r'#define PP_FRAME\(fp, size\)', '#ifdef PP_TRACE\n#define UT_FRAME(e, size) ut_frame_((e), (u32)(size))\n#else\n#define UT_FRAME(e, size) (e)\n#endif\n#define PP_FRAME(fp, size)')
    # LD / ST / LDR / STR / LDA / STA / LDR_IX / STR_IX call the site-less accessor functions: give them their source site
    # (file, line, expression, function) through globals set just before the access (statement expressions keep nested
    # accesses apart; the address and the stored value are evaluated first)
    sub1(h, r'void ut_host_write\(u32 a, u32 n\);', 'extern const char *ut_cs_file, *ut_cs_txt, *ut_cs_fn; extern unsigned ut_cs_line;\n'
         '#define PP_SETSITE(txt) (ut_cs_file = __FILE__, ut_cs_line = __LINE__, ut_cs_txt = (txt), ut_cs_fn = __func__)\n'
         'void ut_host_write(u32 a, u32 n);')
    for fn_, gen, tok in ((g + '/runtime/state.h', '_Generic(', {'LD_1': 'x', 'ST_2': 'x', 'LD_3': 'f', 'LD_4': 'f', 'ST_4': 'f', 'ST_5': 'f'}),
                          (g + '/runtime/records.h', 'PP_REC_G(', {'LDR': 'p', 'STR': 'p', 'LDA': 'p', 'STA': 'p', 'LDR_IX': 'p', 'STR_IX': 'p'})):
        out, n = [], 0
        for line in open(fn_).read().split('\n'):
            m = re.match(r'#define (\w+)\(([^)]*)\) ' + re.escape(gen), line)
            if m and m.group(1) in tok:
                i = line.index(gen, m.end(2))
                j = matching(line, i + len(gen) - 1)
                gexpr = line[i:j + 1]
                call = line[j + 1:]
                assert call.startswith('(') and call.endswith(')'), (fn_, line)
                args = split_top(call[1:-1])
                isst = m.group(1).startswith('ST')
                if isst:
                    assert len(args) == 2 and args[1].strip() == '(v)', (fn_, line)
                    body = '({ u32 _a = %s; __auto_type _v = (v); PP_SETSITE(#%s); %s(_a, _v); })' % (args[0].strip(), tok[m.group(1)], gexpr)
                else:
                    assert len(args) == 1, (fn_, line)
                    body = '({ u32 _a = %s; PP_SETSITE(#%s); %s(_a); })' % (args[0].strip(), tok[m.group(1)], gexpr)
                line = line[:i] + body
                n += 1
            out.append(line)
        if n != len(tok):
            sys.exit('accessor macro patch: %s patched %d of %d' % (fn_, n, len(tok)))
        open(fn_, 'w').write('\n'.join(out))
    # heap free paths (eight copies of heap_free)
    n = 0
    for dp, dn, fn in os.walk(g):
        for f in fn:
            if f.endswith('.c'):
                p = os.path.join(dp, f)
                t = open(p, errors='replace').read()
                if 'heap_poison(block + 32 * 1u,' in t:
                    open(p, 'w').write(t.replace('        heap_poison(block + 32 * 1u,', '#ifdef PP_TRACE\n        ut_free_blk(block);\n#endif\n        heap_poison(block + 32 * 1u,', 1))
                    n += 1
    return tree, n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-j', type=int, default=4)
    ap.add_argument('--work', default='/tmp/s1-audit-d')
    ap.add_argument('--only')
    ap.add_argument('--sets', default='modes,playthru,pak')
    ap.add_argument('--no-build', action='store_true')
    a = ap.parse_args()
    work = os.path.abspath(a.work)
    os.makedirs(work, exist_ok=True)
    if not a.no_build:
        tree, nfree = make_tree(work)
        print('patched scratch tree %s (%d heap_free copies hooked)' % (tree, nfree), flush=True)
    tree = os.path.join(work, 'tree', 'game')
    os.environ['PP_TRACE'] = '1'
    res = os.environ.get('RUSH_RESOURCES') or '/Users/joshuagross/Source/rush-2149-rebuild/Rush2049-Mac/Resources'
    os.environ['RUSH_RESOURCES'] = res
    t0 = time.time()
    binp = gram.build_runner(tree, os.path.join(work, 'build'), os.path.join(work, 'build.log'))
    print('runner built in %.0fs: %s' % (time.time() - t0, binp), flush=True)
    sess = gram.sessions(a.sets.split(','))
    if a.only:
        want = set(a.only.split(','))
        sess = [s for s in sess if s[1] in want]
    out = os.path.join(work, 'out')
    os.makedirs(out, exist_ok=True)

    def one(s):
        kind, name, args = s
        p = os.path.join(out, name)
        t = p + '.ut.tsv'
        if os.path.exists(t):
            os.remove(t)
        env = dict(os.environ, PP_STUB_QUIET='1', UT_OUT=t, PP_TRACE_OUT=p + '.trace.tsv', PP_TRACE_SITE_OUT=p + '.site.tsv')
        cmd = [binp, '--resources', res, '--other', os.path.join(gram.PLAY, 'other_lanes.txt')] + list(args) + ['--timeout', '1800']
        ts = time.time()
        with open(p + '.log', 'w') as lo, open(p + '.err', 'w') as le:
            r = subprocess.run(cmd, stdout=lo, stderr=le, env=env)
        end = ''
        for l in open(p + '.log'):
            if l.startswith(('SUMMARY', 'DIED', 'TIMEOUT')):
                end = l.split()[0]
        return name, r.returncode, end, os.path.exists(t), time.time() - ts
    agg = {}
    oob_stat = collections.Counter()
    bad = 0
    with cf.ThreadPoolExecutor(a.j) as ex:
        for name, rc, end, ok, dt in ex.map(one, sess):
            print('%-16s rc %d %-8s ut %s %.0fs' % (name, rc, end or 'end?', 'ok' if ok else 'MISSING', dt), flush=True)
    # merge every session whose table exists (a rerun of a few sessions with --only keeps the others)
    full = gram.sessions(a.sets.split(','))
    for kind, name, args in full:
        fn = os.path.join(out, name + '.ut.tsv')
        if not os.path.exists(fn):
            bad += 1
            print('missing: %s' % name)
            continue
        for l in list(open(fn))[1:]:
            f = l.rstrip('\n').split('\t')
            if len(f) < 13:
                continue
            if f[0] == 'C':
                for i, k in enumerate(('oob_parsed', 'oob_in_heap', 'oob_outside')):
                    oob_stat[k] += int(f[(6, 8, 9)[i]])
                continue
            f[1] = f[1][f[1].rfind('/game/') + 6:] if '/game/' in f[1] else f[1]
            key = (f[1], f[2], f[3], f[7])
            r = agg.setdefault(key, {'func': f[4], 'port': f[5], 'reads': 0, 'count': 0, 'nonzero': 0, 'sessions': 0, 'addr': f[10], 'value': f[11] if f[7].startswith('O:') else '-', 'alloc': f[12], 'ports': set()})
            r['reads'] += int(f[6]); r['count'] += int(f[8]); r['nonzero'] += int(f[9]); r['sessions'] += 1; r['ports'].add(f[5])
    sess = full
    dest = os.path.join(HERE, 'data')
    os.makedirs(dest, exist_ok=True)
    import site_trace          # the fresh per-site table of the same sessions (all accessors, LD/ST/LDR sites included)
    site_trace.merge([os.path.join(out, s[1] + '.site.tsv') for s in sess], os.path.join(work, 'site_fresh_raw.tsv.gz'))
    with gzip.open(os.path.join(dest, 'uninit_trace.tsv.gz'), 'wt') as o:
        o.write('file\tline\ttext\tcls\tfunc\tports\treads\tcount\tnonzero\tsessions\taddr\tvalue\talloc\n')
        for k in sorted(agg):
            r = agg[k]
            o.write('\t'.join([k[0], k[1], k[2], k[3], r['func'], ','.join(sorted(r['ports'])), str(r['reads']), str(r['count']), str(r['nonzero']), str(r['sessions']), r['addr'], r['value'], r['alloc']]) + '\n')
    import json
    json.dump(dict(oob_stat), open(os.path.join(dest, 'uninit_stats.json'), 'w'))
    print('uninit_run: %d sessions, %d missing, %d merged rows' % (len(sess), bad, len(agg)))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
