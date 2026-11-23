#!/usr/bin/env python3
"""tools/render/mutate_live.py — mutation kill check for the renderer lane's
hand ports (game/render/rdl_hud.c, game/render/render_adapters.c)
against the whole-frame ROM oracle (tools/render/rdl_frame_oracle, references/display-lists-and-textures.md).

Each mutant: one operator applied at one site inside a function body (relational
/ equality flip, + <-> -, && <-> ||, integer literal +-1, a pp_st_* / pp_call_*
statement deleted). Not mutated: shadow-frame sizes, pp_call argument counts,
the gfx-lock message pair (host shims are no-ops in the single-threaded host). The mutated adapter unit is compiled and linked in front of
the production library (its hand_render_register() wins), then the non-xfail
oracle cases run until one FAILs (= killed). Survivors are listed; the result
is written to $OUT/mutate_live.txt.

    python3 tools/render/mutate_live.py [--max N] [--build DIR]
    python3 tools/render/mutate_live.py --claims [--build DIR]
--claims: every case whose name ends in `_trunc` claims to
tell the ROM's trunc.w.s from round-to-nearest; each such case is run ALONE
against every trunc.w.s -> round.w.s mutant and must kill it (exit 1 if any
claimed case lets one survive). Result: $OUT/mutate_live_claims.txt.
Needs `make -C game/render oracle` built first (same GC_BUILD_DIR).
"""
import os, re, subprocess, sys, shutil, tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')   # the tree: game (default) | a path to a scratch copy (tools/refactor/tree.sh)
GCN = os.path.basename(os.path.normpath(GCT))
GCB = os.environ.get('GC_BUILD_DIR', '/tmp/render-build')
args = sys.argv[1:]
MAX = int(args[args.index('--max') + 1]) if '--max' in args else 400
if '--build' in args: GCB = args[args.index('--build') + 1]
CLAIMS = '--claims' in args
B = os.path.join(GCB, 'render')
PB = os.path.join(GCB, 'ported')
OUT = os.environ.get('OUT', B)

HUD = os.path.join(GCT, 'render/rdl_hud.c')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout: ported/hand/render_adapters.c is render/render_adapters.c
ADP = layout.path(GCT, 'ported/hand/render_adapters.c')
ADP_REL = os.path.relpath(ADP, GCT)        # where the adapter sits relative to rdl_hud.c (it #includes it)
PRT = layout.path(GCT, 'ported/rt')
CASES = os.path.join(ROOT, 'tools/render/cases_live.txt')

CF = ['-O1', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
      '-I' + PRT, '-I' + os.path.join(PRT, 'test'), '-I' + os.path.join(GCT, 'core'),
      '-I' + GCT, '-I' + os.path.join(GCT, 'render')]
PHOST = [os.path.join(PB, 'host', x) for x in ('core/core.o', 'core/pi_map.o', 'physics/pa_flag_reset.o',
                                               'physics/pa_input_smooth.o', 'physics/pa_pre_sub.o')]


def sh(cmd, **kw):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, **kw)


def cases():
    out = []
    for line in open(CASES):
        line = re.split(r'(?:^|\s)#', line)[0].strip()      # comments: '#' at a token start (formats may contain %#x)
        if not line or ' xfail' in ' ' + line: continue
        out.append(line.replace('${ROOT}', ROOT))
    return out


def body_ranges(src):
    """line ranges [a, b) of function bodies (top-level { ... })"""
    lines = src.split('\n')
    rng, depth, start = [], 0, None
    for i, l in enumerate(lines):
        o, c = l.count('{'), l.count('}')
        if depth == 0 and o > c and not l.lstrip().startswith(('static const', 'const', '#')) and '(' in ''.join(lines[max(0, i - 2):i + 1]):
            start = i
        depth += o - c
        if depth == 0 and start is not None:
            rng.append((start + 1, i)); start = None
    return rng


OPS = [(r'==', '!='), (r'!=', '=='), (r'(?<![<>=!])<(?![<=])', '<='), (r'<=', '<'), (r'(?<![<>=\-])>(?![>=])', '>='),
       (r'>=', '>'), (r'&&', '||'), (r'\|\|', '&&'), (r'(?<![+\-])\+(?![+=])', '-'), (r'(?<![+\-])-(?![\->=])', '+')]


def mutants(src, tag):
    lines = src.split('\n')
    for a, b in body_ranges(src):
        for i in range(a, b):
            l = lines[i]
            code = l.split('//')[0].split('/*')[0]
            if not code.strip() or code.strip().startswith(('#', '*', '/*')): continue   # preprocessor, comment lines
            # not mutated (no game semantics in the host build): shadow-frame sizes
            # (PP_FRAME*), the gfx-lock message pair (single-threaded host shims)
            if 'PP_FRAME' in code or 'osRecvMesg' in code or 'osJamMesg' in code: continue
            for pat, rep in OPS:
                for m in re.finditer(pat, code):
                    yield (tag, i + 1, f'{m.group(0)} -> {rep}', i, l[:m.start()] + rep + l[m.end():])
            for m in re.finditer(r'(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(u?)(?![\w.])', code):
                if code[:m.start()].endswith('", '): continue        # pp_call_* argument count, not a value
                v = int(m.group(1), 0)
                if v > 0xFFFF and m.group(1).startswith('0x8'): continue   # addresses: covered by deletions
                for d in ((1, -1) if v > 0 else (1,)):
                    nv = hex(v + d) if m.group(1).startswith('0x') else str(v + d)
                    yield (tag, i + 1, f'{m.group(1)} -> {nv}', i, l[:m.start(1)] + nv + l[m.end(1):])
            # float->int conversion mode: the ROM's trunc.w.s vs round-to-nearest
            # (cvt.w.s under the default FCSR mode);  P5 live-lane audit
            for m in re.finditer(r'pp_f2i_s32\(', code):
                yield (tag, i + 1, 'trunc.w.s -> round.w.s', i, l[:m.start()] + '(s32)__builtin_lrint(' + l[m.end():])
            s = code.strip()
            if re.match(r'(pp_st_|pp_call_[vi]\(|pp_call_i\()', s) and s.endswith(';'):
                yield (tag, i + 1, 'delete statement', i, '')


def main():
    oracle_src = os.path.join(ROOT, 'tools/render/rdl_frame_oracle.c')
    lib = os.path.join(PB, 'libgamecore_ported.a')
    gclib = os.path.join(GCB, 'lib', 'libgamecore.a')   # the hand-written subsystems (the boot layer the ports name)
    if not os.path.exists(lib): sys.exit('build first: make -C game/render oracle GC_BUILD_DIR=' + GCB)
    tmp = tempfile.mkdtemp(prefix='mutlive-')
    os.makedirs(os.path.join(tmp, 'render')); os.makedirs(os.path.dirname(os.path.join(tmp, ADP_REL)), exist_ok=True)
    # fixed objects
    r = sh(['cc'] + CF + ['-c', oracle_src, '-o', os.path.join(tmp, 'oracle.o')])
    if r.returncode: sys.exit(r.stdout)
    r = sh(['cc'] + CF + ['-c', os.path.join(PRT, 'test', 'mipsi.c'), '-o', os.path.join(tmp, 'mipsi.o')])
    if r.returncode: sys.exit(r.stdout)
    live_o = os.path.join(B, 'rdl_live.o')
    hud, adp = open(HUD).read(), open(ADP).read()
    cl = cases()

    def build(hud_src, adp_src):
        open(os.path.join(tmp, 'render/rdl_hud.c'), 'w').write(hud_src)
        open(os.path.join(tmp, ADP_REL), 'w').write(adp_src)
        r = sh(['cc'] + CF + ['-c', os.path.join(tmp, ADP_REL), '-o', os.path.join(tmp, 'ra.o')])
        if r.returncode: return None, 'compile-error'
        exe = os.path.join(tmp, 'oracle')
        r = sh(['cc', '-o', exe, os.path.join(tmp, 'oracle.o'), os.path.join(tmp, 'ra.o'), live_o, os.path.join(tmp, 'mipsi.o'),
                os.path.join(B, 'librender.a'), lib, gclib] + PHOST + ['-lz', '-lm', '-lpthread'])
        if r.returncode: return None, 'link-error: ' + r.stdout[-300:]
        return exe, None

    def case_name(c):
        return (re.search(r'name=(\S+)', c) or re.search(r'(\S+)$', c.split()[0])).group(1)

    def run(hud_src, adp_src):
        exe, err = build(hud_src, adp_src)
        if err: return err
        for c in cl:
            r = sh([exe] + c.split() + ["-q"], timeout=120)
            if os.environ.get("MUTDEBUG"): print(c, r.returncode, r.stdout[-400:])
            if r.returncode != 0: return 'killed by ' + case_name(c)
        return 'SURVIVED'

    if CLAIMS:
        claimed = [c for c in cl if case_name(c).endswith('_trunc')]
        if not claimed: sys.exit('no _trunc cases in ' + CASES)
        lines, bad = [], 0
        exe, err = build(hud, adp)
        if err: sys.exit('unmutated build: ' + err)
        for c in claimed:   # the unmutated build must pass each claimed case
            if sh([exe] + c.split() + ['-q'], timeout=120).returncode != 0: sys.exit('unmutated build fails ' + case_name(c))
        for src_name, src in (('rdl_hud.c', hud), ('render_adapters.c', adp)):
            for tag, ln, desc, idx, newline in mutants(src, src_name):
                if not desc.startswith('trunc.w.s'): continue
                ls = src.split('\n'); ls[idx] = newline; m = '\n'.join(ls)
                exe, err = build(m, adp) if src_name == 'rdl_hud.c' else build(hud, m)
                if err: sys.exit(f'{tag}:{ln} mutant: {err}')
                for c in claimed:
                    r = sh([exe] + c.split() + ['-q'], timeout=120)
                    v = 'killed' if r.returncode != 0 else 'SURVIVED'
                    bad += v == 'SURVIVED'
                    lines.append(f'{tag}:{ln} {desc} | {case_name(c)}: {v}')
                    print(lines[-1], flush=True)
        shutil.rmtree(tmp, ignore_errors=True)
        summ = f'mutate_live --claims: {len(lines) - bad}/{len(lines)} (mutant, claimed case) pairs killed'
        with open(os.path.join(OUT, 'mutate_live_claims.txt'), 'w') as f:
            f.write(summ + '\n' + '\n'.join(lines) + '\n')
        print(summ)
        sys.exit(1 if bad or not lines else 0)

    base = run(hud, adp)
    if base != 'SURVIVED': sys.exit('unmutated build does not pass: ' + base)
    res, n = [], 0
    for src_name, src in (('rdl_hud.c', hud), ('render_adapters.c', adp)):
        for tag, ln, desc, idx, newline in mutants(src, src_name):
            if n >= MAX: break
            lines = src.split('\n'); lines[idx] = newline; m = '\n'.join(lines)
            v = run(m, adp) if src_name == 'rdl_hud.c' else run(hud, m)
            n += 1
            res.append((tag, ln, desc, v))
            print(f'{tag}:{ln} {desc}: {v}', flush=True)
    shutil.rmtree(tmp, ignore_errors=True)
    real = [x for x in res if not x[3].startswith(('compile-error', 'link-error'))]
    killed = [x for x in real if x[3].startswith('killed')]
    surv = [x for x in real if x[3] == 'SURVIVED']
    summ = f'mutate_live: {len(killed)}/{len(real)} mutants killed ({len(res) - len(real)} did not compile), {len(surv)} survived'
    with open(os.path.join(OUT, 'mutate_live.txt'), 'w') as f:
        f.write(summ + '\n')
        for x in res: f.write('%s:%d %s: %s\n' % x)
    print(summ)
    for x in surv: print('  SURVIVOR %s:%d %s' % x[:3])


if __name__ == '__main__':
    main()
