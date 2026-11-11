#!/usr/bin/env python3
"""tools/sbs/verdict.py OUT — verdict of one side-by-side run (docs/081 sec. 7).

Reads OUT/emu and OUT/run (frames.txt, hash.bin) and prints:
  frames compared, timeline check (game state + traced words per frame), hash check (first frame with an
  unexpected block difference), runner status (DIED / TIMEOUT / SYNCLOST), the KNOWN entries in force.
Exit 0 = PASS (no unexpected difference in any compared frame), 1 = FAIL."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compare

out = sys.argv[1]
fail = []
emu = [l.split() for l in open(os.path.join(out, 'emu/frames.txt')) if l[:1].isdigit()]
run_lines = open(os.path.join(out, 'run/frames.txt')).read().splitlines()
run = [l.split() for l in run_lines if l[:1].isdigit()]
names = ['state', 'frame_counter', 'state_req', 'rng_seed', 'dt', 'vi_tick']
tl = None
for e, r in zip(emu, run):
    if e[2:] != r[2:] or e[1] != r[1]:
        diff = [names[i] for i in range(min(len(e) - 2, len(names))) if e[2 + i] != r[2 + i]]
        if e[1] != r[1]:
            diff.insert(0, 'vi_field')
        tl = (int(e[0]), diff, e, r)
        break
n = min(len(emu), len(run))
print('frames: emulator %d, runner %d, compared %d' % (len(emu), len(run), n))
if len(run) < len(emu):
    print('FAIL: the runner stopped %d frames before the emulator' % (len(emu) - len(run)))
    fail.append('short')
sess = os.path.basename(open(os.path.join(out, 'session')).read().strip())[:-4] if os.path.exists(os.path.join(out, 'session')) else ''
kt = {}
for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'known_timeline.txt')):
    p = l.split(None, 3)
    if len(p) >= 3 and not l.startswith('#'):
        kt[p[0]] = (int(p[1]), p[2])
limit = None
if tl:
    print('TIMELINE first difference at sbs frame %d: %s\n  emu: %s\n  run: %s' % (tl[0], ', '.join(tl[1]), ' '.join(tl[2]), ' '.join(tl[3])))
    if sess in kt and tl[0] >= kt[sess][0]:
        print('TIMELINE difference is KNOWN (%s, tools/sbs/known_timeline.txt): frames >= %d are NOT compared' % (kt[sess][1], tl[0]))
        limit = tl[0]
    else:
        fail.append('timeline')
        limit = tl[0]
else:
    print('TIMELINE match: %d frames (state, VI field, frame counter, request, RNG seed, dt, VI tick)' % n)
eh = compare.read_hashes(os.path.join(out, 'emu/hash.bin'))
rh = compare.read_hashes(os.path.join(out, 'run/hash.bin'))
# every frame from 0 is part of the verdict (the BOOT:* entries of expected.txt apply to frames 0..2 only,
# sbs_common.h); SBS_BOOT_FRAMES=N excludes frames < N (diagnostics only)
BOOT = int(os.environ.get('SBS_BOOT_FRAMES', '0'))
first = None; boot = []; nmatch = 0
for k in sorted(set(eh) & set(rh)):
    if limit is not None and k >= limit:
        break
    d = [i for i in range(512) if eh[k][2][i] != rh[k][2][i]]
    if k < BOOT:
        if d:
            boot.append((k, len(d)))
        continue
    if d and first is None:
        first = (k, d)
    if not d:
        nmatch += 1
if boot:
    print('BOOT frames 0..%d: %s (differences listed in docs/081 sec. 5.1, not part of the verdict)' % (BOOT - 1, ', '.join('frame %d: %d blocks' % b for b in boot)))
if first:
    print('RDRAM first unexpected difference at sbs frame %d: %d x 16 KB blocks %s' % (first[0], len(first[1]),
          ' '.join('%08X' % (0x80000000 + i * 0x4000) for i in first[1][:16])))
    print('  (tools/sbs/sbs.sh dump %s %d  -> exact ranges; tools/sbs/sbs.sh watch ... -> writers)' % (out, first[0]))
    fail.append('rdram')
else:
    print('RDRAM match outside tools/sbs/expected.txt: frames %d..%d' % (BOOT, (limit - 1) if limit is not None else max(set(eh) & set(rh))))
for l in run_lines:
    if l.startswith(('SYNCLOST', 'SYNCSTATS')):
        print('runner ' + l)
        if l.startswith('SYNCLOST'):
            fail.append('synclost')
so = open(os.path.join(out, 'run/stdout.txt')).read()
for l in so.splitlines():
    if l.startswith(('DIED', 'TIMEOUT')):
        print('runner ' + l)
        fail.append('runner')
known = [l.split(None, 3) for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'expected.txt')) if ' KNOWN:' in l]
for k in known:
    print('KNOWN %s %s-%s %s' % (k[2], k[0], k[1], k[3].strip()[:100]))
print('RDRAM frames matching (from frame %d): %d' % (BOOT, nmatch))
covered = (first[0] if first else (limit if limit is not None else n))
print('COVERED frames %d..%d compared without an unexpected difference' % (BOOT, covered - 1))
req = int(os.environ.get('SBS_REQUIRE_FRAMES', '0'))
if req and covered < req:
    print('FAIL: the required window (frames 0..%d) is not fully compared (covered to %d)' % (req - 1, covered - 1))
    fail.append('window')
matched = first[0] if first else (limit if limit is not None else n)
print('RESULT %s matched_frames=%d first_divergence=%s' % ('FAIL' if fail else 'PASS', matched, first[0] if first else -1))
sys.exit(1 if fail else 0)
