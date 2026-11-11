#!/usr/bin/env python3
"""tools/coverage/deadcode/validate.py - spot-validate class-(c) predictions (docs/083 sec. 6).

  validate.py [SESSION ...]     sessions = tools/coverage/deadcode/sessions/<name>.txt

Uses the cov10 emulator (/tmp/m64-cov10/m64cov, docs/079) through tools/harvest/slot.sh with a
timeout. '#cfg Key=Value' lines patch the session's private mupen64plus.cfg (e.g. DisableExtraMem).
Output: dumps/deadcode/runs/<name>/ (*.cov, trace.log, shots); prints each predicted function's
entry count (C + J records over all phases)."""
import glob, os, re, shutil, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/coverage'))
sys.dont_write_bytecode = True
import run_sessions as R  # noqa: E402  (expand(): @include from tools/coverage/sessions)

D = R.D
PRED = {   # session: [(addr, sig-ovl or None, name)]
    'noexp': [(0x800C8918, None, 'func_800C8918 audio shutdown'), (0x80020274, None, 'func_80020274 MusyX quit'),
              (0x800202C4, None, 'func_800202C4 MusyX busy poll')],
    'zrace': [(0x800AD128, None, "steering_sensitivity")],
    'records': [(0x803AD0D4, 'ovl1', 'func_803AD0D4 page 0'), (0x803ACF5C, 'ovl1', 'func_803ACF5C page 1'),
                (0x803ACD5C, 'ovl1', 'func_803ACD5C page 4'), (0x803AC54C, 'ovl1', 'func_803AC54C page 8'),
                (0x803AAF0C, 'ovl1', 'func_803AAF0C page 12')],
    'records2': [(0x803ACF5C, 'ovl1', 'func_803ACF5C page 1'), (0x803AC54C, 'ovl1', 'func_803AC54C page 8'),
                 (0x803AAF0C, 'ovl1', 'func_803AAF0C page 12'), (0x803AB848, 'ovl1', 'func_803AB848 page 10')],
    'bootstart': [(0x803990D0, 'ovl1', 'func_803990D0 state 0x04000000')],
    'carscroll': [(0x80390D2C, 'ovl1', 'func_80390D2C model release')],
}
OVL1_SIG = '3C0E803C'


def run(name, rom):
    lines = R.expand(os.path.join(HERE, 'sessions', name + '.txt'))
    env = dict(os.environ, M64COV_DIR=D, M64COV_GFX='glide')
    cfgpatch = {}
    for l in lines:
        m = re.match(r'#env\s+(\w+)=(\S+)', l)
        if m:
            env[m.group(1)] = m.group(2)
        m = re.match(r'#cfg\s+(\w+)=(\S+)', l)
        if m:
            cfgpatch[m.group(1)] = m.group(2)
    out = os.path.join(ROOT, 'dumps/deadcode/runs', name)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    sd = os.path.join(D, 'sess', 'deadcode_' + name)
    shutil.rmtree(sd, ignore_errors=True)
    os.makedirs(os.path.join(sd, 'cfg'))
    os.makedirs(os.path.join(sd, 'save'))
    cfg = open(os.path.join(D, 'cfg/mupen64plus.cfg')).read().replace(os.path.join(D, 'save'), os.path.join(sd, 'save'))
    for k, v in cfgpatch.items():
        cfg, n = re.subn(r'^%s = .*$' % k, '%s = %s' % (k, v), cfg, flags=re.M)
        assert n, k
    open(os.path.join(sd, 'cfg/mupen64plus.cfg'), 'w').write(cfg)
    env['M64COV_CFG'] = os.path.join(sd, 'cfg')
    script = os.path.join(out, 'script.expanded.txt')
    open(script, 'w').writelines(lines)
    with open(os.path.join(out, 'emu.log'), 'w') as log:
        rc = subprocess.call(['sh', os.path.join(ROOT, 'tools/harvest/slot.sh'), 'timeout', '900',
                              os.path.join(D, 'm64cov'), rom, script, out], env=env, stdout=log, stderr=log)
    sh = os.path.join(out, 'shots')
    os.makedirs(sh, exist_ok=True)
    for raw in glob.glob(os.path.join(out, '*.raw')):
        subprocess.call([sys.executable, os.path.join(ROOT, 'tools/coverage/raw2png.py'), raw,
                         os.path.join(sh, os.path.basename(raw)[:-4] + '.png')])
        os.remove(raw)
    cnt = {}
    for p in glob.glob(os.path.join(out, '*.cov')):
        for l in open(p):
            if l[0] in 'CJ':
                k, a, s, n = l.split()
                key = (int(a, 16), 'ovl1' if s == OVL1_SIG else ('ovl2' if s != '0' else None))
                cnt[key] = cnt.get(key, 0) + int(n)
    print('%s rc=%d' % (name, rc))
    for a, ovl, nm in PRED.get(name, []):
        n = cnt.get((a, ovl), 0)
        print('  %-5s 0x%08X %-32s entries=%d' % ('PASS' if n else 'FAIL', a, nm, n))
    return rc


if __name__ == '__main__':
    rom = os.path.join(ROOT, 'San Francisco Rush 2049 (USA).z64')
    for n in sys.argv[1:] or sorted(PRED):
        run(n, rom)
