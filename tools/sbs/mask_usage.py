#!/usr/bin/env python3
"""tools/sbs/mask_usage.py DIR.. — how much of each expected.txt entry actually differs (docs/081 sec. 4).
For every dump pair DIR/emu_d/d_N.bin, DIR/run_d/d_N.bin: the differing words inside each entry (union
over all pairs). Prints per entry: frames-with-difference / pairs, differing words, and the differing runs
(merged within 16 bytes) so an entry can be narrowed to what differs; entries that never differ are
marked UNUSED."""
import sys, os, glob, array
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compare
ents = compare.load_mask(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'expected.txt'))
pairs = []
for arg in sys.argv[1:]:
    d, _, mx = arg.partition(':')          # DIR[:MAXFRAME]: only frames < MAXFRAME (inside the lockstep)
    for e in sorted(glob.glob(os.path.join(d, 'emu_d/d_*.bin'))):
        if mx and int(os.path.basename(e)[2:-4]) >= int(mx):
            continue
        r = e.replace('emu_d', 'run_d')
        if os.path.exists(r):
            pairs.append((e, r))
use = [set() for _ in ents]; frames = [0] * len(ents)
for e, r in pairs:
    a = array.array('I', open(e, 'rb').read()); b = array.array('I', open(r, 'rb').read())
    n = os.path.basename(e)[2:-4]
    for i, (lo, hi, cls, why) in enumerate(ents):
        if cls.startswith('BOOT:') and int(n) >= 3:
            continue
        hit = False
        for w in range(lo >> 2, hi >> 2):
            if a[w] != b[w]:
                use[i].add(w << 2); hit = True
        if hit:
            frames[i] += 1
print('dump pairs: %d' % len(pairs))
for i, (lo, hi, cls, why) in enumerate(ents):
    runs = []
    for w in sorted(use[i]):
        if runs and w - runs[-1][1] < 16:
            runs[-1][1] = w + 4
        else:
            runs.append([w, w + 4])
    tag = 'UNUSED' if not use[i] else ''
    print('%08X %08X %-22s %3d/%d %6d words %s %s' % (0x80000000 + lo, 0x80000000 + hi, cls, frames[i], len(pairs), len(use[i]), tag,
          ' '.join('%08X-%08X' % (0x80000000 + x, 0x80000000 + y) for x, y in runs[:12]) + (' ...' if len(runs) > 12 else '')))
