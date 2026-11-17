#!/usr/bin/env python3
"""gen.py — wave-2 `world` batch: candidate C -> host C (tools/port/port.py as a
library, unmodified) -> ROM-vs-C oracle tournament -> chosen port.

Bar (docs/040 A.2/B.4, docs/041 sec 4): behavioural identity with the ROM on
real states — 8 MB RDRAM + return identical in the mipsi differential oracle
(game/runtime/oracle.c, linked read-only into our own binary).

  gen.py index            every C definition of every batch function in the decomp
                          (all attempt files, not only triage's best 3) -> data/sources.json
  gen.py cands [NAME..]   transform every candidate (staged with tools/port2/triage.py's
                          stage(); always the *slice* pre-pass so stand-in same-file
                          callees are never emitted as static copies) -> $BUILD/cands/NAME/K.c
  gen.py tourney [NAME..] for each round K, build an oracle whose registry holds the K-th
                          candidate of every function, run the batch cases; record verdicts
                          -> data/tourney.json
  gen.py pick             first candidate that PASSes every differential (>=1) ->
                          game/tests/oracle_world/gen/NAME.c (unless overrides/NAME.c exists)

Writes only tools/port2/world/ and game/tests/oracle_world/ (+ build dir).
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import concurrent.futures, json, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port2'))
sys.dont_write_bytecode = True
import port as P          # noqa: E402  (read-only library use)
import triage as T        # noqa: E402  (read-only library use: stage/slice/index)

DECOMP = P.DECOMP
OUT = os.path.join(ROOT, 'game/tests/oracle_world')
RT = os.path.join(ROOT, 'game/runtime')
CORE = os.path.join(ROOT, 'game/core')
BUILD = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build')).rstrip('/'), 'wave2-world')
DATA = os.path.join(HERE, 'data')
MAXC = 14


def batch():
    out = []
    for l in open(os.path.join(ROOT, 'tools/port2/batches/world.txt')):
        if l.startswith('#') or not l.strip():
            continue
        t = l.split()
        out.append((t[1], int(t[0], 16), int(t[2])))
    return out


def inv_rows():
    import csv
    return {r['name']: r for r in csv.DictReader(open(os.path.join(ROOT, 'tools/plan/inventory/functions.csv')))}


def cmd_index():
    rows = inv_rows()
    tri = {f['name']: f for f in json.load(open(os.path.join(ROOT, 'tools/port2/triage.json')))['functions']}
    want = {}
    for n, a, s in batch():
        for nm in T.names_of(rows[n]):
            want[nm] = n
    idx = T.index_sources(set(want))
    out = {}
    for n, a, s in batch():
        names = T.names_of(rows[n])
        lst, seen = [], set()
        for c in tri[n]['candidates']:                       # triage order first
            if (c['path'], c['sym']) not in seen:
                seen.add((c['path'], c['sym'])); lst.append({'kind': c['kind'], 'path': c['path'], 'sym': c['sym']})
        extra = []
        for nm in names:
            for k, rel in idx.get(nm, []):
                if (rel, nm) not in seen and k != 'm2c':
                    extra.append((T.attempt_rank(rel, names), k, rel, nm))
        for _, k, rel, nm in sorted(extra):
            if (rel, nm) in seen:
                continue
            seen.add((rel, nm)); lst.append({'kind': k, 'path': rel, 'sym': nm})
        out[n] = lst[:MAXC]
    json.dump(out, open(os.path.join(DATA, 'sources.json'), 'w'), indent=1)
    print('indexed %d functions, %d candidates' % (len(out), sum(len(v) for v in out.values())))


def header(name, addr, size, src):
    return ('/* wave-2 port (tools/port2/world/gen.py; transform %s).\n'
            ' *   function : %s   ROM addr : 0x%08X   size: %d bytes\n'
            ' *   source   : %s (NOT byte-matched; accepted on ROM-vs-C oracle identity)\n'
            ' * Hand fixes go in game/tests/oracle_world/overrides/%s.c. */\n'
            % (P.GEN_VERSION, name, addr, size, src, name))


def gen_one(job):
    name, addr, size, k, c = job
    d = os.path.join(BUILD, 'stage', '%s_%d' % (name, k))
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    try:
        text, fn = T.stage(dict(c, key='%s_%d' % (name, k)), d)
        drop, st = set(), None
        inc = ['-I', d, '-I', os.path.join(DECOMP, 'include'),
               '-I', os.path.dirname(os.path.join(DECOMP, c['path'])), '-I', os.path.join(DECOMP, 'src')]
        for _ in range(40):
            st = T.slice_to(text, c['sym'], drop)
            if st is None:
                return job, None, 'slice: target body not found'
            f = os.path.join(d, 'slice_' + fn)
            open(f, 'w').write(st)
            open(os.path.join(d, 'chk_' + fn), 'w').write(P.preprocess(st))
            r = subprocess.run(T.CLANG + inc + [os.path.join(d, 'chk_' + fn)], capture_output=True, text=True)
            if r.returncode == 0:
                break
            err = next((l for l in r.stderr.splitlines() if 'error' in l), r.stderr[:160])
            m = re.search(r"conflicting types for '(\w+)'", err)
            if not m or m.group(1) in drop or m.group(1) == c['sym']:
                return job, None, 'parse: ' + re.sub(r'^.*?error: ', '', err)[:200]
            drop.add(m.group(1))
        out = os.path.join(d, 'out.c')
        P.port(f, out, only=[c['sym']], scratch=d, header=header(name, addr, size, c['path']))
        t = open(out).read()
        if c['sym'] != name:      # alt-name source: rename to the batch name
            t = re.sub(r'\b(pp_(?:info_|thunk_)?)%s\b' % re.escape(c['sym']), r'\g<1>' + name, t)
            t = t.replace('"%s"' % c['sym'], '"%s"' % name)
        dst = os.path.join(BUILD, 'cands', name, '%d.c' % k)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'w').write(t)
        r = subprocess.run(['cc'] + CFLAGS + ['-c', dst, '-o', os.devnull], capture_output=True, text=True)
        if r.returncode:
            return job, None, 'compile: ' + r.stderr[:200]
        return job, dst, ''
    except P.Unsupported as e:
        return job, None, 'port: ' + str(e)[:200]
    except Exception as e:
        return job, None, 'crash %s: %s' % (type(e).__name__, str(e)[:160])


CFLAGS = ['-O2', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w',
          '-I' + RT, '-I' + CORE, '-I' + os.path.join(ROOT, 'game')]


def cmd_cands(only):
    srcs = json.load(open(os.path.join(DATA, 'sources.json')))
    jobs = [(n, a, s, k, c) for n, a, s in batch() if not only or n in only for k, c in enumerate(srcs[n])]
    res = {}
    p = os.path.join(DATA, 'cands.json')
    if os.path.exists(p):
        res = json.load(open(p))
    for n in {j[0] for j in jobs}:
        res[n] = {}
        shutil.rmtree(os.path.join(BUILD, 'cands', n), ignore_errors=True)
    with concurrent.futures.ProcessPoolExecutor(os.cpu_count() or 4) as ex:
        for job, dst, err in ex.map(gen_one, jobs):
            n, a, s, k, c = job
            res[n][str(k)] = {'path': c['path'], 'sym': c['sym'], 'kind': c['kind'], 'ok': bool(dst), 'err': err}
    json.dump(res, open(p, 'w'), indent=1, sort_keys=True)
    for n, a, s in batch():
        if n in res:
            ok = sum(v['ok'] for v in res[n].values())
            print('%-24s %d/%d candidates transform' % (n, ok, len(res[n])))


# ------------------------------------------------------------------ oracle build
def write_registry(path, names):
    ents = sorted(names, key=lambda x: x[1])
    t = ['/* GENERATED by tools/port2/world — wave-2 world registry */', '#include "pp_rt.h"']
    t += ['extern const PPPortInfo pp_info_%s;' % n for n, a in ents]
    t += ['const PPPortInfo *const pp_registry[] = {'] + ['    &pp_info_%s,' % n for n, a in ents] + ['};']
    t += ['const int pp_registry_count = %d;' % len(ents), '']
    open(path, 'w').write('\n'.join(t))


RT_SRCS = [os.path.join(RT, f) for f in ('pp_registry.c', 'pp_fallback_rom.c', 'mipsi.c')] + \
          [os.path.join(CORE, 'core.c'), os.path.join(CORE, 'os_shim.c'),
           os.path.join(OUT, 'rt', 'hand_stub.c'), os.path.join(OUT, 'rt', 'oracle_w2.c')]


def cc(src, obj):
    if os.path.exists(obj) and os.path.getmtime(obj) >= os.path.getmtime(src):
        return None
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    r = subprocess.run(['cc'] + CFLAGS + ['-c', src, '-o', obj], capture_output=True, text=True)
    return r.stderr if r.returncode else None


def build_oracle(tag, files):
    """files: [(name, addr, cpath)] -> linked oracle path"""
    bd = os.path.join(BUILD, 'o_' + tag)
    os.makedirs(bd, exist_ok=True)
    reg = os.path.join(bd, 'registry.c')
    write_registry(reg, [(n, a) for n, a, _ in files])
    rtobj = [os.path.join(BUILD, 'rt', os.path.basename(s)[:-2] + '.o') for s in RT_SRCS]
    objs = [os.path.join(bd, n + '.o') for n, a, _ in files] + [os.path.join(bd, 'registry.o')]
    pairs = list(zip(RT_SRCS, rtobj)) + list(zip([c for _, _, c in files] + [reg], objs))
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        errs = [e for e in ex.map(lambda p: cc(*p), pairs) if e]
    if errs:
        raise SystemExit('build failed:\n' + errs[0][:2000])
    keep = []
    for (n, a, c), o in zip(files, objs):
        if ('_pp_info_' + n) in subprocess.run(['nm', o], capture_output=True, text=True).stdout.split():
            keep.append((n, a, c))
        else:
            print('  %s: %s defines no pp_info_%s (skipped)' % (tag, c, n))
    if len(keep) != len(files):
        return build_oracle(tag, keep)
    exe = os.path.join(bd, 'oracle')
    subprocess.run(['cc', '-o', exe] + objs + rtobj + ['-lz', '-lm'], check=True)
    return exe


def run_oracle(exe, names, extra=(), timeout=None):
    """run the oracle on NAMES' cases; a hung C candidate (infinite loop: the
    oracle has no CAND watchdog) is caught by `timeout` and, for a multi-function
    run, isolated by re-running each function alone."""
    env = dict(os.environ, ROOT=ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'))
    rep = exe + '.tsv'
    if os.path.exists(rep):
        os.remove(rep)
    timeout = timeout or int(os.environ.get('W2_ORACLE_TIMEOUT', '900'))
    try:
        r = subprocess.run([exe, os.path.join(OUT, 'test', 'cases.txt'), '-f', ','.join(names), '-r', rep, '-q',
                            '-a', os.path.join(OUT, 'test', 'ipa_maps.txt')] + list(extra),
                           capture_output=True, text=True, env=env, timeout=timeout * (1 if len(names) == 1 else 3))
    except subprocess.TimeoutExpired:
        if len(names) == 1:
            return {names[0]: {'verdict': 'TIMEOUT', 'pass': 0, 'total': 0, 'invalid': 0,
                               'note': 'C candidate did not return within %ds (hang)' % timeout}}, ''
        out = {}
        for n in names:
            out.update(run_oracle(exe, [n], extra, timeout)[0])
        return out, ''
    out = {}
    for line in open(rep).read().splitlines()[1:]:
        f = line.split('\t')
        out[f[0]] = {'verdict': f[3], 'pass': int(f[4]), 'total': int(f[5]), 'invalid': int(f[11]), 'note': f[12]}
    return out, r.stdout


def cmd_tourney(only):
    cands = json.load(open(os.path.join(DATA, 'cands.json')))
    p = os.path.join(DATA, 'tourney.json')
    res = json.load(open(p)) if os.path.exists(p) else {}
    addr = {n: a for n, a, s in batch()}
    # functions with a hand override are not re-tournamented (their candidates are
    # known-bad; some hang) unless named explicitly
    names = [n for n, a, s in batch() if n in cands and (n in only if only else
             not os.path.exists(os.path.join(OUT, 'overrides', n + '.c')))]
    for n in names:
        res[n] = {}
    for k in range(MAXC):
        files = [(n, addr[n], os.path.join(BUILD, 'cands', n, '%d.c' % k)) for n in names
                 if cands[n].get(str(k), {}).get('ok')]
        if not files:
            continue
        exe = build_oracle('round%d' % k, files)
        out, _ = run_oracle(exe, [f[0] for f in files])
        for n, _, _ in files:
            res[n][str(k)] = out.get(n, {'verdict': 'UNTESTED'})
        print('round %d: %d candidates, %d PASS' % (k, len(files), sum(1 for n, _, _ in files
                                                                        if out.get(n, {}).get('verdict') == 'PASS')))
    json.dump(res, open(p, 'w'), indent=1, sort_keys=True)
    for n in names:
        v = res[n]
        print('%-24s %s' % (n, ' '.join('%s:%s(%d/%d)' % (k, x['verdict'][:4], x.get('pass', 0), x.get('total', 0))
                                         for k, x in sorted(v.items(), key=lambda kv: int(kv[0])))))


def cmd_pick():
    cands = json.load(open(os.path.join(DATA, 'cands.json')))
    tour = json.load(open(os.path.join(DATA, 'tourney.json')))
    os.makedirs(os.path.join(OUT, 'gen'), exist_ok=True)
    picked = {}
    rej = json.load(open(os.path.join(DATA, 'rejected.json'))) if os.path.exists(os.path.join(DATA, 'rejected.json')) else {}
    for n, a, s in batch():
        if n in rej:                 # vacuous PASS (audit.py): never accepted
            if os.path.exists(os.path.join(OUT, 'gen', n + '.c')):
                os.remove(os.path.join(OUT, 'gen', n + '.c'))
            continue
        best = None
        for k, v in sorted(tour.get(n, {}).items(), key=lambda kv: int(kv[0])):
            if v['verdict'] == 'PASS':
                best = k
                break
        if best is None or os.path.exists(os.path.join(OUT, 'overrides', n + '.c')):
            if os.path.exists(os.path.join(OUT, 'gen', n + '.c')) and best is None:
                os.remove(os.path.join(OUT, 'gen', n + '.c'))
            continue
        src = os.path.join(BUILD, 'cands', n, '%s.c' % best)
        shutil.copy(src, os.path.join(OUT, 'gen', n + '.c'))
        picked[n] = dict(cands[n][best], cand=int(best), **tour[n][best])
    json.dump(picked, open(os.path.join(DATA, 'picked.json'), 'w'), indent=1, sort_keys=True)
    print('picked %d' % len(picked))


def batch_addr(n):
    return {x: a for x, a, _ in batch()}[n]


if __name__ == '__main__':
    a = sys.argv[1:]
    {'index': lambda: cmd_index(), 'cands': lambda: cmd_cands(a[1:]), 'tourney': lambda: cmd_tourney(a[1:]),
     'pick': lambda: cmd_pick()}[a[0]]()

