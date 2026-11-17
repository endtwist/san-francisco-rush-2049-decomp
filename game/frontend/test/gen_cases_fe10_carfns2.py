# gen_cases_fe10_carfns2.py — cases of the car-select per-frame function
# 0x8039EF08 and its overlay callees 0x80390DCC / 0x80390BC0 / 0x8039ED20 /
# 0x8039E444 / 0x80390A28 (lane fe10, references/front-end-screens.md; game/frontend/fe10_carfns2.c);
# exec'd by gen_cases_fe10.py with its globals (case, d, out).
# State: the car-select fixture (fx:car: one player, attract, mode 0, car 2,
# 13-entry car list, model slots of car 2 / 28 shown, sound records 0 / 1 in
# use) and the archived m64ctl car-select dump, plus designed perturbations.
F2_GFX = (0x8002EB70, 2, 0)
F2_NPL, F2_MODE, F2_VIEWS, F2_ATTR, F2_VENUE = 0x8014A108, 0x8014A110, 0x80151AD0, 0x80156994, 0x8014978C
F2_LEN, F2_IDX, F2_CAR, F2_CONF, F2_FRAMES = 0x803BA020, 0x803B9FD4, 0x803B9FD0, 0x803BA028, 0x803BA030
F2_ROW = 0x803B28B8
F2_KIND = lambda p, r: 0x803BA060 + 0x4C * p + 4 * r
F2_ENT = lambda p, k: 0x803B9BC8 + 0x9C * p + 12 * k
F2_SLOT = lambda c: 0x803BA2F0 + 24 * c
F2_SND = lambda i: 0x803BA230 + 12 * i
F2_IDMTX = 0x8011418C
F2_VEC = 0x807F1000            # a zero page in every dump: vector (x, y, z) for 0x80390DCC
F2_OUT = 0x807F1100


def f2f(x):
    import struct
    return struct.unpack('>I', struct.pack('>f', x))[0]


def f2_pl(n):
    """players 2..n: player 1's list (entries, length, index, car, rows)"""
    q = [(F2_NPL, 2, n)]
    for p in range(1, n):
        q += [(F2_LEN + 2 * p, 2, 13), (F2_IDX + p, 1, 0), (F2_CAR + p, 1, 2), (F2_ROW + 4 * p, 4, 0),
              (0x8014A118 + 0x4C * p + 0x48, 4, 0x80146150)]
        for k in range(13):
            q += [(F2_ENT(p, k), 4, f2f(0.5)), (F2_ENT(p, k) + 4, 4, f2f(0.4)), (F2_ENT(p, k) + 8, 4, (13 * p + k) << 16)]
        q += [(F2_KIND(p, r), 4, k) for r, k in enumerate([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11])]
    return q


# ---- 0x8039EF08 ------------------------------------------------------------------
F2_RES = '80097798:21/5'      # resource_request (sound bank) waits on a message queue: eret in mipsi; stubbed, args logged


def FR(note, *pk, stubs=(), dump='fx:car'):
    case('carfrm', dump, pokes=[F2_GFX] + list(pk), stubs=[F2_RES] + list(stubs), note=note)


FR('as captured')
FR('as captured (m64ctl dump)', dump='rdram_carselect_ds')
FR('no players', (F2_NPL, 2, 0))
FR('empty list', (F2_LEN, 2, 0))
FR('empty list, mode 2', (F2_LEN, 2, 0), (F2_MODE, 4, 2))
for idx in (0, 3, 12):
    for h in (0.0, 0.5, 0.99, 1.0, -0.2, 1.3):
        FR('index %d highlight %g' % (idx, h), (F2_IDX, 1, idx), *[(F2_ENT(0, k), 4, f2f(h)) for k in range(13)])
# heading: confirmed / turntable / spin
for fr in (0, 8, 9, 10, 12, 280):
    for hd in (0.4, 3.0, 7.0, -3.5, -9.0, 3.1415927, 15.0, -15.0):
        FR('confirmed frames %d heading %g' % (fr, hd), (F2_CONF, 1, 1), (F2_FRAMES, 4, fr), (F2_ENT(0, 0) + 4, 4, f2f(hd)),
           (F2_ENT(0, 5) + 4, 4, f2f(-hd)))
for hd in (0.4, 6.2, 6.3, 7.0, -1.0):
    FR('spin heading %g' % hd, (F2_ENT(0, 0) + 4, 4, f2f(hd)), (F2_ENT(0, 7) + 4, 4, f2f(hd + 0.1)))
# turntable (row kind 11 under the cursor): quadrant easing; 0x803B9690 (3.665 > pi) poked to reach the first quadrant
for c90 in (None, 2.0):
    for hd in (0.01, 0.5, 1.4, 2.5, 3.1, -0.01, -0.5, -1.4, -1.6, -2.5, -3.1, 4.0, -4.0, 9.0, -9.0, 13.0, -13.0, 4.67, -1.53, 1.62, 1.52):
        pk = [(F2_ROW, 4, 10), (F2_ENT(0, 0) + 4, 4, f2f(hd)), (F2_ENT(0, 1) + 4, 4, f2f(hd * 0.25))]
        if c90 is not None:
            pk.append((0x803B9690, 4, f2f(c90)))
        FR('turntable heading %g c90 %s' % (hd, c90), *pk)
# position by car % 13 == 10, views
for v in (1, 2, 4):
    FR('views %d' % v, (F2_VIEWS, 2, v))
    FR('views %d, car 10 selected' % v, (F2_VIEWS, 2, v), (F2_IDX, 1, 10))
# battle colours, 0x801164BE
for be in (0, 1):
    FR('mode 6 4BE %d' % be, (F2_MODE, 4, 6), (0x801164BE, 2, be))
FR('mode 2 (no mirror, slots 0)', (F2_MODE, 4, 2))
FR('mode 3', (F2_MODE, 4, 3))
# players
for n in (2, 3, 4):
    for mode in (0, 6):
        FR('%d players mode %d' % (n, mode), *f2_pl(n), (F2_MODE, 4, mode))
FR('2 players, player 2 confirmed', *f2_pl(2), (F2_CONF + 1, 1, 1))
FR('2 players, player 2 empty list', *f2_pl(2), (F2_LEN + 2, 2, 0))
# one player: 0x8039ED20 / 0x8039E444 flag (row kind under the cursor, player 1 confirmed)
for row in range(11):
    FR('row %d' % row, (F2_ROW, 4, row))
FR('confirmed, row 2', (F2_ROW, 4, 2), (F2_CONF, 1, 1))
FR('confirmed 2, row 2', (F2_ROW, 4, 2), (F2_CONF, 1, 2))
# mode 2 extra slots (node: +0 -> +0x28 -> +0 -> car record: +8 car, +C, +F..+11 colour, +12, +14, +15)
F2_NODE = [(0x807F2000, 4, 0x807F2010), (0x807F2010 + 0x28, 4, 0x807F2040), (0x807F2040, 4, 0x807F2060),
           (0x807F2068, 1, 4), (0x807F206C, 1, 1), (0x807F206F, 1, 0x30), (0x807F2070, 1, 0x40), (0x807F2071, 1, 0x90),
           (0x807F2072, 1, 2), (0x807F2074, 1, 25), (0x807F2075, 1, 0xF6)]
for cnt in (0, 1, 3):
    for shown in (-1, 4, 5):
        for node in (0, 1):
            pk = [(F2_MODE, 4, 2), (0x803BA00C, 1, cnt), (0x803BA01A, 2, shown & 0xFFFF), (0x803BA01C, 2, 0xFFFF), (0x803BA01E, 2, 1)]
            if node:
                pk += F2_NODE + [(0x8015269C, 4, 0x807F2000), (0x803BA0A0 + 0, 4, 0)]
            FR('mode 2 slots %d shown %d node %d' % (cnt, shown, node), *pk)

# ---- 0x80390DCC ------------------------------------------------------------------
def MD(note, args, *pk, stubs=None):
    case('carmodel', 'fx:car', args=args, pokes=[F2_GFX, (F2_VEC, 4, f2f(1.0)), (F2_VEC + 4, 4, f2f(2.0)), (F2_VEC + 8, 4, f2f(40.0))] + list(pk),
         stubs=stubs, note=note)


def MA(car=2, slot=0, r=5, g=2, b=0x1A, w=0, alpha=0x80):
    return [car, slot, r, g, b, w, F2_VEC, F2_IDMTX, alpha]


MD('car 2 shown, colour same', MA())
for slot in (0, 1, 2, 3, 5, -1):
    for views in (1, 3):
        MD('slot %d views %d' % (slot, views), MA(slot=slot), (F2_VIEWS, 2, views), (F2_SLOT(2), 1, 0))
for c in ((6, 2, 0x1A), (5, 3, 0x1A), (5, 2, 0x1B), (0x85, 2, 0x1A), (5, 0x82, 0x9A)):
    MD('colour %X %X %X' % c, MA(r=c[0], g=c[1], b=c[2]))
MD('colour stored 0x85', MA(r=0x85), (F2_SLOT(2) + 8, 1, 0x85))
for sc in (1, 2):
    MD('0x801613AB %d' % sc, MA(), (0x801613AB, 1, sc))
for attr in (0, 1):
    for venue in (-1, 0, 5, 6):
        for ty in (2, 1):
            MD('tyre attr %d venue %d stored %d' % (attr, venue, ty), MA(), (F2_ATTR, 1, attr), (F2_VENUE, 1, venue & 0xFF), (F2_SLOT(2) + 0xC, 4, ty))
for f10, f14 in ((1.0, 1.0), (1.1, 1.0), (1.0, 0.9)):
    MD('option floats %g %g' % (f10, f14), MA(), (F2_SLOT(2) + 0x10, 4, f2f(f10)), (F2_SLOT(2) + 0x14, 4, f2f(f14)))
MD('not shown', MA(slot=1), (F2_SLOT(2), 1, 0), stubs=['800B15B4/3', '800B2658/3'])
MD('hide pending', MA(), (F2_SLOT(2) + 1, 1, 1))
MD('sound off', MA(), (F2_SLOT(2) + 2, 1, 0))
for v in (0, 1):
    MD('sound playing %d' % v, MA(), stubs=['800AC898:%d/1' % v])
MD('no sound allocated (car 2: record found)', MA(), (F2_SLOT(2) + 3, 1, 0))
MD('no sound allocated car 5', MA(car=5), (F2_SLOT(5) + 3, 1, 0), stubs=['80097798:33/5'])
MD('car 28 slot 2', MA(car=28, slot=2))
MD('alpha low byte 0 (0x100)', MA(alpha=0x100))
# alpha 0: hide
MD('hide: not hidden', MA(alpha=0), (F2_SLOT(2) + 1, 1, 0))
MD('hide: hidden, handle -1', MA(car=3, alpha=0))
for ps in (0, 1):
    for sh in (0, 1):
        MD('hide: hidden, playing %d shown %d' % (ps, sh), MA(alpha=0), (F2_SLOT(2) + 1, 1, 1), (F2_SLOT(2), 1, sh),
           stubs=['800AC898:%d/1' % ps, '80390D2C/1', '80090228/2'])

# ---- 0x80390BC0 ------------------------------------------------------------------
def SN(note, car, *pk, stubs=('80097798:77/5',)):
    case('carsnd', 'fx:car', args=[car, car % 13, F2_OUT], pokes=[F2_GFX] + list(pk), stubs=list(stubs), note=note)


SN('car 2 in use', 2)
SN('car 28 in use', 28)
SN('car 2 not in use', 2, (F2_SND(0) + 4, 1, 0))
SN('car 28 not in use, also in 5', 28, (F2_SND(1) + 4, 1, 0), (F2_SND(5) + 5, 1, 28))
SN('car 5 new', 5)
SN('car 5 new, first free 9', 5, *[(F2_SND(i) + 5, 1, 40 + i) for i in range(2, 9)])
SN('car 5 table full', 5, *[(F2_SND(i) + 5, 1, 40 + i) for i in range(2, 16)])
SN('car 5 in record 15', 5, (F2_SND(15) + 5, 1, 5), (F2_SND(15) + 4, 1, 1))
SN('car -3 (lb sign)', -3 & 0xFFFF, (F2_SND(4) + 5, 1, 0xFD))
SN('car 0x105 (s16)', 0x10005)

# ---- 0x8039ED20 ------------------------------------------------------------------
for flag in (0, 1, 2):
    for car in (2, 5, 0):
        case('cartint', 'fx:car', args=[flag], pokes=[F2_GFX, (F2_CAR, 1, car)], note='flag %d car %d' % (flag, car))
case('cartint', 'fx:car', args=[1], pokes=[F2_GFX, (0x80139320 + 64 * 7, 4, 0)], note='car 7 no model')

# ---- 0x8039E444 ------------------------------------------------------------------
def ST(note, *pk, s6=0, stubs=None, ports=None):
    case('carstats', 'fx:car', args=[s6], pokes=[F2_GFX] + list(pk), stubs=stubs, note=note, ports=ports)


ST('as captured (row 0: bars released)')
ST('2 players', (F2_NPL, 2, 2), (F2_ROW, 4, 2))
ST('mode 2', (F2_MODE, 4, 2), (F2_ROW, 4, 2))
ST('confirmed', (F2_CONF, 1, 1), (F2_ROW, 4, 2))
for row in range(11):
    ST('row %d' % row, (F2_ROW, 4, row))
ST('row 6, bars present', (F2_ROW, 4, 6), *[(0x803B2618 + 0x34 * i, 2, i + 0x30) for i in range(0, 11, 2)], stubs=['800A7AE4/2'])
ST('row 2, header object 5', (F2_ROW, 4, 2), (0x803B25C8, 4, 5))
# references/race-rules.md: the header object 0x803B25C8 is the v0 of 0x800AB70C (scene_node_create_for_views), the bar texts the v0 of 0x8008E398
# (sign_extend_call). The lines above run both as ROM code; these run them as their PRODUCTION ports (port=), so the
# return each port gives its caller is checked. Before the scene_node_create_for_views override (ret 'v') the header became 0.
for row in (1, 2, 3, 4, 5):
    ST('row %d, production scene_node_create_for_views' % row, (F2_ROW, 4, row), ports=['800AB70C'])
ST('row 2, production scene_node_create_for_views + sign_extend_call', (F2_ROW, 4, 2), ports=['800AB70C', '8008E398'])
ST('row 3, production ports, header object 5 (record +8 written)', (F2_ROW, 4, 3), (0x803B25C8, 4, 5), ports=['800AB70C', '8008E398'])
for fv in (-0.5, 0.0, 0.25, 1.0):
    ST('row 3, 0x800BEA30 = %g' % fv, (F2_ROW, 4, 3), (0x8017A630, 4, f2f(fv)))
ST('row 1, views 2', (F2_ROW, 4, 1), (F2_VIEWS, 2, 2))
ST('row 4, bar kinds 5 / 0xFFFF', (F2_ROW, 4, 4), (0x803B2600, 2, 5), (0x803B2604, 2, 0xFFFF), (0x803B2610, 2, 7))
for row in (1, 4):
    ST('row %d, negative option bytes' % row, (F2_ROW, 4, row), (0x8011119C + 0xD + 2, 1, 0xFB), (0x80110E78 + 0xD + 2, 1, 0xFF))   # remainders -1: text "0" (a "-" sign makes the ROM text code spin)
ST('row 2, values unchanged', (F2_ROW, 4, 2), *[(t + 0xD + 2, 1, 0) for t in (0x80111080, 0x80111230, 0x8011103C, 0x8011119C, 0x80110E78)],
   *[(0x803B2618 + 0x34 * i + 2, 2, 0) for i in range(11)])
ST('row 2, bars present', (F2_ROW, 4, 2), *[(0x803B2618 + 0x34 * i, 2, i + 0x30) for i in range(0, 11, 2)], stubs=['80090254/1'])

# ---- 0x80390A28 ------------------------------------------------------------------
def WH(note, car, slot, *pk):
    case('carwheels', 'fx:car', args=[car, slot], pokes=[F2_GFX] + list(pk), note=note)


for car, slot in ((2, 0), (28, 2), (2, 1), (0x10002, 0x30000)):
    WH('car %X slot %X' % (car, slot), car, slot)
    for f0, f1 in ((1.0, 1.0), (1.25, 0.8), (1.0, 1.5), (0.5, 1.0)):
        sl = slot & 0xFFFF
        WH('car %X slot %X options %g %g' % (car, slot, f0, f1), car, slot, (0x801112DC + 0x34 + 52 * sl + 4 * ((car & 0xFFFF) % 13), 4, f2f(f0)),
           (0x801113E0 + 0x34 + 52 * sl + 4 * ((car & 0xFFFF) % 13), 4, f2f(f1)))
for row in (1, 4):
    ST('row %d, negative option bytes, remainder 0' % row, (F2_ROW, 4, row), (0x8011119C + 0xD + 2, 1, 0xFC), (0x80110E78 + 0xD + 2, 1, 0xFE))

# ---- stale-value / argument cases (mutation) ---------------------------------------
import gzip as _gz, os as _os, struct as _st
_F2D = _gz.open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), '..', 'fixtures', 'car.bin.gz')).read()
if _F2D[0x400:0x404] == bytes.fromhex('3C088003')[::-1]:
    _b = bytearray(_F2D)
    for _i in range(0, len(_b) - 3, 4):
        _b[_i:_i + 4] = _b[_i:_i + 4][::-1]
    _F2D = bytes(_b)
f2w = lambda a: _st.unpack('>I', _F2D[a & 0x7FFFFF:(a & 0x7FFFFF) + 4])[0]
F2_DCC = '80390DCC/6'          # 0x80390DCC itself stubbed: its arguments a0..a3, sp+0x10, sp+0x14 logged
FR('model calls logged', stubs=[F2_DCC])
FR('model calls logged, mode 6', (F2_MODE, 4, 6), stubs=[F2_DCC])
FR('model calls logged, 2 players', *f2_pl(2), stubs=[F2_DCC])
FR('model calls logged, 2 players mode 6', *f2_pl(2), (F2_MODE, 4, 6), stubs=[F2_DCC])
FR('model calls logged, views 2, car 10 selected', (F2_VIEWS, 2, 2), (F2_IDX, 1, 10), stubs=[F2_DCC])
for shown in (-1, 4, 5, 6):
    for node in (0, 1):
        pk = [(F2_MODE, 4, 2), (0x803BA00C, 1, 3), (0x803BA01A, 2, shown & 0xFFFF), (0x803BA01C, 2, 3), (0x803BA01E, 2, 0xFFFF),
              (0x80152698 + 12, 4, 0x807F2000)] + F2_NODE   # slot 3 always has a car (a node without one faults in the ROM too)
        if node:
            pk += [(0x8015269C, 4, 0x807F2000)]
        FR('mode 2 logged shown %d node %d' % (shown, node), *pk, *[(F2_ENT(k, j) + 9, 1, 13 * k + j) for k in (1, 2, 3) for j in range(13)],
           stubs=[F2_DCC])
FR('confirmed frames 8, 0x803B9688 = 1.0', (F2_CONF, 1, 1), (F2_FRAMES, 4, 8), (0x803B9688, 4, f2f(1.0)))
FR('confirmed frames 9, 0x803B9688 = 1.0', (F2_CONF, 1, 1), (F2_FRAMES, 4, 9), (0x803B9688, 4, f2f(1.0)))
FR('after 0x8039E444: wrap constants poked', (F2_ROW, 4, 10), (0x803B96EC, 4, f2f(1.0)), (0x803B96F0, 4, f2f(0.5)), (0x803B96F4, 4, f2f(-0.5)),
   *f2_pl(1))
for lang in (2, 3):
    ST('row 2, language %d' % lang, (F2_ROW, 4, 2), (0x80140BDC, 1, lang))
ST('row 2, values unchanged, stale offsets', (F2_ROW, 4, 2), *[(t + 0xD + 2, 1, 0) for t in (0x80111080, 0x80111230, 0x8011103C, 0x8011119C, 0x80110E78)],
   *[(0x803B2618 + 0x34 * i + 2, 2, 0) for i in range(11)], *[(0x803B2618 + 0x34 * i + o, 4, f2f(7.0)) for i in range(11) for o in (0x28, 0x2C, 0x30)])
# wheels: the wheel table of car 2 redirected to a designed one
WH('car 2, wheel table redirected', 2, 0, (0x80110D08 + 8, 4, 0x807F3000), *[(0x807F3070 + 4 * i, 4, f2f(0.5 * i - 1.0)) for i in range(12)])
WH('car 28 slot 2, wheel table redirected', 28, 2, (0x80110D08 + 8, 4, 0x807F3000), *[(0x807F3070 + 4 * i, 4, f2f(0.25 * i + 3.0)) for i in range(12)])
# model: stale record words / flags
_M2 = 0x80139320 + 64 * 2
MD('hide: playing, shown, record words stale', MA(alpha=0), (F2_SLOT(2) + 1, 1, 1), *[(_M2 + o, 4, 0x11111111) for o in range(4, 0x2C, 4)],
   stubs=['800AC898:1/1', '80390D2C/1', '80090228/2'])
_MD2 = f2w(_M2)
MD('flags of model %d stale' % _MD2, MA(), (0x8012E700 + 68 * _MD2, 4, 0xFFFFFFFF), (0x8012E704 + 68 * _MD2, 4, 0x12345678))
MD('model calls logged (not shown)', MA(slot=1), (F2_SLOT(2), 1, 0), stubs=['800B15B4/3', '800B2658/3', '8008B0D8/3', '8008AE8C/3', '80390A28/1c'])
MD('model calls logged (hide pending, colour)', MA(r=7), (F2_SLOT(2) + 1, 1, 1), (0x801613AB, 1, 2), stubs=['8008B0D8/3', '800B10D4/6', '8008D870/3'])
for attr, venue in ((0, 3), (0, 6), (1, 3)):
    MD('tyre logged attr %d venue %d' % (attr, venue), MA(), (F2_ATTR, 1, attr), (F2_VENUE, 1, venue), (F2_SLOT(2) + 0xC, 4, 7), stubs=['8008D870/3'])
MD('option floats changed, logged', MA(), (F2_SLOT(2) + 0x10, 4, f2f(1.5)), stubs=['80390A28/1c', '8008D870/3'])
MD('show: sound on, logged', MA(), (F2_SLOT(2) + 2, 1, 0), stubs=['800B2828/3'])
# sound records: beyond record 15 (the model slots 0x803BA2F0..) and a car-0 record before the free one
SN('car 5, model slot 0 bytes look like a record of car 5', 5, (0x803BA2F4, 1, 1), (0x803BA2F5, 1, 5))
SN('car 5, record 2 = car 0 (not free)', 5, (F2_SND(2) + 5, 1, 0))
SN('car 5 new, logged', 5, stubs=('80097798:77/5', '800BB02C/3'))
SN('car 0x10005 new, logged', 0x10005, stubs=('80097798:77/5', '800BB02C/3'))

# ---- 0x80390D2C fe_car_snd_release (lane lead, after the group's report): the record search,
# the resident wait (0x800AC898 stubbed: 1 = resident; the wait loop itself needs a mid-call change),
# release + stat calls logged, the record reset; s16 sign of the car argument
def snd_recs(cars, handles=None):
    q = []
    for k, c in enumerate(cars):
        r = 0x803BA230 + 12 * k
        q += [(r, 4, (handles[k] if handles else 0x00100000 + k)), (r + 4, 1, 1), (r + 5, 1, c & 0xFF)]
    return q
SNDSTUB = ['800AC898:1/1', '80096130/1', '800FE4AC/1']
ALLM1 = [-1] * 16
for car, k in ((0, 0), (3, 5), (12, 15), (7, -1), (-1, 2)):
    cars = list(ALLM1)
    if k >= 0: cars[k] = car
    case('carsndrel', 'fx:car', args=[car], pokes=snd_recs(cars), stubs=SNDSTUB, note='snd release car %d at record %d' % (car, k))
cars = list(ALLM1); cars[2] = 4; cars[9] = 4
case('carsndrel', 'fx:car', args=[4], pokes=snd_recs(cars), stubs=SNDSTUB, note='snd release: first of two matches')
case('carsndrel', 'fx:car', args=[0x10004], pokes=snd_recs([4] + ALLM1[1:]), stubs=SNDSTUB, note='snd release: (s16) of a0')
case('carsndrel', 'fx:car', args=[0x8004], pokes=snd_recs([4] + ALLM1[1:]), stubs=SNDSTUB, note='snd release: negative s16, no match')
case('carsndrel', 'fx:car', args=[0x0004], pokes=snd_recs([4] + ALLM1[1:]), stubs=['800AC898:1/1', '80096130/1'], note='snd release: stat_race_end as ROM code')
