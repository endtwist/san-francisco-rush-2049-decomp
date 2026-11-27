#!/usr/bin/env python3
"""tools/port2/ui/vtest.py — run the ROM-vs-C oracle over EVERY variant of the
wave-2 `ui` batch in one binary.

Builds (in $GC_BUILD_DIR/wave2-ui/vt/): each variant object from
$GC_BUILD_DIR/wave2-ui/variants/<name>/<tag>.c, a registry of all variants,
the wave-1 validation runtime (game/runtime: pp_registry.c,
pp_fallback_rom.c, mipsi.c, oracle.c — compiled read-only from their place)
+ game/core, and links `oracle_variants`. Each case line of
game/tests/oracle_ui/test/cases.txt is replicated per variant (NAME -> NAME~tag).
Writes $GC_BUILD_DIR/wave2-ui/vt/report.tsv and variant_results.json.

  vtest.py [-f NAME,NAME] [-v]
"""
import json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
W2 = os.path.join(ROOT, 'game/tests/oracle_ui')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build'))
B = os.path.join(GCB, 'wave2-ui')
VT = os.path.join(B, 'vt')
RT = os.path.join(ROOT, 'game/runtime')
GC = os.path.join(ROOT, 'game')
CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I', RT, '-I', os.path.join(GC, 'core'), '-I', GC]


def cc(src, obj):
    if os.path.exists(obj) and os.path.getmtime(obj) >= os.path.getmtime(src):
        return None
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    return subprocess.Popen(['cc'] + CFLAGS + ['-c', src, '-o', obj], stderr=subprocess.PIPE, text=True)


def build_runtime():
    objs = []
    procs = []
    for s in ('pp_registry.c', 'pp_fallback_rom.c', 'mipsi.c'):
        o = os.path.join(VT, 'rt', s[:-2] + '.o')
        procs.append((s, cc(os.path.join(RT, s), o)))
        objs.append(o)
    for s in ('core/core.c', 'core/test/rdram_mirror.c', 'core/os_shim.c', 'core/pi_map.c'):
        o = os.path.join(VT, 'host', s[:-2] + '.o')
        procs.append((s, cc(os.path.join(GC, s), o)))
        objs.append(o)
    for f in ('hand_none.c', 'oracle_w2.c'):
        hs = os.path.join(W2, 'support', f)
        o = os.path.join(VT, 'support', f[:-2] + '.o')
        procs.append((hs, cc(hs, o)))
        objs.append(o)
    for s, p in procs:
        if p and p.wait():
            sys.exit('compile failed %s: %s' % (s, p.stderr.read()[:2000]))
    return objs


def main():
    args = sys.argv[1:]
    filt = None
    if '-f' in args:
        filt = set(args[args.index('-f') + 1].split(','))
    verbose = '-v' in args
    man = json.load(open(os.path.join(B, 'variants.json')))
    os.makedirs(VT, exist_ok=True)
    rt = build_runtime()
    infos, objs, procs = [], [], []
    for name, rec in man.items():
        for v in rec['variants']:
            src = os.path.join(B, 'variants', name, v['tag'] + '.c')
            o = os.path.join(VT, 'v', name, v['tag'] + '.o')
            procs.append((src, cc(src, o), name, v, o))
    bad = set()
    for src, p, name, v, o in procs:
        if p and p.wait():
            bad.add((name, v['tag']))
            print('COMPILE-FAIL %s %s: %s' % (name, v['tag'], p.stderr.read().splitlines()[:3]))
            continue
        objs.append(o)
        infos.append((rec_addr(man, name), '%s__%s' % (name, v['tag'])))
    infos.sort()
    reg = os.path.join(VT, 'registry_variants.c')
    txt = '#include "pp_rt.h"\n' + ''.join('extern const PPPortInfo pp_info_%s;\n' % n for _, n in infos)
    txt += 'const PPPortInfo *const pp_registry[] = {\n' + ''.join('    &pp_info_%s,\n' % n for _, n in infos) + '    0\n};\n'
    txt += 'const int pp_registry_count = %d;\n' % len(infos)
    if not os.path.exists(reg) or open(reg).read() != txt:
        open(reg, 'w').write(txt)
    p = cc(reg, os.path.join(VT, 'registry_variants.o'))
    if p and p.wait():
        sys.exit(p.stderr.read())
    exe = os.path.join(VT, 'oracle_variants')
    r = subprocess.run(['cc', '-o', exe] + objs + [os.path.join(VT, 'registry_variants.o')] + rt + ['-lz', '-lm'],
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr[:3000])
    # expand cases per variant
    lines = []
    for l in open(os.path.join(W2, 'test', 'cases.txt')):
        t = l.split()
        if not t or l.startswith('#'):
            continue
        name = t[1]
        if name not in man or (filt and name not in filt):
            continue
        for v in man[name]['variants']:
            if (name, v['tag']) in bad:
                continue
            t2 = list(t)
            t2[1] = '%s~%s' % (name, v['tag'])
            lines.append(' '.join(t2))
    cf = os.path.join(VT, 'cases_variants.txt')
    open(cf, 'w').write('\n'.join(lines) + '\n')
    rep = os.path.join(VT, 'report.tsv')
    env = dict(os.environ, ROOT=ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'))
    ipa = os.path.join(VT, 'ipa_maps.txt')
    open(ipa, 'w').write(open(os.path.join(W2, 'test', 'ipa_maps_ui.txt')).read() +
                         open(os.path.join(ROOT, 'game/tests/oracle/test/ipa_maps.txt')).read())
    cmd = [exe, cf, '-a', ipa, '-r', rep, '-q']
    cmd.append('-v')     # per-differential lines: REF instruction count + bytes changed (vacuity evidence)
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    open(os.path.join(VT, 'oracle.log'), 'w').write(r.stdout + r.stderr)
    import re as _re
    refc = {}
    for l in (r.stdout).splitlines():
        m = _re.match(r'\s+(?:PASS|FAIL) (\S+?)(?:<-|\(direct\)|\(entry\))\S* #\d+: REF ok \((\d+) instr, (\d+) bytes changed\)', l)
        if m:
            d = refc.setdefault(m.group(1), [0, 0, 0])
            d[0] += int(m.group(3)); d[1] = max(d[1], int(m.group(2))); d[2] += int(m.group(3)) > 0
    res = {}
    for l in open(rep).read().splitlines()[1:]:
        f = l.split('\t')
        nm, tag = f[0].split('~')
        rc = refc.get(f[0], [0, 0, 0])
        res.setdefault(nm, {})[tag] = {'verdict': f[3], 'pass': int(f[4]), 'total': int(f[5]), 'invalid': int(f[11]),
                                        'note': f[12] if len(f) > 12 else '', 'ref_changed': rc[0], 'ref_max_instr': rc[1],
                                        'ref_effectful': rc[2]}
    old = os.path.join(VT, 'variant_results.json')
    allres = json.load(open(old)) if os.path.exists(old) else {}
    for nm in res:
        if filt is None or nm in filt:
            allres[nm] = res[nm]
    json.dump(allres, open(old, 'w'), indent=1)
    for nm in man:
        if filt and nm not in filt:
            continue
        rr = res.get(nm, {})
        s = '  '.join('%s:%s %d/%d%s' % (t, x['verdict'][:4], x['pass'], x['total'], ' inv%d' % x['invalid'] if x['invalid'] else '')
                      for t, x in sorted(rr.items()))
        print('%-26s %s' % (nm, s or '-'))


def rec_addr(man, name):
    return man[name]['addr']


if __name__ == '__main__':
    main()
