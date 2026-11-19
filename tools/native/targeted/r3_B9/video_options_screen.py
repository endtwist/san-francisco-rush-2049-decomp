"""Seeds for video_options_screen (0x800B8C14), the per-frame handler of the VIDEO options screen. The sessions call it 11 times, always with the
same few inputs; these seeds pin every branch: the shared pad words (gstate & 0x7C03FFFE) against the current player's, the setup call when the
screen is closed, the deadline wait (video_options.adjust_on_1B8), the confirm state (adjust_on_1BB[1]: any of the low three buttons ends it, button 4
also clears the choice, left/right toggles it), button 1 / 4 (leave_code = 2), left/right with and without repeat on the rows 0 and 1 at the clamp
limits (-32 and 32 exactly, and one inside), up and down over rows with hidden ones (wrap 3 -> 0 and 0 -> 3), button 2 on row 3 (reset) and on
other rows, the title box following the current player's pad, and the exits (abort_flag -> code 4, leave_code -> code 16, with the shared pad
words or the pause panel).

The expected callee log is modelled here (the harness drops a seed whose log differs from what the reference calls); the callees' effects are not
applied, so every decision reads the entry words. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800B8C14, 'sym': b'', 'ret': 'v'}

GSTATE, GNEXT = 0x801174B4, 0x801174B8
ANY_EDGE, ANY_REP, ANY_CUR = 0x8015694C, 0x80149784, 0x80156944
PLAYER, EDGE_P, REP_P, CUR_P = 0x8015698C, 0x80156998, 0x80143A00, 0x80156978
OPEN, WAIT, CONFIRM, CHOICE, LEAVE = 0x8011AD30, 0x8011AD54, 0x8011AD58, 0x8011AD5C, 0x8011AD3C
SEL, YOFF, XOFF, WORD48, WORD1398 = 0x8011AD44, 0x8011AD4C, 0x8011AD50, 0x8011AD48, 0x80161398
ACTIVE, CTRL, PADS, ABORT, OPTS = 0x8011AD40, 0x8011AD6C, 0x80156CF0, 0x80157244, 0x80146108

SETUP, DEADLINE, PLAY, LEFTRIGHT, UPDOWN, VIEWPORT = 0x800B8820, 0x800015BC, 0x800B5FC4, 0x800B5F88, 0x800B5F4C, 0x80001F2C
DRAW, TITLE, EXIT, PAUSE = 0x800B59F0, 0x800B574C, 0x800B5688, 0x800B4FB0


def s32(v):
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v & 0x80000000 else v


def put_byte(w, addr, v):
    base = addr & ~3
    sh = 24 - 8 * (addr & 3)
    w[base] = (w.get(base, 0) & ~(0xFF << sh) & 0xFFFFFFFF) | ((v & 0xFF) << sh)


def scenario(gstate=0, shared=(0, 0, 0), player=0, own=(0, 0, 0), opened=1, wait=0, confirm=0, choice=0, leave=0, sel=0, y=0, x=0,
             active=(1, 1, 1, 1), ctrl=0, connected=1, abort=0, deadline=0, extra_player=1):
    """the entry words and the callee log of one call"""
    w = {GSTATE: gstate, PLAYER: player, SEL: sel & 0xFFFFFFFF, YOFF: y & 0xFFFFFFFF, XOFF: x & 0xFFFFFFFF, LEAVE: leave, WORD48: 7, WORD1398: 9}
    if gstate & 0x7C03FFFE:
        w[ANY_EDGE], w[ANY_REP], w[ANY_CUR] = shared
        btn, rep, hold = shared
    else:
        w[EDGE_P + 4 * player], w[REP_P + 4 * player], w[CUR_P + 4 * player] = own
        btn, rep, hold = own
    put_byte(w, OPEN, opened)
    put_byte(w, WAIT, wait)
    put_byte(w, CONFIRM, confirm)
    put_byte(w, CHOICE, choice)
    for i, a in enumerate(active):
        put_byte(w, ACTIVE + i, a)
    put_byte(w, CTRL, ctrl)
    put_byte(w, PADS + 16 * player, connected)
    put_byte(w, ABORT, abort)
    btn, rep, hold = s32(btn), s32(rep), s32(hold)
    kids = []

    def k(addr, args=(), ret=0):
        kids.append((addr, list(args), ret))

    if not opened:
        k(SETUP)
    if wait == 1:
        k(DEADLINE, [], deadline)
    elif confirm == 1:
        if btn & 7:
            k(PLAY, [btn])
        elif btn & 0x3000:
            k(LEFTRIGHT, [btn])
    elif btn & 5:
        k(PLAY, [btn])
    elif hold & 0x3000:
        if rep & 0x3000:
            dz = -1 if rep & 0x1000 else 1
            k(LEFTRIGHT, [btn])
            if sel == 0:
                yy = max(-32, min(32, y + dz))
                k(VIEWPORT, [x, yy])
            elif sel == 1:
                xx = max(-32, min(32, x + dz))
                k(VIEWPORT, [xx, y])
    elif btn & 0xC00:
        k(UPDOWN, [btn])
    elif btn & 2:
        if sel == 3:
            k(VIEWPORT, [0, 0])
    k(DRAW)
    if gstate & 0x7C0000:
        if (0 if connected else 1) != ctrl:
            k(TITLE)
    if abort or leave:
        k(EXIT)
        if not gstate & 0x7C03FFFE:
            k(PAUSE, [1])
    return {'words': w, 'kids': kids}


def seeds(D):
    out = []

    def add(**kw):
        sc = scenario(**kw)
        out.append({'args': [], 'words': sc['words'], 'kids': [D.kid(a, args, r) for a, args, r in sc['kids']]})

    SH = 0x00040000      # a bit of the 0x7C0000 group, and of 0x7C03FFFE
    for own in ((0, 0, 0), (1, 0, 0), (4, 0, 0), (2, 0, 0), (0x400, 0, 0), (0x800, 0, 0), (0x1000, 0x1000, 0x1000), (0x2000, 0x2000, 0x2000),
                (0, 0x1000, 0x1000), (0x2000, 0, 0x2000), (0x3000, 0x2000, 0x3000), (0x8, 0, 0), (0x4000, 0, 0), (0x400, 0, 0x1000),
                (0x7, 0, 0), (0x400, 0x1000, 0), (0x1000, 0, 0)):
        for sel in (0, 1, 2, 3):
            add(own=own, sel=sel, y=5, x=-7, player=1 if sel % 2 else 0)
    for y, x in ((32, 32), (31, 31), (-32, -32), (-31, -31), (-32, 32), (32, -32)):
        for own in ((0x1000, 0x1000, 0x1000), (0x2000, 0x2000, 0x2000)):
            for sel in (0, 1):
                add(own=own, sel=sel, y=y, x=x)
    for active in ((1, 1, 1, 1), (1, 0, 1, 1), (1, 1, 0, 1), (1, 0, 0, 1), (1, 1, 1, 0), (0, 1, 1, 1), (1, 1, 0, 0), (0, 0, 1, 1)):
        for own in ((0x400, 0, 0), (0x800, 0, 0)):
            for sel in (0, 1, 2, 3):
                add(own=own, sel=sel, active=active)
    for opened in (0, 1):
        for wait, deadline in ((1, 0), (1, 1), (1, 5), (0, 0)):
            add(opened=opened, wait=wait, deadline=deadline, own=(0, 0, 0))
    for confirm in (1, 2):
        for own in ((1, 0, 0), (2, 0, 0), (4, 0, 0), (7, 0, 0), (0x1000, 0, 0), (0x2000, 0, 0), (0x400, 0, 0), (0, 0, 0), (8, 0, 0)):
            for choice in (0, 1):
                add(confirm=confirm, own=own, choice=choice)
    for abort, leave in ((0, 0), (1, 0), (0, 2), (1, 2), (0, 5)):
        for gstate in (0, 0x00000002, 0x00800000, 0x00000001):
            for shared in ((0, 0, 0), (1, 0, 0)):
                add(gstate=gstate, shared=shared, abort=abort, leave=leave, own=(0, 0, 0))
    for gstate in (0, 0x00040000, 0x00010000, 0x00800000, 0x00020000):
        for connected in (0, 1, 2):
            for ctrl in (0, 1, 2):
                for player in (0, 2, 3):
                    add(gstate=gstate, connected=connected, ctrl=ctrl, player=player, own=(0, 0, 0), shared=(0, 0, 0))
    for gstate in (0x00000002, 0x7C000000, 0x00010000 | 2):
        for shared in ((0x1000, 0x1000, 0x1000), (0x400, 0, 0), (1, 0, 0), (2, 0, 0), (0x2000, 0x2000, 0x2000)):
            for sel in (0, 3):
                add(gstate=gstate, shared=shared, sel=sel)
    return out
