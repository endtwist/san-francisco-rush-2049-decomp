#!/usr/bin/env python3
"""mutate_loop.py OUT.json — mutation pass for the functions driven by the bounded
differential (cases_loop.txt, tools/loopdiff.c): every operator site of mutate_exec.py
OPS in pp_<name>() (all lines of these bodies execute in the loop cases), compile the
mutant, relink tools/loopdiff with it, run that function's loop cases; killed iff any
case is not PASS (FAIL, INVALID-after-REF-ok cannot happen: REF is the ROM), or the
mutant crashes / hangs (timeout)."""
import json, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from mutate_exec import OPS, CFLAGS, P, ROOT, B, C   # same operators and flags
man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
C1 = os.path.join(P, 'coverage/1')

def main():
    out = sys.argv[1]
    cases = {}
    for l in open(os.path.join(C1, 'cases_loop.txt')):
        if l.strip() and not l.startswith('#'):
            w = l.replace('${ROOT}', ROOT).split(); cases.setdefault(w[0], []).append(w)
    srcs = subprocess.run(['make', '-s', '-C', P, 'list'], capture_output=True, text=True).stdout.split()
    port = [os.path.join(B, 'obj', s[:-2] + '.o') for s in srcs]
    rest = [os.path.join(B, 'obj', s) for s in ('rt/pp_fallback_rom.o', 'rt/mipsi.o', 'hand/hand_adapters.o')] + \
           [os.path.join(B, 'host', s) for s in ('race/race.o', 'core/core.o', 'core/test/rdram_mirror.o', 'core/os_shim.o')] + [os.path.join(C, 'loopdiff.o')]
    work = tempfile.mkdtemp(prefix='mutloop', dir=C)
    res = {}
    for n, cl in cases.items():
        rec = man[n]; rel = rec['override_file'] if rec.get('override') else rec['file']
        src = open(os.path.join(P, rel)).read()
        i = src.find(' pp_%s(' % n, src.find('@ 0x%08X: mechanically' % int(rec['addr'], 16)))
        i = src.find('{', i); j = src.find('\nPPRet pp_thunk_%s' % n)
        sites = []
        for k, (pat, _) in enumerate(OPS):
            for m in re.finditer(pat, src[i:j]):
                sites.append((k, i + m.start(), i + m.end(), src[:i + m.start()].count('\n') + 1))
        mine = os.path.join(B, 'obj', rel[:-2] + '.o')
        objs = [o for o in port if o != mine]
        r = {'mutants': 0, 'killed': 0, 'survived': [], 'sites': len(sites)}
        for k, a0, b0, ln in sites:
            pat, rep = OPS[k]
            mut = src[:a0] + re.sub(pat, rep, src[a0:b0], count=1) + src[b0:]
            mc, mo, exe = (os.path.join(work, n + x) for x in ('.c', '.o', '.exe'))
            open(mc, 'w').write(mut)
            if subprocess.run(['cc'] + CFLAGS + ['-c', mc, '-o', mo], capture_output=True).returncode: continue
            if subprocess.run(['cc', '-o', exe] + objs + [mo] + rest + ['-lz', '-lm'], capture_output=True).returncode:
                r['note'] = 'link failed'; break
            killed = False
            for w in cl:
                try:
                    p = subprocess.run([exe] + w[1:], capture_output=True, text=True, timeout=120)
                    if not p.stdout.startswith('PASS'): killed = True
                except subprocess.TimeoutExpired:
                    killed = True
                if killed: break
            r['mutants'] += 1; r['killed'] += killed
            if not killed: r['survived'].append('line %d: %r -> %r' % (ln, src[a0:b0], re.sub(pat, rep, src[a0:b0], count=1)))
        res[n] = r
        print('%-24s %d/%d mutants killed (all body lines executed by the loop cases)' % (n, r['killed'], r['mutants']))
        for s in r['survived']: print('   survived', s)
    json.dump(res, open(out, 'w'), indent=1)

if __name__ == '__main__':
    main()
