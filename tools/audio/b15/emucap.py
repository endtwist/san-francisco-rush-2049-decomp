#!/usr/bin/env python3
"""emucap.py SESSION [SESSION..] — batch 15 lane A (docs/107): entry captures of the audio boot path for the musyx
oracle. Copy of the lane-b13a capture driver (docs/095): runs a session (tools/audio/b15/NAME.txt, else
tools/coverage/sessions/NAME.txt) from power-on in the cov10 frontend + harvest10 entry-capture core (private copy
/tmp/m64-harvest-b13a, tools/harvest/emu/build.sh), with the functions of V1A_TARGETS (comma list of addresses)
armed. Output dumps/b15a/emu/<NAME>/ (cap/*.bin.gz + .regs + manifest.tsv, trace.log); the case lines of
game/tests/oracle_musyx/test/cases_designed_audio15_v1a.txt name these captures (they SKIP when dumps/ is absent).
  V1A_TARGETS=0x80010C68,0x800143C0,... python3 tools/audio/b15/emucap.py audio15_boot"""
import json, os, re, shutil, subprocess, sys, time
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
EMU = '/tmp/m64-harvest-b13a'
DIRS = [os.path.join(ROOT, 'tools/audio/b15'), os.path.join(ROOT, 'tools/coverage/sessions')]
ROM = os.path.join(ROOT, 'San Francisco Rush 2049 (USA).z64')


def find(n):
    for d in DIRS:
        if os.path.exists(os.path.join(d, n)):
            return os.path.join(d, n)
    sys.exit('no session ' + n)


def expand(p):
    out = []
    for l in open(p):
        if l.startswith('@include'):
            out += expand(find(l.split()[1]))
        elif l.startswith('@chord'):
            _, pp, h, pr = l.split()[:4]
            h, pr = int(h, 16), int(pr, 16)
            out += ['hold %s %08X\n' % (pp, h), 'wait 3\n', 'hold %s %08X\n' % (pp, h | pr), 'wait 3\n',
                    'hold %s %08X\n' % (pp, h), 'wait 2\n', 'release %s\n' % pp, 'wait 4\n']
        else:
            out.append(l)
    return out


def targets():
    sz = {}
    for s in json.load(open(os.path.join(ROOT, 'SFRush2049-decomp/data/rom_symbols.json'))):
        for f in s['functions']:
            sz.setdefault(f['vram'], f['size'])
    sel = os.environ.get('V1A_TARGETS')
    addrs = sel.split(',') if sel else open(os.path.join(ROOT, 'dumps/b15a/emu/v1a_boot/targets.txt')).read().split()
    guided = os.environ.get('B13A_GUIDED', '1') == '1'
    rows = []
    for a in addrs:
        v = int(a, 16)
        s = sz.get(v, 0)
        if v == 0x80104A58:
            s = 0xB8
        rows.append('%08X f%08X %s %d %s %s\n' % (v, v, os.environ.get('B13A_MAX', '6'), s if guided else 0, '-', 'e'))
    return rows


def run(name, tag):
    lines = expand(find(name + '.txt'))
    out = os.path.join(ROOT, 'dumps/b15a/emu', name + (('-' + tag) if tag else ''))
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(os.path.join(out, 'cap'))
    env = dict(os.environ, M64COV_DIR=EMU, M64COV_GFX=os.environ.get('B13A_GFX', 'null'))
    for l in lines:
        m = re.match(r'#env\s+(\w+)=(\S+)', l)
        if m:
            env[m.group(1)] = m.group(2)
    sd = os.path.join(EMU, 'sess', name + (('-' + tag) if tag else ''))
    shutil.rmtree(sd, ignore_errors=True)
    os.makedirs(os.path.join(sd, 'cfg'))
    os.makedirs(os.path.join(sd, 'save'))
    cfg = open(os.path.join(EMU, 'cfg/mupen64plus.cfg')).read().replace(os.path.join(EMU, 'save'), os.path.join(sd, 'save'))
    open(os.path.join(sd, 'cfg/mupen64plus.cfg'), 'w').write(cfg)
    env['M64COV_CFG'] = os.path.join(sd, 'cfg')
    tf = os.path.join(out, 'targets.txt')
    open(tf, 'w').writelines(['# ADDR NAME MAX SIZE WANT FLAGS\n'] + targets())
    env['M64COV_CAPTARGETS'] = tf
    env['M64COV_CAPDIR'] = os.path.join(out, 'cap')
    env.setdefault('HARVEST_SNAP_EVERY', '4')
    script = os.path.join(out, 'script.expanded.txt')
    open(script, 'w').writelines(lines)
    t0 = time.time()
    with open(os.path.join(out, 'emu.log'), 'w') as log:
        rc = subprocess.call(['sh', os.path.join(ROOT, 'tools/harvest/slot.sh'), 'timeout', os.environ.get('B13A_TIMEOUT', '3600'),
                              os.path.join(EMU, 'm64cov'), ROM, script, out], env=env, stdout=log, stderr=log)
    man = os.path.join(out, 'cap/manifest.tsv')
    caps = sum(1 for l in open(man) if l.strip() and not l.startswith(('#', 'name'))) if os.path.exists(man) else 0
    tr = open(os.path.join(out, 'trace.log')).read() if os.path.exists(os.path.join(out, 'trace.log')) else ''
    print('%-12s rc=%d %5.0fs timeouts=%d captures=%d' % (name, rc, time.time() - t0, tr.count('TIMEOUT'), caps), flush=True)


if __name__ == '__main__':
    tag = os.environ.get('B13A_TAG', '')
    for n in sys.argv[1:]:
        run(n, tag)
