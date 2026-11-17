# gen_cases_fe10_ptcird.py — cases of game/frontend/fe10_ptcird.c (0x803A5948, batch 14, references/front-end-screens.md); exec'd by
# gen_cases_fe10.py with its globals (case, d, out) after gen_cases_fe10_ptend.py (helpers _ecaps, _eregs, ec).
#
# Base states: the 4 real entry captures of 0x803A5948 (cov10 session circuit: the CIRCUIT select screen, from power-on
# with pad input only; the ovl1 front-end image is resident), a0 = the blit. The captures show the circuit list with
# the "points needed" message (u32 0x803BACF8 == 2). Designed perturbations drive the other screens: the name entry
# (s8 0x803B3414), the YES / NO dialog (s8 0x803B3418), the circuit-complete / kind-info messages, the row
# highlight / alpha / race-count / kind fields, the message-box handle.
import struct as _stc
CD = 0x803A5948
_cc = _ecaps(CD)


def _f(v):
    return _stc.unpack('>I', _stc.pack('>f', v))[0]


for c in _cc[1:]:      # capture 0: another thread holds the text lock (the ROM's osRecvMesg would block: eret)
    ec('cird_draw', c, args=[_eregs(c).get('r4', 0)])
if _cc:
    b = _cc[-1]   # capture 0 is taken while another thread holds the text lock (osRecvMesg would block: eret)
    a0 = _eregs(b).get('r4', 0)
    MSGS = [(0x803BACF8, 4, 0), (0x803B342C, 1, 0), (0x803B3428, 1, 0)]

    def cc(pokes, note, stubs=None):
        ec('cird_draw', b, args=[a0], pokes=pokes, stubs=stubs, note=note)

    for v in (0, 2, -1):
        cc([(0x803B33C0, 4, v)], 'models built %d' % v)
    # name entry: the two extra-line flags, the cursor on every kind of key (and the END key -2), typed text
    for f1, f2 in ((0, 0), (1, 0), (0, 1), (-1, 1)):
        cc([(0x803B3414, 1, 1), (0x803B341C, 1, f1), (0x803B3420, 1, f2)], 'name entry, flags %d %d' % (f1, f2))
    for cur in (-2, -1, 0, 11, 12, 31, 32):
        cc([(0x803B3414, 1, 1), (0x803B9A80, 2, cur)] + [(0x803BAD98 + i, 1, 0x41 + i) for i in range(20)], 'name entry, cursor %d' % cur)
    cc([(0x803B3414, 1, 1), (0x803BACF0, 4, 0)], 'name entry, no box')
    # YES / NO
    for ch in (0, 1, -1):
        cc([(0x803B3418, 1, 1), (0x803BADC4, 1, ch)], 'yes/no, choice %d' % ch)
    cc([(0x803B3418, 1, 1), (0x803BACF0, 4, 0)], 'yes/no, no box')
    # the list rows: highlight at / around the two skip limits and the colour limit, alpha 0 / 1 / 0x80 / 0xFF
    for k in range(4):
        for hl in (0.0, 0.6981316, 0.70, 1.5707963, 1.58, 2.4434609, 2.45, 3.1415927, -1.0):
            cc([(0x803B30C0 + 0x40 * k + 8, 4, _f(hl)), (0x803B30C0 + 0x40 * k + 0x3C, 1, 0xFF)], 'row %d highlight %s' % (k, hl))
    for al in (0, 1, 0x80, 0xFF):
        cc([(0x803B30C0 + 0x40 * k + 0x3C, 1, al) for k in range(4)] + [(0x803B30C0 + 0x40 * k + 8, 4, 0) for k in range(4)], 'alpha %d' % al)
    ROWS = [(0x803B30C0 + 0x40 * k + 0x3C, 1, 0xFF) for k in range(4)] + [(0x803B30C0 + 0x40 * k + 8, 4, 0) for k in range(4)]
    for race, done in ((0, 0), (0, 1), (2, 2), (3, 1), (-1, -1)):
        cc(ROWS + [(0x803B9A84, 2, race), (0x8013A71C + 9, 1, done)], 'race %d, progress %d' % (race, done))
    for kind in (0, 1, 2, 3):
        cc(ROWS + [(0x803BAD38, 4, kind)], 'kind %d' % kind)
    for sc in (0.0, 1.0, 2.5, -3.0):
        cc(ROWS + [(0x803B33C8, 4, _f(sc))], 'scale %s' % sc)
    # the messages under the list
    for kind in (0, 1, 2, 3):
        for lock_ in (0, 1):
            for need in (0, 4, 5, 9):
                cc([(0x803BAD38, 4, kind), (0x80156994, 1, lock_), (0x80111784 + 4 * kind, 4, need)],
                   'points needed, kind %d unlock %d need %d' % (kind, lock_, need))
    for prog in (0, 1, 3):
        cc([(0x803B342C, 1, 1), (0x8013A71C + 8, 1, prog), (0x80154451, 1, prog)], 'circuit complete, %d' % prog)
    for k24 in (0, 1):
        for prog in (0, 2):
            cc([(0x803BACF8, 4, 0), (0x803B3428, 1, 1), (0x803B3424, 1, k24), (0x8013A71C + 8, 1, prog), (0x8013A71C + 9, 1, prog)],
               'kind info, 3424 %d prog %d' % (k24, prog))
    # page 1 draws through 0x803A5658 (its own function, which waits on the text lock: stubbed on both sides)
    cc([(0x803BACF8, 4, 1), (0x803B3428, 1, 1)], 'kind info, page 1', stubs=['803A5658'])
    cc([(0x803BACF8, 4, 1), (0x803B3428, 1, 1), (0x803BACF0, 4, 0)], 'kind info, page 1, no box', stubs=['803A5658'])
    cc([(0x803BACF8, 4, 0)], 'no message')
    cc([(0x803BACF8, 4, 3), (0x803B3428, 1, 0)], 'message 3, none')
    # widths as signed values (callee stubbed on both sides): the unsigned compare of the box width
    for wv in ('5', '13', '14', '200', 'FFFFFFF0'):
        cc([], 'width 0x%s' % wv, stubs=['800B3FA4:%s/2' % wv])
        cc([(0x803B342C, 1, 1)], 'circuit complete, width 0x%s' % wv, stubs=['800B3FA4:%s/2' % wv])
        cc([(0x803BACF8, 4, 0), (0x803B3428, 1, 1)], 'kind info, width 0x%s' % wv, stubs=['800B3FA4:%s/2' % wv])
        cc([(0x803BACF8, 4, 0), (0x803B3428, 1, 1), (0x803B3424, 1, 1)], 'kind info 3424, width 0x%s' % wv, stubs=['800B3FA4:%s/2' % wv])
