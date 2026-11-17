#!/usr/bin/env python3
"""tools/port/mut_hand_x.py — mutation of a HAND port through the wave-1 oracle's -x cross-check
(core lane, batch 12, docs/088 sec. 4; moved from dumps/core12/ by the batch 12 audit). tools/port/mutgate.py
only mutates generated / override ports; the 10 race.c hand ports that run in production at the addresses of
attribution.tsv had agreement (-x) but no mutation of the hand code.

  mut_hand_x.py NAME SRC CFUNC [--max N] [--extra CASEFILE]   (--extra: gating lines not yet in cases_all.txt)
     NAME   the shadowed registry port (its gating cases in $GCB/ported/cases_all.txt are the inputs)
     SRC    the hand-port source compiled into the oracle as a HOST object (e.g. game/race/race.c)
     CFUNC  the C function whose body is mutated (e.g. race_road_next)
  mut_hand_x.py --all                the 10 race.c hand ports of docs/088 sec. 4 (SPECS below; race_road_length
                                     once on the real cases and once with the designed wrap-around lines)
  mut_hand_x.py --import DIR         (re)write the summary rows from result JSONs in DIR (batch 12: the lane's
                                     dumps/core12/mut_hand/*.json)

Every site of tools/port/mutate.py's operators inside CFUNC's body (ALL sites, not only executed ones: a site
the cases never execute counts as a survivor, so the rate is a lower bound) is mutated one at a time; the
mutant source is compiled with the Makefile's HOST_CFLAGS in place of $GCB/ported/host/<SRC>.o, the oracle
is relinked from `make list-oracle-link`, and run on NAME's cases with -x. Killed = the oracle's
"hand-port cross-check" line reports 0 agreeing functions (the hand port differs from the ROM on some
input), or the run crashes / times out. Identical object code = EQUIVALENT (not counted).
Output: JSON on stdout + $GCB/mut_hand/<NAME>[.<variant>].json (full log, local), and one row per (NAME,
variant) in the tracked summary tools/port/data/mutation/hand_x.tsv (variant = real | extra:<case file>;
body_sha256 = sha256 of CFUNC's body as measured: a row whose body changed since is stale)."""
import glob, hashlib, json, os, re, subprocess, sys, time

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..'))
TSV = os.path.join(ROOT, 'tools/port/data/mutation/hand_x.tsv')
COLS = ['name', 'variant', 'src', 'cfunc', 'body_sha256', 'cases', 'sites', 'mutants', 'killed', 'equivalent', 'rate', 'survivors', 'measured']
# docs/088 sec. 4: shadowed registry port -> running race.c hand port
SPECS = [('vec3_length', 'race_vec_mag'), ('vec3_normalize_safe', 'race_vec_normalize'), ('race_split_time', 'race_split_time'),
         ('race_road_length', 'race_road_length'), ('race_car_tracked', 'race_car_tracked'), ('race_road_next', 'race_road_next'),
         ('race_record_init', 'race_record_init'), ('race_lap_time_record', 'race_lap_time_record'), ('race_car_snapshot', 'race_car_snapshot'),
         ('race_check_checkpoints', 'race_check_checkpoints')]
DESIGNED = {'race_road_length': 'game/tests/oracle/test/cases_gate_core12.txt'}   # race_road_length wrap-around lines
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  (docs/133: where a porting-era path of ported/ lives in game/)
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')


def PP(rel):
    """game/ path of a porting-era path relative to ported/ (tools/refactor/layout_map.tsv)"""
    return layout.path(GCT, 'ported/' + rel)


P = os.path.join(GCT, 'tests/oracle')      # the wave-1 oracle suite (ported/ before docs/133)
RT = os.path.join(GCT, 'runtime')
GCB = os.environ.get('GC_BUILD_DIR', '/tmp/game-build').rstrip('/')
B = os.path.join(GCB, 'ported')
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
from mutate import OPS  # noqa: E402  (read-only reuse of the shared operator list)

HOST_CFLAGS = ['-O2', '-std=c11', '-ffp-contract=off', '-w', '-I', RT,
               '-I', os.path.join(GCT, 'core'), '-I', GCT]
OPTS = ['-k', os.path.join(P, 'known_failures.txt'), '-a', os.path.join(P, 'test/ipa_maps.txt'),
        '-A', os.path.join(P, 'test/capture_maps.txt'), '-z', os.path.join(ROOT, 'tools/port/data/fninfo.tsv'), '-q', '-x']


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def body(src, cfunc):
    m = re.search(r'^[A-Za-z_][\w \*]*\b%s\s*\([^;{]*\)\s*\{' % re.escape(cfunc), src, re.M)
    if not m:
        sys.exit('no definition of %s' % cfunc)
    i = m.end()
    depth, j = 1, i
    while depth:
        c = src[j]
        depth += (c == '{') - (c == '}')
        j += 1
    return i, j - 1


def agree(out):
    m = re.search(r'hand-port cross-check: (\d+) functions compared, (\d+) agree', out)
    return m and m.group(1) == m.group(2) and m.group(1) != '0'


def body_sha(srcrel, cfunc):
    src = open(os.path.join(ROOT, srcrel)).read()
    i, j = body(src, cfunc)
    return hashlib.sha256(src[i:j].encode()).hexdigest()[:16]


def read_rows():
    rows = {}
    if os.path.exists(TSV):
        for l in open(TSV):
            if l.startswith('#') or l.startswith('name\t') or not l.strip():
                continue
            r = dict(zip(COLS, l.rstrip('\n').split('\t')))
            rows[(r['name'], r['variant'])] = r
    return rows


def write_row(res, variant, sha, when):
    rows = read_rows()
    surv = [x.split(': SURVIVED')[0] for x in res.get('log', []) if 'SURVIVED' in x]
    rows[(res['name'], variant)] = dict(
        name=res['name'], variant=variant, src=res['src'], cfunc=res['cfunc'], body_sha256=sha, cases=str(res['cases']),
        sites=str(res['sites']), mutants=str(res['mutants']), killed=str(res['killed']), equivalent=str(res['equivalent']),
        rate='%.0f%%' % (100.0 * res['killed'] / res['mutants']) if res['mutants'] else '-',
        survivors='; '.join(surv).replace('\t', ' ') or '-', measured=when)
    os.makedirs(os.path.dirname(TSV), exist_ok=True)
    with open(TSV + '.tmp', 'w') as f:
        f.write('# tools/port/mut_hand_x.py: mutation of the hand ports that run in production, through the wave-1 oracle -x\n'
                '# (docs/088 sec. 4). ALL sites of CFUNC (not only executed lines): the rate is a lower bound. One row per\n'
                '# (name, variant); variant real = the gating cases of cases_all.txt, extra:<file> = plus that case file.\n')
        f.write('\t'.join(COLS) + '\n')
        for k in sorted(rows):
            f.write('\t'.join(rows[k].get(c, '') for c in COLS) + '\n')
    os.replace(TSV + '.tmp', TSV)


def import_dir(d):
    for p in sorted(glob.glob(os.path.join(d, '*.json'))):
        res = json.load(open(p))
        base = os.path.basename(p)[:-5]
        # the lane's files: <NAME>.json (with the designed lines where DESIGNED has NAME), <NAME>.real_only.json
        if base.endswith('.real_only'):
            variant = 'real'
        elif res['name'] in DESIGNED:
            variant = 'extra:' + os.path.basename(DESIGNED[res['name']])
        else:
            variant = 'real'
        when = time.strftime('%Y-%m-%d', time.localtime(os.path.getmtime(p)))
        write_row(res, variant, body_sha(res['src'], res['cfunc']), when)
        print('%s %s: %d/%d' % (res['name'], variant, res['killed'], res['mutants']))
    print('-> %s' % os.path.relpath(TSV, ROOT))


def main():
    a = sys.argv[1:]
    if a[:1] == ['--import']:
        return import_dir(a[1])
    if a[:1] == ['--all']:
        rc = 0
        for n, cf in SPECS:
            rc |= subprocess.run([sys.executable, os.path.abspath(__file__), n, 'game/race/race.c', cf]).returncode
            if n in DESIGNED:
                rc |= subprocess.run([sys.executable, os.path.abspath(__file__), n, 'game/race/race.c', cf,
                                      '--extra', os.path.join(ROOT, DESIGNED[n])]).returncode
        sys.exit(rc)
    mx = int(a[a.index('--max') + 1]) if '--max' in a else 100000
    name, srcrel, cfunc = a[0], a[1], a[2]
    srcp = os.path.join(ROOT, srcrel)
    src = open(srcp).read()
    i, j = body(src, cfunc)
    wd = os.path.join(GCB, 'mut_hand', name)
    os.makedirs(wd, exist_ok=True)
    cases = os.path.join(wd, 'cases.txt')
    extra = [a[a.index('--extra') + 1]] if '--extra' in a else []
    lines = []
    for f in [os.path.join(B, 'cases_all.txt')] + extra:
        lines += [l.replace('${ROOT}', ROOT) for l in open(f) if not l.startswith('#') and len(l.split()) > 2 and l.split()[1] == name]
    open(cases, 'w').writelines(lines)
    hosto = os.path.join(B, 'host', os.path.relpath(srcp, GCT)[:-2] + '.o')
    link = sh(['make', '-s', '-C', RT, 'BUILD=' + B, 'list-oracle-link']).stdout.split()
    if hosto not in link:
        sys.exit('%s not an oracle link input' % hosto)
    env = dict(os.environ, ROOT=ROOT)
    inc = ['-I', os.path.dirname(srcp)]
    # same file name for the original and every mutant: byte-identical objects = equivalent
    cdir = os.path.join(wd, 'c')
    os.makedirs(cdir, exist_ok=True)
    cf = os.path.join(cdir, os.path.basename(srcp))
    open(cf, 'w').write(src)
    oo = os.path.join(wd, 'orig.o')
    r = sh(['cc'] + HOST_CFLAGS + inc + ['-c', cf, '-o', oo])
    if r.returncode:
        sys.exit('compile failed: ' + r.stderr[-800:])
    orig = open(oo, 'rb').read()
    exe = os.path.join(wd, 'oracle')
    # baseline: the unmutated hand port must agree on every case
    sh(['cc', '-o', exe] + [o if o != hosto else oo for o in link] + ['-lz', '-lm'])
    base = sh([exe, cases, '-f', name] + OPTS, env=env, timeout=1800)
    if not agree(base.stdout):
        sys.exit('baseline: hand port does not agree on every case:\n' + base.stdout[-1500:])
    sites = []
    for k, (pat, _) in enumerate(OPS):
        for m in re.finditer(pat, src[i:j]):
            s = i + m.start()
            # skip sites inside comments
            line0 = src.rfind('\n', 0, s) + 1
            if '//' in src[line0:s] or src.rfind('/*', 0, s) > src.rfind('*/', 0, s):
                continue
            sites.append((src[:s].count('\n') + 1, k, s, i + m.end()))
    sites.sort()
    res = {'name': name, 'src': srcrel, 'cfunc': cfunc, 'cases': sum(1 for _ in open(cases)),
           'sites': len(sites), 'mutants': 0, 'killed': 0, 'equivalent': 0, 'log': []}
    for ln, k, s, e in sites[:mx]:
        pat, rep = OPS[k]
        new = re.sub(pat, rep, src[s:e], count=1)
        open(cf, 'w').write(src[:s] + new + src[e:])
        mo = os.path.join(wd, 'm.o')
        what = '%r -> %r line %d' % (src[s:e], new, ln)
        if sh(['cc'] + HOST_CFLAGS + inc + ['-c', cf, '-o', mo]).returncode:
            res['log'].append(what + ': COMPILE ERROR (not counted)')
            continue
        if open(mo, 'rb').read() == orig:
            res['equivalent'] += 1
            res['log'].append(what + ': EQUIVALENT (identical object)')
            continue
        lk = sh(['cc', '-o', exe] + [o if o != hosto else mo for o in link] + ['-lz', '-lm'])
        if lk.returncode:
            res['log'].append(what + ': LINK ERROR (not counted) ' + lk.stderr[:200])
            continue
        try:
            rr = sh([exe, cases, '-f', name] + OPTS, env=env, timeout=600)
            killed = not agree(rr.stdout)
            why = 'killed' if killed else 'SURVIVED'
            if rr.returncode not in (0, 1) and killed:
                why = 'killed (crash rc=%d)' % rr.returncode
        except subprocess.TimeoutExpired:
            killed, why = True, 'killed (timeout)'
        res['mutants'] += 1
        res['killed'] += killed
        res['log'].append('%s: %s' % (what, why))
    open(cf, 'w').write(src)
    variant = ('extra:' + os.path.basename(extra[0])) if extra else 'real'
    out = os.path.join(GCB, 'mut_hand')
    os.makedirs(out, exist_ok=True)
    json.dump(res, open(os.path.join(out, name + ('' if variant == 'real' else '.' + variant.replace(':', '_')) + '.json'), 'w'), indent=1)
    write_row(res, variant, hashlib.sha256(src[i:j].encode()).hexdigest()[:16], time.strftime('%Y-%m-%d'))
    print(json.dumps({k: v for k, v in res.items() if k != 'log'}))
    for l in res['log']:
        if 'SURVIVED' in l:
            print('  ' + l)


if __name__ == '__main__':
    main()
