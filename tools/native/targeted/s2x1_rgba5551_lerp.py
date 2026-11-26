"""Seeds for rgba5551_lerp (0x800B0EA0), which no recorded session logs (car_paint_palette_build, its only caller, calls it directly).
The arguments are the ones car_paint_palette_build passes: ratio 0, 8, .. 240 (its three ramps), right 1 (black with the alpha bit), and as
left every paint colour (an entry of paint_colors_rgba5551, 0x8013F300) that the recorded calls of car_paint_palette_build read in the
session images of $DC_CASES (no colour value is written here). Entry only; the reference records the result (seed_cases.py)."""
import glob
import os

TEMPLATE = {'addr': 0x800B0EA0, 'sym': b'game/render/rgba5551_lerp.c', 'ret': 'i', 'sp': 0x8081A000}

PAINT_COLORS = 0x0013F300      # paint_colors_rgba5551, physical
PAINT_COUNT = 32
PALETTE_BUILD = 0x800B10D4     # car_paint_palette_build


def paint_colors(D):
    cases = os.environ.get('DC_CASES', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'native-cases'))
    found = set()
    for f in sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % PALETTE_BUILD))):
        for r in D.read(f) or []:
            for addr, entry, _ in r['w']:
                if PAINT_COLORS <= addr < PAINT_COLORS + 4 * PAINT_COUNT:
                    found.add(entry)
    if not found:
        raise SystemExit('s2x1_rgba5551_lerp: no recorded car_paint_palette_build call in %s' % cases)
    return sorted(found)


def seeds(D):
    return [{'args': [ratio, left, 1]} for left in paint_colors(D) for ratio in range(0, 248, 8)]
