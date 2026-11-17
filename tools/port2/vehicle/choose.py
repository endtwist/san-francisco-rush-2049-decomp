#!/usr/bin/env python3
"""tools/port2/vehicle/choose.py — oracle-driven candidate selection for the
wave-2 vehicle batch.

Every transformed candidate (gen.py -> $BUILD/cands/<name>/c<k>.c) is compiled
under a unique name <name>__c<k> into ONE selection oracle (wave-1 rt/oracle.c
+ mipsi + ROM fallback, linked read-only from game/runtime). Each case of
game/tests/oracle_vehicle/test/cases.txt is replicated per candidate. A candidate
is acceptable iff it PASSes (every differential byte-identical: 8 MB RDRAM +
return, isolation mode: callees = ROM code). Chosen per function: an override
in game/objects/ if present (never replaced), else the
first PASSing candidate in priority order (draft_c > provisional > attempt);
with no PASS the candidate with the most passing differentials is kept as the
reference (FAIL); VACUOUS / UNTESTED choices are recorded but not copied to gen/
(not registered) unless --untested.

Writes game/tests/oracle_vehicle/gen/<name>.c (chosen candidate, real names) and
game/tests/oracle_vehicle/selection.json (every candidate's verdict).
  choose.py [NAME ...] [-j N] [--untested]
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import concurrent.futures, json, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
W2 = os.path.join(ROOT, 'game/tests/oracle_vehicle')
RT = os.path.join(ROOT, 'game/runtime')
GC = os.path.join(ROOT, 'game')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build'))
BUILD = os.path.join(GCB, 'wave2-vehicle')
SEL = os.path.join(BUILD, 'sel')
CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I', RT, '-I', os.path.join(GC, 'core'), '-I', GC]
RT_SRCS = [os.path.join(RT, f) for f in ('mipsi.c', 'pp_fallback_rom.c', 'pp_registry.c')] + \
          [os.path.join(GC, 'core/core.c'), os.path.join(GC, 'core/os_shim.c'), os.path.join(W2, 'rt/w2_hand_none.c'),
           os.path.join(W2, 'rt/w2_oracle.c')]


def cc(src, obj, extra=()):
    if os.path.exists(obj) and os.path.getmtime(obj) > os.path.getmtime(src):
        return None
    r = subprocess.run(['cc'] + CFLAGS + list(extra) + ['-c', src, '-o', obj], capture_output=True, text=True)
    return None if r.returncode == 0 else r.stderr[:600]


def rt_objs():
    d = os.path.join(BUILD, 'rtobj')
    os.makedirs(d, exist_ok=True)
    objs = []
    for s in RT_SRCS:
        o = os.path.join(d, os.path.basename(s)[:-2] + '.o')
        e = cc(s, o)
        if e:
            sys.exit('rt build failed %s: %s' % (s, e))
        objs.append(o)
    return objs


def rename(code, name, new):
    code = re.sub(r'\bpp_(thunk_|info_)?%s\b' % re.escape(name), lambda m: 'pp_%s%s' % (m.group(1) or '', new), code)
    return code.replace('{ "%s", ' % name, '{ "%s", ' % new)


def registry(infos, path):
    infos = sorted(infos, key=lambda x: (x[1], x[0]))
    s = '#include "pp_rt.h"\n' + ''.join('extern const PPPortInfo pp_info_%s;\n' % n for n, _ in infos)
    s += 'const PPPortInfo *const pp_registry[] = {\n' + ''.join('    &pp_info_%s,\n' % n for n, _ in infos)
    s += '    0 };\nconst int pp_registry_count = %d;\n' % len(infos)
    open(path, 'w').write(s)


def run_oracle(exe, casefile, filt, report):
    env = dict(os.environ, ROOT=ROOT)
    r = subprocess.run([exe, casefile, '-s', os.path.join(W2, 'test/os_stubs.txt'), '-a', os.path.join(W2, 'test/ipa_maps.txt'),
                        '-r', report, '-q', '-f', filt],
                       capture_output=True, text=True, env=env)
    rows = {}
    if os.path.exists(report):
        lines = open(report).read().splitlines()[1:]
        for l in lines:
            t = l.split('\t')
            rows[t[0]] = {'verdict': t[3], 'pass': int(t[4]), 'total': int(t[5]), 'cases': int(t[6]),
                          'invalid': int(t[11]), 'note': t[12] if len(t) > 12 else '',
                          'ref_changed': int(t[13]) if len(t) > 13 else -1}
    return rows, r.stdout


PRIO = {'override': -2, 'hand': -1, 'draft_c': 0, 'provisional': 1, 'matched_c': 0, 'standalone': 2, 'attempt': 3, 'attempt+': 4, 'm2c': 5}


def main():
    args = sys.argv[1:]
    jobs = os.cpu_count() or 4
    untested = '--untested' in args
    args = [a for a in args if a != '--untested']
    if '-j' in args:
        i = args.index('-j'); jobs = int(args[i + 1]); del args[i:i + 2]
    db = json.load(open(os.path.join(BUILD, 'cands.json')))
    names = [n for n in db if not args or n in args]
    shutil.rmtree(SEL, ignore_errors=True)
    os.makedirs(os.path.join(SEL, 'obj'))
    srcs, infos, meta = [], [], {}
    for n in names:
        for c in db[n]['cands']:
            if not c['ok']:
                continue
            u = '%s__c%d' % (n, c['k'])
            p = os.path.join(SEL, u + '.c')
            open(p, 'w').write(rename(open(os.path.join(BUILD, 'cands', n, 'c%d.c' % c['k'])).read(), n, u))
            srcs.append(p); infos.append((u, db[n]['addr'])); meta[u] = (n, c)
        ov = os.path.join(W2, 'overrides', n + '.c')
        if os.path.exists(ov):
            u = '%s__ovr' % n
            p = os.path.join(SEL, u + '.c')
            open(p, 'w').write(rename(open(ov).read(), n, u))
            srcs.append(p); infos.append((u, db[n]['addr']))
            meta[u] = (n, {'k': 'ovr', 'kind': 'override', 'path': os.path.relpath(ov, ROOT), 'sym': n, 'mode': 'hand'})
    registry(infos, os.path.join(SEL, 'registry.c'))
    srcs.append(os.path.join(SEL, 'registry.c'))
    objs, bad = [], set()
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        futs = {ex.submit(cc, s, os.path.join(SEL, 'obj', os.path.basename(s)[:-2] + '.o')): s for s in srcs}
        for f, s in futs.items():
            e = f.result()
            if e:
                bad.add(os.path.basename(s)[:-2]); print('compile FAIL', s, e[:300])
            else:
                objs.append(os.path.join(SEL, 'obj', os.path.basename(s)[:-2] + '.o'))
    if bad:   # rebuild registry without the ones that do not compile
        infos = [i for i in infos if i[0] not in bad]
        registry(infos, os.path.join(SEL, 'registry.c'))
        os.remove(os.path.join(SEL, 'obj', 'registry.o'))
        cc(os.path.join(SEL, 'registry.c'), os.path.join(SEL, 'obj', 'registry.o'))
    exe = os.path.join(SEL, 'oracle_sel')
    r = subprocess.run(['cc', '-o', exe] + objs + rt_objs() + ['-lz', '-lm'], capture_output=True, text=True)
    if r.returncode:
        sys.exit('link failed: ' + r.stderr[:2000])
    # replicate cases per candidate
    cases = [l for l in open(os.path.join(W2, 'test/cases.txt')) if l.strip() and not l.startswith('#')]
    per_fn = {}
    for u, (n, c) in meta.items():
        if u in bad:
            continue
        per_fn.setdefault(n, []).append(u)
    cmap = {}
    for l in open(os.path.join(HERE, 'cand_argmaps.txt')):
        if l.strip() and not l.startswith('#'):
            nm, k, m = l.split()[:3]
            cmap[(nm, k)] = m

    def rep(l, n, u):
        l = re.sub(r'^(\w+) %s ' % re.escape(n), r'\1 %s ' % u, l)
        k = u.rsplit('__c', 1)[-1]
        if (n, k) in cmap and l.split()[0] in ("capture", "capos", "entry", "entryos"):
            body, _, com = l.partition('#')
            body = ' '.join(x for x in body.split() if not x.startswith('args='))
            l = '%s %s # %s' % (body, cmap[(n, k)], com.strip()) + '\n'
        return l
    work = []
    for n, us in per_fn.items():
        mine = [l for l in cases if l.split()[1] == n]
        if not mine:
            continue
        cf = os.path.join(SEL, 'cases_%s.txt' % n)
        open(cf, 'w').write(''.join(rep(l, n, u) for l in mine for u in us))
        work.append((n, cf, ','.join(us)))
    results = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        futs = {ex.submit(run_oracle, exe, cf, filt, os.path.join(SEL, 'rep_%s.tsv' % n)): n for n, cf, filt in work}
        for f, n in futs.items():
            rows, _ = f.result()
            results.update(rows)
    selp = os.path.join(W2, 'selection.json')
    sel = json.load(open(selp)) if os.path.exists(selp) else {}
    os.makedirs(os.path.join(W2, 'gen'), exist_ok=True)
    for n in names:
        cands = []
        for u, (nn, c) in meta.items():
            if nn != n:
                continue
            v = results.get(u, {'verdict': 'NOCOMPILE' if u in bad else 'UNTESTED', 'pass': 0, 'total': 0,
                                'cases': 0, 'invalid': 0, 'note': ''})
            cands.append(dict(v, k=c['k'], kind=c['kind'], path=c['path'], sym=c['sym'], mode=c.get('mode', '')))
        cands.sort(key=lambda x: (PRIO.get(x['kind'], 9), x['k'] if isinstance(x['k'], int) else -1))
        ov = [x for x in cands if x['kind'] == 'override']
        passing = [x for x in cands if x['verdict'] == 'PASS']
        if ov:
            chosen = ov[0]
        elif passing:
            chosen = max(passing, key=lambda x: (x['total'], -PRIO.get(x['kind'], 9)))
        elif any(x['total'] for x in cands):
            chosen = max(cands, key=lambda x: (x['pass'], x['total'], -PRIO.get(x['kind'], 9)))
        elif untested and cands:
            chosen = cands[0]
        else:
            chosen = None
        out = os.path.join(W2, 'gen', n + '.c')
        # only evidence-bearing choices enter gen/ (and so the registry): PASS,
        # or FAIL (kept so the oracle keeps reporting it; must be listed in
        # known_failures.txt). VACUOUS / UNTESTED bodies (often empty stubs)
        # must never shadow the ROM function in production dispatch.
        if chosen and chosen['kind'] != 'override' and (chosen['verdict'] in ('PASS', 'FAIL') or untested):
            shutil.copy(os.path.join(BUILD, 'cands', n, 'c%d.c' % chosen['k']), out)
        elif os.path.exists(out):
            os.remove(out)
        sel[n] = {'addr': '0x%08X' % db[n]['addr'], 'size': db[n]['size'], 'chosen': chosen, 'candidates': cands}
        v = chosen['verdict'] if chosen else ('UNTESTED' if cands else 'NOSOURCE')
        print('%-26s %-9s %s  (%d cand, %d PASS)' % (n, v, ('%s %s' % (chosen['kind'], chosen['path'])) if chosen else '',
                                                    len(cands), len(passing)))
    json.dump(sel, open(selp, 'w'), indent=1, sort_keys=True)
    subprocess.check_call([sys.executable, '-B', os.path.join(HERE, 'assemble.py')])


if __name__ == '__main__':
    main()
