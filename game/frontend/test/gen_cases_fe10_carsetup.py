# gen_cases_fe10_carsetup.py — cases of the car-select set-up 0x803A0FD8
# (gamecore/frontend/fe10_carsetup.c); exec'd by gen_cases_fe10.py with its
# globals (case, GFX, ATTR, VENUE, MODE, NPL, REC, PROF0).
#
# Base states: the car-select dumps (fx:car, m64ctl rdram_carselect_ds /
# rdram_carselect_live): the car-select resources are loaded there, so every
# callee runs as ROM code. The SELECT TRACK dump (fx:track, the state right
# before the set-up) is not usable as is: the resource request 0x80097798
# waits on a message queue (eret) and, stubbed, the object allocator
# 0x8008E26C spins (the car-select models are not loaded yet).
# 0x80097798 is stubbed (5 arguments logged) where attract is cleared: the
# non-attract resource ids 0x51 / 0x50 are not resident in the attract dumps.
#
# Profile of player 1 (fx:car): P 0x80146150 -> *P +0x2C -> D 0x8013A028:
#   D+0x744 + 16 c + k  s8 option k of car c (0x800CDA60)
#   D+0x4D car (0x800CDE88), D+0x4E transmission (0x800CDDE8) (D+0x47 = 0)
# Unlock tables (s8): 0x80150ED8 + 9 p + v (0x800F7604), 0x80150F00 + 5 p + v
# (0x800F75D0), 0x80150F40 + 6 p + v (0x800F75B0), 0x80150EB8 + 8 p + v
# (0x800F75EC), 0x80150E30 + 13 p + car (0x800F7620).
CS_D = 0x8013A028
CS_OPT = lambda c, k: CS_D + 0x744 + 16 * c + k
CS_U1, CS_U2, CS_U3, CS_UT, CS_UC = 0x80150ED8, 0x80150F00, 0x80150F40, 0x80150EB8, 0x80150E30
CS_LIST = 0x803B3010
CS_REQ = ['80097798/5']


def cs(*pk, n=None, mode=None, attr=None, venue=None):
    """car-select state: players n (records -> player 1's profile, unlock rows
    as player 1's), game mode, attract, venue"""
    q = [GFX]
    if attr is not None:
        q.append((ATTR, 1, attr))
    if venue is not None:
        q.append((VENUE, 1, venue))
    if mode is not None:
        q.append((MODE, 4, mode))
    if n is not None:
        q.append((NPL, 2, n))
        for p in range(1, max(n, 0)):
            q.append((REC(p) + 0x48, 4, PROF0))
            q += [(CS_U1 + 9 * p + v, 1, 1) for v in range(3)]
            q += [(CS_U2 + 5 * p + v, 1, 1) for v in range(3)]
            q += [(CS_U3 + 6 * p + v, 1, 1) for v in range(3)]
            q += [(CS_UT + 8 * p + v, 1, 1) for v in range(2)]
            q += [(CS_UC + 13 * p + v, 1, 1) for v in range(13)]
    return q + list(pk)


case('carsetup', 'fx:car', pokes=cs(), note='as captured (car select, attract, 1 player)')
case('carsetup', 'rdram_carselect_ds', pokes=cs(), note='m64ctl car select')
case('carsetup', 'rdram_carselect_live', pokes=cs(), note='m64ctl car select (live)')
case('carsetup', 'fx:car', pokes=cs(attr=1), stubs=CS_REQ, note='resource request stubbed, attract')
# resource ids: attract / venue < 6 / venue >= 6
for venue in (0, 5, 6, 7, 0x12):
    case('carsetup', 'fx:car', pokes=cs(attr=0, venue=venue), stubs=CS_REQ, note='not attract, venue %d' % venue)
# players / game mode (0x80151AD0 view count, mode 2 split, mode 4 / 6 rows)
for n in (0, 1, 2, 3, 4):
    for mode in (0, 2, 4, 6):
        for attr in (0, 1):
            case('carsetup', 'fx:car', pokes=cs(n=n, mode=mode, attr=attr), stubs=CS_REQ, note='players %d mode %d attract %d' % (n, mode, attr))
for mode in (1, 3, 5, 7):
    case('carsetup', 'fx:car', pokes=cs(n=2, mode=mode), note='players 2 mode %d' % mode)
case('carsetup', 'fx:car', pokes=cs(n=-1), note='players -1')
# 0x801407D0: the f32 rows from row 0 (== 0) or from the profile
for v in (0, 1):
    for n in (1, 2):
        case('carsetup', 'fx:car', pokes=cs((0x801407D0, 1, v), n=n), note='801407D0 = %d players %d' % (v, n))
# option values: k 1..3 stepped down by the unlock tests, floor 0
for k, tab, rej in ((1, CS_U1, 3), (2, CS_U2, 2), (3, CS_U3, 4)):
    for c in (0, 7, 12):
        case('carsetup', 'fx:car', pokes=cs((CS_OPT(c, k), 1, rej)), note='opt k %d car %d = %d: rejected once' % (k, c, rej))
        case('carsetup', 'fx:car', pokes=cs((CS_OPT(c, k), 1, 1), (tab, 1, 0), (tab + 1, 1, 0)), note='opt k %d car %d: floor 0' % (k, c))
    case('carsetup', 'fx:car', pokes=cs((CS_OPT(5, k), 1, 0x7F)), note='opt k %d = 127: down to the last accepted' % k)
    case('carsetup', 'fx:car', pokes=cs((CS_OPT(5, k), 1, 0x80)), note='opt k %d = -128' % k)
    case('carsetup', 'fx:car', pokes=cs((CS_OPT(5, k), 1, 2), (tab + 1, 1, 0), n=2), note='opt k %d players 2' % k)
# k 4: at most 1 unless mode 4
for v in (0, 1, 2, 5, 0x80):
    for mode in (0, 4):
        case('carsetup', 'fx:car', pokes=cs((CS_OPT(3, 4), 1, v), mode=mode), note='opt k 4 = %d mode %d' % (v, mode))
# k 5..11 (the byte tables and the two f32 rows)
for k, v in ((5, 0x7F), (6, 0x80), (7, 3), (8, 0xFF), (9, 9), (10, 0x80), (10, 0x7F), (11, 0), (11, 0xFE)):
    case('carsetup', 'fx:car', pokes=cs((CS_OPT(6, k), 1, v), (0x801407D0, 1, 1)), note='opt k %d = %d' % (k, v))
# the car: 0x800F7620 rejects (step down, 0 -> 12)
for car, rej in ((3, ()), (2, (2,)), (0, (0,)), (1, (0, 1)), (12, ()), (5, (5, 4, 3, 2, 1, 0))):
    pk = [(CS_D + 0x4D, 1, car)] + [(CS_UC + v, 1, 0) for v in rej] + [(CS_UC + 12, 1, 1)]
    case('carsetup', 'fx:car', pokes=cs(*pk), note='car %d, rejected %s' % (car, rej))
# its index in the car-order list (list 0x803B3010 = 2 3 0 1 7 4 5 6 8 9 10 11 12)
for car in (2, 3, 6, 12):
    case('carsetup', 'fx:car', pokes=cs((CS_D + 0x4D, 1, car), (CS_UC + car, 1, 1)), note='car %d in the list' % car)
case('carsetup', 'fx:car', pokes=cs((CS_LIST, 1, 13)), note='car 2 not in the list: index p + 1')
case('carsetup', 'fx:car', pokes=cs((CS_LIST, 1, 13), (CS_LIST + 1, 1, 0xFE), n=2), note='car not in the list, players 2')
case('carsetup', 'fx:car', pokes=cs((CS_D + 0x4D, 1, 13), (CS_UC + 13, 1, 1)), note='car 13 (not in the list)')
# transmission: mode 6 -> 6; else 0x800CDDE8 stepped by -2 while 0x800F75EC rejects
for t, rej in ((0, ()), (1, ()), (3, ()), (4, (4, 2)), (2, (2,))):
    pk = [(CS_D + 0x4E, 1, t)] + [(CS_UT + v, 1, 0) for v in rej] + [(CS_UT + v, 1, 1) for v in (0, 1) if v not in rej]
    case('carsetup', 'fx:car', pokes=cs(*pk), note='transmission %d rejected %s' % (t, rej))
case('carsetup', 'fx:car', pokes=cs((CS_D + 0x4E, 1, 0), (CS_UT, 1, 0), (CS_UT + 0xFE, 1, 1)), note='transmission 0 rejected: wraps to 254')
case('carsetup', 'fx:car', pokes=cs((CS_D + 0x4E, 1, 3), (CS_UT + 3, 1, 0)), note='transmission 3 rejected -> 1')
# the camera floats (rodata) and the f32 of the list slots
case('carsetup', 'fx:car', pokes=cs((0x803B9720, 4, 0x7FC00001), (0x803B972C, 4, 0x3F800000), (0x803B973C, 4, 0xC0490FDB)), note='rodata floats perturbed, 1 view')
case('carsetup', 'fx:car', pokes=cs((0x803B9724, 4, 0x41200000), (0x803B9734, 4, 0xBF000000), n=2), note='rodata floats perturbed, 2 views')
# language byte (string ids -> 0x80092E2C)
# (the dump holds 0x16; 1..5 fault in 0x800B36BC on both sides: no string table)
for lang in (0x10, 0x11, 0x17):
    case('carsetup', 'fx:car', pokes=cs((0x80140BDC, 1, lang)), note='language byte %X' % lang)
# the implicit interface of 0x8039FF04 (player = the byte at the caller's sp + 3):
# stubbed, the caller's word sp + 0 logged (flag k)
for n in (1, 2, 4):
    case('carsetup', 'fx:car', pokes=cs(n=n), stubs=['8039FF04/0k'], note='0x8039FF04 stubbed, sp+0 logged, players %d' % n)
# ROM-range edge (0x8039FF04 stubbed: its per-player tables end at player 4):
# 6 players in mode 2 (view count 4 / 2): the car-order list
# rows of players 4 / 5 run over the counts s16 0x803BA020[0..2] (row p = 5 is
# 0x803BA019..25): count 0 becomes list[7] list[8]; a negative count takes
# the empty-list arms (index p + 1; no list slots)
for l78 in ((0xFF, 0xF0), (0, 0), (0, 5)):
    for attr in (0, 1):
        case('carsetup', 'fx:car', pokes=cs((CS_LIST + 7, 1, l78[0]), (CS_LIST + 8, 1, l78[1]), n=6, mode=2, attr=attr), stubs=CS_REQ + ['8039FF04/0k'],
             note='6 players, list[7..8] = %02X %02X attract %d' % (l78[0], l78[1], attr))
# designed stale values (mutation check): every target the set-up writes holds
# a different value first
CS_STALE = [(0x803BA02C, 1, 5), (0x803BA027, 1, 6), (0x803BA028, 4, 0x07070707), (0x80146180, 4, 0x09090909), (0x80154188, 4, 0),
            (0x803B25A8, 4, 0x7F7F7F7F), (0x803B25B0, 4, 0x7F7F7F7F), (0x803B25B4, 4, 0x7F7F7F7F), (0x803B25B8, 4, 0x7F7F7F7F),
            (0x803B25C0, 4, 0x7F7F7F7F), (0x803B25C4, 4, 0x7F7F7F7F), (0x803B28A8, 1, 0), (0x8011103C + 13, 4, 0x55555555),
            (0x8011103C + 17, 4, 0x55555555), (0x803B28B8, 4, 5), (0x803BA048, 1, 5), (0x803BA038, 4, 5), (0x803BA1D0, 4, 5)]
for n in (1, 2):
    for v7d0 in (0, 1):
        case('carsetup', 'fx:car', pokes=cs(*CS_STALE, (0x801407D0, 1, v7d0), (0x801112DC, 4, 0x40000000), (0x801113E0, 4, 0x40400000), n=n),
             note='stale targets, players %d, 801407D0 %d' % (n, v7d0))
case('carsetup', 'fx:car', pokes=cs(*CS_STALE, (0x803BA020, 2, 5), (0x803B9FD8, 4, 0x0B0B0B0B), n=0), note='stale targets, 0 players')
# the callees' arguments logged (stubs on both sides): language byte - 1, the
# constant arguments, every unlock test (always rejecting: down to the floor)
case('carsetup', 'fx:car', pokes=cs(), stubs=['80092E2C:3812/4', '8008AE8C/3', '8008B0D8/3', '800BB140/1', '800B2928/1', '800F7604:0/2', '800F75D0:0/2', '800F75B0:0/2'],
     note='callee arguments logged, unlock tests reject')
case('carsetup', 'fx:car', pokes=cs(n=2, mode=4), stubs=['80092E2C:3811/4', '8008AE8C/3', '8008B0D8/3', '800F7604:0/2'], note='callee arguments logged, players 2')
# car 0 rejected -> 12 (13 would be accepted too); car 13 not in the list with
# the byte after the player's list row = 13
case('carsetup', 'fx:car', pokes=cs((CS_D + 0x4D, 1, 0), (CS_UC, 1, 0), (CS_UC + 12, 1, 1), (CS_UC + 13, 1, 1)), note='car 0 rejected -> 12, 13 acceptable')
case('carsetup', 'fx:car', pokes=cs((CS_D + 0x4D, 1, 13), (CS_UC + 13, 1, 1), (0x803B9FD8 + 13, 1, 13)), note='car 13 not in the list, row[13] = 13')
