# gen_cases_fe10_carfns1.py — cases of the car-select statics of fe10_carfns1.c
# (lane fe10, references/front-end-screens.md); exec'd by gen_cases_fe10.py with its globals (case, d, out).
# State: the car-select fixture (fx:car: one player, attract, mode 0, venue 0)
# plus designed perturbations; fake ghost lists live at 0x807F0000.. (nodes)
# / 0x807F1000.. (data records), a page that is zero in the fixture.
# Callees mipsi cannot run on a fake list (0x800CC804 reads the node's
# record) are stubbed on both sides with their arguments logged.
import struct as _st1
F1 = lambda x: _st1.unpack('>I', _st1.pack('>f', x))[0]
G1_GFX = (0x8002EB70, 2, 0)
G1_MODE, G1_NPL, G1_ATTR, G1_VENUE, G1_2570 = 0x8014A110, 0x8014A108, 0x80156994, 0x8014978C, 0x80152570
G1_PROF = 0x801391F8                  # player 1's profile record in the fixture (name "PLAYER 1", +0xC / +0x10 = 0)
G1_NAME = 0x504C415945522031          # "PLAYER 1"
G1_OTHER = 0x47484F5354000000         # "GHOST"
G1_N = lambda i: 0x807F0000 + 0x10 * i
G1_D = lambda i: 0x807F1000 + 0x40 * i
G1_TAB = 0x807F0800                   # slot table base (0x803BA010) of the designed cases
G1_TD = lambda j: 0x807F1800 + 0x40 * j
G1_MVP = 0x807F3000                  # +4 of a record 0x800CC804 rejects: -> 0x807F3010 (+0x48 = 0)
G1_MVST = ['800CBE08/1', '800A2990/3']   # the real 0x800CC804's callees (allocator / model): stubbed


def g1_rec(a, nxt, venue=0, f70=0, mine=1, k18=0, k1c=0, t=1.0, f4=0, f24=1, f28=1, mv=None):
    if mv is not None:                # the real 0x800CC804: +0x28 != 0 and +4 == 0 -> 1; +0x28 == 0 and +4 -> ... +0x48 == 0 -> 0
        f28, f4 = (1, 0) if mv else (0, G1_MVP)
    return [(G1_MVP, 4, G1_MVP + 0x10)] * (mv == 0) + [(a, 4, nxt), (a + 4, 4, f4), (a + 8, 1, venue), (a + 9, 1, f70), (a + 0xA, 8, G1_NAME if mine else G1_OTHER),
            (a + 0x12, 1, 0), (a + 0x18, 4, k18), (a + 0x1C, 4, k1c), (a + 0x20, 4, F1(t)), (a + 0x24, 4, f24), (a + 0x28, 4, f28)]


def g1_list(recs, tab=None):
    """recs: list of dicts (g1_rec keywords) chained from the head 0x80152028;
    tab: three dicts for the slot table entries (None: the fixture's table)"""
    q = [(0x80152028, 4, G1_N(0) if recs else 0)]
    for i, r in enumerate(recs):
        q += [(G1_N(i), 4, G1_D(i))] + g1_rec(G1_D(i), G1_N(i + 1) if i + 1 < len(recs) else 0, **r)
    if tab is not None:
        q.append((0x803BA010, 4, G1_TAB))
        for j, r in enumerate(tab):
            q += [(G1_TAB + 4 * j, 4, G1_TD(j))] + g1_rec(G1_TD(j), 0, **r)
    return q


# ---- 0x8039D05C leave ----------------------------------------------------------------
G1_LST = ['800A4AC4/1', '800DC720/1', '80090254/1', '800B358C/1', '80091C04/1']
case('car_leave', 'fx:car', pokes=[G1_GFX], note='as captured, gfx 0')
for attr in (0, 1):
    for venue in (0, 5, 6, 0x12):
        case('car_leave', 'fx:car', pokes=[G1_GFX, (G1_ATTR, 1, attr), (G1_VENUE, 1, venue)], stubs=G1_LST,
             note='attract %d venue %d' % (attr, venue))
for n in (0, 1, 2, 3, 4):
    for mix in (0, 1):
        pk = [G1_GFX, (G1_NPL, 2, n)]
        if mix:
            pk += [(0x803B9FC0, 4, 0), (0x803B9FC8, 4, 0), (0x803B28AC, 4, 0), (0x803B25CC, 4, 0xFFFFFFFF), (0x803B25D0, 4, 0x18005),
                   (0x803B25D4, 4, 0x7), (0x803B25C8, 4, 0x28003), (0x803B2618 + 0x34, 2, 0x12), (0x803B2618 + 0x34 * 10, 2, 0x8001),
                   (0x803AF9A8 + 4, 4, 0xFFFFFFFF), (0x803AF9A8 + 0xB00 + 0x44, 4, 0x5), (0x803AF9A8 + 0x1600 + 0xAC4, 4, 0x10007),
                   (0x803BA1D4, 4, 0x55)]
        case('car_leave', 'fx:car', pokes=pk, stubs=G1_LST, note='players %d mix %d' % (n, mix))
case('car_leave', 'fx:car', pokes=[G1_GFX, (G1_NPL, 2, 0xFFFF)], stubs=G1_LST, note='players -1')

# ---- 0x803A0498 ghost slots ------------------------------------------------------------
G1_MIVG1, G1_MIVG0 = '800CC804:1/1', '800CC804:0/1'
G1_GST = ['800CBE8C/1']


def gh(note, recs, tab=None, pk=(), mode=2, attr=1, sel=0, mivg=1, extra=()):
    """mivg 1 / 0: 0x800CC804 stubbed with that value; None: the real one (per record mv=)"""
    q = [G1_GFX, (G1_MODE, 4, mode), (G1_ATTR, 1, attr), (0x801426EC, 1, sel)] + g1_list(recs, tab) + list(pk)
    st = G1_MVST if mivg is None else [G1_MIVG1 if mivg else G1_MIVG0]
    case('car_ghosts', 'fx:car', pokes=q, stubs=st + G1_GST + list(extra), note=note)


case('car_ghosts', 'fx:car', pokes=[(0x803BA018, 2, 0x1234)], note='as captured (mode 0)')
for mode in (0, 1, 3, 6):
    gh('mode %d' % mode, [dict(t=1.0)], mode=mode)
T5 = [3.0, 1.0, 4.0, 1.5, 9.0]
for sel in (0, 1):
    for mivg in (0, 1):
        for attr in (0, 1):
            gh('empty sel %d mivg %d attr %d' % (sel, mivg, attr), [], sel=sel, mivg=mivg, attr=attr)
            gh('5 others sel %d mivg %d attr %d' % (sel, mivg, attr), [dict(t=x, mine=0) for x in T5], sel=sel, mivg=mivg, attr=attr)
        for n in (1, 2, 3, 4):
            for order in (1, -1):
                ts = [1.0 + k for k in range(n)][::order]
                gh('%d others order %d sel %d mivg %d' % (n, order, sel, mivg), [dict(t=x, mine=0) for x in ts], sel=sel, mivg=mivg)
        # venue / 0x80152570 filters, the slot table (+0x28, venue)
        recs = [dict(t=2.0, mine=0), dict(t=1.0, venue=3, mine=0), dict(t=0.5, f70=1, mine=0), dict(t=3.0, mine=0)]
        tab = [dict(t=0.7, mine=0), dict(t=2.5, f28=0, mine=0), dict(t=4.0, venue=1, mine=0)]
        gh('filters sel %d mivg %d' % (sel, mivg), recs, tab, sel=sel, mivg=mivg)
        gh('filters 2570 sel %d mivg %d' % (sel, mivg), recs, tab, pk=[(G1_2570, 1, 1)], sel=sel, mivg=mivg)
        tab2 = [dict(t=0.7, mine=0), dict(t=2.5, mine=0), dict(t=1.2, f70=1, mine=0)]
        gh('table only sel %d mivg %d' % (sel, mivg), [], tab2, sel=sel, mivg=mivg)
        gh('table + list sel %d mivg %d' % (sel, mivg), [dict(t=x, mine=0) for x in (2.0, 0.1, 5.0)], tab2, sel=sel, mivg=mivg)
        gh('table 3 others sel %d mivg %d' % (sel, mivg), [dict(t=x, mine=0) for x in (2.0, 0.1, 5.0, 0.3)],
           [dict(t=x, mine=0) for x in (0.2, 7.0, 3.0)], sel=sel, mivg=mivg)
# own records: the best and its neighbours
for attr in (0, 1):
    for mivg in (0, 1):
        for ts in ((5.0, 1.0, 2.0, 3.0, 4.0, 6.0, 7.0, 8.0), (5.0, 8.0, 7.0, 6.0, 4.0, 3.0, 2.0, 1.0), (5.0, 4.0, 6.0, 3.0, 7.0, 2.0, 8.0),
                   (5.0, 2.0, 4.0, 1.0, 3.0, 8.0, 6.0, 9.0, 7.0), (5.0,), (5.0, 5.0, 4.5)):
            recs = [dict(t=ts[0])] + [dict(t=x, mine=0) for x in ts[1:]]
            gh('own %s attr %d mivg %d' % (ts, attr, mivg), recs, attr=attr, mivg=mivg)
        # the best among several own records (time, name, +0x18, +0x1C)
        recs = [dict(t=6.0), dict(t=3.0), dict(t=1.0, k18=1), dict(t=1.0, k1c=1), dict(t=0.5, mine=0), dict(t=4.0), dict(t=2.0, venue=2),
                dict(t=9.0, mine=0)]
        gh('several own attr %d mivg %d' % (attr, mivg), recs, attr=attr, mivg=mivg)
        tab = [dict(t=2.5), dict(t=1.5, f28=0), dict(t=8.0, mine=0)]
        gh('own in table attr %d mivg %d' % (attr, mivg), [dict(t=3.0, mine=0), dict(t=0.4, mine=0), dict(t=5.0)], tab, attr=attr, mivg=mivg)
        tab = [dict(t=0.2), dict(t=9.5, mine=0), dict(t=0.1, mine=0)]
        gh('own table best attr %d mivg %d' % (attr, mivg), [dict(t=3.0, mine=0), dict(t=0.4), dict(t=5.0, mine=0), dict(t=0.15, mine=0)], tab,
           attr=attr, mivg=mivg)
        tab = [dict(t=x, mine=0) for x in (0.05, 0.3, 9.0)]
        gh('own, table neighbours attr %d mivg %d' % (attr, mivg), [dict(t=0.6), dict(t=0.25, mine=0), dict(t=0.9, mine=0)], tab, attr=attr, mivg=mivg)
        tab = [dict(t=x, mine=0) for x in (0.3, 0.05, 0.9)]
        gh('own, table neighbours 2 attr %d mivg %d' % (attr, mivg), [dict(t=0.6), dict(t=0.25, mine=0), dict(t=0.7, mine=0), dict(t=0.1, mine=0), dict(t=2.0, mine=0)],
           tab, attr=attr, mivg=mivg)
# the table's own records (+0x18 / +0x1C mismatch, slower than the list's best), empty list with an own table record
tab = [dict(t=0.5, k18=1), dict(t=0.4, k1c=1), dict(t=3.0)]
gh('own table mismatches', [dict(t=2.0), dict(t=4.0, mine=0)], tab)
gh('own only in table, empty list', [], [dict(t=2.0), dict(t=1.0, mine=0), dict(t=3.0, mine=0)])
gh('own, list 2570 / venue mismatch', [dict(t=2.0), dict(t=1.0, mine=0, f70=1), dict(t=3.0, mine=0, venue=4), dict(t=1.5, mine=0)])
gh('own, table venue / 2570 mismatch', [dict(t=2.0), dict(t=1.0, mine=0)], [dict(t=1.5, mine=0, venue=4), dict(t=1.2, mine=0, f70=1), dict(t=1.7, mine=0)])
gh('own, table faster first', [dict(t=2.0), dict(t=3.0, mine=0)], [dict(t=1.5, mine=0), dict(t=1.7, mine=0), dict(t=1.2, mine=0)])
gh('own, table slower', [dict(t=2.0), dict(t=1.0, mine=0)], [dict(t=3.5, mine=0), dict(t=2.7, mine=0), dict(t=4.2, mine=0)])
gh('own, table slower 2', [dict(t=2.0), dict(t=3.0, mine=0), dict(t=2.5, mine=0)], [dict(t=3.5, mine=0), dict(t=2.2, mine=0), dict(t=2.7, mine=0)])
gh('own fastest, 2 slower', [dict(t=0.5), dict(t=3.0, mine=0), dict(t=2.0, mine=0)])
gh('own fastest, 3 slower', [dict(t=0.5), dict(t=3.0, mine=0), dict(t=2.0, mine=0), dict(t=1.0, mine=0)])
gh('own fastest, 1 slower, 1 faster in table', [dict(t=0.5), dict(t=3.0, mine=0)], [dict(t=0.2, mine=0), dict(t=4.0, mine=0), dict(t=5.0, mine=0)])
# sel 1: a table record behind both list records (slot 3)
gh('sel table to slot 3', [dict(t=1.0, mine=0), dict(t=2.0, mine=0)], [dict(t=3.0, mine=0), dict(t=0.5, mine=0, f28=0), dict(t=4.0, mine=0)], sel=1)
gh('sel table to slots', [dict(t=1.0, mine=0), dict(t=2.0, mine=0), dict(t=2.5, mine=0)], [dict(t=3.0, mine=0), dict(t=0.5, mine=0), dict(t=1.5, mine=0)], sel=1)
# the real 0x800CC804 (records it rejects / accepts in one list)
for attr in (0, 1):
    for sel in (0, 1):
        gh('real mivg sel %d attr %d' % (sel, attr), [dict(t=x, mine=0, mv=k & 1) for k, x in enumerate((3.0, 1.0, 2.0, 0.5, 4.0, 1.5))], sel=sel, attr=attr, mivg=None)
        gh('real mivg own sel %d attr %d' % (sel, attr), [dict(t=5.0, mv=1)] + [dict(t=x, mine=0, mv=k & 1) for k, x in enumerate((1.0, 2.0, 3.0, 4.0, 6.0, 7.0, 8.0, 9.0))],
           sel=sel, attr=attr, mivg=None)
        gh('real mivg own 2 sel %d attr %d' % (sel, attr), [dict(t=5.0, mv=1)] + [dict(t=x, mine=0, mv=(k >> 1) & 1) for k, x in enumerate((4.0, 3.0, 4.5, 2.0, 6.0, 7.0, 5.5, 9.0))],
           sel=sel, attr=attr, mivg=None)
        gh('real mivg own 3 sel %d attr %d' % (sel, attr), [dict(t=5.0, mv=1)] + [dict(t=x, mine=0, mv=1 - ((k >> 1) & 1)) for k, x in enumerate((4.0, 3.0, 4.5, 2.0, 6.0, 7.0, 5.5, 9.0))],
           sel=sel, attr=attr, mivg=None)
        gh('real mivg own rejected sel %d' % sel, [dict(t=5.0, mv=0), dict(t=6.0, mv=1), dict(t=4.0, mine=0, mv=1)], sel=sel, attr=attr, mivg=None)
# equal times: a record as fast as the nearest faster neighbour falls to the second one
gh('real mivg, equal to nearest faster', [dict(t=5.0, mv=1), dict(t=3.0, mine=0, mv=1), dict(t=4.0, mine=0, mv=1), dict(t=4.0, mine=0, mv=0),
                                          dict(t=6.0, mine=0, mv=1), dict(t=7.0, mine=0, mv=1), dict(t=7.0, mine=0, mv=0)], mivg=None)
gh('table equal to nearest faster', [dict(t=5.0), dict(t=3.0, mine=0), dict(t=4.0, mine=0), dict(t=6.0, mine=0), dict(t=7.0, mine=0)],
   [dict(t=4.0, mine=0), dict(t=7.0, mine=0), dict(t=4.0, mine=0)], attr=0)
# the slot table at the top of the address space (its three entries wrap past 0: the end test fails at once)
gh('sel 1, table base wraps', [dict(t=1.0, mine=0)], pk=[(0x803BA010, 4, 0xFFFFFFF8)], sel=1)
gh('own, 8008AD04 says 1', [dict(t=1.0), dict(t=2.0, mine=0)], extra=['8008AD04:1/2'])

# ---- 0x8039D300 colour products ------------------------------------------------------------
for p in range(4):
    for car in (0, 2, 12):
        pk = [(0x803B9FD0 + p, 1, car)]
        for k, tb in enumerate((0x80110E85, 0x80111049, 0x8011108D, 0x801111A9, 0x8011123D)):
            pk.append((tb + 13 * p + car, 1, (p + k + car) % 4))
        case('car_d300', 'fx:car', args=[p], pokes=pk, note='player %d car %d' % (p, car))
case('car_d300', 'fx:car', args=[0], pokes=[(0x80110E85 + 2, 1, 0xFF), (0x8011123D + 2, 1, 0x7F)], note='negative / large option byte')

# ---- 0x8039D494 row kind offered -------------------------------------------------------------
for k in list(range(20)) + [0x40, 0xFFFFFFFF]:
    case('car_d494', 'fx:car', args=[k, 0], note='kind %X as captured' % k)
    for attr in (0, 1):
        for mode in (0, 2, 6):
            for f980 in (0, 1):
                case('car_d494', 'fx:car', args=[k, 1], pokes=[(G1_ATTR, 1, attr), (G1_MODE, 4, mode), (0x803AF980, 4, f980), (0x803B9FD1, 1, 2)],
                     note='kind %X attract %d mode %d 980 %d' % (k, attr, mode, f980))
for k in (13, 14):
    case('car_d494', 'fx:car', args=[k, 0], pokes=[(0x801407D0, 1, 1)], note='kind %d 7D0 set' % k)
for venue in (-1, 0, 5, 6):
    case('car_d494', 'fx:car', args=[11, 0], pokes=[(G1_ATTR, 1, 0), (G1_VENUE, 1, venue)], note='kind 11 venue %d' % venue)
for k in (7, 8, 9):
    for f164 in (0, 1):
        for car in (2, 1, 12):
            case('car_d494', 'fx:car', args=[k, 0], pokes=[(G1_MODE, 4, 6), (0x801164BE, 2, f164), (0x803B9FD0, 1, car)],
                 note='kind %d mode 6 164BE %d car %d' % (k, f164, car))
    for flags in (0, 1, 2, 4, 7, 6, 5, 3):
        case('car_d494', 'fx:car', args=[k, 0], pokes=[(0x803B3022, 1, flags)], note='kind %d car flags %d' % (k, flags))
for k in (0x10, 0x11, 0x12):
    for mode in (1, 2, 3):
        case('car_d494', 'fx:car', args=[k, 0], pokes=[(G1_MODE, 4, mode), (0x803AF980, 4, 1)], note='kind %X mode %d 980 1' % (k, mode))

# ---- 0x8039E3BC the row-kind list (player in t4) -----------------------------------------------
for p in range(4):
    for attr, mode, f980, f7d0 in ((1, 0, 0, 0), (0, 2, 1, 1), (0, 6, 0, 1), (1, 2, 1, 0), (0, 6, 1, 1)):
        case('car_e3bc', 'fx:car', args=[p], pokes=[(G1_ATTR, 1, attr), (G1_MODE, 4, mode), (0x803AF980, 4, f980), (0x801407D0, 1, f7d0),
                                                     (0x803BA050 + 4 * p, 4, 0x77)],
             note='player %d attract %d mode %d 980 %d 7D0 %d' % (p, attr, mode, f980, f7d0))

# ---- 0x8039FF04 the player's objects / matrices (player at the caller's sp+0) ----------------------
G1_OBJ = lambda p, i: 0x803AF9A8 + 0xB00 * p + 0x40 * i
for p in (0, 1):
    for f1ad0, f3060 in ((1, 2.0), (2, 2.0), (3, 0.5), (0, 1.0)):
        for mode in (0, 2):
            pk = [(0x80151AD0, 2, f1ad0), (0x803B3060, 4, F1(f3060)), (G1_MODE, 4, mode)]
            if p == 0:
                pk += [(G1_OBJ(0, i) + 4, 4, 0xFFFFFFFF) for i in (0, 19, 38, 39, 41)]
            case('car_ff04', 'fx:car', args=[p], pokes=pk, note='player %d 1AD0 %d 3060 %g mode %d' % (p, f1ad0, f3060, mode))
for kind in (0, 1, 2, 3, 4, 6):
    case('car_ff04', 'fx:car', args=[0], pokes=[(G1_OBJ(0, 5), 4, kind), (G1_OBJ(0, 5) + 4, 4, 0xFFFFFFFF)], note='one object kind %d' % kind)
case('car_ff04', 'fx:car', args=[0x100], note='player word 0x100 (the byte at +3 is 0)')
case('car_ff04', 'fx:car', args=[0x201], pokes=[(0x80140BDC, 1, 2)], note='player word 0x201, language 2')

# ---- 0x8039E200 the list cursor (s1 = cursor, s2 = step) ------------------------------------------
G1_E2SC = {
    'all': ([dict()] * 4, [dict()] * 3),
    'mixed': ([dict(venue=3), dict(f24=0), dict(f4=1), dict()], [dict(f70=1), dict(f4=1, f24=0), dict()]),
    'none': ([dict(venue=3)] * 4, [dict(venue=2), dict(f70=1), dict(f24=0)]),
}
G1_SLOTS = {'free': (0, 0, 0), 'taken': (G1_N(1), G1_TAB + 4, G1_N(3)), 'taken2': (G1_N(0), G1_N(2), G1_TAB + 8)}
for scn, (recs, tab) in sorted(G1_E2SC.items()):
    for sl, slots in sorted(G1_SLOTS.items()):
        for mivg in (0, 1):
            pk = g1_list(recs, tab) + [(0x8015269C + 4 * k, 4, v) for k, v in enumerate(slots)] + [(0x8015202C, 4, G1_N(2))]
            for cur in (0, G1_N(0), G1_N(1), G1_N(3), G1_TAB, G1_TAB + 4, G1_TAB + 8, 0x807F2000):
                for dd in (1, 0xFFFFFFFF, 0, 0x80, 0x17F):
                    case('car_e200', 'fx:car', args=[cur, dd], pokes=pk + [(0x807F2000, 4, G1_D(2))],
                         stubs=[G1_MIVG1 if mivg else G1_MIVG0], note='%s slots %s mivg %d cursor %X d %X' % (scn, sl, mivg, cur, dd))
# empty list: the cursor 0 forward starts at the empty head; backward from a table entry finds no predecessor
for cur in (0, G1_TAB, G1_TAB + 4, G1_TAB + 8):
    for dd in (1, 0xFFFFFFFF):
        case('car_e200', 'fx:car', args=[cur, dd], pokes=g1_list([], G1_E2SC['mixed'][1]), stubs=[G1_MIVG1], note='empty list cursor %X d %X' % (cur, dd))

# ---- 0x8039156C / 0x80391470 (record resets) ----------------------------------------------------------
for t in ('car_156c', 'car_1470'):
    case(t, 'fx:car', note='as captured')
    case(t, 'fx:car', pokes=[(0x80153E88 + 8 * k + 1, 1, 0x55) for k in (0, 6, 12)] + [(0x80153E88 + 13 * 8 + 1, 1, 0x66)] +
         [(0x803BA230 + 4 * k, 4, 0x11223344 + k) for k in range(0x30)] + [(0x803BA2F0 + 4 * k, 4, 0xA5A5A5A5) for k in range(0, 0x138, 3)] +
         [(0x8013FE8C + 4 * k, 4, 0x01020304) for k in range(15)] + [(0x803BA7D0, 4, 0x77777777)], note='every field preset')

# ---- 0x8039D6A4 the option rows' scroll / fade / models (player in fp) ----------------------------------
G1_OB = lambda p: 0x803AF9A8 + 0xB00 * p
case('car_d6a4', 'fx:car', args=[0], note='as captured')
case('car_d6a4', 'fx:car', args=[1], note='player 1 (0x803B9B90[1] == 0: nothing)')
case('car_d6a4', 'fx:car', args=[0x100], note='fp 0x100 (s8 0)')


def d6(note, p=0, snap=0, cur=None, cnt=None, cam=None, s200=None, s210=None, ydelta=None, hl=None, conf=0, allc=0, attr=1, mode=0,
       w9c8=None, ft=None, pk=(), stubs=None):
    """player p's rows: snap 0x803B9BA0[p], cursor / row count, old camera height +0x9F4, steps 0x803BA200 / 0x803BA210,
    old row y = slot + ydelta (per row: list or scalar), highlights +8 (list or scalar), confirmed, every player confirmed"""
    o = G1_OB(p)
    q = [(0x803B9B90 + 4 * p, 4, 1), (0x803B9BA0 + 4 * p, 4, snap), (0x803BA028 + p, 1, conf), (0x803BA02C, 1, allc), (G1_ATTR, 1, attr), (G1_MODE, 4, mode)]
    if cur is not None: q.append((0x803B28B8 + 4 * p, 4, cur))
    if cnt is not None: q.append((0x803BA050 + 4 * p, 4, cnt))
    if cam is not None: q.append((o + 0x9F4, 4, F1(cam)))
    if s200 is not None: q.append((0x803BA200 + 4 * p, 4, F1(s200)))
    if s210 is not None: q.append((0x803BA210 + 4 * p, 4, F1(s210)))
    if w9c8 is not None: q.append((o + 0x9C8, 4, F1(w9c8)))
    if ft is not None: q.append((0x8002EB94, 4, F1(ft)))
    if ydelta is not None:
        ys = ydelta if isinstance(ydelta, (list, tuple)) else [ydelta] * 19
        for k, dy in enumerate(ys):
            q.append((o + 0x40 * k + 0x34, 4, F1(-5.4 - 1.8 * k + dy)))
    if hl is not None:
        hs = hl if isinstance(hl, (list, tuple)) else [hl] * 19
        for k, h in enumerate(hs):
            q.append((o + 0x40 * k + 8, 4, F1(h)))
    if p:   # player p's row-kind list = player 0's
        q += [(0x803BA060 + 0x4C * p + 4 * i, 4, k) for i, k in enumerate([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11])]
    case('car_d6a4', 'fx:car', args=[p], pokes=q + list(pk), stubs=stubs, note=note)


for snap in (0, 1):
    for cur, cnt in ((0, 11), (5, 11), (10, 11), (1, 2), (0, 1)):
        d6('snap %d cursor %d count %d' % (snap, cur, cnt), snap=snap, cur=cur, cnt=cnt)
    for cam, s200 in ((-10.0, 0.0), (5.0, 0.0), (-4.2, 0.0), (-4.05, 100.0), (-100.0, 0.0), (100.0, 0.0), (-30.0, 0.0), (-4.0, 0.0), (-4.1, 0.0)):
        d6('snap %d camera %g step %g' % (snap, cam, s200), snap=snap, cam=cam, s200=s200)
    for yd, s210 in ((3.0, 0.0), (-3.0, 0.0), (0.1, 0.0), (-0.1, 0.0), (50.0, 0.0), (-200.0, 0.0), (3.0, 100.0), (0.0, 0.0), (2.0, 15.0)):
        d6('snap %d row dy %g step %g' % (snap, yd, s210), snap=snap, ydelta=yd, s210=s210)
    for hl in (0.5, 5.0, -1.0, 2.0, 0.01, [1.6] * 19):
        for cur in (0, 3):
            d6('snap %d highlights %s cursor %d' % (snap, hl if not isinstance(hl, list) else 'list', cur), snap=snap, hl=hl, cur=cur)
    for conf, allc in ((1, 0), (0, 1), (1, 1), (2, 0)):
        d6('snap %d confirmed %d all %d' % (snap, conf, allc), snap=snap, conf=conf, allc=allc)
    for attr, mode in ((0, 0), (0, 2), (0, 6), (1, 2), (1, 6)):
        d6('snap %d attract %d mode %d' % (snap, attr, mode), snap=snap, attr=attr, mode=mode, pk=[(0x803AF980, 4, 1), (0x801407D0, 1, 1)])
    d6('snap %d 9C8 wraps' % snap, snap=snap, w9c8=6.2)
    d6('snap %d 9C8 negative' % snap, snap=snap, w9c8=-1.0)
    # rows across the window edges: scroll the cursor so the rows fade in / out at both ends
    for cur in range(11):
        d6('snap %d cursor %d window' % (snap, cur), snap=snap, cur=cur, ydelta=[0.4 * ((k % 5) - 2) for k in range(19)])
for p in (1, 2, 3):
    d6('player %d' % p, p=p, pk=[(0x803B9FD0 + p, 1, 2), (0x803BA050 + 4 * p, 4, 11)], ydelta=1.0, hl=1.0)
