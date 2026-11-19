"""Seeds for AnimateDot (0x80109A60): the player-count limit `players >= 5` and the slot limit `slot < slot count` are never taken at their boundary in
the recorded calls. Each distinct recorded call (read from the recordings under $DC_CASES; nothing of them is copied into the repository) gives
  - the same call with 5 players (the dot is hidden: UpdateBlit when the blit was not hidden);
  - the same call with the slot count equal to the dot's slot (hidden through the second test) and one above it (shown, the recorded calls).
The callee log is what the original calls; a variant whose reference calls differ is dropped by the harness. Entry only; the reference records
the result (seed_cases.py)."""
import glob
import os

TEMPLATE = {'addr': 0x80109A60, 'sym': b'', 'ret': 'i'}
UPDATE = 0x80094EC8
NPLAYERS = 0x80151AD0
NSLOTS = 0x801543C8
SLOTS = 0x80142DB4


def seeds(D):
    cases = os.environ.get('DC_CASES', '/tmp/r2-B6-cases')
    seen = set()
    out = []
    for f in sorted(glob.glob(os.path.join(cases, '*', '80109A60.dcc'))):
        for c in D.read(f):
            key = (c['args'][0][1], tuple(sorted((a, e) for a, e, x in c['w'])))
            if key in seen:
                continue
            seen.add(key)
            node = c['args'][0][1]
            words = {a & 0x1FFFFFFF: e for a, e, x in c['w']}
            args = [b for k, b in c['args']]
            hide = (words.get((node + 0x18) & 0x1FFFFFFF, 0) >> 8) & 0xFF
            ident = words.get((node + 0x2C) & 0x1FFFFFFF, 0)
            tw = words.get((SLOTS + (ident & 15) * 2) & 0x1FFFFFFC, 0)
            slot = (tw >> (16 if ((SLOTS + (ident & 15) * 2) & 2) == 0 else 0)) & 0xFFFF
            slot = slot - 0x10000 if slot & 0x8000 else slot
            hidden_kids = [] if hide == 1 else [D.kid(UPDATE, [node])]
            w = dict(words)
            w[NPLAYERS & 0x1FFFFFFF] = (w.get(NPLAYERS & 0x1FFFFFFF, 0) & 0xFFFF) | (5 << 16)
            out.append({'args': args, 'words': w, 'kids': hidden_kids})
            if slot >= 0:
                for ns, kids in ((slot, hidden_kids), (slot + 1, c['kids'])):
                    w = dict(words)
                    w[NSLOTS & 0x1FFFFFFF] = (w.get(NSLOTS & 0x1FFFFFFF, 0) & 0xFFFF0000) | ns
                    out.append({'args': args, 'words': w, 'kids': kids})
    return out
