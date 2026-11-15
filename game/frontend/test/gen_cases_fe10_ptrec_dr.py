# gen_cases_fe10_ptrec_dr.py — designed cases of the RECORDS / TOTALS drawers of gamecore/frontend/fe10_ptrec.c,
# 0x803923B0 fe_rec_draw (rec_draw) and 0x803915E8 fe_rec_records_draw (rec_rdraw) (batch 14, docs/104).
# exec'd by gen_cases_fe10_ptrec.py with its helpers (rc, _rcaps) and globals (case, d, out).
# Base states: the real entry captures of each drawer with snap 0 (live scroll state): rec_draw on the TOTALS
# page (totals session, page 1) and on the options session's RECORDS state switched to page 1; rec_rdraw on the
# RECORDS page of the options and totals sessions. Designed pokes on top drive the branch outcomes.
import struct as _dst


def _fw(v):
    return _dst.unpack('>I', _dst.pack('>f', v))[0]


_SETUP, _SNAP, _VHDR, _VROW = 0x803BA7D0, 0x803BA7D4, 0x803BA7D8, 0x803BA7DC
_ROWSB, _TOTA, _PAGE, _CURR, _CONF, _CURT = 0x803BA7F0, 0x803BA7FC, 0x803BA804, 0x803BA808, 0x803BA80C, 0x803BA810
_DLGA, _DLGC = 0x803BA84D, 0x803BA854
_OBJ, _SCALE, _ROWH, _XBASE, _YTOP, _YBOT = 0x803B5F28, 0x803B64E8, 0x803B64EC, 0x803B64F0, 0x803B64F4, 0x803B64F8
_T488, _Y4B4 = _OBJ + 0x488, _OBJ + 0x4B4


def _o(k, off):
    return _OBJ + 0x40 * k + off


_dr = [c for c in _rcaps(0x803923B0) if c in ('totals_f803923B0_3', 'totals_f803923B0_4', 'options_f803923B0_1')]
_rd = [c for c in _rcaps(0x803915E8) if c in ('options_f803915E8_1', 'totals_f803915E8_1')]
# the options capture is on the RECORDS page: switched to TOTALS with both TOTALS rows offered / shown
_DRB = {'options_f803923B0_1': [(_PAGE, 4, 1), (_TOTA, 4, 0x01010101)]}


def dr(note, pk, stubs=None):
    for c in _dr:
        rc('rec_draw', c, pokes=_DRB.get(c, []) + pk, stubs=stubs, note='%s [%s]' % (note, c))


def rd(note, pk, stubs=None):
    for c in _rd:
        rc('rec_rdraw', c, pokes=pk, stubs=stubs, note='%s [%s]' % (note, c))


# ---- 0x803923B0 fe_rec_draw ---------------------------------------------------------------------------
dr('not set up', [(_SETUP, 4, 0)])
dr('page 2 (nothing)', [(_PAGE, 4, 2)])
dr('page 0 -> 0x803915E8', [(_PAGE, 4, 0)])
dr('snap', [(_SNAP, 4, 1)])
# TOTALS rows offered (0x803BA7FE/7FF: counted for the title) x cursor
for r0, r1 in ((0, 1), (1, 0), (0, 0), (2, 1), (1, 2)):
    for cur in (0, 1, 2, -1):
        dr('rows %d %d cursor %d' % (r0, r1, cur), [(_TOTA + 2, 1, r0), (_TOTA + 3, 1, r1), (_CURT, 4, cur)])
# the y window narrower than the rows (title y from the window), scale / row height
for yb, sc, rh in ((100.0, 1.0, 40.0), (119.0, 2.0, 40.0), (-120.0, 2.0, 40.0), (-120.0, 0.5, 30.0), (60.0, 1.0, 80.0)):
    for cur in (0, 1):
        dr('window bot %s scale %s row %s cursor %d' % (yb, sc, rh, cur), [(_YBOT, 4, _fw(yb)), (_SCALE, 4, _fw(sc)), (_ROWH, 4, _fw(rh)), (_CURT, 4, cur)])
# title tilt wraps past 0x803B9440
for t in (6.2, 6.5, -1.0, 100.0):
    dr('title tilt %s' % t, [(_T488, 4, _fw(t))])
# header follow: the previous title y (the target, copied to sp+0x70) vs the new one, speed 0x803BA7D8
for dy in (0.0, 1.0, -1.0, 10.0, -10.0, 40.0, -40.0, 210.0, -210.0, 2000.0):
    for v in (0.0, 180.0, 5000.0):
        dr('header dy %s speed %s' % (dy, v), [(_Y4B4, 4, _fw(90.0 + dy)), (_VHDR, 4, _fw(v))])
for sc in (2.0, 0.5):
    dr('header dy 40 scale %s' % sc, [(_Y4B4, 4, _fw(130.0)), (_VHDR, 4, _fw(0.0)), (_SCALE, 4, _fw(sc))])
# row tilts (rows 11 / 12 = records 11 / 12 +8): towards 0x803B9450 on the cursor row, else towards 0
for cur in (0, 1):
    for t11, t12 in ((0.0, 0.0), (3.1, 0.01), (5.0, -1.0), (3.14159274, 3.0), (-1.0, 5.0), (1.0, 1.0)):
        for sn in (0, 1):
            dr('cursor %d tilts %s %s snap %d' % (cur, t11, t12, sn),
               [(_CURT, 4, cur), (_o(11, 8), 4, _fw(t11)), (_o(12, 8), 4, _fw(t12)), (_SNAP, 4, sn)])
# row follow: the previous row y (record +0x30.. copied to sp+0x70) vs the new one, speed 0x803BA7DC, then the
# alpha window: hidden above top + h / below bottom - h, ramps over one row height, 255 inside
for y11, y12 in ((1000.0, -1000.0), (150.0, -150.0), (130.0, -130.0), (-1000.0, 1000.0), (121.0, 81.0), (119.0, 79.0),
                 (90.0, 50.0), (-125.0, -100.0), (140.0, -142.0), (0.0, 0.0)):
    for v in (0.0, 180.0, 6000.0):
        dr('rows y %s %s speed %s' % (y11, y12, v), [(_o(11, 0x34), 4, _fw(y11)), (_o(12, 0x34), 4, _fw(y12)), (_VROW, 4, _fw(v))])
for yt, yb in ((40.0, -40.0), (200.0, 100.0), (60.0, 50.0)):
    dr('window %s %s' % (yt, yb), [(_YTOP, 4, _fw(yt)), (_YBOT, 4, _fw(yb)), (_o(11, 0x34), 4, _fw(yt + 10)), (_o(12, 0x34), 4, _fw(yb - 10))])
# shown bytes: row 11 text 0x803BA7FE, row 11 value 0x803BA809 (the ROM reads 0(s3)), row 12 text / value 0x803BA7FF
for b7fe, b809, b7ff in ((0, 0, 0), (0, 1, 1), (1, 0, 0), (1, 1, 0), (0, 0, 1), (2, 1, 3), (1, 0xFF, 1)):
    for y in (90.0, 1000.0):
        dr('shown 7FE %d 809 %d 7FF %d y %s' % (b7fe, b809, b7ff, y),
           [(_TOTA + 2, 1, b7fe), (0x803BA809, 1, b809), (_TOTA + 3, 1, b7ff), (_o(11, 0x34), 4, _fw(y)), (_o(12, 0x34), 4, _fw(y)), (_SNAP, 4, 0)])
# the value records' / rows' fields read back (x base, depth, text slots, handles)
dr('x base / depth', [(_XBASE, 4, _fw(17.0)), (0x803B64FC, 4, _fw(-3.0)), (0x803B6500, 4, _fw(2.0))])
dr('text slots', [(_o(11, 6), 2, 3), (_o(12, 6), 2, 4), (_OBJ + 0x3C6, 2, 5), (_OBJ + 0x406, 2, 6)])
dr('handles', [(_o(k, 4), 4, 0x100 + k) for k in range(11, 21)] + [(_OBJ + 0x3C4, 4, 0x200), (_OBJ + 0x404, 4, 0x201)])
dr('language 2', [(0x80140BDC, 1, 2)])

# ---- 0x803915E8 fe_rec_records_draw --------------------------------------------------------------------
for a, c in ((1, 0), (0, 1), (1, 1), (2, 0), (0, 2), (0xFF, 1)):
    rd('dialog flags %d %d' % (a, c), [(_DLGA, 1, a), (_DLGC, 1, c)])
rd('snap', [(_SNAP, 4, 1)])
# rows offered (title count) x cursor
for rows in ((1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0), (1, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0), (1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1),
             (0, 1, 2, 1, 0, 1, 0, 1, 0, 1, 0)):
    for cur in (0, 1, 3, 5, 10, 11, -1):
        rd('rows %s cursor %d' % (''.join(map(str, rows)), cur), [(_ROWSB + i, 1, v) for i, v in enumerate(rows)] + [(_CURR, 4, cur)])
for yb, sc, rh in ((100.0, 1.0, 40.0), (119.0, 2.0, 40.0), (-120.0, 2.0, 40.0), (-120.0, 0.5, 30.0), (60.0, 1.0, 80.0)):
    for cur in (0, 1):
        rd('window bot %s scale %s row %s cursor %d' % (yb, sc, rh, cur), [(_YBOT, 4, _fw(yb)), (_SCALE, 4, _fw(sc)), (_ROWH, 4, _fw(rh)), (_CURR, 4, cur)])
for t in (6.2, 6.5, -1.0, 100.0):
    rd('title tilt %s' % t, [(_T488, 4, _fw(t))])
for dy in (0.0, 1.0, -1.0, 10.0, -10.0, 40.0, -40.0, 210.0, -210.0, 2000.0):
    for v in (0.0, 180.0, 5000.0):
        rd('header dy %s speed %s' % (dy, v), [(_Y4B4, 4, _fw(90.0 + dy)), (_VHDR, 4, _fw(v))])
for sc in (2.0, 0.5):
    rd('header dy 40 scale %s' % sc, [(_Y4B4, 4, _fw(130.0)), (_VHDR, 4, _fw(0.0)), (_SCALE, 4, _fw(sc))])
# row tilts towards 0x803B943C on the cursor row unless confirming, else towards 0
for cur in (0, 1, 2):
    for cf in (0, 1):
        for t0, t1, t2 in ((0.0, 0.0, 0.0), (3.1, 0.01, 5.0), (5.0, -1.0, 3.14159274), (-1.0, 5.0, 1.0)):
            for sn in (0, 1):
                rd('cursor %d confirm %d tilts %s %s %s snap %d' % (cur, cf, t0, t1, t2, sn),
                   [(_CURR, 4, cur), (_CONF, 1, cf), (_o(0, 8), 4, _fw(t0)), (_o(1, 8), 4, _fw(t1)), (_o(2, 8), 4, _fw(t2)), (_SNAP, 4, sn)])
# row kinds (+0: 11 base x, 9 -80, else -120)
for k0, k1, k2 in ((11, 9, 0), (9, 11, 12), (10, 8, 11), (-1, 9, 9)):
    rd('kinds %d %d %d' % (k0, k1, k2), [(_o(0, 0), 4, k0), (_o(1, 0), 4, k1), (_o(2, 0), 4, k2)])
# row follow + alpha window
for y0, y1, y2 in ((1000.0, -1000.0, 150.0), (150.0, -150.0, 130.0), (130.0, -130.0, 0.0), (-1000.0, 1000.0, -125.0),
                   (121.0, 81.0, 41.0), (119.0, 79.0, 39.0), (-125.0, -100.0, -142.0), (140.0, -142.0, 1000.0), (0.0, 0.0, 0.0)):
    for v in (0.0, 180.0, 6000.0):
        rd('rows y %s %s %s speed %s' % (y0, y1, y2, v),
           [(_o(0, 0x34), 4, _fw(y0)), (_o(1, 0x34), 4, _fw(y1)), (_o(2, 0x34), 4, _fw(y2)), (_VROW, 4, _fw(v))])
for yt, yb in ((40.0, -40.0), (200.0, 100.0), (60.0, 50.0)):
    rd('window %s %s' % (yt, yb), [(_YTOP, 4, _fw(yt)), (_YBOT, 4, _fw(yb)), (_o(0, 0x34), 4, _fw(yt + 10)), (_o(2, 0x34), 4, _fw(yb - 10))])
# row 1's value record (+0x380): shown byte 0x803BA7F1 x alpha
for b, y in ((0, 80.0), (1, 80.0), (1, 1000.0), (2, 80.0), (0, 1000.0)):
    rd('row 1 shown %d y %s' % (b, y), [(_ROWSB + 1, 1, b), (_o(1, 0x34), 4, _fw(y)), (_SNAP, 4, 0)])
# the note rows 3..10: the cursor on a note row draws the marker record +0x340 (tilt +0x348 towards 0x803B943C while
# confirming, text by the tilt, shown by the row byte and the marker alpha); a cursor < 3 or >= 11 hides it
_NOTES = [(_ROWSB + i, 1, 1) for i in range(3, 11)] + [(_o(i, 0x34), 4, _fw(80.0 - 40.0 * (i - 1))) for i in range(3, 11)]
for cur in (2, 3, 5, 10, 11, 12):
    for cf in (0, 1):
        for tm in (0.0, 3.1, 5.0, -1.0, 0.01, 3.14159274):
            for sn in (0, 1):
                if cur not in (3, 5) and (tm, sn) != (0.0, 0):
                    continue
                rd('note cursor %d confirm %d marker tilt %s snap %d' % (cur, cf, tm, sn),
                   _NOTES + [(_CURR, 4, cur), (_CONF, 1, cf), (_OBJ + 0x348, 4, _fw(tm)), (_SNAP, 4, sn)])
for cur in (3, 5):
    for b, y in ((0, 0.0), (1, 1000.0), (1, -1000.0), (2, 0.0)):
        rd('note cursor %d row byte %d y %s' % (cur, b, y), _NOTES + [(_CURR, 4, cur), (_ROWSB + cur, 1, b), (_o(cur, 0x34), 4, _fw(y))])
rd('note marker fields', _NOTES + [(_CURR, 4, 4), (_XBASE, 4, _fw(17.0)), (0x803B64FC, 4, _fw(-3.0)), (_OBJ + 0x346, 2, 7), (_OBJ + 0x344, 4, 0x300)])
rd('x base / depth', [(_XBASE, 4, _fw(17.0)), (0x803B64FC, 4, _fw(-3.0)), (0x803B6500, 4, _fw(2.0))])
rd('text slots / handles', [(_o(k, 6), 2, 3 + k) for k in range(11)] + [(_o(k, 4), 4, 0x100 + k) for k in range(24)] + [(_OBJ + 0x386, 2, 9)])
rd('language 2', [(0x80140BDC, 1, 2)])
