#!/usr/bin/env python3
"""run_sessions.py — run the cov10 scripted emulator sessions (docs/079 sec. 3).

  run_sessions.py [SESSION ...] [--rom PATH] [--jobs N] [--gfx glide|null]

Each SESSION is tools/coverage/sessions/<name>.txt (default: every file not starting
with '_'). The script is expanded (@include _x.inc; @chord P HOLD PRESS = one cheat-code
step), its '#env K=V' lines become the
emulator environment (pads, paks), its '#cfg Key=Value' lines patch the session's private
mupen64plus.cfg (e.g. DisableExtraMem = True: no Expansion Pak; batch 12), the controller-pak save dir is wiped (fresh
deterministic start), and the cov10 frontend runs it. Output per session in
dumps/cov10/runs/<name>/: one <phase>.cov per phase (call counts), trace.log (game-state
changes + every script step), shots/*.png. dumps/ is gitignored (local evidence only);
reachmap.py turns the .cov files into the committed tools/coverage/data/reach/*.tsv.

Needs the private emulator: tools/coverage/emu/build.sh (exit 2 = SKIP when the local-only
harness/ tree or the ROM is missing). Every emulator run goes through tools/harvest/slot.sh (machine-wide
heavy-job slots) with its time limit inside the slot (`slot.sh timeout N m64cov ...`, docs/080 sec. 8.4;
COV_TIMEOUT, default 3600 s)."""
import argparse, glob, os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
SESS = os.path.join(HERE, 'sessions')
D = os.environ.get('M64COV_DIR', '/tmp/m64-cov10')


def expand(path, seen=()):
    out = []
    for l in open(path):
        if l.startswith('@include'):
            inc = os.path.join(SESS, l.split()[1])
            if inc in seen:
                sys.exit('include loop ' + inc)
            out += expand(inc, seen + (inc,))
        elif l.startswith('@chord'):
            # @chord P HOLD PRESS: hold HOLD, then press PRESS on top of it (one code step of the
            # docs/054 matcher: held buttons held, pressed buttons newly pressed, nothing else)
            _, p, h, pr = l.split()[:4]
            h, pr = int(h, 16), int(pr, 16)
            out += ['hold %s %08X\n' % (p, h), 'wait 3\n', 'hold %s %08X\n' % (p, h | pr), 'wait 3\n',
                    'hold %s %08X\n' % (p, h), 'wait 2\n', 'release %s\n' % p, 'wait 4\n']
        else:
            out.append(l)
    return out


def run(name, rom, gfx):
    src = os.path.join(SESS, name + '.txt')
    lines = expand(src)
    env = dict(os.environ, M64COV_DIR=D, M64COV_GFX=gfx)
    cfgpatch = {}
    for l in lines:
        m = re.match(r'#env\s+(\w+)=(\S+)', l)
        if m:
            env[m.group(1)] = m.group(2)
        m = re.match(r'#cfg\s+(\w+)=(\S+)', l)
        if m:
            cfgpatch[m.group(1)] = m.group(2)
    out = os.path.join(ROOT, 'dumps/cov10/runs', name)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    # private per-session config + save dir (fresh controller pak each run)
    sd = os.path.join(D, 'sess', name)
    shutil.rmtree(sd, ignore_errors=True)
    os.makedirs(os.path.join(sd, 'cfg'))
    os.makedirs(os.path.join(sd, 'save'))
    cfg = open(os.path.join(D, 'cfg/mupen64plus.cfg')).read().replace(os.path.join(D, 'save'), os.path.join(sd, 'save'))
    for k, v in cfgpatch.items():
        cfg, n = re.subn(r'^%s = .*$' % k, '%s = %s' % (k, v), cfg, flags=re.M)
        if not n:
            sys.exit('%s: #cfg %s: no such key in mupen64plus.cfg' % (name, k))
    open(os.path.join(sd, 'cfg/mupen64plus.cfg'), 'w').write(cfg)
    env['M64COV_CFG'] = os.path.join(sd, 'cfg')
    script = os.path.join(out, 'script.expanded.txt')
    open(script, 'w').writelines(lines)
    t0 = time.time()
    with open(os.path.join(out, 'emu.log'), 'w') as log:
        rc = subprocess.call(['sh', os.path.join(ROOT, 'tools/harvest/slot.sh'), 'timeout', os.environ.get('COV_TIMEOUT', '3600'),
                              os.path.join(D, 'm64cov'), rom, script, out], env=env, stdout=log, stderr=log)
    dt = time.time() - t0
    sh = os.path.join(out, 'shots')
    os.makedirs(sh, exist_ok=True)
    for raw in glob.glob(os.path.join(out, '*.raw')):
        subprocess.call([sys.executable, os.path.join(HERE, 'raw2png.py'), raw,
                         os.path.join(sh, os.path.basename(raw)[:-4] + '.png')])
        os.remove(raw)
    for f in glob.glob(os.path.join(sd, 'save', '*')):
        shutil.copy(f, out)          # the controller-pak image the session left (if any)
    tr = open(os.path.join(out, 'trace.log')).read() if os.path.exists(os.path.join(out, 'trace.log')) else ''
    to = tr.count('TIMEOUT')
    end = re.findall(r'^S (\d+) END', tr, re.M)
    print('%-10s rc=%d %5.0fs frames=%s timeouts=%d phases=%d' % (
        name, rc, dt, end[0] if end else '?', to, len(glob.glob(os.path.join(out, '*.cov')))), flush=True)
    return name, rc, to


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('sessions', nargs='*')
    ap.add_argument('--rom', default=os.environ.get('RUSH_ROM', os.path.join(ROOT, 'San Francisco Rush 2049 (USA).z64')))
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--gfx', default='glide')
    a = ap.parse_args()
    if not os.path.exists(a.rom):
        print('SKIP: no ROM at %s (set RUSH_ROM)' % a.rom)
        sys.exit(2)
    if not os.path.exists(os.path.join(D, 'm64cov')):
        rc = subprocess.call(['bash', os.path.join(HERE, 'emu/build.sh')])
        if rc:
            sys.exit(rc)
    names = a.sessions or sorted(os.path.basename(p)[:-4] for p in glob.glob(os.path.join(SESS, '*.txt'))
                                 if not os.path.basename(p).startswith('_'))
    with ThreadPoolExecutor(a.jobs) as ex:
        res = list(ex.map(lambda n: run(n, a.rom, a.gfx), names))
    bad = [n for n, rc, to in res if rc]
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
