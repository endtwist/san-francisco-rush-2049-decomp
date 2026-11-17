# gen_cases_fe10_ptrum.py — cases of game/frontend/fe10_ptrum.c (batch 14, references/front-end-screens.md); exec'd by gen_cases_fe10.py
# with its globals (case, d, out) after gen_cases_fe10_ptend.py (its helpers _ecaps, _eregs, ec, _recs).
#
# Base states: the 4 real entry captures of 0x8010BC84 (cov10 session rumble: pause -> RUMBLE PAK, from power-on
# with pad input only), a0 = the blit from the captured register file. Designed perturbations: the pause state
# 0x801170FC (6 = this page shown), the blit's hidden byte +0x1A, players, each player's pak record (s8 +6:
# 0 = no pak), the layout words.
RB = 0x8010BC84
_rb = _ecaps(RB)
for c in _rb:
    ec('rum_draw', c, args=[_eregs(c).get('r4', 0)])
if _rb:
    b = _rb[0]
    a0 = _eregs(b).get('r4', 0)
    PAK = lambda v: 0x80144036 + 0x304 * v
    for st in (0, 5, 6, 7):
        for hid in (0, 1, -1, 2):
            ec('rum_draw', b, args=[a0], pokes=[(0x801170FC, 4, st), (a0 + 0x1A, 1, hid)], note='state %d hidden %d' % (st, hid))
    R = _recs(b)
    for n in (0, 1, 2, 3, 4, -1):
        for paks in ((1, 1, 1, 1), (0, 1, 1, 1), (1, 0, 1, 1), (1, 1, 1, 0), (0, 0, 0, 0), (-1, 2, 0x7F, 1)):
            ec('rum_draw', b, args=[a0], pokes=[(0x8014A108, 2, n)] + R + [(0x8014A118 + 0x4C * p + 1, 1, p) for p in range(4)]
               + [(PAK(p), 1, paks[p]) for p in range(4)], note='players %d paks %s' % (n, paks))
    for x, y in ((0, 0), (-50, -7), (0x7FFF, 0x12345)):
        ec('rum_draw', b, args=[a0], pokes=[(0x8011712A, 2, x), (0x8011712C, 4, y), (PAK(0), 1, 0),
                                            (0x80117100 + 0x60 - 0x4E, 2, x), (0x80117100 + 0x60 - 0x4C, 4, y)], note='layout %d,%d' % (x, y))
    # the line height as a signed value (callee stubbed on both sides): odd / negative heights take the rounding
    # fix-up of h / 2
    for hv in ('FFFFFFF5', 'FFFFFFF6', '9', '0'):
        ec('rum_draw', b, args=[a0], pokes=[(PAK(0), 1, 0)], stubs=['800B3F50:%s' % hv], note='line height 0x%s' % hv)
