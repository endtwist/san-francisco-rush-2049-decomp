"""Seeds for RenameBlit (0x800EF5B0), which no recorded session calls: store the new name; with `preserve` look the texture up again
(MBOX_FindTexture_Err, which also writes the texture index at blit+12) and store its record at +8, otherwise InitBlit; then
UpdateBlit. The callee log of each seed is declared here (the harness checks the reference makes exactly these calls and answers them
with the declared return values); the exit words come from the reference (seed_cases.py).

Blits at both ends of the pool and in the middle, preserve 0 / 1 / other nonzero, language bytes 0, 1, 3, a lookup that fails (0) and
one that returns a record."""
TEMPLATE = {'addr': 0x800EF5B0, 'sym': b'', 'ret': 'v'}

BLIT0 = 0x80146210
LANG = 0x80140BDC
FIND, INIT, UPDATE = 0x800B24EC, 0x800B362C, 0x80094EC8


def seeds(D):
    out = []
    for idx in (0, 7, 199):
        blit = BLIT0 + 64 * idx
        for preserve in (0, 1, 5):
            for lang in (0, 1, 3):
                for ti in ((0, 0x80123450) if preserve else (0,)):
                    name = 0x80119900 + idx
                    if preserve:
                        kids = [D.kid(FIND, [name, blit + 12, 0, (lang - 1) & 0xFFFFFFFF, 1], ti), D.kid(UPDATE, [blit])]
                    else:
                        kids = [D.kid(INIT, [blit]), D.kid(UPDATE, [blit])]
                    out.append({'args': [blit, name, preserve], 'words': {LANG: lang << 24, blit: 0x11111111, blit + 4: 0x22222222,
                                                                           blit + 8: 0x33333333, blit + 12: 0x44445555}, 'kids': kids})
    return out
