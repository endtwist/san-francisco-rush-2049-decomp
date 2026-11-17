#!/usr/bin/env python3
"""tools/port2/vehicle/discover.py — real call contexts for the wave-2 vehicle
batch (tools/port2/batches/vehicle.txt) -> game/tests/oracle_vehicle/test/cases.txt.

Plain survey (wave-1 rt/survey.c) + deep survey (deepsurvey.c: the same with
the libultra stubs of test/os_stubs.txt; contexts found only that way become
`capos` cases, run by rt/w2_oracle.c with the same stubs).
Same method as tools/port/discover.py (wave 1, used read-only): every game
function (tools/port/data/functable.json) is run with zero args in mipsi on
every distinct full 8 MB RDRAM dump (wave-1 rt/survey.c, built into our own
build dir); a parent that reaches target T on dump D is a capture context
(real args + real memory at each entry of T).

Survey output per dump is cached in $GC_BUILD_DIR/wave2-vehicle/survey/
(keyed by dump content hash), so re-runs only survey new dumps.

Dumps: game/*/fixtures/*.bin[.gz], $M64CTL/*.bin (default /tmp/m64ctl),
/tmp/m64-w2-vehicle/*.bin (our own emulator captures), $PP_EXTRA_DUMPS.

IPA argument maps: tools/port/data/argmaps.txt (wave 1, read-only) overlaid by
game/tests/oracle_vehicle/argmaps.txt (ours): `NAME args=MAP` / `NAME@PARENT args=MAP`.

  discover.py [--budget 40000000] [--per-dump-parents 8] [--max-fixture-cases 64] [--max-other-cases 64] [--hits 8] [-j N]
"""
import concurrent.futures, glob, gzip, hashlib, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
W2 = os.path.join(ROOT, 'game/tests/oracle_vehicle')
PORTED = os.path.join(ROOT, 'game/tests/oracle')
M64 = os.environ.get('M64CTL', '/tmp/m64ctl')
OWN = '/tmp/m64-w2-vehicle'
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build'))
BUILD = os.path.join(GCB, 'wave2-vehicle')
RAM = 0x800000


def opt(name, default):
    a = sys.argv
    return int(a[a.index(name) + 1]) if name in a else default


def batch():
    out = []
    for l in open(os.path.join(ROOT, 'tools/port2/batches/vehicle.txt')):
        if l.startswith('#') or not l.strip():
            continue
        t = l.split()
        out.append((t[1], int(t[0], 16), int(t[2])))
    return out


def read_dump(p):
    try:
        d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    except OSError:
        return None
    if len(d) != RAM:
        return None
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d)
        b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]
        d = bytes(b)
    return d


def placeholder(p):
    if p.startswith(ROOT + '/'):
        return '${ROOT}/' + os.path.relpath(p, ROOT)
    if p.startswith(M64.rstrip('/') + '/'):
        return '${M64CTL}/' + os.path.relpath(p, M64)
    return p


def candidate_dumps():
    fx = sorted(glob.glob(os.path.join(ROOT, 'game/*/fixtures/*.bin.gz')) +
                glob.glob(os.path.join(ROOT, 'game/*/fixtures/*.bin')))
    other = sorted(p for p in glob.glob(os.path.join(M64, '*.bin')) if os.path.getsize(p) == RAM)
    own = sorted(p for p in glob.glob(os.path.join(OWN, '*.bin')) if os.path.getsize(p) == RAM)
    other += [p for p in os.environ.get('PP_EXTRA_DUMPS', '').split(':') if p]
    return [(p, 'fixture') for p in fx] + [(p, 'm64ctl') for p in other] + [(p, 'w2') for p in own]


def load_argmaps(table):
    by_name = {k: v['addr'] for k, v in table.items()}
    argmaps, parent_maps = {}, {}
    for f in (os.path.join(ROOT, 'tools/port/data/argmaps.txt'), os.path.join(W2, 'argmaps.txt')):
        if not os.path.exists(f):
            continue
        for line in open(f):
            if not line.strip() or line.startswith('#'):
                continue
            key, m = line.split()[0], line.split()[1]
            if '@' in key:
                n, par = key.split('@', 1)
                pa = by_name[par] if par in by_name else int(par, 16)
                parent_maps[(n, pa)] = m
            else:
                argmaps[key] = m
    return argmaps, parent_maps


def cross_batch_ipa(have):
    """IPA maps of ROM callees owned by the OTHER wave-2 batches (their test/ipa_maps.txt
    entries above the GENERATED comment), for addresses not mapped yet. A vehicle port calling
    such a callee runs it as ROM code in this batch's oracle, so its argument placement must be
    known here too: e.g. 0x80090308 (wave2/loop) takes its argument from the caller's stack word
    at sp+0 (entity_physics_update 0x80090B18 `sw t8,0(sp)` in the jal delay slot; harvest10
    walls findings, docs/080 sec 6)."""
    known = {l.split()[0].upper() for l in have if l.strip() and not l.startswith('#')}
    out = []
    for f in sorted(glob.glob(os.path.join(ROOT, 'game/tests/oracle_*/test/ipa_maps.txt'))):
        if os.path.dirname(os.path.dirname(f)) == W2:
            continue
        for line in open(f):
            t = line.split()
            if line.startswith('#') or len(t) != 2:
                break                      # the oracle stops reading at the first non-entry line
            if t[0].upper() not in known:
                known.add(t[0].upper())
                out.append('%s %s\n' % (t[0].upper(), t[1]))
    return out


def main():
    per_dump = opt('--per-dump-parents', 8)
    max_fx = opt('--max-fixture-cases', 64)
    max_other = opt('--max-other-cases', 64)
    hits = opt('--hits', 8)
    jobs = opt('-j', os.cpu_count() or 4)
    budget = opt('--budget', 40000000)
    sdir = os.path.join(BUILD, 'survey')
    os.makedirs(sdir, exist_ok=True)
    survey = os.path.join(BUILD, 'survey_bin')
    rt = os.path.join(PORTED, 'rt')
    if not os.path.exists(survey):
        subprocess.check_call(['cc', '-O2', '-I', rt, '-o', survey, os.path.join(rt, 'survey.c'),
                               os.path.join(rt, 'mipsi.c'), '-lz', '-lm'])
    table = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
    by_addr = {v['addr']: k for k, v in table.items()}
    targets = batch()
    for n, a, _ in targets:
        by_addr.setdefault(a, n)
    addrs = os.path.join(BUILD, 'addrs.txt')
    open(addrs, 'w').write('\n'.join('%08X' % a for a in sorted(by_addr)) + '\n')
    seen, dumps = {}, []
    for p, kind in candidate_dumps():
        d = read_dump(p)
        if d is None:
            continue
        h = hashlib.sha256(d).hexdigest()
        if h in seen:
            continue
        seen[h] = p
        dumps.append((p, kind, h[:16]))
    print('%d distinct full RDRAM dumps' % len(dumps))

    deep = os.path.join(BUILD, 'deepsurvey')
    stubs = os.path.join(W2, 'test', 'os_stubs.txt')
    src = os.path.join(HERE, 'deepsurvey.c')
    if not os.path.exists(deep) or os.path.getmtime(deep) < os.path.getmtime(src):
        subprocess.check_call(['cc', '-O2', '-I', rt, '-o', deep, src, os.path.join(rt, 'mipsi.c'), '-lz', '-lm'])
    stub_tag = hashlib.sha256(open(stubs, 'rb').read()).hexdigest()[:8]

    def run(job):
        (p, kind, h), mode = job
        if mode == 'plain':
            cache = os.path.join(sdir, '%s_%d.tsv' % (h, budget))
            cmd = [survey, p, addrs, str(budget)]
        else:
            cache = os.path.join(sdir, '%s_%d_os%s.tsv' % (h, budget, stub_tag))
            cmd = [deep, p, addrs, stubs, str(budget)]
        if not os.path.exists(cache):
            out = subprocess.run(cmd, capture_output=True, text=True).stdout
            open(cache + '.tmp', 'w').write(out)
            os.rename(cache + '.tmp', cache)
        return job, open(cache).read()
    reach = {}
    want = {a for _, a, _ in targets}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for ((p, kind, h), mode), out in ex.map(run, [(d, m) for m in ('plain', 'os') for d in dumps]):
            for line in out.splitlines():
                parent, ok, ic, hl = (line.split('\t') + [''] * 4)[:4]
                if ok != '1' or not hl:
                    continue
                for e in hl.split(','):
                    a, nh = e.split(':')
                    a = int(a, 16)
                    if a in want:
                        reach.setdefault(a, []).append((p, kind, by_addr[int(parent, 16)], int(parent, 16),
                                                        int(nh), int(ic), mode))
    argmaps, parent_maps = load_argmaps(table)
    lines = ['# GENERATED by tools/port2/vehicle/discover.py — oracle cases for game/tests/oracle_vehicle/test.sh.',
             '# capture NAME DUMP PARENTHEX MAXHITS [args=MAP]  # parent name, dump kind']
    ctx = {}
    for n, a, _ in targets:
        # plain (no OS stubs) contexts first; OS-stub contexts (capos) fill up
        cs = sorted(reach.get(a, []), key=lambda x: (x[6] != 'plain', x[5], x[2]))
        chosen = {'fixture': [], 'm64ctl': [], 'w2': []}
        per = {}
        for p, kind, pname, paddr, nh, ic, mode in cs:
            lst = per.setdefault(p, [])
            cap = max_fx if kind == 'fixture' else max_other
            if len(lst) >= per_dump or pname in lst or len(chosen[kind]) >= cap or paddr == a:
                continue
            lst.append(pname)
            chosen[kind].append((p, pname, paddr, mode))
        for kind in ('fixture', 'm64ctl', 'w2'):
            for p, pname, paddr, mode in chosen[kind]:
                am = parent_maps.get((n, paddr), argmaps.get(n, ''))
                lines.append('%s %s %s %08X %d %s # parent %s, %s' % ('capture' if mode == 'plain' else 'capos', n,
                                                                     placeholder(p), paddr, hits, am, pname, kind))
        ctx[n] = {k: len(v) for k, v in chosen.items()}
        ctx[n]['os'] = sum(1 for v in chosen.values() for x in v if x[3] != 'plain')
    spec = os.path.join(W2, 'test', 'direct_spec.txt')
    if os.path.exists(spec):
        lines.append('# --- direct calls expanded from test/direct_spec.txt over every distinct dump ---')
        for l in open(spec):
            if not l.strip() or l.startswith('#'):
                continue
            t = l.split()
            for p, kind, h in dumps:
                lines.append('%s %s %s %s  # %s' % (t[1], t[0], placeholder(p), ' '.join(t[2:]), kind))
            ctx.setdefault(t[0], {'fixture': 0, 'm64ctl': 0, 'w2': 0, 'os': 0})['direct'] = len(dumps)
    direct = os.path.join(W2, 'test', 'cases_direct.txt')
    if os.path.exists(direct):
        lines.append('# --- hand-written direct cases (test/cases_direct.txt) ---')
        lines += [l.rstrip('\n') for l in open(direct) if l.strip() and not l.startswith('#')]
    open(os.path.join(W2, 'test', 'cases.txt'), 'w').write('\n'.join(lines) + '\n')
    # IPA maps for ROM callees the ports call (wave-1 file is the base)
    ipa = [l for l in open(os.path.join(PORTED, 'test', 'ipa_maps.txt')) if not l.startswith('#')]
    names = {k: v['addr'] for k, v in table.items()}
    own = os.path.join(W2, 'argmaps.txt')
    if os.path.exists(own):
        for line in open(own):
            if line.strip() and not line.startswith('#') and '@' not in line.split()[0]:
                k, m = line.split()[:2]
                if k in names:
                    ipa.append('%08X %s\n' % (names[k], m.split('=', 1)[1]))
    ipa += cross_batch_ipa(ipa)
    ipa.append('# GENERATED by tools/port2/vehicle/discover.py (wave-1 ipa_maps.txt + game/tests/oracle_vehicle/argmaps.txt + other wave-2 batches\' callee maps); must stay LAST\n')
    open(os.path.join(W2, 'test', 'ipa_maps.txt'), 'w').write(''.join(ipa))
    json.dump({'dumps': [[placeholder(p), k] for p, k, _ in dumps], 'contexts': ctx},
              open(os.path.join(W2, 'test', 'contexts.json'), 'w'), indent=1)
    nany = sum(1 for v in ctx.values() if v['fixture'] + v['m64ctl'] + v['w2'])
    print('%d targets: %d with a context, %d with none' % (len(targets), nany, len(targets) - nany))
    for n, v in ctx.items():
        if not v['fixture'] + v['m64ctl'] + v['w2']:
            print('  no context:', n)
    # emulator entry captures (tools/port2/vehicle/emu) go last
    subprocess.check_call([sys.executable, '-B', os.path.join(HERE, 'entries.py')])


if __name__ == '__main__':
    main()
