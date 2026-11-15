# gen_cases_fe10_ptrec_small.py — designed cases of the small RECORDS-screen functions (fe10_ptrec.c: setup, leave,
# page, pak counts, rows, page kind); exec'd by gen_cases_fe10_ptrec.py (helpers rc / _rcaps / _rregs).
_TRK, _KND, _NOTE, _STATI, _CTL, _NCNT = 0x803BA858, 0x803BA880, 0x803BA800, 0x803BA818, 0x803B65A4, 0x803BA830
_PAKL = 0x8012E6D8
_OBJ = 0x803B5F28
_tc = _rcaps(0x80394058)
_bases = [c for c in _tc if c in ('totals_f80394058_2', 'options_f80394058_3')] or _tc[:2]

# ---- 0x80392F28 page kind: TRACK at every range edge (< 12 / < 20 / < 24 / < 25 / < 29 / else), negative
for b in _rcaps(0x80392F28)[:1] + _bases:
    for t in (-1, 0, 11, 12, 19, 20, 23, 24, 25, 28, 29, 0x7F, -0x80):
        rc('rec_kind', b, pokes=[(_TRK, 1, t), (_KND, 4, 0x55), (0x803BA860, 1, 0x66), (0x803BA7FC, 4, 0x02030405)],
           note='TRACK %d' % t)

# ---- 0x80393004 rows from the shown controller's note count (-4..-1, 0..12) for every controller
for b in _rcaps(0x80393004)[:1] + _bases:
    for ctl in (0, 1, 3):
        for n in (-4, -1, 0, 1, 2, 3, 4, 5, 7, 8, 9, 12):
            rc('rec_rows', b, pokes=[(_CTL, 1, ctl), (_NCNT + 4 * ctl, 4, n), (0x803BA7E0, 4, 0x5A5A5A5A), (0x803BA7E4, 4, 0x5A5A5A5A),
                                     (0x803BA7E8, 4, 0x5A5A5A5A), (0x803BA7F0, 4, 0x5A5A5A5A), (0x803BA7F4, 4, 0x5A5A5A5A),
                                     (0x803BA7F8, 4, 0x5A5A5A5A)], note='controller %d notes %d' % (ctl, n))

# ---- 0x803930B8 pak counts: controller present byte, the three pak checks (stubbed answers, argument logged),
# and a fake note list (nodes at 0x807F0000.., data -> record whose +0x10 byte is the controller)
def _notes(ctls):
    p = []
    base = 0x807F0000
    for i, c in enumerate(ctls):
        node, link, data, rec = base + 0x40 * i, base + 0x40 * i + 0x10, base + 0x40 * i + 0x20, base + 0x40 * i + 0x30
        nxt = base + 0x40 * (i + 1) if i + 1 < len(ctls) else 0
        p += [(node, 4, link), (link, 4, nxt), (link + 8, 4, data), (data, 4, rec), (rec + 0x10, 1, c)]
    p += [(_PAKL + 8, 4, base if ctls else 0), (_PAKL + 0xC, 4, base + 0x40 * (len(ctls) - 1) if ctls else 0)]
    return p
_CS = ['800A1A3C:%X/1', '800A35F8:%X/1', '80094FC4:%X/1']
for b in _rcaps(0x803930B8)[:2] + _bases:
    for v in ((1, 0, 0), (0, 0, 0), (1, 1, 0), (1, 0, 1), (1, 2, 3)):
        for pres in (0, 1):
            rc('rec_counts', b, pokes=[(0x80156CF0 + 16 * c, 1, pres if c != 2 else 1) for c in range(4)] + _notes([0, 1, 0, 3, 2, 0]),
               stubs=[s % x for s, x in zip(_CS, v)], note='present %d pak answers %s' % (pres, v))
    for ctls in ([], [1], [0], [0, 0, 0], [3, 2, 1, 0, 1], [5]):
        rc('rec_counts', b, pokes=[(0x80156CF0 + 16 * c, 1, 1) for c in range(4)] + _notes(ctls),
           stubs=[s % x for s, x in zip(_CS, (1, 0, 0))], note='notes of controllers %s' % ctls)

# ---- 0x803931C0 page(a0): 0 (counts + rows run as ROM code, pak answers stubbed), 1 (TRACK >= 0x1D without a
# note -> 0 and the STATS index walked onto an offered byte, wrapping at 13), other values
for b in _rcaps(0x803931C0)[:2] + _bases:
    for a0 in (0, 2, -1):
        rc('rec_page', b, args=[a0], pokes=[(0x80156CF0 + 16 * c, 1, 1) for c in range(4)] + _notes([0, 1]) + [(0x803BA84D, 1, 1),
           (0x803BA850, 1, 1), (0x803BA854, 1, 1), (0x803BA80C, 1, 1), (0x803BA7D4, 4, 0)],
           stubs=[s % x for s, x in zip(_CS, (1, 0, 0))], note='page %d' % a0)
    for note in (0, 0x807F0000):
        for t in (0x1C, 0x1D, 0x20, -1):
            for kind in (0, 3, 5):
                for st, on in ((0, 0), (12, 0), (5, 5), (11, 3)):
                    tab = 0x803B6554 + 13 * kind
                    pk = [(_NOTE, 4, note), (_TRK, 1, t), (_KND, 4, kind), (_STATI + 4 * kind, 4, st), (0x803BA7D4, 4, 0)]
                    pk += [(tab + i, 1, 1 if i == on else 0) for i in range(13)]
                    rc('rec_page', b, args=[1], pokes=pk, note='page 1 note %X TRACK %d kind %d stat %d offered %d' % (note, t, kind, st, on))

# ---- 0x803932E4 leave: object handles (-1 skipped), the box / sound handles zero or set (callees stubbed, logged)
_LS = ['80090254/1', '800DC720/1', '800B358C/1', '800B557C/0']
for b in _rcaps(0x803932E4) + _bases:
    rc('rec_leave', b, stubs=_LS, note='leave, callees logged')
    for box, snd in ((0, 0), (0x807F0100, 0), (0, 0x807F0200), (0x807F0100, 0x807F0200)):
        pk = [(0x803B6530, 4, box), (0x803B652C, 4, snd), (0x803BA7D0, 4, 1), (0x803B6528, 1, 1)]
        pk += [(_OBJ + 0x40 * i + 4, 4, (0xFFFFFFFF if i % 3 == 0 else 0x00010000 + 0x111 * i)) for i in range(24)]
        rc('rec_leave', b, pokes=pk, stubs=_LS, note='leave box %X sound %X, mixed handles' % (box, snd))

# ---- 0x80393B3C setup: objects with / without a model handle, every text kind (the 0x42000 kinds 0..2, 7..11)
for b in _rcaps(0x80393B3C):
    for keep in (0, 1, 5, 23):
        pk = [(_OBJ + 0x40 * i + 4, 4, 0x00020000 + i if i == keep else 0xFFFFFFFF) for i in range(24)]
        rc('rec_setup', b, pokes=pk, note='setup, object %d has a model' % keep)
    for k in range(13):
        pk = [(_OBJ + 4, 4, 0xFFFFFFFF), (_OBJ, 4, k)] + [(_OBJ + 0x40 * i + 4, 4, 0x00020000) for i in range(1, 24)]
        rc('rec_setup', b, pokes=pk, note='setup, object 0 kind %d' % k)
