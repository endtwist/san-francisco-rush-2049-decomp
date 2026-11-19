"""Seeds for ui_draw_flags_set (0x800878E0): the boundary `draw_mode >= 4` of the 0x4000 branch taken at exactly 4 (the sessions
reach draw modes -1, 0..3 there, never 4). Entry only; the reference records the result (seed_cases.py)."""

FLAGS = 0x8012E608
MODE = 0x8014A248
CURSOR = 0x80149438
LIST = 0x80124FE8


def seeds(D):
    out = []
    for mode in (3, 4, 5, 0, -1):
        out.append({'args': [0x4000], 'words': {FLAGS: 0, MODE: mode, CURSOR: LIST}, 'kids': []})
    return out
