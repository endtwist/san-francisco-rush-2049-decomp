"""Seeds for font_char_width (0x800BDDFC): the character codes at the edges of its branches. The sessions ask for printable codes and the perturbation moves a code by one
bit or one step; the seeds state the codes 0, 9, 10 (newline), 31, 32 (space), 33, 127, 255, 256 (the first code the table of 256 does not hold), 257, 1000 and
65535, on every recorded font (header, glyph records and character table are the recorded entry words). Entry only; the reference records the result
(seed_cases.py)."""
import glob
import os
import dcc_lib as D

TEMPLATE = {'addr': 0x800BDDFC, 'sym': b'font_char_width', 'ret': 'i', 'sp': 0x8081A000}


def templates():
    seen = {}
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '800BDDFC.dcc'))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        for c in D.read(f):
            key = tuple(sorted((w[0], w[1]) for w in c['w'] if w[0] in (0x1497F0 & 0x1FFFFFFF,)))
            seen.setdefault(key, c)
    return list(seen.values())


def seeds(_):
    out = []
    for t in templates():
        base = {(w[0] | 0x80000000): w[1] for w in t['w']}
        for code in (0, 9, 10, 31, 32, 33, 127, 255, 256, 257, 1000, 65535):
            out.append({'args': [code], 'words': dict(base), 'kids': []})
    return out
