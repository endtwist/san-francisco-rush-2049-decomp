#!/usr/bin/env python3
"""discover2.py — coverage group 2: real call contexts for the ported
functions of subsystems audio, game_loop, race, render, modes, ai, memory_res,
math, multiplayer, boot_sched (read-only use of gamecore/ported + tools/port).

Differences from tools/port/discover.py (which writes test/cases.txt; this
writes only coverage/2/cases_capture.txt):
  * dumps: repo fixtures + coverage/2/fixtures/*.bin.gz (new emulator states
    captured for this group) + /tmp/m64ctl (if present) + $PP_EXTRA_DUMPS;
  * a parent that later FAULTS (zero args, or a mipsi limit) still counts for
    every target it reached before the fault: the oracle's capture mode diffs
    at the target's entry, so the hit is a real call with real memory;
  * larger budget (--budget, default 20M instr) so frame-level parents reach
    deep callees;
  * more contexts per function (--per-dump-parents 3, --max-cases 24), chosen
    to maximise distinct dumps and parents.
  discover2.py [--only-new] [--budget N] [--per-dump-parents N] [--max-cases N] [--hits N]
"""
import concurrent.futures, glob, gzip, hashlib, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../../..'))
PORTED = os.path.join(ROOT, 'game/tests/oracle')
M64 = os.environ.get('M64CTL', '/tmp/m64ctl')
BUILD = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build')), 'ported')
GROUPS = ["audio", "game_loop", "race", "render", "modes", "ai", "memory_res", "math", "multiplayer", "boot_sched"]
RAM = 0x800000


def opt(name, default):
    a = sys.argv
    return int(a[a.index(name) + 1]) if name in a else default


def read_dump(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    if len(d) != RAM:
        return None
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d)
        b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]
        d = bytes(b)
    return d


def placeholder(p):
    vd = os.path.join(BUILD, 'cov2', 'variants') + '/'
    if p.startswith(vd):
        return '${COV2VAR}/' + p[len(vd):]
    if p.startswith(ROOT + '/'):
        return '${ROOT}/' + os.path.relpath(p, ROOT)
    if p.startswith(M64.rstrip('/') + '/'):
        return '${M64CTL}/' + os.path.relpath(p, M64)
    return p


def candidate_dumps():
    fx = sorted(glob.glob(os.path.join(ROOT, 'game/*/fixtures/*.bin.gz')) +
                glob.glob(os.path.join(ROOT, 'game/*/fixtures/*.bin')))
    mine = sorted(glob.glob(os.path.join(COV, 'fixtures/*.bin.gz')))
    other = sorted(p for p in glob.glob(os.path.join(M64, '*.bin')) if os.path.getsize(p) == RAM)
    extra = [p for p in os.environ.get('PP_EXTRA_DUMPS', '').split(':') if p]
    sys.path.insert(0, HERE)
    import variants
    var = variants.materialize()
    return [(p, 'fixture') for p in fx] + [(p, 'cov2') for p in mine] + [(p, 'variant') for p in var] + \
           [(p, 'm64ctl') for p in other] + [(p, 'extra') for p in extra]


def main():
    budget = opt('--budget', 20000000)
    per_dump = opt('--per-dump-parents', 3)
    max_cases = opt('--max-cases', 24)
    hits = opt('--hits', 8)
    survey = os.path.join(BUILD, 'survey')
    if not os.path.exists(survey):
        r = subprocess.run(['make', '-s', '-C', os.path.join(ROOT, 'game/runtime'), 'BUILD=' + BUILD, 'survey'], capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stderr)
    table = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
    manifest = json.load(open(os.path.join(PORTED, 'manifest.json')))['functions']
    targets = {n for n, rec in manifest.items() if rec.get('compiles') and rec.get('subsystem') in GROUPS}
    by_addr = {v['addr']: k for k, v in table.items()}
    os.makedirs(os.path.join(BUILD, 'cov2'), exist_ok=True)
    addrs = os.path.join(BUILD, 'cov2', 'addrs.txt')
    open(addrs, 'w').write('\n'.join('%08X' % v['addr'] for v in table.values()) + '\n')
    seen, dumps = {}, []
    for p, kind in candidate_dumps():
        d = read_dump(p)
        if d is None:
            continue
        h = hashlib.sha256(d).hexdigest()
        if h in seen:
            continue
        seen[h] = p
        dumps.append((p, kind))
    print('%d distinct full RDRAM dumps' % len(dumps), {k: sum(1 for _, x in dumps if x == k) for k in set(x for _, x in dumps)})
    cache_dir = os.path.join(BUILD, 'cov2', 'survey_cache')
    os.makedirs(cache_dir, exist_ok=True)

    def run(pk):
        p, _ = pk
        key = hashlib.sha1(('%s:%d:%d' % (p, os.path.getmtime(p), budget)).encode()).hexdigest()
        cf = os.path.join(cache_dir, key + '.tsv')
        if os.path.exists(cf):
            return pk, open(cf).read()
        out = subprocess.run([survey, p, addrs, str(budget)], capture_output=True, text=True).stdout
        open(cf, 'w').write(out)
        return pk, out
    reach = {}
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        for (p, kind), out in ex.map(run, dumps):
            for line in out.splitlines():
                parent, ok, ic, hl = (line.split('\t') + [''] * 4)[:4]
                if not hl:
                    continue
                for e in hl.split(','):
                    a, n = e.split(':')
                    t = by_addr.get(int(a, 16))
                    if t in targets:
                        reach.setdefault(t, []).append((p, kind, by_addr[int(parent, 16)], int(parent, 16),
                                                        int(n), int(ic), ok == '1'))
    argmaps = {}
    for line in open(os.path.join(ROOT, 'tools/port/data/argmaps.txt')):
        if line.strip() and not line.startswith('#'):
            argmaps[line.split()[0]] = line.split()[1]
    for line in open(os.path.join(COV, 'argmaps2.txt')):
        if line.strip() and not line.startswith('#'):
            argmaps[line.split()[0]] = line.split()[1]
    lines = ['# GENERATED by game/tests/oracle/coverage/2/tools/discover2.py — capture cases (coverage group 2).',
             '# capture NAME DUMP PARENTHEX MAXHITS [args=MAP]  # parent, dump kind, parent-ok']
    ctx = {}
    for n in sorted(targets, key=lambda x: table[x]['addr']):
        # prefer clean parents with small icount, round-robin over dumps so the
        # contexts span as many distinct states as possible
        cands = sorted(reach.get(n, []), key=lambda x: (not x[6], x[5]))
        by_dump = {}
        for c in cands:
            if c[2] == n:
                continue
            by_dump.setdefault(c[0], []).append(c)
        chosen, rnd = [], 0
        while len(chosen) < max_cases and rnd < per_dump:
            for p in sorted(by_dump, key=lambda q: (by_dump[q][0][1] not in ('cov2', 'variant'), q)):
                lst = by_dump[p]
                used = {c[2] for c in chosen if c[0] == p}
                pick = next((c for c in lst if c[2] not in used), None)
                if pick and len(chosen) < max_cases:
                    chosen.append(pick)
            rnd += 1
        am = argmaps.get(n, '')
        for p, kind, pname, paddr, nh, ic, ok in chosen:
            lines.append('capture %s %s %08X %d %s # parent %s, %s%s' % (
                n, placeholder(p), paddr, hits, am, pname, kind, '' if ok else ', parent faults later'))
        ctx[n] = len(chosen)
    out = os.path.join(COV, 'cases_capture.txt')
    open(out, 'w').write('\n'.join(lines) + '\n')
    none = sorted(n for n in targets if not ctx.get(n))
    print('targets %d: %d with a capture context, %d with none; %d case lines -> %s' % (
        len(targets), len(targets) - len(none), len(none), sum(ctx.values()), out))
    json.dump({'dumps': [[placeholder(p), k] for p, k in dumps], 'contexts': ctx, 'no_context': none},
              open(os.path.join(COV, 'reports', 'contexts.json'), 'w'), indent=1)


if __name__ == '__main__':
    main()
