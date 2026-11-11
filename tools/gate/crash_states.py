#!/usr/bin/env python3
"""tools/gate/crash_states.py — DEVELOPMENT ONLY (docs/078). Cuts single-poll RDRAM states out
of the crash10 frame streams for the hand-port oracle (gamecore/crash/test): for each
scenario the polls trigger-1 (the tick in which the crash byte is set runs on it), trigger,
trigger+1, the poll before the wreck state returns to 0 (the respawn tick: 1 -> 2 -> respawn
in one tick), that poll, and every 100th poll of the stream; raw 8 MB big-endian files dumps/crash10/states/NAME_pPOLL.bin and
MANIFEST.sha256.
usage: crash_states.py [STREAMDIR] [OUTDIR]   (default dumps/crash10, dumps/crash10/states)"""
import hashlib, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import crash_frames as cf

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SCEN = ('wall', 'jump', 'flip', 'carcar')

def main():
    sd = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'dumps/crash10')
    od = sys.argv[2] if len(sys.argv) > 2 else os.path.join(sd, 'states')
    os.makedirs(od, exist_ok=True)
    out = []
    for s in SCEN:
        path = os.path.join(sd, s + '.crf.gz')
        frames = []
        trig = resp = None
        for k, (h, m) in enumerate(cf.frames(path)):
            frames.append(h['poll'])
            if h['trig']: trig = h['poll']
            if trig and h['poll'] > trig + 1 and resp is None and cf.s8(m, cf.RECS + 0x358) == 0: resp = h['poll']
        want = {trig - 1, trig, trig + 1}
        if resp: want |= {resp - 1, resp}
        want |= {p for p in frames if (p - frames[0]) % 100 == 0}
        for h, m in cf.frames(path):
            if h['poll'] in want:
                fn = os.path.join(od, '%s_p%d.bin' % (s, h['poll']))
                open(fn, 'wb').write(m)
                out.append(os.path.basename(fn))
        print('%s: trigger %s, respawned at %s, %d states' % (s, trig, resp, len(want)))
    with open(os.path.join(od, 'MANIFEST.sha256'), 'w') as mf:
        for fn in sorted(out):
            mf.write('%s  %s\n' % (hashlib.sha256(open(os.path.join(od, fn), 'rb').read()).hexdigest(), fn))

if __name__ == '__main__':
    main()
