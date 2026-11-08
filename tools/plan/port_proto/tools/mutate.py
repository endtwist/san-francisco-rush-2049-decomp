#!/usr/bin/env python3
"""mutate.py — does the oracle have teeth? For each ported function, apply
small source mutations to the generated C (one at a time), rebuild, rerun the
function's oracle cases, and count how many mutants the oracle kills.
Run after run_oracle.py (uses gen/cases.txt). Writes mutation_results.json.
  mutate.py [--per N] [NAME ...]
"""
import json, os, random, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import run_oracle as ro

OPS = [
    (r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '),
    (r' == ', ' != '), (r' != ', ' == '),
    (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '),
    (r'(0x1\.[0-9a-f]+p[+-]\d+f)', r'(\1 * 1.0001f)'),
    (r' \+ (\d+)( /\*[^*]*\*/)?\)', lambda m: ' + %d%s)' % (int(m.group(1)) + 4, m.group(2) or '')),   # field offset
    (r'pp_ld_s16\(', 'pp_ld_u16('), (r'pp_ld_u8\(', 'pp_ld_s8('),
]


def body_span(src, name):
    i = src.index('\n%s pp_%s(' % (src.split('pp_%s(' % name)[0].split('\n')[-1].strip(), name)) \
        if False else src.find(' pp_%s(' % name, src.find('mechanically ported'))
    j = src.find('\nPPRet pp_thunk_%s' % name)
    return i, j


def sites(src, name):
    i, j = body_span(src, name)
    out = []
    for k, (pat, rep) in enumerate(OPS):
        for m in re.finditer(pat, src[i:j]):
            out.append((k, i + m.start(), i + m.end()))
    return out


def main():
    args = sys.argv[1:]
    per = 6
    if '--per' in args:
        k = args.index('--per')
        per = int(args[k + 1])
        del args[k:k + 2]
    res = json.load(open(os.path.join(ro.PROTO, 'oracle_results.json')))
    names = args or [n for n, r in res.items() if r.get('oracle') == 'PASS']
    cases = [l for l in open(os.path.join(ro.GEN, 'cases.txt')) if l.strip()]
    lh_path = os.path.join(ro.SCR, 'line_hits.json')
    line_hits = json.load(open(lh_path)) if os.path.exists(lh_path) else {}
    out = {}
    exe = os.path.join(ro.SCR, 'oracle_mut')
    for name in names:
        src_path = os.path.join(ro.HAND, name + '.c')
        if not os.path.exists(src_path):
            src_path = os.path.join(ro.GEN, name + '.c')
        src = open(src_path).read()
        st = sites(src, name)
        rnd = random.Random(name)
        rnd.shuffle(st)
        # one mutant per operator kind first, then fill
        chosen, kinds = [], set()
        for s in st:
            if s[0] not in kinds:
                chosen.append(s)
                kinds.add(s[0])
        for s in st:
            if len(chosen) >= per:
                break
            if s not in chosen:
                chosen.append(s)
        chosen = chosen[:per]
        mycases = os.path.join(ro.SCR, 'mut_cases.txt')
        open(mycases, 'w').write(''.join(l for l in cases if l.split()[1] == name))
        reg = os.path.join(ro.SCR, 'mut_registry.c')
        open(reg, 'w').write('#include "pp_rt.h"\nextern const PPPortInfo pp_info_%s;\n'
                             'const PPPortInfo *pp_registry[] = { &pp_info_%s, 0 };\n' % (name, name))
        killed, log, cov_n, cov_k = 0, [], 0, 0
        hits = line_hits.get(name, {})
        for kind, a, b in chosen:
            line = src.count('\n', 0, a) + 1
            covered = hits.get(str(line), 0) > 0
            pat, rep = OPS[kind]
            frag = src[a:b]
            new = re.sub(pat, rep, frag, count=1)
            mut = src[:a] + new + src[b:]
            mp = os.path.join(ro.SCR, 'mut_%s.c' % name)
            open(mp, 'w').write(mut)
            cc = ro.sh(['clang', '-std=gnu11', '-O1', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
                        '-I', ro.RT, '-o', exe, os.path.join(ro.RT, 'oracle.c'), os.path.join(ro.RT, 'pp_rt.c'),
                        os.path.join(ro.RT, 'mipsi.c'), reg, mp, '-lz', '-lm'])
            if cc.returncode:
                log.append('%r -> %r: does not compile (not counted)' % (frag, new))
                continue
            try:
                r = ro.sh([exe, mycases], timeout=600)
                dead = r.returncode != 0
            except subprocess.TimeoutExpired:
                dead = True
            killed += dead
            cov_n += covered
            cov_k += covered and dead
            log.append('%r -> %r line %d (%s): %s' % (frag, new, line, 'executed' if covered else 'NOT executed by oracle inputs',
                                                   'killed' if dead else 'SURVIVED'))
        n = sum(1 for l in log if 'not counted' not in l)
        out[name] = {'mutants': n, 'killed': killed, 'covered_mutants': cov_n, 'covered_killed': cov_k, 'log': log}
        print('%-26s killed %d/%d   (on executed lines: %d/%d)' % (name, killed, n, cov_k, cov_n))
        for l in log:
            if 'SURVIVED' in l:
                print('    ' + l)
    json.dump(out, open(os.path.join(ro.PROTO, 'mutation_results.json'), 'w'), indent=1)
    tm = sum(v['mutants'] for v in out.values())
    tk = sum(v['killed'] for v in out.values())
    cm = sum(v['covered_mutants'] for v in out.values())
    ck = sum(v['covered_killed'] for v in out.values())
    print('TOTAL killed %d/%d mutants; on lines the oracle inputs executed: %d/%d' % (tk, tm, ck, cm))


if __name__ == '__main__':
    main()
