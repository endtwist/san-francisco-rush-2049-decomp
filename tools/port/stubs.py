#!/usr/bin/env python3
"""tools/port/stubs.py [--write] [--frames N] [--ms T] — the production stub
inventory (docs/071 sec. 6): the playable worklist seed.

1. static: every ROM address a production source (merged registry sources,
   hand adapters and the hand-port sources they compile) pp_calls with a
   literal address that has no port in the production dispatch table
   (hand > merged registry) -> classified by the production library itself as
   shim (host shim table) or STUB (loud stub);
2. dynamic: gamecore/ported/test/stubscan (production library, no ROM code)
   runs the roots of tools/port/data/stub_roots.txt (game_loop and its
   per-frame callees) on every real RDRAM dump and counts the calls that
   reached the stub, per address.
Writes $GC_BUILD_DIR/ported/stubs/STUBS.md; --write also copies it to
gamecore/ported/STUBS.md. Needs `make -C gamecore/ported lib stubscan regcheck`
built in the same GC_BUILD_DIR (stubs.sh does that).
"""
import glob, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')   # the tree: gamecore (reference, default) | game | a path (tools/refactor/tree.sh, docs/129)
GCN = os.path.basename(os.path.normpath(GCT))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout (docs/133)
sys.path.insert(0, HERE)
import regcheck  # noqa: E402  (production source list + call-site regex)

GCB = os.environ.get('GC_BUILD_DIR') or os.path.join(os.environ.get('TMPDIR', '/tmp'), GCN + '-build')
B = os.path.join(GCB.rstrip('/'), 'ported')
OUT = os.path.join(B, 'stubs')


def dumps():
    d = []
    d += sorted(glob.glob(os.path.join(ROOT, 'dumps/m64ctl/*.bin')))
    d += sorted(f for f in glob.glob(os.path.join(ROOT, 'dumps/race/*.bin')) if os.path.getsize(f) == 8 << 20)
    d += sorted(glob.glob(os.path.join(GCT, 'battle/fixtures/*.bin.gz')))
    return [f for f in d if f.endswith('.gz') or os.path.getsize(f) == 8 << 20]


def fninfo():
    names = {}
    for line in open(os.path.join(HERE, 'data/fninfo.tsv')):
        if line.startswith('#'):
            continue
        t = line.rstrip('\n').split('\t')
        if len(t) >= 3:
            names[int(t[0], 16)] = (t[2], t[3] if len(t) > 3 else '', int(t[1]))
    return names


def main():
    frames = int(sys.argv[sys.argv.index('--frames') + 1]) if '--frames' in sys.argv else 2
    ms = sys.argv[sys.argv.index('--ms') + 1] if '--ms' in sys.argv else '2000'
    os.makedirs(OUT, exist_ok=True)
    disp = os.path.join(B, 'dispatch.tsv')
    subprocess.run([os.path.join(B, 'regcheck'), disp], capture_output=True)
    hand, reg = regcheck.load_dispatch(disp)
    ported = set(hand) | set(reg)
    names = fninfo()
    # 1. static call sites to unported addresses
    sites, callers = {}, {}
    for f in regcheck.sources(os.path.join(B, 'merge', 'sources.mk')):
        txt = open(f, errors='replace').read()
        for m in regcheck.CALL_RE.finditer(txt):
            a = int(m.group(2), 16)
            if a in ported:
                continue
            sites[a] = sites.get(a, 0) + 1
            callers.setdefault(a, set()).add(os.path.splitext(os.path.basename(f))[0])
    stat = os.path.join(OUT, 'static.txt')
    open(stat, 'w').write(''.join('0x%08X\n' % a for a in sorted(sites)))
    # excluded wave-2 ports (kept out of production: no evidence / known wrong)
    excl = {}
    ml = os.path.join(B, 'merge', 'merge.log')
    if os.path.exists(ml):
        for line in open(ml):
            m = re.match(r'exclude (\S+) (0x[0-9A-F]+) (\S+): kept out \((.*)\)', line)
            if m:
                excl[int(m.group(2), 16)] = '%s %s' % (m.group(1), m.group(4)[:40])
    # 2. dynamic run
    ds = dumps()
    tsv = os.path.join(OUT, 'stubscan.tsv')
    r = subprocess.run([os.path.join(B, 'stubscan'), '-roots', os.path.join(HERE, 'data/stub_roots.txt'),
                        '-frames', str(frames), '-ms', ms, '-static', stat, '-o', tsv] + ds,
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit('stubscan failed: %s %s' % (r.stdout, r.stderr))
    dyn, roots, cls, gcst = {}, {}, {}, []
    for line in open(tsv):
        t = line.rstrip('\n').split('\t')
        if t[0] == 'STUB':
            dyn[int(t[1], 16)] = (t[2], int(t[3]), int(t[4]), t[5], t[6])
        elif t[0] == 'ROOT':
            st = roots.setdefault(t[1], {})
            st[t[4]] = st.get(t[4], 0) + 1
            if t[4] != 'ok':
                st.setdefault('_ex', '%s: %s' % (t[2], t[5][:70]))
        elif t[0] == 'STATIC':
            cls[int(t[1], 16)] = t[2]
        elif t[0] == 'GCSTUB':
            gcst.append((t[1], t[2], int(t[3])))
    static_stubs = {a for a, c in cls.items() if c == 'stub'}
    shims = {a for a, c in cls.items() if c == 'shim'}

    def nm(a, lab=None):
        n = names.get(a)
        return n[0] if n else (lab or 'func_%08X' % a)

    L = []
    L.append('# Production stub inventory (playable worklist seed)\n')
    L.append('GENERATED by `tools/port/stubs.py --write` (docs/071 sec. 6) — do not edit; re-run '
             '`sh gamecore/ported/stubs.sh` after porting.\n')
    L.append('Production = `libgamecore_ported.a` (merged registry: wave 1 + wave 2, hand adapters '
             'installed by `pp_hand_install`, host shims, loud counting stub; no ROM code). '
             'A stub returns 0 in every register: everything listed here is a place where the '
             'production game diverges from the ROM today.\n')
    L.append('- dispatch table: %d entries (%d hand, %d merged registry)' % (len(ported), len(hand), len(reg)))
    L.append('- statically reachable unported callees (literal-address pp_call sites in production sources): '
             '%d -> %d loud stubs + %d host shims' % (len(sites), len(static_stubs), len(shims)))
    L.append('- dynamic: %d real RDRAM dumps (dumps/m64ctl, dumps/race 8 MB states, battle fixtures) x %d frames x '
             '%d roots (`tools/port/data/stub_roots.txt`: game_loop 0x800FD464 + its per-frame callees, run '
             'unconditionally; watchdog %s ms) -> %d distinct stub addresses hit, %d calls\n'
             % (len(ds), frames, sum(1 for l in open(os.path.join(HERE, 'data/stub_roots.txt'))
                                     if l.strip() and not l.startswith('#')), ms, len(dyn), sum(v[1] for v in dyn.values())))
    L.append('## 1. Stubs hit on real dumps (by calls)\n')
    L.append('| # | addr | name | calls | dumps | first root | first dump | static sites | note |')
    L.append('|---|---|---|---|---|---|---|---|---|')
    for i, (a, v) in enumerate(sorted(dyn.items(), key=lambda kv: (-kv[1][1], kv[0])), 1):
        L.append('| %d | 0x%08X | %s | %d | %d | %s | %s | %d | %s |' % (
            i, a, nm(a, v[0]), v[1], v[2], v[3], v[4], sites.get(a, 0),
            excl.get(a, '') or (v[0] if v[0].startswith('overlay:') and nm(a, v[0]) != v[0] else '')))
    L.append('\n### 1b. GC_STUB sites executed by the same runs (C stand-ins in hand-lane code; counts are cumulative per process, docs/073 sec. 7)\n')
    if gcst:
        L.append('| site | stand-in | executions |')
        L.append('|---|---|---|')
        for site, why, n in sorted(gcst, key=lambda x: -x[2]):
            L.append('| %s | %s | %d |' % (site, why.replace('|', '/'), n))
    else:
        L.append('none.')
    L.append('\n## 2. Roots (per dump x frame)\n')
    L.append('| root | ok | fault | timeout | example |')
    L.append('|---|---|---|---|---|')
    for name, st in roots.items():
        L.append('| %s | %d | %d | %d | %s |' % (name, st.get('ok', 0), st.get('fault', 0), st.get('timeout', 0),
                                              st.get('_ex', '').replace('|', '/')))
    L.append('\n## 3. Statically reachable stubs not hit on any dump (by call sites)\n')
    L.append('| addr | name | sites | called from (production sources) | note |')
    L.append('|---|---|---|---|---|')
    for a in sorted(static_stubs - set(dyn), key=lambda x: (-sites[x], x)):
        cs = sorted(callers[a])
        L.append('| 0x%08X | %s | %d | %s | %s |' % (a, nm(a), sites[a], ', '.join(cs[:6]) + (' +%d' % (len(cs) - 6) if len(cs) > 6 else ''),
                                                   excl.get(a, '')))
    L.append('\n## 4. Host shims reached statically (not stubs; docs/060)\n')
    L.append(', '.join('0x%08X %s' % (a, nm(a)) for a in sorted(shims)) + '\n')
    text = '\n'.join(L) + '\n'
    open(os.path.join(OUT, 'STUBS.md'), 'w').write(text)
    if '--write' in sys.argv:
        open(layout.path(GCT, 'ported/STUBS.md'), 'w').write(text)
    print('stubs: %d static unported callees (%d stubs, %d shims); %d stub addresses hit on %d dumps; %s'
          % (len(sites), len(static_stubs), len(shims), len(dyn), len(ds), os.path.join(OUT, 'STUBS.md')))


if __name__ == '__main__':
    main()
