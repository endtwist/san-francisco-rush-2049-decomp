# gen_cases_fe10_cardraw.py — cases of the car-select UI draw callbacks (gamecore/frontend/fe10_cardraw.c);
# exec'd by gen_cases_fe10.py with its globals (case, d, out).
#
# Base states: the load10 emulator dumps of the car-select screen (dumps/load10/emu/*_car.bin.gz: c01..c12 /
# v00..v05 / v14..v18 one player, modes 0 / 4 / 5; v06..v13 battle, two players) and the front-end lane's
# fixtures/car.bin.gz. The callbacks' elements are found in each dump: the UI walker passes a0 = the 0x40-byte
# element whose +0x28 word is the callback (0x80146000..0x80148000). Designed perturbations: players, confirmed
# bytes, game mode, slide / alpha of the screen rows, element packed word / size, car index, ghost list.
import gzip as _gz, os as _os
_ROOT = _os.path.abspath(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '..', '..', '..'))
_DD = _os.environ.get('DUMPS', _os.path.join(_ROOT, 'dumps'))
CDFN = {'cd3a6c': 0x803A3A6C, 'cd3da4': 0x803A3DA4, 'cd4134': 0x803A4134, 'cd4340': 0x803A4340, 'cd44fc': 0x803A44FC}
_cd_cache = {}


def cd_load(rel):
    if rel not in _cd_cache:
        p = _os.path.join(_DD, rel) if not rel.startswith('/') else rel
        b = _gz.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
        w = b[0x400:0x404]
        if (int.from_bytes(w, 'little') >> 26) == 0x0F and (int.from_bytes(w, 'big') >> 26) != 0x0F:
            bb = bytearray(b)
            for i in range(0, len(bb) - 3, 4):
                bb[i:i + 4] = bb[i:i + 4][::-1]
            b = bytes(bb)
        _cd_cache[rel] = b
    return _cd_cache[rel]


def cd_elems(rel, fn):
    b = cd_load(rel)
    k = CDFN[fn].to_bytes(4, 'big')
    r, i = [], 0x146000
    while True:
        i = b.find(k, i, 0x148000)
        if i < 0:
            return r
        if i % 4 == 0:
            r.append(0x80000000 + i - 0x28)
        i += 4


def cd_w(rel, a, n=4):
    b = cd_load(rel)
    return int.from_bytes(b[a - 0x80000000:a - 0x80000000 + n], 'big')


# the gfx pointer 0x80149438 is 0 between frames in the captures: every case points it at a zero page
# (0x807F0000) so the display-list words the text / sprite callees append are compared too
CDL = [(0x80149438, 4, 0x807F0000)]


def cc(fn, rel, e, pokes=None, stubs=None, note=''):
    case(fn, 'fx:car', args=[e], pokes=CDL + (pokes or []), stubs=stubs, note=note)
    out[-1] = out[-1].replace(d('fx:car'), '${DUMPS}/' + rel if not rel.startswith('/') else rel, 1)


CDUMPS = ['load10/emu/%s_car.bin.gz' % r for r in
          ['c%02d' % i for i in range(1, 13)] + ['v%02d' % i for i in list(range(0, 19))]]
CDUMPS.append('../gamecore/frontend/fixtures/car.bin.gz')

# ---- as captured: every element of every callback in every dump ----------------------------------
for rel in CDUMPS:
    for fn in CDFN:
        for e in cd_elems(rel, fn):
            cc(fn, rel, e, note='as captured')


import struct as _st


def fw(x):
    return _st.unpack('>I', _st.pack('>f', x))[0]


NPL, GMODE, CONF, CARIDX, SCR = 0x8014A108, 0x8014A110, 0x803BA028, 0x803B9FD0, 0x803AF9A8
ROW = lambda p, k: SCR + 0xB00 * p + 0x40 * k
C02, V06, V14 = 'load10/emu/c02_car.bin.gz', 'load10/emu/v06_car.bin.gz', 'load10/emu/v14_car.bin.gz'
ONE = [C02, 'load10/emu/c07_car.bin.gz', V14]


def vis(p, k, slide=0.0, alpha=255):
    return [(ROW(p, k) + 8, 4, fw(slide)), (ROW(p, k) + 0x3C, 1, alpha)]


# ---- 0x803A3A6C stat-bar colour (rows 7 / 8 / 9) -------------------------------------------------
for rel in (C02, V06):
    for e in cd_elems(rel, 'cd3a6c'):
        v = cd_w(rel, e + 0x2C)
        p, k = v & 15, (v >> 16) & 0xFF
        cc('cd3a6c', rel, e, pokes=[(NPL, 2, p)], note='player gone')
        cc('cd3a6c', rel, e, pokes=[(CONF + p, 1, 1)], note='confirmed')
        cc('cd3a6c', rel, e, pokes=[(CONF + p, 1, 1), (e + 0x1A, 1, 0)], note='confirmed, shown')
        for sl, al in ((0.0, 255), (1.5, 255), (3.0, 255), (0.69813168, 255), (2.44346094, 255), (0.7, 0), (2.5, 0), (0.0, 1)):
            for hid in (0, 1):
                cc('cd3a6c', rel, e, pokes=vis(p, k, sl, al) + [(e + 0x1A, 1, hid)], note='slide %g alpha %d hidden %d' % (sl, al, hid))
for rel in ONE + [V06]:
    for e in cd_elems(rel, 'cd3a6c'):
        v = cd_w(rel, e + 0x2C)
        p, k = v & 15, (v >> 16) & 0xFF
        for car in (0, 3, 7, 12, -1):
            cc('cd3a6c', rel, e, pokes=vis(p, k) + [(CARIDX + p, 1, car), (e + 0x2C, 4, v | 0xF0000000 if car == 3 else v)],
               note='car %d' % car)
e0 = cd_elems(C02, 'cd3a6c')[0]
for k in (7, 8, 9, 6, 10, 0x47, 0x108):
    for p in (0, 1):
        for w, h in ((0x40, 0x20), (-5, -7), (7, 9), (-0x8000, 0x7FFF)):
            cc('cd3a6c', C02, e0, pokes=vis(p, k & 0xFF) + [(NPL, 2, 2), (e0 + 0x2C, 4, (k << 16) | p | 0x50), (e0 + 0x14, 2, w), (e0 + 0x16, 2, h),
                                                            (CARIDX + p, 1, 5)], note='row %X player %d size %d %d' % (k, p, w, h))

# ---- 0x803A3DA4 stat bars (rows 13 / 14) --------------------------------------------------------
for rel in (C02, V06):
    for e in cd_elems(rel, 'cd3da4'):
        v = cd_w(rel, e + 0x2C)
        p, k = (v >> 4) & 15, v >> 16
        cc('cd3da4', rel, e, pokes=[(NPL, 2, p)], note='player gone')
        cc('cd3da4', rel, e, pokes=[(CONF + p, 1, 1), (e + 0x1A, 1, 0)], note='confirmed, shown')
        for sl, al in ((0.0, 255), (1.5, 255), (3.0, 255), (1.5707963, 255), (1.5708, 255), (2.5, 0)):
            for hid in (0, 1):
                cc('cd3da4', rel, e, pokes=vis(p, k, sl, al) + [(e + 0x1A, 1, hid)], note='slide %g alpha %d hidden %d' % (sl, al, hid))
for rel in ONE + [V06]:
    for e in cd_elems(rel, 'cd3da4'):
        v = cd_w(rel, e + 0x2C)
        p, k = (v >> 4) & 15, v >> 16
        for car in (0, 4, 11, -2):
            cc('cd3da4', rel, e, pokes=vis(p, k, 3.0) + [(CARIDX + p, 1, car)], note='car %d' % car)
e0 = cd_elems(C02, 'cd3da4')[0]
for k in (0xD, 0xE, 0xF, 0xC, 0x10D):
    for r in (0, 1, 2):
        for p in (0, 1):
            for w, h in ((0x40, 0x20), (-5, -7), (7, 13), (1, -1)):
                for sl in (0.0, 3.0):
                    cc('cd3da4', C02, e0, pokes=vis(p, k, sl) + [(NPL, 2, 2), (e0 + 0x2C, 4, (k << 16) | (p << 4) | r | 0x300), (e0 + 0x14, 2, w),
                                                                (e0 + 0x16, 2, h), (CARIDX + p, 1, 6)],
                       note='row %X r %d player %d size %d %d slide %g' % (k, r, p, w, h, sl))
# the stat value extremes (f32 stats of the car table)
for st in (0.0, 0.75, 100.0, -3.5, 2.0):
    for k, base in ((0xD, 0x80111310), (0xE, 0x80111414)):
        cc('cd3da4', C02, e0, pokes=vis(0, k) + [(e0 + 0x2C, 4, (k << 16) | 1), (CARIDX, 1, 2), (base + 8, 4, fw(st))], note='row %X stat %g' % (k, st))

# ---- 0x803A4134 per-player list cells -----------------------------------------------------------
for rel in ONE + [V06]:
    for e in cd_elems(rel, 'cd4134'):
        v = cd_w(rel, e + 0x2C)
        cc('cd4134', rel, e, pokes=[(e + 0x1A, 1, 0)], note='shown flag 0')
        cc('cd4134', rel, e, pokes=[(e + 0x2C, 4, v & 0x7FFFFFFF)], note='first call')
        cc('cd4134', rel, e, pokes=[(e + 0x2C, 4, v & 0x7FFFFFFF), (CONF + ((v >> 8) & 15), 1, 1)], note='first call, confirmed')
e0 = cd_elems(C02, 'cd4134')[0]
for npl in (1, 2, 3, 4):
    for pl in (0, 1, 2, 3):
        for mode in (0, 2):
            for i, j in ((0, 0), (1, 1), (3, 2), (2, 1)):
                cc('cd4134', C02, e0, pokes=[(NPL, 2, npl), (GMODE, 4, mode), (e0 + 0x2C, 4, (pl << 8) | (i << 4) | j | 0x7F0000), (e0 + 0x16, 2, 0x43),
                                             (CONF + pl, 1, 0)], note='first call players %d p %d mode %d i %d j %d' % (npl, pl, mode, i, j))
for h in (-0x43, 0x47, 8, 0):
    cc('cd4134', C02, e0, pokes=[(e0 + 0x2C, 4, 0x11), (e0 + 0x16, 2, h)], note='first call height %d' % h)
for cf in (0, 1, 2, -1):
    for j in (0, 1):
        for tv in (0.5, 0.0, 0.01, 1.0, -3.0, 0.03):
            for w in (0x40, 3, -2):
                cc('cd4134', C02, e0, pokes=[(e0 + 0x2C, 4, 0x80000000 | 0x120 | j), (CONF + 1, 1, cf), (NPL, 2, 2), (e0 + 0x14, 2, w),
                                             (0x803BA190 + 16 + 8, 4, fw(tv)), (e0 + 0x1A, 1, 1 - (cf == 1))],
                   note='laid out conf %d j %d table %g width %d' % (cf, j, tv, w))

# ---- 0x803A4340 one-player labels ---------------------------------------------------------------
for rel in ONE + [V06]:
    e = cd_elems(rel, 'cd4340')[0]
    for npl in (0, 1, 2, 3):
        for mode in (0, 2, 6):
            for cf in (0, 1, 2):
                cc('cd4340', rel, e, pokes=[(NPL, 2, npl), (GMODE, 4, mode), (CONF, 1, cf), (CONF + 1, 1, 0)],
                   note='players %d mode %d conf %d' % (npl, mode, cf))
e = cd_elems(C02, 'cd4340')[0]

# ---- 0x803A44FC names / stat rows / ghost list / waiting text -----------------------------------
SHOWN, HUM, IDS, CNT, NGH, GH = 0x803B9B90, 0x80151AD0, 0x803BA060, 0x803BA050, 0x803BA00C, 0x8015269C


def recs(rel):
    n48 = cd_w(rel, 0x8014A118 + 0x48)
    return [(0x8014A118 + 0x4C * q + 0x48, 4, n48) for q in range(1, 4) if cd_w(rel, 0x8014A118 + 0x4C * q + 0x48) == 0]


def ids(p, lst):
    return [(IDS + 0x4C * p + 4 * i, 4, x) for i, x in enumerate(lst)] + [(CNT + 4 * p, 4, len(lst))]


GREC = [(0x807F8000, 4, 0x807F8100), (0x807F8100 + 0x20, 4, fw(83.4567)), (0x807F810A, 4, 0x41424300),
        (0x807F8010, 4, 0x807F8200), (0x807F8200 + 0x20, 4, fw(0.0)), (0x807F820A, 4, 0x5A000000)]
for rel in ONE + [V06]:
    e = cd_elems(rel, 'cd44fc')[0]
    for npl in (0, 1, 2):
        for hum in (1, 2, 3):
            cc('cd44fc', rel, e, pokes=recs(rel) + [(NPL, 2, npl), (HUM, 2, hum), (SHOWN + 4, 4, 1)], note='players %d humans %d' % (npl, hum))
    cc('cd44fc', rel, e, pokes=[(SHOWN, 4, 0), (SHOWN + 4, 4, 2)], note='not shown')
    # confirmed: waiting text, 0 / 1 / several other unconfirmed players
    for npl in (1, 2, 3, 4):
        for others in ((1, 1, 1), (0, 1, 1), (0, 0, 1), (0, 0, 0), (1, 0, 0)):
            cc('cd44fc', rel, e, pokes=recs(rel) + [(NPL, 2, npl), (CONF, 1, 1), (CONF + 1, 1, others[0]), (CONF + 2, 1, others[1]), (CONF + 3, 1, others[2]),
                                        (SHOWN, 4, 1), (SHOWN + 4, 4, 0), (SHOWN + 8, 4, 0), (SHOWN + 12, 4, 0)],
               note='confirmed players %d others %s' % (npl, others))
# stat rows: every id, visible / hidden by slide / alpha, the humans count, alpha above 0x7F
for idl in (list(range(0, 8)), list(range(8, 16)), list(range(16, 20)) + [0, 1, 2, 3], [19, 20, 0x7F, 0x100]):
    for hum in (1, 2):
        for sl in (0.0, 3.0):
            pk = ids(0, idl) + [(HUM, 2, hum)]
            for x in idl:
                if x < 0x2C:
                    pk += vis(0, x, sl, 0xC8)
            cc('cd44fc', C02, cd_elems(C02, 'cd44fc')[0], pokes=pk, note='ids %s humans %d slide %g' % (idl, hum, sl))
e = cd_elems(C02, 'cd44fc')[0]
for sl, al in ((0.0, 0), (1.5, 255), (0.05, 255), (0.0500001, 255), (1.5707963, 255), (1.58, 255), (0.06, 0), (2.0, 255), (0.04, 7)):
    cc('cd44fc', C02, e, pokes=ids(0, [0, 1, 15, 16]) + vis(0, 0, sl, al) + vis(0, 1, 0.0, 255), note='row 0 slide %g alpha %d' % (sl, al))
for n in (0, -4, 1, 2):
    cc('cd44fc', C02, e, pokes=[(CNT, 4, n)] + vis(0, 0) + vis(0, 1), note='row count %d' % n)
# ghost names 16..18 with and without a ghost record, the "%d" of 0x803B28B0
for g in (0, 1):
    pk = ids(0, [16, 17, 18, 15]) + vis(0, 16) + vis(0, 17) + vis(0, 18) + vis(0, 15) + [(0x803B28B0, 2, 4)]
    if g:
        pk += GREC + [(GH, 4, 0x807F8000), (GH + 4, 4, 0x807F8010), (GH + 8, 4, 0x807F8000)]
    else:
        pk += [(GH, 4, 0), (GH + 4, 4, 0), (GH + 8, 4, 0)]
    cc('cd44fc', C02, e, pokes=pk, note='ghost names, records %d' % g)
# mode 2: the ghost list rows (0x803BA00C + 1 entries), with / without records, 0x803AF980
for ng in (-1, 0, 1, 2, 3):
    for g in (0, 1, 2):
        for af in (0, 1):
            pk = [(GMODE, 4, 2), (NGH, 1, ng), (0x803AF980, 4, af)] + GREC
            pk += [(GH + 4 * i, 4, (0, 0x807F8000, 0x807F8010)[g] if i != 1 else (0, 0x807F8010, 0)[g]) for i in range(3)]
            cc('cd44fc', C02, e, pokes=pk, note='ghost list %d records %d AF980 %d' % (ng, g, af))
# two players (battle dump), one shown / both, the other confirmed
for sh in ((1, 1), (0, 1), (1, 0)):
    cc('cd44fc', V06, cd_elems(V06, 'cd44fc')[0], pokes=[(SHOWN, 4, sh[0]), (SHOWN + 4, 4, sh[1]), (CONF + 1, 1, 1)] + vis(1, 0) + vis(1, 1),
       note='battle shown %s, player 2 confirmed' % (sh,))

# ---- designed against the mutation survivors (dumps/fedraw/mutation_cardraw.txt) ------------------
# The captured rows 7..18 sit below the screen (y -18 .. -25): their text is clipped (0x80087110 emits
# nothing), so the value / label strings are not observable. ONS moves a row's +0x30 / +0x4F0 positions
# on screen (row 1's x / z, y -6.3), and the ghost-list / name anchor 0x803B0358 likewise.
def ons(p, k, y=-6.3):
    return [(ROW(p, k) + 0x30, 4, fw(-5.4)), (ROW(p, k) + 0x34, 4, fw(y)), (ROW(p, k) + 0x38, 4, fw(15.0)),
            (ROW(p, k) + 0x4F0, 4, fw(5.4)), (ROW(p, k) + 0x4F4, 4, fw(y)), (ROW(p, k) + 0x4F8, 4, fw(15.0))]


ANCH = [(0x803B0358, 4, fw(-3.0)), (0x803B035C, 4, fw(4.0)), (0x803B0360, 4, fw(15.0))]
e = cd_elems(C02, 'cd44fc')[0]
# every value id on screen, with distinct car-table bytes around the car index (+-1, *13 neighbours)
TBL = [0x80110E85, 0x80111049, 0x8011108D, 0x801111A9, 0x8011123D, 0x80111299, 0x80111589, 0x801115CD]
for car in (0, 2):
    for grp in ((0, 1, 2, 3), (4, 5, 6, 10), (11, 12, 15, 16), (17, 18, 7, 13)):
        pk = ids(0, list(grp)) + [(CARIDX, 1, car), (0x803B28B0, 2, 37), (0x8012E67C, 1, 1), (0x8012E67D, 1, 0), (0x8012E67B, 1, 2)]
        for t in TBL:
            for o in range(-1, 16):
                pk.append((t + o, 1, (o + 3) % 3))
        for i, x in enumerate(grp):
            pk += vis(0, x) + ons(0, x, -5.4 - 0.9 * i)
        if 16 in grp or 17 in grp:
            pk += GREC + [(GH, 4, 0x807F8000), (GH + 4, 4, 0), (GH + 8, 4, 0x807F8010)]
        cc('cd44fc', C02, e, pokes=pk, note='values on screen %s car %d' % (grp, car))
# hidden-row skips with a following visible row (the loop bound after a skip), exact rodata edges
for first in ((0x3F32B8C2, 255), (0x401C61AA, 255), (0x3F800000, 255), (0, 0)):
    for n in (1, 2, 3):
        pk = ids(0, [0, 1, 2][:n]) + [(ROW(0, 0) + 8, 4, first[0]), (ROW(0, 0) + 0x3C, 1, first[1])]
        pk += vis(0, 1) + ons(0, 1) + vis(0, 2, 0.0, 9) + ons(0, 2, -7.2) + [(IDS + 12, 4, 1)]
        cc('cd44fc', C02, e, pokes=pk, note='first row slide %08X alpha %d, %d rows' % (first + (n,)))
for sl in (0x3FC90FDB, 0x3FC90FDC, 0x3FC90FDA):
    cc('cd44fc', C02, e, pokes=ids(0, [1]) + [(ROW(0, 1) + 8, 4, sl), (ROW(0, 1) + 0x3C, 1, 255)] + ons(0, 1), note='slide word %08X (dispatch edge)' % sl)
# the car name and the ghost list anchored on screen, 1 / 2 humans, two ghosts with records
for hum in (1, 2):
    for ng in (1, 2):
        pk = ANCH + [(HUM, 2, hum), (GMODE, 4, 2), (NGH, 1, ng)] + GREC + [(GH, 4, 0x807F8000), (GH + 4, 4, 0), (GH + 8, 4, 0x807F8010)]
        cc('cd44fc', C02, e, pokes=pk, note='name / ghost list on screen humans %d ghosts %d' % (hum, ng))
        cc('cd44fc', C02, e, pokes=pk + [(0x8015269C, 4, 0), (0x801526A0, 4, 0x807F8000), (0x803AF980, 4, 1)],
           note='ghost list on screen, first slot empty, humans %d ghosts %d' % (hum, ng))
# confirmed: waiting text on screen
for npl, others in ((2, (0, 1, 1)), (3, (0, 0, 1)), (3, (1, 1, 1)), (4, (1, 0, 0))):
    cc('cd44fc', C02, e, pokes=recs(C02) + [(0x803B3048, 4, fw(-3.0)), (0x803B304C, 4, fw(2.0)), (0x803B3050, 4, fw(15.0)), (NPL, 2, npl), (CONF, 1, 1),
                                           (CONF + 1, 1, others[0]), (CONF + 2, 1, others[1]), (CONF + 3, 1, others[2]), (SHOWN + 4, 4, 0),
                                           (SHOWN + 8, 4, 0), (SHOWN + 12, 4, 0)] + [(0x801146AC + 4 * q, 4, 3 + q) for q in range(4)],
       note='waiting text on screen players %d others %s' % (npl, others))
# 0x803A3A6C / 0x803A3DA4: a later player's confirmed byte (index p, not -p), the rodata edges
for fn in ('cd3a6c', 'cd3da4'):
    e0 = cd_elems(C02, fn)[0]
    v = cd_w(C02, e0 + 0x2C)
    for p in (1, 2):
        w2 = (v & ~0xFF) | (p if fn == 'cd3a6c' else p << 4)
        k = (v >> 16) & 0xFF if fn == 'cd3a6c' else v >> 16
        for cf, cm in ((1, 0), (0, 1)):
            cc(fn, C02, e0, pokes=vis(p, k) + [(NPL, 2, 3), (e0 + 0x2C, 4, w2), (CONF + p, 1, cf), (CONF - p, 1, cm), (e0 + 0x1A, 1, 0)],
               note='player %d confirmed %d, byte at -p %d' % (p, cf, cm))
    for sl in (0.3, 0.1, 2.0):
        cc(fn, C02, e0, pokes=vis(0, (v >> 16) & 0xFF if fn == 'cd3a6c' else v >> 16, sl), note='slide %g' % sl)
e0 = cd_elems(C02, 'cd3da4')[0]
for sl, nxt in ((0x3FC90FDB, 0x40490FDB), (0x40400000, 0), (0x40400000, 0x3F000000), (0x401C61AA, 0)):
    cc('cd3da4', C02, e0, pokes=[(ROW(0, 0xD) + 8, 4, sl), (ROW(0, 0xD) + 0xC, 4, nxt), (ROW(0, 0xD) + 0x3C, 1, 255)],
       note='slide word %08X, next word %08X' % (sl, nxt))
# 0x803A4134: the laid-out words poisoned before the first call; the width column at 1 / 2 / 3
e0 = cd_elems(C02, 'cd4134')[0]
for i, j in ((0, 0), (1, 1), (2, 0)):
    cc('cd4134', C02, e0, pokes=[(e0 + 0x2C, 4, (i << 4) | j), (e0 + 0xE, 2, 0x5A5A), (e0 + 0x20, 2, 0x1234), (e0 + 0x1C, 4, 0x77777777)],
       note='first call over poisoned layout i %d j %d' % (i, j))
for c in (0, 1, 2, 3, 4):
    cc('cd4134', C02, e0, pokes=[(e0 + 0x2C, 4, 0x80000011), (e0 + 0x14, 2, 0x40), (0x803BA190 + 4, 4, fw((c + 1.5) / 64.0)), (e0 + 0x22, 2, 0x5A5A)],
       note='width column %d' % c)
