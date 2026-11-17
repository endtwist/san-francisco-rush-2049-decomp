#!/usr/bin/env python3
"""tools/port2/vehicle/entries.py — append emulator ENTRY captures to
game/tests/oracle_vehicle/test/cases.txt (replaces the previous entry block).

Captures come from tools/port2/vehicle/emu (w2cap: 8 MB RDRAM + full register
file at a REAL function entry, one instance at a time, everything under
/tmp/m64-w2-vehicle). Layout: /tmp/m64-w2-vehicle/cap/<session>/<NAME>_<k>.bin.gz
+ .regs. Case line: `entry NAME ${W2CAP}/<session>/<NAME>_<k>.bin.gz ...regs [args=MAP]`
(rt/w2_oracle.c; ${W2CAP} defaults to /tmp/m64-w2-vehicle/cap). Mode `entryos`
(libultra stub set of test/os_stubs.txt active for REF and every ROM callee of
CAND, as capos): a mid-frame entry state soon reaches osRecvMesg & co, which
mipsi cannot run (eret). Functions listed in test/entry_plain.txt get plain `entry`.
Also called at the end of discover.py.   entries.py [--max N per function per session]
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
W2 = os.path.join(ROOT, 'game/tests/oracle_vehicle')
CAP = os.environ.get('W2CAP', '/tmp/m64-w2-vehicle/cap')
MARK = '# --- emulator entry captures (tools/port2/vehicle/entries.py) ---'


def argmaps():
    m = {}
    for f in (os.path.join(ROOT, 'tools/port/data/argmaps.txt'), os.path.join(W2, 'argmaps.txt')):
        if os.path.exists(f):
            for l in open(f):
                if l.strip() and not l.startswith('#') and '@' not in l.split()[0]:
                    m[l.split()[0]] = l.split()[1]
    return m


def main():
    mx = int(sys.argv[sys.argv.index('--max') + 1]) if '--max' in sys.argv else 99
    names = [l.split()[1] for l in open(os.path.join(ROOT, 'tools/port2/batches/vehicle.txt'))
             if l.strip() and not l.startswith('#')]
    eos = set()
    p = os.path.join(W2, 'test', 'entry_plain.txt')
    if os.path.exists(p):
        eos = {l.split()[0] for l in open(p) if l.strip() and not l.startswith('#')}
    am = argmaps()
    cf = os.path.join(W2, 'test', 'cases.txt')
    old = open(cf).read().split('\n' + MARK)[0].rstrip('\n')
    out = [old, MARK]
    n = 0
    for name in names:
        for sess in sorted(os.listdir(CAP)) if os.path.isdir(CAP) else []:
            ks = []
            for g in glob.glob(os.path.join(CAP, sess, name + '_*.bin.gz')):
                m = re.match(re.escape(name) + r'_(\d+)\.bin\.gz$', os.path.basename(g))
                if m and os.path.exists(g[:-7] + '.regs'):
                    ks.append(int(m.group(1)))
            for k in sorted(ks)[:mx]:
                b = '${W2CAP}/%s/%s_%d' % (sess, name, k)
                out.append('%s %s %s.bin.gz %s.regs %s # emulator entry capture, session %s' % (
                    'entry' if name in eos else 'entryos', name, b, b, am.get(name, ''), sess))
                n += 1
    open(cf, 'w').write('\n'.join(out) + '\n')
    print('entries.py: %d entry cases' % n)


if __name__ == '__main__':
    main()
