"""Seeds for MBOX_FindTexture_Err (0x800B24EC): the clamps of the bank range (`lo < 0`, `hi < 0 || hi >= bank count`) and the miss path, which the
recorded calls never reach at their boundary (every caller passes lo 0 and a hi inside the range, and a name is always found before the last
bank). Each distinct recorded call (read from the recordings under $DC_CASES; nothing of them is copied into the repository) gives
  - variants with lo and hi from {-1, -128, 0, bank count, bank count + 1, 127}: the clamped range is the recorded one, so the callee log stays
    the same (a variant whose reference calls differ is dropped by the harness);
  - when the name was found: the same calls with the matching search answering "not found" and the later banks unloaded (a miss through the
    whole range, which the clamped hi must not extend), with the same hi variants;
  - hi = 0: only bank 0 searched (the recorded log up to the first bank probe, which these calls find unloaded).
Entry only; the reference records the result (seed_cases.py)."""
import glob
import os

TEMPLATE = {'addr': 0x800B24EC, 'sym': b'', 'ret': 'i'}
LANG = 0x80140BDC
BSEARCH = 0x80092C58
LOADED = 0x80092D80


def seeds(D):
    cases = os.environ.get('DC_CASES', '/tmp/r2-B6-cases')
    seen = set()
    out = []
    for f in sorted(glob.glob(os.path.join(cases, '*', '800B24EC.dcc'))):
        for c in D.read(f):
            key = (tuple(b for k, b in c['args'][:2]), tuple(k['addr'] for k in c['kids']), tuple(b for kk in c['kids'] for k_, b in kk['args']))
            if key in seen:
                continue
            seen.add(key)
            words = {a: e for a, e, x in c['w']}
            lang = (words.get(LANG & 0x1FFFFFFF, 0) >> 24) & 0xFF
            args = [b for k, b in c['args']]
            kids = c['kids']
            klists = [kids]
            if kids and kids[-1]['addr'] == BSEARCH and kids[-1]['ret'][0] != 0 and lang > 0:
                miss = dict(kids[-1])
                miss['ret'] = (0, 0, 0, 0)
                miss['chg'] = []
                last = [k for k in kids if k['addr'] == LOADED][-1]['args'][0][1]
                # the banks after the one that matched are not loaded: the whole range is searched without a hit
                rest = [D.kid(LOADED, [i], 0) for i in range(last + 1, lang)]
                klists.append(kids[:-1] + [miss] + rest)
            for kl in klists:
                for lo, hi in ((0, 0xFF), (0xFF, 0xFF), (0x80, 0x7F), (0, lang), (0xFF, lang), (0, lang + 1), (0xFF, (lang + 1) & 0xFF)):
                    a = list(args)
                    a[2], a[3] = lo, hi
                    out.append({'args': a, 'words': dict(words), 'kids': kl})
            if len(kids) >= 2 and kids[1]['addr'] == LOADED and kids[1]['ret'][0] == 0:
                a = list(args)
                a[2], a[3] = 0, 0
                out.append({'args': a, 'words': dict(words), 'kids': kids[:2]})
    return out
