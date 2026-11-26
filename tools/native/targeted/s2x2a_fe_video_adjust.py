"""Seeds for fe_video_adjust (0x8010EA08), the screen-adjust view of the VIDEO screen, which no recorded session opens (fe_video_draw calls it directly
when the adjust view is up). The state is the VIDEO screen's own: each seed takes the entry words of a recorded fe_video_draw call of the menu_video
session (the fonts, the language tables, video_nodes, views[0], the video options), so the adjust view draws over the screen the game had at that
frame (the two message boxes as the recording has them). Entry only; the reference records the result (seed_cases.py).

Regenerate (the cases derive from the ROM and stay out of git). REF is the reference export that `tools/native/diffcheck --perturb`
makes (<DC_BUILD>/ref-<rev>/game); DC_CASES the recorded sessions (default /tmp/native-merge3/cases); DC_SESSION_IMAGES the session
reference images (default /private/tmp/native-run-model/dumps, model_pointer_check.py --make-images). DC_CASES must hold the menu_video recordings (fe_video_draw 0x8010F218).
    DC_CASES=... DC_BUILD=... GC_BUILD_DIR=... RUSH_RESOURCES=Rush2049-Mac/Resources python3 tools/native/targeted/seed_cases.py \
        --cases OUT --ref-tree REF --dc-tree game --tree game --fn fe_video_adjust --spec tools/native/targeted/s2x2a_fe_video_adjust.py --build BUILD
writes OUT/targeted/8010EA08.dcc; diffcheck reads it once OUT/targeted is linked into DC_CASES."""
import glob
import os

TEMPLATE = {'addr': 0x8010EA08, 'sym': b'game/frontend/fe10_video.c', 'ret': 'v', 'sp': 0x8081A000}

CASES = os.environ.get('DC_CASES', '/tmp/native-merge3/cases')


def seeds(D):
    out = []
    for f in sorted(glob.glob(os.path.join(CASES, '*menu_video', '8010F218.dcc'))):
        for r in D.read(f):
            words = {0x80000000 | a: e for a, e, x in r['w'] if (0x80000000 | a) < 0x80800000}
            out.append({'args': [], 'words': words})
    return out
