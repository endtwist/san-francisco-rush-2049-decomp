#!/usr/bin/env python3
"""tools/port2/ui/mutate.py — does the wave-2 ui oracle have teeth?

For each named function (default: every validated gen/ function):
  1. coverage: rebuild its file with clang source-based coverage, run its
     oracle cases, and collect the source lines of pp_<name> the captured
     contexts actually EXECUTE (llvm-cov);
  2. mutants: small source mutations (wave-1 tools/port/mutate.py operator set
     plus constant/logic flips), only on executed lines, up to --per N;
     each mutant is compiled, the oracle relinked with it in place of the
     real object, and the function's cases rerun; killed = oracle FAIL.
Executed-line kill rate = killed / mutants. Needs gamecore/wave2/ui/test.sh
to have built the oracle objects first.

  mutate.py [--per N] [NAME ...]  -> $GC_BUILD_DIR/wave2-ui/mutation.json
"""
import json, os, random, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
W2 = os.path.join(ROOT, 'gamecore/wave2/ui')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gamecore-build'))
B = os.path.join(GCB, 'wave2-ui', 'build')
MB = os.path.join(GCB, 'wave2-ui', 'mut')
RT = os.path.join(ROOT, 'gamecore/ported/rt')
LLVM = '/opt/homebrew/opt/llvm/bin'
TIMEOUT = int(os.environ.get('W2UI_MUT_TIMEOUT', '90'))
SDK = subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True).stdout.strip()
LCC = [os.path.join(LLVM, 'clang')] + (['-isysroot', SDK] if SDK else [])
CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I', RT, '-I', os.path.join(ROOT, 'gamecore/core'), '-I', os.path.join(ROOT, 'gamecore')]
OPS = [
    (r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '),
    (r' == ', ' != '), (r' != ', ' == '), (r' && ', ' || '), (r' \|\| ', ' && '),
    (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '),
    (r'(0x1\.[0-9a-f]+p[+-]\d+f)', r'(\1 * 1.0001f)'),
    (r' \+ (\d+)( /\*[^*]*\*/)?\)', lambda m: ' + %d%s)' % (int(m.group(1)) + 4, m.group(2) or '')),
    (r'\(\((-?\d+)\)\)', lambda m: '((%d))' % (int(m.group(1)) + 1)),
    (r'pp_ld_s16\(', 'pp_ld_u16('), (r'pp_ld_u8\(', 'pp_ld_s8('), (r'pp_ld_s8\(', 'pp_ld_u8('),
    (r'pp_st_s32\(', 'pp_st_s16('), (r'pp_st_u8\(', 'pp_st_u16('),
    # call-argument / cast constants (wrappers whose only logic is the arguments they pass)
    (r'pp_ai\(\(u32\)\((-?\d+)\)\)', lambda m: 'pp_ai((u32)(%d))' % (int(m.group(1)) + 1)),
    (r'pp_ai\(\(u32\)\((0x[0-9A-Fa-f]+)u\)\)', lambda m: 'pp_ai((u32)(0x%Xu))' % (int(m.group(1), 16) + 4)),
]


def objs():
    """oracle objects as built by gamecore/wave2/ui/Makefile (test.sh), from the
    CURRENT source lists (stale objects of moved files are ignored)."""
    out = []
    for d in ('gen', 'unvalidated'):
        for f in sorted(os.listdir(os.path.join(W2, d))):
            if f.endswith('.c') and f != 'registry.c':
                out.append(os.path.join(B, d, f[:-2] + '.o'))
    out += [os.path.join(B, x) for x in ('rt/pp_registry.o', 'rt/pp_fallback_rom.o', 'rt/mipsi.o', 'support/oracle_w2.o',
                                         'support/hand_none.o', 'host/core.o', 'host/os_shim.o')]
    return out


def run_cases(exe, name, extra_env=None):
    cf = os.path.join(MB, 'cases_%s.txt' % name)
    lines = [l for l in open(os.path.join(W2, 'test', 'cases.txt')) if l.split()[1:2] == [name]]
    open(cf, 'w').write(''.join(lines))
    env = dict(os.environ, ROOT=ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'))
    env.update(extra_env or {})
    try:
        r = subprocess.run([exe, cf, '-a', os.path.join(B, 'ipa_maps.txt'), '-f', name, '-q'],
                           capture_output=True, text=True, env=env, timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        # a mutant that never returns (e.g. a loop bound flipped) differs from the ROM,
        # which returned on every context: counted as killed
        return 'FAIL ported oracle (timeout %ds)' % TIMEOUT
    return r.stdout


def main():
    args = sys.argv[1:]
    per = 24
    if '--per' in args:
        i = args.index('--per'); per = int(args[i + 1]); del args[i:i + 2]
    names = args or sorted(f[:-2] for f in os.listdir(os.path.join(W2, 'gen')) if f.endswith('.c') and f != 'registry.c')
    os.makedirs(MB, exist_ok=True)
    allo = objs()
    outp = os.path.join(GCB, 'wave2-ui', 'mutation.json')
    out = json.load(open(outp)) if os.path.exists(outp) else {}
    for name in names:
        d = 'gen' if os.path.exists(os.path.join(W2, 'gen', name + '.c')) else 'unvalidated'
        src_path = os.path.join(W2, d, name + '.c')
        mine = os.path.join(B, d, name + '.o')
        rest = [o for o in allo if o != mine]
        src = open(src_path).read()
        # 1. executed lines
        co, ce = os.path.join(MB, name + '.cov.o'), os.path.join(MB, name + '.cov.oracle')
        subprocess.check_call(LCC + CFLAGS + ['-fprofile-instr-generate', '-fcoverage-mapping',
                              '-c', src_path, '-o', co])
        subprocess.check_call(LCC + ['-fprofile-instr-generate', '-o', ce, co] + rest + ['-lz', '-lm'])
        raw = os.path.join(MB, name + '.profraw')
        if os.path.exists(raw):
            os.remove(raw)
        base = run_cases(ce, name, {'LLVM_PROFILE_FILE': raw})
        prof = os.path.join(MB, name + '.profdata')
        subprocess.check_call([os.path.join(LLVM, 'llvm-profdata'), 'merge', '-o', prof, raw])
        show = subprocess.run([os.path.join(LLVM, 'llvm-cov'), 'show', ce, '-instr-profile', prof, src_path,
                               '-show-line-counts'], capture_output=True, text=True).stdout
        executed = set()
        for l in show.splitlines():
            m = re.match(r'\s*(\d+)\|\s*([0-9.]+[kMG]?)\|', l)
            if m and m.group(2) not in ('0',):
                executed.add(int(m.group(1)))
        i = src.find(' pp_%s(' % name, src.find('#include "pp_rt.h"'))
        i = src.find(' pp_%s(' % name, i + 1) if src.find(' pp_%s(' % name, i + 1) > 0 else i  # the definition
        j = src.find('\nPPRet pp_thunk_%s' % name)
        body_lines = set(range(src[:i].count('\n') + 1, src[:j].count('\n') + 1))
        ex_body = executed & body_lines
        sites = []
        for k, (pat, _) in enumerate(OPS):
            for m in re.finditer(pat, src[i:j]):
                a, b = i + m.start(), i + m.end()
                if src[:a].count('\n') + 1 in ex_body:
                    sites.append((k, a, b))
        random.Random(name).shuffle(sites)
        res = {'executed_lines': len(ex_body), 'body_lines': len(body_lines), 'sites': len(sites),
               'mutants': 0, 'killed': 0, 'log': [], 'baseline_pass': 'FAIL ported oracle' not in base}
        for k, a, b in sites[:per]:
            pat, rep = OPS[k]
            mut = src[:a] + re.sub(pat, rep, src[a:b], count=1) + src[b:]
            mc, mo, exe = (os.path.join(MB, name + x) for x in ('.mut.c', '.mut.o', '.mut.oracle'))
            open(mc, 'w').write(mut)
            if subprocess.run(['cc'] + CFLAGS + ['-c', mc, '-o', mo]).returncode:
                continue
            ln = subprocess.run(['cc', '-o', exe] + rest + [mo, '-lz', '-lm'], capture_output=True, text=True)
            if ln.returncode:
                sys.exit(ln.stderr[:800])
            o = run_cases(exe, name)
            killed = 'FAIL ported oracle' in o
            if 'timeout' in o:
                res.setdefault('timeouts', 0)
                res['timeouts'] += 1
            res['mutants'] += 1
            res['killed'] += killed
            res['log'].append('line %d: %r -> %r: %s' % (src[:a].count('\n') + 1, src[a:b],
                                                          re.sub(pat, rep, src[a:b], count=1), 'killed' if killed else 'SURVIVED'))
        out[name] = res
        print('%-26s exec %d/%d lines, %d/%d mutants killed' % (name, len(ex_body), len(body_lines), res['killed'], res['mutants']), flush=True)
        json.dump(out, open(outp, 'w'), indent=1)
    json.dump(out, open(outp, 'w'), indent=1)
    json.dump(out, open(os.path.join(W2, 'test', 'mutation.json'), 'w'), indent=1)


if __name__ == '__main__':
    main()
