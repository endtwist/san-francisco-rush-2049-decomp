"""Seeds for video_options_draw (0x800B59F0): the VIDEO options screen. Four button rows (64-byte OptionsRow at 0x8011A994, the right copies
4 rows later), the selected row (0x8011AD44) turns up to pi and the others back to 0 at 12.566371 rad/s * tick_dt (0x8002EB94), the cursor
(selector at 0x8011AB9C) spins at 2*pi per second. The callee calls take the angles as arguments, so the sessions' calls (the angle fixed by
a snap or by pi) never tell apart the update of a turning row (`ang + rate * dt`), the texture choice at exactly pi/2 (`pi/2 < ang`) and the
wrap of the cursor angle at exactly 2*pi. These seeds are entered with the callee log a model of the function (below, in f32 arithmetic on
dyadic values, so every product is exact) predicts: a seed whose log differs from what the reference port really calls is dropped by the
harness. Rows: selected row 0 or 2, angles 0, 0.5, pi/2, pi, 1.0; tick_dt 0 and 0.0625; the cursor angle 0, 1.0, 2*pi; hidden and shown
rows; snap off. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800B59F0, 'sym': b'', 'ret': 'v', 'sp': 0x8081A690}
SP = 0x8081A690
FRAME16, FRAME20, FRAME28 = SP - 16, SP - 12, SP - 4
ROWS = 0x8011A994
ROWS_BUILT, SNAP, SPEED, SELECTED, ACTIVE = 0x8011AC94, 0x8011AC98, 0x8011AC9C, 0x8011AD44, 0x8011AD40
SEL_ANGLE, SEL_MAT, SEL_X = 0x8011AB9C, 0x8011ABA0, 0x8011ABC4
STEP, DT, LANG = 0x80152678, 0x8002EB94, 0x80140BDC
IDENT, NAMES = 0x8011418C, 0x801226A8
MEMCPY, TILT_X, TURN_Z, SCALE = 0x80007C68, 0x800B5898, 0x800B5940, 0x8008B32C
FIND_TEX, TEX_SET, SHOW, HIDE = 0x800B24EC, 0x8008D870, 0x8008B0D8, 0x8008AE8C
NAME = 0x80256ECC
KIND_F = 102


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def bf(b):
    return struct.unpack('>f', struct.pack('>I', b))[0]


def r32(x):
    return bf(fb(x))


PI, HALF_PI, TWO_PI, TURN_RATE = 0x40490FDB, 0x3FC90FDB, 0x40C90FDB, fb(12.566371)


def fkid(D, addr, args, chg=(), ret=0):
    """a callee call with float (('f', bits)) and integer arguments"""
    k = D.kid(addr, [a for a in args if not isinstance(a, tuple)], ret, chg)
    k['args'] = [(KIND_F, a[1]) if isinstance(a, tuple) else (105, a & 0xFFFFFFFF) for a in args]
    return k


def model(D, angs, selected, dt, active, pos_y, sel_angle, speed, step0, sel_y0):
    """the entry words and the callee log of one call (snap off)"""
    t = r32(bf(dt))
    words = {ROWS_BUILT: 1, SNAP: 0, SPEED: fb(speed), SELECTED: selected, ACTIVE: sum(a << (24 - 8 * i) for i, a in enumerate(active)),
             SEL_ANGLE: sel_angle, STEP: fb(step0), DT: dt, LANG: 0x10000000, SEL_X + 4: fb(sel_y0)}
    kids = []
    y = 100.0
    sel_y = 0.0
    for i in range(4):
        row, right = ROWS + 64 * i, ROWS + 64 * (i + 4)
        a = r32(bf(angs[i]))
        words[row + 4] = i                          # handle
        words[right + 4] = i + 4
        words[row + 8] = fb(a)
        words[row + 0x30] = fb(-20.0 * i)           # the position the button had
        words[row + 0x34] = fb(pos_y[i])
        words[row + 0x38] = fb(50.0 + i)
        if i == selected:
            sel_y = y
            if a < bf(PI):
                a = r32(a + r32(bf(TURN_RATE) * t))
            if bf(PI) < a:
                a = bf(PI)
        else:
            if 0.0 < a:
                a = r32(a - r32(bf(TURN_RATE) * t))
            if a < 0.0:
                a = 0.0
        py = pos_y[i]
        ny = y
        if r32(py + r32(180.0 * t)) < ny:
            ny = r32(py + r32(180.0 * t))
        if ny < r32(py - r32(180.0 * t)):
            ny = r32(py - r32(180.0 * t))
        kids.append(D.kid(MEMCPY, [row + 0xC, IDENT, 0x24], row + 0xC))
        kids.append(D.kid(MEMCPY, [FRAME16, row + 0x30, 12], FRAME16,
                          [(FRAME16, fb(-20.0 * i)), (FRAME20, fb(py)), (FRAME16 + 8, fb(50.0 + i))]))
        kids.append(fkid(D, TILT_X, [('f', fb(r32(a - bf(HALF_PI)))), row + 0xC]))
        kids.append(D.kid(MEMCPY, [right + 0xC, row + 0xC, 0x24], right + 0xC))
        kids.append(D.kid(FIND_TEX, [NAMES + (0 if bf(HALF_PI) < a else 16), FRAME28, 0, 15, 1], NAME, [(FRAME28, 0x100D0001)]))
        kids.append(D.kid(TEX_SET, [i, NAME, 0xFFFFFFFF], 0))
        kids.append(D.kid(TEX_SET, [i + 4, NAME, 0xFFFFFFFF], 0))
        if active[i] == 0:
            kids.append(D.kid(HIDE, [i, 1, 15], 0))
            kids.append(D.kid(HIDE, [i + 4, 1, 15], 0))
        else:
            kids.append(D.kid(SHOW, [i, 0, 15], 0))
            kids.append(D.kid(SHOW if i < 3 else HIDE, [i + 4, 0 if i < 3 else 1, 15], 0))
            y = r32(y - 40.0)
    # the cursor
    kids.append(D.kid(MEMCPY, [FRAME16, SEL_X, 12], FRAME16, [(FRAME16, 0), (FRAME20, fb(sel_y0)), (FRAME16 + 8, 0)]))
    ang = r32(bf(sel_angle) + r32(bf(TWO_PI) * t))
    if bf(TWO_PI) < ang:
        ang = r32(ang - bf(TWO_PI))
    kids.append(D.kid(MEMCPY, [SEL_MAT, IDENT, 0x24], SEL_MAT))
    sy = r32(r32(sel_y * 225.0) / 300.0)
    prev = r32(sel_y0)
    st = step0
    spd = r32(speed)
    delta = r32(r32(abs(r32(sy - prev)) * 60.0) / 10.0)
    if bf(fb(st)) < delta:
        s = delta
        s = s if s < r32(540.0 * spd) else r32(540.0 * spd)
        s = s if r32(180.0 * spd) < s else r32(180.0 * spd)
        st = s
    kids.append(fkid(D, TURN_Z, [('f', fb(ang)), SEL_MAT]))
    kids.append(fkid(D, TILT_X, [('f', HALF_PI), SEL_MAT]))
    kids.append(fkid(D, SCALE, [SEL_MAT, SEL_MAT, ('f', fb(0.4))]))
    return words, kids


def seeds(D):
    out = []
    n = 0
    for selected in (0, 2):
        for ang_sel in (0.5, bf(HALF_PI), bf(PI), 0.0, 1.0):
            for dt in (0.0, 0.0625):
                for active in ((1, 1, 1, 1), (1, 0, 1, 1), (0, 1, 1, 0)):
                    for sel_angle in (0.0, 1.0, bf(TWO_PI)):
                        n += 1
                        angs = [fb(0.0), fb(bf(HALF_PI)), fb(1.0), fb(0.25)]
                        angs[selected] = fb(ang_sel)
                        pos_y = [100.0, 90.0, 0.0, -50.0]
                        words, kids = model(D, angs, selected, fb(dt), active, pos_y, fb(sel_angle), (1.0, 0.5)[n % 2],
                                            (0.0, 100.0, 1000.0)[n % 3], (0.0, 75.0, -15.0)[(n // 3) % 3])
                        out.append({'args': [], 'words': words, 'kids': kids})
    return out
