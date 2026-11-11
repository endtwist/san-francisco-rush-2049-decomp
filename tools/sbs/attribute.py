#!/usr/bin/env python3
"""tools/sbs/attribute.py EMU_WATCH RUN_WATCH [RUN_BIN] — name the writers of a watched range (docs/081).

EMU_WATCH: m64sbs SBS_WATCH log (W frame pc ra addr old new mask): each store is mapped to its ROM
function (tools/plan/inventory/functions.csv; the overlay window is reported as ovl:ADDR) and its
caller (from $ra). RUN_WATCH: the runner's --sbs-watch log (W frame field port name pc off addr old,
A addr now): the running ported function and, with RUN_BIN, the C function (atos).
Prints per frame the value-changing stores on each side, side by side."""
import sys, os, bisect, subprocess, collections
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

fn = []
for l in open(os.path.join(ROOT, 'tools/plan/inventory/functions.csv')):
    c = l.split(',')
    if c[0] == 'image' or not c[1].startswith('0x'):
        continue
    try:
        fn.append((int(c[1], 16), int(c[2], 16), c[4], c[0]))
    except ValueError:
        pass
fn.sort()
starts = [f[0] for f in fn]


def rom_fn(a):
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and fn[i][0] <= a < fn[i][1]:
        f = fn[i]
        tag = '' if f[3] == 'static' else f[3] + ':'
        return '%s%s 0x%08X' % (tag, f[2], f[0])
    return '?0x%08X' % a


def kv(parts):
    d = {}
    for p in parts:
        if '=' in p:
            k, v = p.split('=', 1)
            d[k] = v
    return d


emu = collections.defaultdict(list)
for l in open(sys.argv[1]):
    p = l.split()
    if not p or p[0] != 'W':
        continue
    d = kv(p[1:])
    if 'same' in p:
        continue
    pc, ra = int(d['pc'], 16), int(d['ra'], 16)
    emu[int(d['frame'])].append('%s %s->%s  in %s  (ra %s)' % (d['addr'], d['old'], d['new'], rom_fn(pc), rom_fn(ra)))

run = collections.defaultdict(list)
offs = set()
pend = None
for l in open(sys.argv[2]):
    p = l.split()
    if not p:
        continue
    if p[0] == 'W':
        port_addr, port_name = p[3].split('=')[1], p[4]
        d = kv(p[1:])
        pend = [int(d['frame']), d['addr'], d['old'], None, port_addr, port_name, d.get('off')]
        offs.add(d.get('off'))
    elif p[0] == 'A' and pend:
        pend[3] = kv(p[1:])['now']
        run[pend[0]].append(pend)
        pend = None
sym = {}
if len(sys.argv) > 3 and offs and os.path.exists(sys.argv[3]):
    ol = sorted(o for o in offs if o)
    try:
        r = subprocess.run(['atos', '-o', sys.argv[3], '-l', '0x100000000'] + ['0x%x' % (0x100000000 + int(o, 16)) for o in ol],
                           capture_output=True, text=True, timeout=120)
        for o, s in zip(ol, r.stdout.splitlines()):
            sym[o] = s.strip()
    except Exception:
        pass
for n in sorted(set(emu) | set(run)):
    print('frame %d' % n)
    for e in emu.get(n, []):
        print('  emu: ' + e)
    for w in run.get(n, []):
        if w[2] == w[3]:
            continue
        print('  run: %s %s->%s  in port %s %s  (C: %s)' % (w[1], w[2], w[3], w[4], w[5], sym.get(w[6], 'off ' + str(w[6]))))
