"""Seeds for audio_options_boxes_create_once (0x800FECA4), which no recorded session calls. The function returns 1; the first time (the s8 audio_options.boxes_created at 0x80110634
is 0) it creates the screen's boxes unless gstate (0x801174B4) has a bit of the mask 0x7C03FFFE (a front-end state), and then sets the flag to 1. The seeds cover the branches that need
no callee: the flag already set (every non-zero byte, with gstate inside and outside the mask) and the flag clear with a bit of the mask set (only the flag changes: the function creates
no box). The path that builds the boxes (flag clear, gstate outside the mask) calls text_font_set_locked(13), audio_options_title_box_set, text_line_height, text_font_set_locked(10) and
ui_box_create, each a whole subsystem of its own state (font resources and font metrics, the language string table, the blit pool and the UI box table); it is not seeded here (see the
report of the run). The argument is unused: values around zero and the extremes. Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800FECA4, 'sym': b'game/hud/audio_options_boxes_create_once.c', 'ret': 'i', 'sp': 0x8081A000}

CREATED = 0x80110634
CONTROLLER_FLAG = 0x8011064C
GSTATE = 0x801174B4
MASK = 0x7C03FFFE


def seeds(D):
    out = []
    n = 0
    gin = (1 << 1, 1 << 2, MASK, 0x04000000, 0x00040000, 0x7C03FFFF, 0xFFFFFFFF, 0x7C000000, 0x80040002)
    gout = (0, 1, 0x80000000, 0x80000001, 0x00000001)
    for flag in L.BYTES:
        for g in gin + gout:
            if flag == 0 and (g & MASK) == 0:
                continue                       # would build the boxes: not seeded
            n += 1
            w = {GSTATE: g}
            L.put(w, CREATED, 1, flag)
            L.put(w, CONTROLLER_FLAG, 1, (0, 1, 0x55)[n % 3])
            out.append({'args': [(0, 1, -1, 0x7FFFFFFF, 0x80000000, 0x1234)[n % 6]], 'words': w})
    return out
