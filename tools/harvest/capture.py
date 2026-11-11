#!/usr/bin/env python3
"""capture.py — harvest10 entry captures for one shard (docs/080).

  capture.py --shard NAME [--names a,b] [--sessions s1,s2] [--per-session K] [--sessions-per-fn S]
             [--rom PATH] [--jobs J]

For every function of tools/harvest/shards/NAME.tsv (or --names), pick the S sessions
(default 3) where the real game enters it most (tools/coverage/data/reach), favouring
different sessions over the hottest one, and arm an entry capture of at most K (default 4)
entries per session (caphook.c: new call sites, new script phases, then every HARVEST_CAP_GAP frames).
Sessions are the cov10 scripts (tools/coverage/sessions) plus the harvest-only scripts in
tools/harvest/sessions (searched first; @include finds .inc files in both).
Every session runs from power-on in the shard's own emulator /tmp/m64-harvest-NAME
(tools/harvest/emu/build.sh NAME), each inside one tools/harvest/slot.sh slot.
Output: dumps/harvest10/NAME/<session>/  cap/<fn>_<k>.bin.gz + .regs + cap/manifest.tsv,
trace.log, *.cov, emu.log. A re-run of a session never wipes the earlier run (kept case lines
point into it): it goes to <session>/run-YYYYmmdd-HHMMSS/ (run_dir()). Poke steps in a script are preconditions: the manifest lists
them per capture and feed.py excludes them from comparison (ignore=)."""
import argparse, glob, os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
SESS_DIRS = [os.path.join(HERE, 'sessions'), os.path.join(ROOT, 'tools/coverage/sessions')]
sys.path.insert(0, HERE)
from worklist import read_tsv  # noqa: E402


def find_script(name):
    for d in SESS_DIRS:
        p = os.path.join(d, name)
        if os.path.exists(p):
            return p
    sys.exit('no session script ' + name)


def expand(path, seen=()):
    out = []
    for l in open(path):
        if l.startswith('@include'):
            inc = find_script(l.split()[1])
            if inc in seen:
                sys.exit('include loop ' + inc)
            out += expand(inc, seen + (inc,))
        elif l.startswith('@chord'):
            _, p, h, pr = l.split()[:4]
            h, pr = int(h, 16), int(pr, 16)
            out += ['hold %s %08X\n' % (p, h), 'wait 3\n', 'hold %s %08X\n' % (p, h | pr), 'wait 3\n',
                    'hold %s %08X\n' % (p, h), 'wait 2\n', 'release %s\n' % p, 'wait 4\n']
        else:
            out.append(l)
    return out


def fninfo():
    out = {}
    for l in open(os.path.join(ROOT, 'tools/port/data/fninfo.tsv')):
        if l.startswith('#'):
            continue
        t = l.split('\t')
        out.setdefault('0x' + t[0].upper(), int(t[1]))
    return out


def unexecuted(shard):
    """name -> WANT list 'PC:t|f|x,..' (outcomes no gating line took yet): the shard's last eval
    (eval.py -C), else the wave-1 build's branches_unexecuted.txt; absent = '-' (any new outcome)"""
    files = sorted(glob.glob(os.path.join(ROOT, 'dumps/harvest10', shard, 'eval', 'branches_*.txt')))
    gcb = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gamecore-build')).rstrip('/')
    if not files and os.path.exists(os.path.join(gcb, 'ported/branches_unexecuted.txt')):
        files = [os.path.join(gcb, 'ported/branches_unexecuted.txt')]
    out = {}
    K = {'never-taken': 't', 'never-fallthrough': 'f', 'unexec': 'x'}
    for f in files:
        for l in open(f):
            t = l.split()
            if len(t) < 2 or l.startswith('#'):
                continue
            w = []
            for x in t[2:]:
                pc, _, kind = x.partition(':')
                if kind in K:
                    w.append('%s:%s' % (pc, K[kind]))
            out[t[0]] = ','.join(w) if w else 'none'
    return out


def plan(rows, per_session, per_fn, only_sessions, shard):
    """session -> [(addr, name, K, size, want, flags)]"""
    size, unx = fninfo(), unexecuted(shard)
    out = {}
    for r in rows:
        sess = [kv.split(':') for kv in r['sessions'].split(',') if kv]
        sess = [(s, int(n)) for s, n in sess if not only_sessions or s in only_sessions]
        if only_sessions:
            # harvest-only sessions are not in the reach tables: arm every function there
            sess += [(s, 0) for s in only_sessions if s not in dict(sess)]
        want = unx.get(r['name'], '-')
        flags = ('e' if r['cls'] == 'VACUOUS' else '') + ('r' if 'return' in r['note'] else '')
        for s, _n in sess[:per_fn]:
            sz = size.get(r['addr'].upper().replace('0X', '0x'), 0)
            if want == 'none' and not flags:
                sz = 0          # every ROM branch outcome covered and not VACUOUS: no guided run
            out.setdefault(s, []).append((r['addr'], r['name'], per_session, sz,
                                          want if want != 'none' else '-', flags or '-'))
    return out


def run_dir(shard, sess):
    """Output dir of a new run of SESS. Never deletes or reuses an earlier run: kept case lines
    reference ${ROOT}/dumps/harvest10/SHARD/<run>/cap/FN_k.* and must keep resolving. The first
    run of a session is dumps/harvest10/SHARD/SESS/ (the layout of every earlier run); every later
    run of the same session goes to a timestamped subdir SESS/run-YYYYmmdd-HHMMSS[-n]/, which
    feed.py finds like any other run (it globs every */cap/manifest.tsv under the shard)."""
    base = os.path.join(ROOT, 'dumps/harvest10', shard, sess)
    if not os.path.exists(base):
        os.makedirs(os.path.join(base, 'cap'))
        return base
    stamp = time.strftime('run-%Y%m%d-%H%M%S')
    for n in range(1000):
        out = os.path.join(base, stamp + ('-%d' % n if n else ''))
        try:
            os.makedirs(out)          # atomic: two concurrent runs never share a dir
        except FileExistsError:
            continue
        os.makedirs(os.path.join(out, 'cap'))
        return out
    sys.exit('capture.py: no free run dir under ' + base)


def run(shard, sess, targets, rom, gfx):
    emu = '/tmp/m64-harvest-' + shard
    out = run_dir(shard, sess)
    print('%-8s %-10s -> %s' % (shard, sess, os.path.relpath(out, ROOT)), flush=True)
    lines = expand(find_script(sess + '.txt'))
    env = dict(os.environ, M64COV_DIR=emu, M64COV_GFX=gfx)
    for l in lines:
        m = re.match(r'#env\s+(\w+)=(\S+)', l)
        if m:
            env[m.group(1)] = m.group(2)
    # emulator-side scratch (cfg + save) is per run, so concurrent runs of one session never collide
    sd = os.path.join(emu, 'sess', sess + '.' + os.path.basename(out) if out != os.path.join(ROOT, 'dumps/harvest10', shard, sess) else sess)
    shutil.rmtree(sd, ignore_errors=True)
    os.makedirs(os.path.join(sd, 'cfg'))
    os.makedirs(os.path.join(sd, 'save'))
    cfg = open(os.path.join(emu, 'cfg/mupen64plus.cfg')).read().replace(os.path.join(emu, 'save'), os.path.join(sd, 'save'))
    open(os.path.join(sd, 'cfg/mupen64plus.cfg'), 'w').write(cfg)
    env['M64COV_CFG'] = os.path.join(sd, 'cfg')
    tf = os.path.join(out, 'targets.txt')
    with open(tf, 'w') as f:
        f.write('# ADDR NAME MAX SIZE WANT FLAGS (tools/harvest/capture.py, caphook.c)\n')
        for a, n, k, sz, want, flags in targets:
            f.write('%s %s %d %d %s %s\n' % (a[2:], n, k, sz, want, flags))
    env['M64COV_CAPTARGETS'] = tf
    env['M64COV_CAPDIR'] = os.path.join(out, 'cap')
    script = os.path.join(out, 'script.expanded.txt')
    open(script, 'w').writelines(lines)
    t0 = time.time()
    with open(os.path.join(out, 'emu.log'), 'w') as log:
        # the time limit covers the session only, not the wait for a slot (slot.sh timeout ...)
        rc = subprocess.call(['sh', os.path.join(HERE, 'slot.sh'), 'timeout', '7200', os.path.join(emu, 'm64cov'), rom, script, out],
                             env=env, stdout=log, stderr=log)
    man = os.path.join(out, 'cap/manifest.tsv')
    caps = sum(1 for l in open(man) if l.strip() and not l.startswith(('#', 'name'))) if os.path.exists(man) else 0
    tr = open(os.path.join(out, 'trace.log')).read() if os.path.exists(os.path.join(out, 'trace.log')) else ''
    end = re.findall(r'^S (\d+) END', tr, re.M)
    print('%-8s %-10s rc=%d %5.0fs frames=%s timeouts=%d targets=%d captures=%d' % (
        shard, sess, rc, time.time() - t0, end[0] if end else '?', tr.count('TIMEOUT'), len(targets), caps), flush=True)
    return rc


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--shard', required=True)
    ap.add_argument('--names', default='')
    ap.add_argument('--sessions', default='')
    ap.add_argument('--per-session', type=int, default=4)
    ap.add_argument('--sessions-per-fn', type=int, default=3)
    ap.add_argument('--rom', default=os.environ.get('RUSH_ROM', os.path.join(ROOT, 'San Francisco Rush 2049 (USA).z64')))
    ap.add_argument('--jobs', type=int, default=2)
    ap.add_argument('--gfx', default=os.environ.get('HARVEST_GFX', 'null'))
    a = ap.parse_args()
    if not os.path.exists(a.rom):
        print('SKIP: no ROM at %s (set RUSH_ROM)' % a.rom)
        sys.exit(2)
    rc = subprocess.call(['bash', os.path.join(HERE, 'emu/build.sh'), a.shard])
    if rc:
        sys.exit(rc)
    rows = read_tsv(os.path.join(HERE, 'shards', a.shard + '.tsv'))
    if a.names:
        want = set(a.names.split(','))
        rows = [r for r in rows if r['name'] in want or r['addr'] in want]
    only = [s for s in a.sessions.split(',') if s]
    p = plan(rows, a.per_session, a.sessions_per_fn, only, a.shard)
    print('shard %s: %d functions, %d sessions: %s' % (a.shard, len(rows), len(p), ' '.join(sorted(p))), flush=True)
    with ThreadPoolExecutor(a.jobs) as ex:
        res = list(ex.map(lambda s: run(a.shard, s, p[s], a.rom, a.gfx), sorted(p)))
    sys.exit(1 if any(res) else 0)


if __name__ == '__main__':
    main()
