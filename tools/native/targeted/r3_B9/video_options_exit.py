"""Seeds for video_options_exit (0x800B5688), which no recorded session calls: closes the VIDEO options screen when video_options.open (the s8 at
0x8011AD30) is set. The twelve 64-byte VideoNode records from 0x8011A994 hold a scene node id at +4 (-1 = none: only the others are freed);
video_options.multiblit (0x8011AD34) is removed when set. Open flag 0 / 1 / negative; node ids all -1, all set, a mix; multiblit 0 / set.
Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800B5688, 'sym': b'', 'ret': 'v'}

OPEN, MULTIBLIT, NODES = 0x8011AD30, 0x8011AD34, 0x8011A994
VISUAL_UPDATE, SCENE_FREE, BOXES_RELEASE, REMOVE_BLIT, QUADS_FREE = 0x800B55FC, 0x80090088, 0x800B45BC, 0x800B358C, 0x800B557C


def seeds(D):
    out = []
    mixes = [[-1] * 12, list(range(1, 13)), [-1 if i % 3 else i + 20 for i in range(12)], [5] + [-1] * 11, [-1] * 11 + [9]]
    for opened in (0, 1, 0x80):
        for ids in mixes:
            for blit in (0, 0x1234):
                words = {OPEN: opened << 24, MULTIBLIT: blit}
                for i, n in enumerate(ids):
                    words[NODES + 64 * i + 4] = n & 0xFFFFFFFF
                kids = []
                if opened:
                    kids.append(D.kid(VISUAL_UPDATE, [1]))
                    for n in ids:
                        if n != -1:
                            kids.append(D.kid(SCENE_FREE, [n, 0, 0]))
                    kids.append(D.kid(BOXES_RELEASE, [0]))
                    if blit:
                        kids.append(D.kid(REMOVE_BLIT, [blit]))
                    kids.append(D.kid(QUADS_FREE, []))
                out.append({'args': [], 'words': words, 'kids': kids})
    return out
