# gen_cases_fe10_ptrec_in.py — designed cases of the RECORDS input handler 0x8039338C (rec_input) and the state
# 0x2000 screen handler 0x80394058 (rec_screen); exec'd by gen_cases_fe10_ptrec.py (helpers rc / _rcaps / _rregs).
# Base states: the idle RECORDS page captures of the totals and options sessions (real, pad input only).
# A fake Controller Pak note list at 0x807F0000 (a page zero in every capture): node k at B = 0x807F0000 + 0x100 k,
# B+0 -> link L = B+0x10 (L+0 next node, L+4 prev node, L+8 -> X = B+0x60, L+0x14 note name, L+0x2C flag),
# X+0 -> Y = B+0x80, Y+0x10 = the controller byte. Head / tail at 0x8012E6E0 / 0x8012E6E4.
_IN_EDGE, _IN_HELD, _IN_REP, _IN_LINK = 0x8015694C, 0x80156944, 0x80149784, 0x80157244
_IN_CURR, _IN_NOTE, _IN_PAGE, _IN_CONF, _IN_CURT = 0x803BA808, 0x803BA800, 0x803BA804, 0x803BA80C, 0x803BA810
_IN_DA, _IN_DB, _IN_DC, _IN_CTL, _IN_TRACK, _IN_KIND = 0x803BA84D, 0x803BA850, 0x803BA854, 0x803B65A4, 0x803BA858, 0x803BA880
_IN_ROWSA, _IN_TOTA, _IN_STATI, _IN_DONE = 0x803BA7E0, 0x803BA7FC, 0x803BA818, 0x803B6528


def _nb(k):
    return 0x807F0000 + 0x100 * k


def notes(ctls, flags=None):
    """pokes of a note list whose node k belongs to controller ctls[k] (L+0x2C = flags[k])"""
    q = []
    n = len(ctls)
    for k, c in enumerate(ctls):
        b = _nb(k)
        q += [(b, 4, b + 0x10), (b + 0x10, 4, _nb(k + 1) if k + 1 < n else 0), (b + 0x14, 4, _nb(k - 1) if k else 0),
              (b + 0x18, 4, b + 0x60), (b + 0x24, 4, 0x4E4F5445 + k), (b + 0x28, 4, 0x30313200), (b + 0x3C, 4, (flags or [0] * n)[k]),
              (b + 0x60, 4, b + 0x80), (b + 0x90, 1, c)]
    q += [(0x8012E6E0, 4, _nb(0) if n else 0), (0x8012E6E4, 4, _nb(n - 1) if n else 0)]
    return q


def rows(bits):
    """RECORDS rows offered 0..10 from an 11-character string of 0/1"""
    return [(_IN_ROWSA + i, 1, int(ch)) for i, ch in enumerate(bits)]


_INB = [c for c in _rcaps(0x8039338C) if c.endswith('_1')]   # idle RECORDS page: totals_.._1, options_.._1
_INSTUB = ['800B5F88/1', '800B5F4C/1', '800B5FC4/1', '800CD544:%X/1', '800CCEFC:%X/1', '800A3424/2', '800C9404', '800F769C/1', '800C734C/1', '800C7308/1', '800B5570/1']


def ri(pokes, v0=1, note='', stubs=None):
    st = [s % v0 if '%' in s else s for s in _INSTUB] + (stubs or [])
    for b in _INB:
        rc('rec_input', b, pokes=pokes, stubs=st, note=note)


# ---- the cursor on a row that is not offered: steps up (wraps 0 -> 10), note rows follow the shown controller ----
L3 = notes([0, 1, 0, 2])
for cur in (0, 1, 2, 3, 5, 10, 11):
    for rw in ('11000000000', '10000000000', '01000000000', '11011100000', '11000000001', '00000000000'[:0] + '11100000000'):
        for nt in (0, _nb(2), _nb(0)):
            for ctl in (0, 1):
                ri(L3 + rows(rw) + [(_IN_CURR, 4, cur), (_IN_NOTE, 4, nt), (_IN_CTL, 1, ctl)],
                   note='unoffered row: cur %d rows %s note %X ctl %d' % (cur, rw, nt, ctl))
ri(rows('01011000000') + [(_IN_CURR, 4, 2), (_IN_NOTE, 4, 0)] + notes([]), note='unoffered row, empty list')
# ---- dialogs ----
for dc, da, db in ((1, 0, 0), (1, 1, 1), (0, 1, 0), (0, 1, 1)):
    for rep in (0, 0x1000, 0x2000, 0x400):
        ri([(_IN_DC, 1, dc), (_IN_DA, 1, da), (_IN_DB, 1, db), (_IN_REP, 4, rep)], note='dialog C %d A %d B %d rep %X' % (dc, da, db, rep))
# ---- row 1: the shown controller ----
for held in (0x1000, 0x2000, 0x3000, 0):
    for rep in (0, 0x1000, 0x2000, 0x3000):
        for ctl in (0, 3, 1):
            ri([(_IN_CURR, 4, 1), (_IN_HELD, 4, held), (_IN_REP, 4, rep), (_IN_CTL, 1, ctl)], note='row 1 held %X rep %X ctl %d' % (held, rep, ctl))
# ---- rows 3..11: the confirm flag ----
for cur in (2, 3, 7, 10, 11, 12):
    for held, edge in ((0x1000, 0x1000), (0x2000, 0), (0x2000, 0x2000), (0, 0x1000)):
        for cf in (0, 1):
            ri(L3 + rows('11111111111' if cur < 11 else '11000000000') + [(_IN_CURR, 4, cur), (_IN_HELD, 4, held), (_IN_EDGE, 4, edge), (_IN_CONF, 1, cf)],
               stubs=['803932E4'], note='confirm row %d held %X edge %X conf %d' % (cur, held, edge, cf))
# ---- up / down over the rows and through the controller's notes ----
for rep in (0x400, 0x800, 0xC00):
    for cur in (0, 1, 2, 3, 4, 9, 10):
        for rw in ('11011110000', '11100000000', '11011111111', '11000000001', '10011000000'):
            for nt, ctl in ((0, 0), (_nb(0), 0), (_nb(2), 0), (_nb(3), 2), (_nb(1), 1), (_nb(3), 0)):
                ri(L3 + rows(rw) + [(_IN_REP, 4, rep), (_IN_CURR, 4, cur), (_IN_NOTE, 4, nt), (_IN_CTL, 1, ctl)],
                   note='rep %X cur %d rows %s note %X ctl %d' % (rep, cur, rw, nt, ctl))
for rep in (0x400, 0x800):
    for cur in (3, 10, 4):
        for lst in ([1, 1, 1], [], [0], [1, 0, 1], [0, 1, 1]):
            ri(notes(lst) + rows('11011111111') + [(_IN_REP, 4, rep), (_IN_CURR, 4, cur), (_IN_NOTE, 4, _nb(0) if lst else 0), (_IN_CTL, 1, 0)],
               note='rep %X cur %d list %s' % (rep, cur, lst))
# ---- A (edge 2): confirm dialogs, note check, the whole list redrawn ----
for dc, da, db in ((1, 0, 0), (0, 1, 1), (0, 1, 0), (0, 0, 0)):
    for nt in (0, _nb(1)):
        for v0 in (0, 1):
            ri(L3 + [(_IN_EDGE, 4, 2), (_IN_CONF, 1, 1), (_IN_DC, 1, dc), (_IN_DA, 1, da), (_IN_DB, 1, db), (_IN_NOTE, 4, nt)], v0=v0,
               note='A confirm dialog C %d A %d B %d note %X v0 %d' % (dc, da, db, nt, v0))
for cur in (0, 1, 2, 3, 10, 11):
    for nt in (0, _nb(1)):
        for v0 in (0, 1):
            ri(notes([0, 1, 0], [1, 0, 0]) + [(_IN_EDGE, 4, 2), (_IN_CONF, 1, 0), (_IN_CURR, 4, cur), (_IN_NOTE, 4, nt)], v0=v0,
               note='A row %d note %X check %d' % (cur, nt, v0))
for flags in ([0, 0, 0], [1, 1, 1], [1, 0, 1], [0, 1, 0]):
    for v0 in (0, 1):
        ri(notes([0, 1, 0], flags) + [(_IN_EDGE, 4, 2), (_IN_CURR, 4, 0), (_IN_NOTE, 4, 0)], v0=v0, note='A redraw flags %s check %d' % (flags, v0))
ri(notes([]) + [(_IN_EDGE, 4, 2), (_IN_CURR, 4, 0), (_IN_NOTE, 4, 0)], note='A redraw, empty list')
# ---- B / START (edge 5) ----
for e in (1, 4, 5, 3):
    for dc, da in ((1, 0), (0, 1), (0, 0), (1, 1)):
        ri([(_IN_EDGE, 4, e), (_IN_DC, 1, dc), (_IN_DA, 1, da)], stubs=['803932E4'], note='edge %d dialog C %d A %d' % (e, dc, da))
ri([(_IN_EDGE, 4, 1)], note='B: leave (ROM 0x803932E4)')
# ---- the cursor beyond the 11 rows (the bytes after the row table set): the >= 11 / >= 12 tests ----
for cur in (11, 12):
    _x = rows('11011111111') + [(_IN_ROWSA + 11, 1, 1), (_IN_ROWSA + 12, 1, 1), (_IN_CURR, 4, cur)]
    for held, rep in ((0x1000, 0), (0, 0x400), (0, 0x800)):
        ri(L3 + _x + [(_IN_HELD, 4, held), (_IN_REP, 4, rep), (_IN_EDGE, 4, 0x1000)], note='cursor %d held %X rep %X' % (cur, held, rep))
# ---- A on an offered row 0..12 with no confirm: the row tests before the note check ----
for cur in (0, 1, 2, 3, 10, 11, 12):
    for nt in (0, _nb(1)):
        for v0 in (0, 1):
            ri(notes([0, 1, 0], [1, 0, 0]) + rows('11111111111') + [(_IN_ROWSA + 11, 1, 1), (_IN_ROWSA + 12, 1, 1), (_IN_EDGE, 4, 2),
               (_IN_CONF, 1, 0), (_IN_CURR, 4, cur), (_IN_NOTE, 4, nt), (_IN_CTL, 1, 1)], v0=v0, note='A offered row %d note %X check %d' % (cur, nt, v0))
# the real capture whose A press reaches the sound calls (INVALID unstubbed): with the sound / pak callees stubbed
for c in _rcaps(0x8039338C):
    if c.endswith('totals_f8039338C_2'):
        rc('rec_input', c, stubs=[s % 1 if '%' in s else s for s in _INSTUB], note=c + ' stubbed')

# ==== 0x80394058 rec_screen (the RECORDS / TOTALS state handler; its callees run as ROM code, the sound / pak
# callees mipsi cannot run are stubbed and logged) ====
_SCB = [c for c in _rcaps(0x80394058) if c.endswith(('totals_f80394058_2', 'options_f80394058_3', 'totals_f80394058_7'))]
_SCSTUB = ['800B5F88/1', '800B5F4C/1', '800B5FC4/1', '800CD544:1/1', '800CCEFC:1/1', '800A3424/2', '800C9404', '800F769C/1',
           '800C734C/1', '800C7308/1', '800B5570/1']
_TTAB, _STAB = 0x803B6534, 0x803B6554


def rs(pokes, note='', stubs=None, bases=None):
    for b in (bases or _SCB):
        rc('rec_screen', b, pokes=pokes, stubs=_SCSTUB + (stubs or []), note=note)


def p1(*pk, curt=0, kind=0, track=0, note=0, ctl=0):
    """the TOTALS page: both TOTALS rows offered, a note list with controller-0 notes"""
    return L3 + [(_IN_PAGE, 4, 1), (_IN_TOTA, 1, 1), (_IN_TOTA + 1, 1, 1), (_IN_CURT, 4, curt), (_IN_KIND, 4, kind),
                 (_IN_TRACK, 1, track), (_IN_NOTE, 4, note), (_IN_CTL, 1, ctl)] + list(pk)


# real captures with the sound / pak callees stubbed (the unstubbed INVALID one included)
for c in _rcaps(0x80394058):
    rc('rec_screen', c, stubs=_SCSTUB, note=c + ' stubbed')
# set up / not, the shown controller's notes, the selected note, the link flag, the page word
for done in (0, 1):
    for ctl, nt in ((0, 0), (0, _nb(0)), (1, 0), (1, _nb(1)), (2, _nb(0))):
        rs(L3 + [(_IN_DONE, 1, done), (_IN_CTL, 1, ctl), (_IN_NOTE, 4, nt)], note='done %d ctl %d note %X' % (done, ctl, nt))
for link in (1, 0x80):
    for pg in (0, 1):
        rs([(_IN_LINK, 1, link), (_IN_PAGE, 4, pg)], note='link %X page %d' % (link, pg))
for pg in (0, 1, 2, -1):
    rs(p1((_IN_PAGE, 4, pg)), note='page %d' % pg)
rs([(_IN_PAGE, 4, 0), (_IN_EDGE, 4, 1)], stubs=['803932E4'], note='page 0, B (records input)')
# TOTALS: the TRACK row (cursor 0) stepped by the repeat word, skipping tracks whose byte is 0, wrap 0..0x1C / 0x1D
for held in (0x1000, 0x2000):
    for rep in (0x1000, 0x2000, 0, 0x3000):
        for track in (0, 1, 0x1B, 0x1C, 0x1D, 12):
            for nt in (0, _nb(0)):
                rs(p1((_IN_HELD, 4, held), (_IN_REP, 4, rep), track=track, note=nt), bases=_SCB[:2],
                   note='track row held %X rep %X track %d note %X' % (held, rep, track, nt))
for rep in (0x1000, 0x2000):
    for track, zeros in ((1, (0,)), (0x1B, (0x1C, 0x1D)), (0, (0x1C, 0x1D, 1)), (0x1C, (0, 1, 0x1D)), (5, (4, 6))):
        for nt in (0, _nb(0)):
            rs(p1((_IN_HELD, 4, 0x2000), (_IN_REP, 4, rep), *[(_TTAB + z, 1, 0) for z in zeros], track=track, note=nt),
               note='track skip rep %X track %d zero %s note %X' % (rep, track, zeros, nt))
# TOTALS: the STATS row (cursor 1) per page kind, wrapping 0..12, skipping values whose byte is 0
for kind in (0, 1, 2, 5):
    for rep in (0x1000, 0x2000, 0):
        for st in (0, 3, 12):
            rs(p1((_IN_HELD, 4, 0x1000), (_IN_REP, 4, rep), (_IN_STATI + 4 * kind, 4, st), curt=1, kind=kind, track=[0, 12, 20, 0][kind if kind < 3 else 3]),
               bases=_SCB[:2], note='stats row kind %d rep %X stat %d' % (kind, rep, st))
for rep in (0x1000, 0x2000):
    for st, ones in ((0, (5,)), (12, (0, 11)), (6, (6, 7)), (1, (12,))):
        rs(p1((_IN_HELD, 4, 0x2000), (_IN_REP, 4, rep), (_IN_STATI, 4, st), *[(_STAB + i, 1, 1 if i in ones else 0) for i in range(13)], curt=1),
           note='stats skip rep %X stat %d set %s' % (rep, st, ones))
# TOTALS: not held, up / down over the offered TOTALS rows
for rep in (0x400, 0x800, 0xC00, 0):
    for curt in (0, 1):
        for ta, tb in ((1, 1), (1, 0), (0, 1)):
            rs(p1((_IN_REP, 4, rep), (_IN_TOTA, 1, ta), (_IN_TOTA + 1, 1, tb), curt=curt), note='totals rep %X cur %d rows %d%d' % (rep, curt, ta, tb))
# the tail: the STATS index and the cursor moved onto offered values
for st, ones in ((2, (5,)), (12, (0,)), (4, (4,)), (0, (12,))):
    for curt, ta, tb in ((0, 0, 1), (1, 1, 0), (1, 1, 1)):
        rs(p1((_IN_STATI, 4, st), (_IN_TOTA, 1, ta), (_IN_TOTA + 1, 1, tb), *[(_STAB + i, 1, 1 if i in ones else 0) for i in range(13)], curt=curt),
           stubs=['80392F28'], note='tail stat %d set %s cur %d rows %d%d' % (st, ones, curt, ta, tb))
for curt, tc in ((2, 0), (2, 1), (3, 0)):
    rs(p1((_IN_TOTA, 1, 1), (_IN_TOTA + 1, 1, 0), (_IN_TOTA + 2, 1, tc), (_IN_TOTA + 3, 1, 0), curt=curt), stubs=['80392F28'],
       note='tail cursor %d beyond the rows, rows 10%d' % (curt, tc))
# edges: B / A / START leave the TOTALS page (a selected note released)
for e in (1, 2, 4, 7, 8, 0x10):
    for nt in (0, _nb(0), _nb(2)):
        rs(p1((_IN_EDGE, 4, e), note=nt), note='totals edge %X note %X' % (e, nt))
# input words with only bit 0 set (no direction bit): no step, no move (both handlers)
for held, rep in ((1, 1), (0x1000, 1), (0, 1)):
    for curt in (0, 1):
        rs(p1((_IN_HELD, 4, held), (_IN_REP, 4, rep), curt=curt), note='totals held %X rep %X (bit 0 only) cur %d' % (held, rep, curt))
for held, rep, cur in ((0x1000, 1, 1), (0, 1, 3), (0, 1, 0)):
    ri(L3 + rows('11011110000') + [(_IN_HELD, 4, held), (_IN_REP, 4, rep), (_IN_CURR, 4, cur), (_IN_CONF, 1, 1)],
       note='records held %X rep %X (bit 0 only) cur %d conf 1' % (held, rep, cur))
# the TOTALS cursor wrap with the byte after the two rows set (wrap target 1, not 2)
for rep in (0x400, 0):
    rs(p1((_IN_REP, 4, rep), (_IN_TOTA, 1, 0), (_IN_TOTA + 1, 1, 1), (_IN_TOTA + 2, 1, 1), curt=0), stubs=['80392F28'],
       note='totals wrap rep %X, byte after the rows set' % rep)
