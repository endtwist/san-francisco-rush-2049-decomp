"""Seeds for lang_res_swap (0x800A501C): the sessions' calls all find arg1 unloaded (res_slot_find returns -1) and arg0 in slot 0. The seeds state the
two lookups of every outcome (arg1 found at slot 0, at a later slot, not found; arg0 found at slot 0, a middle slot, the last slot 63, not found), the
slot's entry words (all zero, all set), the arguments (type ids 0..255 with the high bits set), and the graphics task count (zero: a non-zero count would
spin for ever). Entry only; the reference records the result (seed_cases.py)."""
import glob
import os
import dcc_lib as D

TEMPLATE = {'addr': 0x800A501C, 'sym': b'lang_res_swap', 'ret': 'v', 'sp': 0x8081A000}
SLOTS = 0x80156D38
TASKS = 0x8002EB70


def template():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '800A501C.dcc'))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        for c in D.read(f):
            return c
    raise SystemExit('no recorded call of lang_res_swap')


def seeds(_):
    t = template()
    kids0 = t['kids']
    find, hook, init, load = (kids0[0]['addr'], kids0[2]['addr'], kids0[3]['addr'], kids0[4]['addr'])
    base = {(w[0] | 0x80000000): w[1] for w in t['w']}
    out = []

    def one(a0, a1, r1, r2, fill):
        words = dict(base)
        words[TASKS] = 0
        kids = [D.kid(find, [a1, -1], r1)]
        if r1 < 0:
            kids.append(D.kid(find, [a0, -1], r2))
            if r2 >= 0:
                kids.append(D.kid(hook, [r2, 1, 1], 0))
                slot = SLOTS + 20 * r2
                for k in range(5):
                    words[slot + 4 * k] = (0x01020304 * (k + 1) + fill) & 0xFFFFFFFF if fill else 0
                kids.append(D.kid(init, [r2], 0))
                kids.append(D.kid(load, [r2], 0))
        return {'args': [a0, a1], 'words': words, 'kids': kids}

    for a0, a1 in ((5, 0), (0, 5), (7, 255), (255, 7), (1, 2), (0x105, 0x1FF), (3, 3)):
        for r1 in (-1, 0, 1, 63):
            if r1 >= 0:
                out.append(one(a0, a1, r1, -1, 0))
                continue
            for r2 in (-1, 0, 1, 31, 62, 63):
                for fill in (0, 0x11111111):
                    out.append(one(a0, a1, r1, r2, fill))
    return out
