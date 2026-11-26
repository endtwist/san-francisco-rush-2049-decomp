"""Seeds for fe_video_adjust (0x8010EA08), the screen-adjust view of the VIDEO screen, which no recorded session opens (fe_video_draw calls it directly
when the adjust view is up). The state is the VIDEO screen's own: each seed takes the entry words of a recorded fe_video_draw call of the menu_video
session (the fonts, the language tables, video_nodes, views[0], the video options), so the adjust view draws over the screen the game had at that
frame (the two message boxes as the recording has them). Entry only; the reference records the result (seed_cases.py)."""
import glob
import os

TEMPLATE = {'addr': 0x8010EA08, 'sym': b'game/frontend/fe10_video.c', 'ret': 'v', 'sp': 0x8081A000}

CASES = os.environ.get('DC_CASES', '/tmp/native-S2-X2a/cases')


def seeds(D):
    out = []
    for f in sorted(glob.glob(os.path.join(CASES, '*menu_video', '8010F218.dcc'))):
        for r in D.read(f):
            words = {0x80000000 | a: e for a, e, x in r['w'] if (0x80000000 | a) < 0x80800000}
            out.append({'args': [], 'words': words})
    return out
