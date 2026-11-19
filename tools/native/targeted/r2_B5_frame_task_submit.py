"""Seeds for frame_task_submit (0x800EDACC), which no recorded session calls (it stops and restarts the graphics thread, so the recorder drops
it): close the frame's display list, fill the graphics task record taskrec[frameidx] and post it. Variations: the frame index 0 and 1, the
frame_events_pending word 0, 1, 2 (the task flags 0 or 2), a display list write pointer (inside the 2D list buffers, whose words are state) before and after the callee's own advance (the text
replay appends commands), the frame block address, the task counter at its wrap, an open 2D list (ui_dl_end answers its address) and none.
The callee log is stated per seed; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800EDACC, 'sym': b'', 'ret': 'v'}

GFXP = 0x801497C8
GFX2P = 0x80149438
BLOCK = 0x8015B250
FRAMEIDX = 0x8015F72C           # the byte at +1 of this word
EVENTS = 0x80114730
TASKCOUNT = 0x8002EB70          # the s16 in the high half
TICK = 0x8002EB64
TASKREC = 0x80156BE0


def seeds(D):
    out = []
    n = 0
    for idx in (0, 1):
        for pend in (0, 1, 2):
            for gfxp, advance in ((0x80125000, 0), (0x80127000, 16), (0x8012C128, 8 * 5)):
                for block in (0x800586D0, 0x80058000):
                    n += 1
                    open2d = n % 2 == 0
                    rec = TASKREC + 128 * idx
                    w = {GFXP: gfxp, GFX2P: 0x80124FE8 if open2d else 0, BLOCK: block, FRAMEIDX & ~3: idx << 16, EVENTS: pend,
                         TASKCOUNT: (0x7FFF if n % 5 == 0 else n) << 16, TICK: 0x1000 + n, rec + 124: 0x80300000 + 0x20000 * idx}
                    chg1 = [(GFXP, gfxp + advance)] if advance else []
                    after = gfxp + advance
                    disp = 0x80124FE8 + 19200 * (n % 2) if open2d else 0
                    kids = [D.kid(0x800ED804, [1], 0, chg1),
                            D.kid(0x800A48C8, [], disp, [(GFX2P, 0)] if open2d else []),
                            D.kid(0x8000BD90, [0x8002E998], 0),
                            D.kid(0x80007080, [0x8002E998], 0),
                            D.kid(0x800075E0, [0x8002E960, rec, 1], 0)]
                    out.append({'args': [], 'words': w, 'kids': kids})
    return out
