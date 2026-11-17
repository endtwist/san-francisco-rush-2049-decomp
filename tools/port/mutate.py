#!/usr/bin/env python3
"""mutate.py — does the oracle have teeth? For each named ported function,
apply small source mutations to its C (one at a time), relink the oracle with
the mutant in place of the real object, rerun that function's cases, count
killed mutants. Adapted from tools/plan/port_proto/tools/mutate.py to the
game/tests/oracle layout. Build the oracle first (game/tests/oracle/test.sh).

  mutate.py [--per N] NAME [NAME ...]     -> $GC_BUILD_DIR/ported/mutation.json
A surviving mutant on a line the oracle inputs execute means the cases do not
pin that behaviour (weak coverage), not that the port is wrong.
"""
import json, os, random, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  (docs/133: where a porting-era path of ported/ lives in game/)
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')


def PP(rel):
    """game/ path of a porting-era path relative to ported/ (tools/refactor/layout_map.tsv)"""
    return layout.path(GCT, 'ported/' + rel)


P = os.path.join(GCT, 'tests/oracle')      # the wave-1 oracle suite (ported/ before docs/133)
RT = os.path.join(GCT, 'runtime')
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build')), 'ported')
CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I', RT, '-I', os.path.join(GCT, 'core'), '-I', GCT]
OPS = [
    (r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '),
    (r' == ', ' != '), (r' != ', ' == '),
    (r' \+ ', ' - '), (r' - ', ' + '), (r' \* ', ' + '),
    (r'(0x1\.[0-9a-f]+p[+-]\d+f)', r'(\1 * 1.0001f)'),
    (r' \+ (\d+)( /\*[^*]*\*/)?\)', lambda m: ' + %d%s)' % (int(m.group(1)) + 4, m.group(2) or '')),
    (r'pp_ld_s16\(', 'pp_ld_u16('), (r'pp_ld_u8\(', 'pp_ld_s8('),
]


def objs():
    srcs = subprocess.run(['make', '-s', '-C', RT, 'list'], capture_output=True, text=True).stdout.split()
    port = [os.path.join(B, 'obj', s[:-2] + '.o') for s in srcs]
    val = [os.path.join(B, 'obj', s) for s in ('rt/pp_fallback_rom.o', 'rt/mipsi.o', 'rt/oracle.o', 'hand/hand_adapters.o')]
    host = [os.path.join(B, 'host', s) for s in ('race/race.o', 'core/core.o', 'core/os_shim.o')]
    return srcs, port, val + host


def main():
    args = sys.argv[1:]
    per = 8
    if '--per' in args:
        i = args.index('--per'); per = int(args[i + 1]); del args[i:i + 2]
    man = json.load(open(PP('gen/manifest.json')))['functions']
    srcs, port, rest = objs()
    out = {}
    os.makedirs(os.path.join(B, 'mut'), exist_ok=True)
    env = dict(os.environ, ROOT=ROOT)
    for name in args:
        rec = man[name]
        rel = rec['override_file'] if rec.get('override') else rec['file']
        src = open(PP(rel)).read()
        i = src.find(' pp_%s(' % name, src.find('mechanically ported'))
        j = src.find('\nPPRet pp_thunk_%s' % name)
        sites = [(k, i + m.start(), i + m.end()) for k, (pat, _) in enumerate(OPS) for m in re.finditer(pat, src[i:j])]
        random.Random(name).shuffle(sites)
        res = {'mutants': 0, 'killed': 0, 'log': []}
        mine = os.path.join(B, 'obj', rel[:-2] + '.o')
        for k, a, b in sites[:per]:
            pat, rep = OPS[k]
            mut = src[:a] + re.sub(pat, rep, src[a:b], count=1) + src[b:]
            mc, mo, exe = (os.path.join(B, 'mut', name + x) for x in ('.c', '.o', '.oracle'))
            open(mc, 'w').write(mut)
            if subprocess.run(['cc'] + CFLAGS + ['-c', mc, '-o', mo]).returncode:
                continue
            ln = subprocess.run(['cc', '-o', exe] + [o for o in port if o != mine] + [mo] + rest + ['-lz', '-lm'],
                                capture_output=True, text=True)
            if ln.returncode:
                sys.exit(ln.stderr[:500])
            r = subprocess.run([exe, os.path.join(P, 'test/cases.txt'), '-a', os.path.join(P, 'test/ipa_maps.txt'),
                                '-f', name, '-q'], capture_output=True, text=True, env=env)
            killed = 'FAIL ported oracle' in r.stdout
            res['mutants'] += 1
            res['killed'] += killed
            line = src[:a].count('\n') + 1
            res['log'].append('%r -> %r line %d: %s' % (src[a:b], re.sub(pat, rep, src[a:b], count=1), line,
                                                       'killed' if killed else 'SURVIVED'))
        out[name] = res
        print('%-28s %d/%d mutants killed' % (name, res['killed'], res['mutants']))
    json.dump(out, open(os.path.join(B, 'mutation.json'), 'w'), indent=1)


if __name__ == '__main__':
    main()
