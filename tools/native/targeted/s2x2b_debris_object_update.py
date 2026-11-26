"""Seeds for debris_object_update (0x8010E4E4): the effect callback of a hit cone / mine object, which the effect list update calls through the node's
callback word, so no session records a call. The state is the one the hit leaves: per reference image of s2x2b_mines_object_hit.py, the image with
the exit words of each recorded mines_object_hit call made from it (the reference's record of that hit, x2b__targeted/8010DCFC.dcc) laid over it,
and the call the effect list makes next frame: the effect node the hit put at the head of the active list (freelist), mode 1."""
import os
import s2x2b_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x8010E4E4, 'sym': b'debris_object_update', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images(first_per_state=True)
FREELIST = 0x801391F0
HITS = os.environ.get('S2X2B_MINES_CASES', '/tmp/native-S2-X2b/cases/x2b__targeted/8010DCFC.dcc')


def seeds(D_):
    out = []
    hits = D.read(HITS) if os.path.exists(HITS) else []
    for f in L.selected(IMAGES):
        w = L.words(f)
        for r in hits:
            entry = {(a | 0x80000000): e for a, e, x in r['w']}
            # the hit was made from this image: every entry word of the record that lies outside the object's own flag / slot word is the image's
            obj = r['args'][0][1] & 0xFFFFFFFF
            same = all(w.get(a, 0) == e for a, e in entry.items() if not (obj <= a < obj + 0x70) and a < 0x80800000)
            if not same:
                continue
            s = dict(w)
            for a, e, x in r['w']:
                a |= 0x80000000
                if a >= 0x80800000:
                    continue
                if x:
                    s[a] = x
                else:
                    s.pop(a, None)
            node = s.get(FREELIST, 0)
            if node:
                out.append({'args': [node, 1], 'words': s, 'kids': []})
    return out
