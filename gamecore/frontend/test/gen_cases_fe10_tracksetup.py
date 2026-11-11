# gen_cases_fe10_tracksetup.py — cases of the SELECT TRACK set-up group
# (gamecore/frontend/fe10_tracksetup.c); exec'd by gen_cases_fe10.py with its
# globals (case, GFX, ATTR, VENUE, MODE, NPL, REC, PROF0, OPT).
#
# Base state: the SELECT TRACK dump (fx:track: attract, mode 0, 1 player,
# venue 0, screen already set up). Player 1's profile 0x80146150 -> D
# 0x8013A028 (0x800CDC3C reads the venue byte D+0x4C / +0x70 (mode 4) /
# +0x84 (mode 5) / +0x60 (mode 6)). Venue availability: s8 0x803B8314[v];
# unlock rows 0x80150DD8 + 0x13 p + v (0x800F7644: any player's byte != 0).
# The venue-model loader 0x8038CD14 (a callee: requests resources, waits on a
# message queue) is stubbed in the set-up cases (its call logged) except where
# noted.
TS_D = 0x8013A028
TS_AV, TS_UL = 0x803B8314, 0x80150DD8
TS_CD14 = ['8038CD14']


def ts(*pk, mode=0, venue=0, n=1, attr=1, lock=()):
    """set-up state: game mode, venue, players n (profiles = player 1's),
    attract, venues locked (availability byte 0)"""
    q = [GFX, (MODE, 4, mode), (VENUE, 1, venue), (NPL, 2, n), (ATTR, 1, attr)]
    for p in range(1, n):
        q.append((REC(p) + 0x48, 4, PROF0))
    for v in lock:
        q.append((TS_AV + v, 1, 0))
    return q + list(pk)


# ---- 0x8038DFEC set-up -----------------------------------------------------------
case('tracksetup', 'fx:track', pokes=ts(), stubs=TS_CD14, note='as captured (mode 0)')
for mode in range(8):
    for attr in (0, 1):
        case('tracksetup', 'fx:track', pokes=ts(mode=mode, attr=attr), stubs=TS_CD14, note='mode %d attract %d' % (mode, attr))
# 0x800CDC3C: the profile's venue per mode; accepted / rejected
for mode, off, vals in ((0, 0x4C, (0, 3, 5, 6)), (1, 0x4C, (2,)), (2, 0x4C, (4, 6)), (4, 0x70, (0, 3, 4)), (5, 0x84, (0, 1)),
                        (6, 0x60, (0, 7, 8)), (7, 0x4C, (1, 9))):
    for v in vals:
        case('tracksetup', 'fx:track', pokes=ts((TS_D + off, 1, v), mode=mode, n=2), stubs=TS_CD14, note='mode %d profile venue %d' % (mode, v))
# availability byte 0 / unlock rows all 0 (0x800F7644 says 0) -> fallback venue
for mode, v in ((0, 2), (4, 15), (5, 18), (6, 7), (1, 0)):
    base = {4: 14, 5: 18, 6: 6}.get(mode, 0)
    off = {4: 0x70, 5: 0x84, 6: 0x60}.get(mode, 0x4C)
    case('tracksetup', 'fx:track', pokes=ts((TS_D + off, 1, v - base), mode=mode, lock=(v,)), stubs=TS_CD14, note='mode %d venue %d unavailable' % (mode, v))
    case('tracksetup', 'fx:track', pokes=ts((TS_D + off, 1, v - base), *[(TS_UL + v, 1, 0)], mode=mode), stubs=TS_CD14, note='mode %d venue %d locked' % (mode, v))
# players 0..4 (the profile loop)
for n in (0, 2, 3, 4):
    for mode in (0, 4, 5, 6):
        case('tracksetup', 'fx:track', pokes=ts(mode=mode, n=n), stubs=TS_CD14, note='players %d mode %d' % (n, mode))
# CIRCUIT: the venue from 0x801543D8 [5 x 0x80154628]
for idx, v in ((0, 3), (2, 5), (1, 0x12), (3, 0x80), (0, 7)):
    case('tracksetup', 'fx:track', pokes=ts((0x80154628, 1, idx), (0x801543D8 + 5 * idx, 1, v), mode=3), stubs=TS_CD14, note='CIRCUIT row %d venue %X' % (idx, v))
# the selection's index among the accepted venues / the carousel (count 19)
for lock in ((), (0,), (1, 2), (0, 1, 2, 3, 4, 5), tuple(range(19)), (3, 9, 10, 11, 12, 13, 14)):
    for v in (0, 4, 8, 12, 17):
        case('tracksetup', 'fx:track', pokes=ts((TS_D + 0x4C, 1, v), mode=1, lock=lock), stubs=TS_CD14, note='mode 1 venue %d locked %s' % (v, lock))
# angle 0x803BA220 / 0x80142726
for b, ang in ((0, 0), (0, 0x7FF), (1, 0x7FD), (3, 0x10), (0xFF, 0), (0x80, 0x100), (0xFF, 0x7FF)):
    case('tracksetup', 'fx:track', pokes=ts((0x80142726, 1, b), (0x803BA220, 2, ang)), stubs=TS_CD14 + ['800C9BE0', '8038A634/1'], note='angle %X step byte %X' % (ang, b))
# (0x800C9BE0 / 0x8038A634 are stubbed there: they rewrite the step byte 0x80142726)
# the selection not among the accepted venues (CIRCUIT venue 0x12): 0x803BA856 keeps its value
for vidx in (0, 3, 9, 10, 12, 18, 0xFFFF, 0x7FFF):
    case('tracksetup', 'fx:track', pokes=ts((0x80154628, 1, 0), (0x801543D8, 1, 0x12), (0x803BA856, 2, vidx), mode=3), stubs=TS_CD14,
         note='CIRCUIT venue 0x12, stale selection index %X' % vidx)
# option rows: 0x803AF980 != 0, option bytes of the mode-4 / mode-6 rows
for mode in (0, 4, 6):
    for o20, o25 in ((0, 0), (1, 1), (2, 0)):
        case('tracksetup', 'fx:track', pokes=ts((OPT + 0x20, 1, o20), (OPT + 0x25, 1, o25), (0x803AF980, 4, 1), mode=mode, attr=0), stubs=TS_CD14,
             note='rows mode %d opt20 %d opt25 %d AF980 1' % (mode, o20, o25))
# the venue models loader run as ROM code too (mode 5: none; mode 4 / 6: the
# arenas' objects; resource request / parsers stubbed)
for mode in (4, 5, 6):
    case('tracksetup', 'fx:track', pokes=ts(mode=mode), stubs=['80097798/5', '80096298/1', '800BADE0', '800BAAA0'], note='mode %d, 0x8038CD14 as ROM' % mode)

# ---- 0x8038ACB0 row shown (k in a1) ------------------------------------------------
for mode in range(8):
    for k in range(21):
        case('tracksetup_row_ok', 'fx:track', args=[k], pokes=[(MODE, 4, mode)], note='mode %d row %d' % (mode, k))
for mode, k, off in ((4, 5, 0x20), (4, 6, 0x20), (4, 7, 0x20), (6, 9, 0x25), (6, 10, 0x25), (6, 11, 0x25)):
    for v in (0, 1, 2, -1):
        case('tracksetup_row_ok', 'fx:track', args=[k], pokes=[(MODE, 4, mode), (OPT + off, 1, v)], note='mode %d row %d opt+%X %d' % (mode, k, off, v))
for n in (1, 2, 3, 4):
    for k in (17, 19):
        case('tracksetup_row_ok', 'fx:track', args=[k], pokes=[(MODE, 4, 0), (NPL, 2, n)], note='row %d players %d' % (k, n))
for v in (-1, 0, 5, 6, 0x12):
    case('tracksetup_row_ok', 'fx:track', args=[12], pokes=[(VENUE, 1, v)], note='row 12 venue %d' % v)
for attr, v in ((0, 5), (1, 5), (0, 4)):
    for k in (0, 1, 2, 13):
        for af in (0, 1):
            case('tracksetup_row_ok', 'fx:track', args=[k], pokes=[(ATTR, 1, attr), (VENUE, 1, v), (0x803AF980, 4, af)], note='row %d attract %d venue %d AF980 %d' % (k, attr, v, af))

# ---- 0x8038B834 venue accepted -----------------------------------------------------
for mode in range(8):
    for v in list(range(19)) + [-1, 0x13]:
        case('tracksetup_venue_ok', 'fx:track', args=[v], pokes=[(MODE, 4, mode)], stubs=['800F7644:1/1'], note='mode %d venue %d' % (mode, v))
for v in (0, 7, 15, 18):
    case('tracksetup_venue_ok', 'fx:track', args=[v], pokes=[(TS_AV + v, 1, 0)], stubs=['800F7644:1/1'], note='venue %d unavailable' % v)
    case('tracksetup_venue_ok', 'fx:track', args=[v], stubs=['800F7644:0/1'], note='venue %d locked (stub)' % v)
    for n in (1, 2):
        case('tracksetup_venue_ok', 'fx:track', args=[v], pokes=[(NPL, 2, n), (TS_UL + v, 1, 0), (TS_UL + 0x13 + v, 1, 1)], note='venue %d unlock rows, players %d' % (v, n))

# ---- 0x8038C93C screen objects -----------------------------------------------------
case('tracksetup_objects', 'fx:track', pokes=[GFX], note='as captured (every record has its object)')
OBJ = ['80092E2C:1234/4', '8008E398:77/4', '8008E06C/2']
for recs in ((0,), (20, 21), (41, 42), (43, 44, 45), (46, 47), tuple(range(48))):
    for lang in (1, 2):
        case('tracksetup_objects', 'fx:track', pokes=[GFX, (0x80140BDC, 1, lang)] + [(0x803B6B14 + 0x40 * r + 4, 4, 0xFFFFFFFF) for r in recs],
             stubs=OBJ, note='records %s without objects, language %d' % (recs, lang))
for kind in (0, 1, 2, 3, 4, 6):
    case('tracksetup_objects', 'fx:track', pokes=[GFX, (0x803B6B14 + 4, 4, 0xFFFFFFFF), (0x803B6B14, 4, kind)],
         stubs=OBJ, note='record 0 kind %X' % kind)
# every venue accepted (0x8038B834 stubbed to 1): 19 carousel records, the
# selection past the middle and the x wrap (the ROM ranges accept at most 8)
for v in (0, 1, 9, 10, 17, 18):
    case('tracksetup', 'fx:track', pokes=ts((TS_D + 0x4C, 1, v), mode=1), stubs=TS_CD14 + ['8038B834:1/1'], note='all venues accepted, venue %d' % v)

# ---- 0x8038CD14 venue models ---------------------------------------------------------
# The resource request 0x80097798 / its parsers 0x80096298, 0x800BADE0,
# 0x800BAAA0, the allocator 0x80097470 and the release 0x80096130 wait on
# message queues (eret in mipsi): stubbed on both sides, arguments logged.
# The allocator stub returns one block for both requests (0x80700003, aligned
# 0x80700008): vertex and display-list stores land in the same block, so
# their order is compared too. The path data 0x801407F0 (0x3D0 points) and
# the segment count 0x803B7CD8 (100) are the ones in the dump.
TS_RES = ['80097798:4321/5', '80096298:80123450/1', '800BADE0', '800BAAA0', '80097470:80700003/2', '80096130/1']
TS_OBJ = ['8008E398:99/4']


def tm(*pk, mode=0, n=1, venue=0):
    return [GFX, (MODE, 4, mode), (NPL, 2, n), (VENUE, 1, venue)] + list(pk)


case('tracksetup_models', 'fx:track', pokes=tm(), stubs=TS_RES, note='mode 0 as captured (venues 4 / 5 locked, 0..3 have objects)')
for mode in (0, 1, 2, 3, 7):
    case('tracksetup_models', 'fx:track', pokes=tm((TS_UL + 4, 1, 1), (TS_UL + 5, 1, 1), mode=mode, venue=3), stubs=TS_RES + TS_OBJ, note='mode %d all tracks unlocked' % mode)
for segs in (1, 2, 3, 5):
    case('tracksetup_models', 'fx:track', pokes=tm((0x803B7CD8, 4, segs)), stubs=TS_RES, note='%d segments' % segs)
for segs in (0, -1):
    case('tracksetup_models', 'fx:track', pokes=tm((0x803B7CD8, 4, segs)), stubs=TS_RES, note='%d segments (no ribbon)' % segs)
# objects missing: track records 0..5 / record 19 (the heading's object)
for recs in ((0,), (1, 2), (3,), (19,), (0, 1, 2, 3, 19)):
    case('tracksetup_models', 'fx:track', pokes=tm(*[(0x803B7CE4 + 0x48 * r, 4, 0xFFFFFFFF) for r in recs], (0x803B7CD8, 4, 3)), stubs=TS_RES + TS_OBJ,
         note='records %s without objects' % (recs,))
# the resource handle -1 (no release)
case('tracksetup_models', 'fx:track', pokes=tm((0x803B7CD8, 4, 2)), stubs=['80097798:FFFFFFFF/5'] + TS_RES[1:], note='resource handle -1')
# path / bounds variants (centre, the larger extent x or z, odd sums)
for b in ((-100, 0, -50, 100, 10, 300), (-301, 7, -9, 3, 9, 1), (5, -3, 1000, 6, -2, 1001), (0, 0, 0, 1, 1, 1)):
    case('tracksetup_models', 'fx:track', pokes=tm(*[(0x801407B4 + 2 * i, 2, b[i] & 0xFFFF) for i in range(3)], *[(0x801407D4 + 2 * i, 2, b[3 + i] & 0xFFFF) for i in range(3)],
                                                   (0x803B7CD8, 4, 4)), stubs=TS_RES, note='bounds %s' % (b,))
for cnt in (13, 60, 7, 0x3D0):   # (fewer points: coincident points, a 0/0 normal -> the float->int fault, REF and C alike)
    case('tracksetup_models', 'fx:track', pokes=tm((0x801407F0, 2, cnt), (0x803B7CD8, 4, 6)), stubs=TS_RES, note='path %d points, 6 segments' % cnt)
# the closest-point lookup 0x800BA61C (last segment) stubbed to chosen indices
for v in (0, 5, 0x3CF):
    case('tracksetup_models', 'fx:track', pokes=tm((0x803B7CD8, 4, 3)), stubs=TS_RES + ['800BA61C:%X/1' % v], note='last segment next point %d' % v)
# arenas: mode 4 / 6 (lock rows, objects present / missing), mode 5
for mode, lo, hi in ((4, 14, 18), (6, 6, 14)):
    case('tracksetup_models', 'fx:track', pokes=tm(mode=mode, venue=2), stubs=TS_OBJ, note='mode %d arenas' % mode)
    case('tracksetup_models', 'fx:track', pokes=tm(*[(TS_UL + v, 1, 0) for v in range(lo, hi, 2)], mode=mode, venue=2), stubs=TS_OBJ, note='mode %d every other arena locked' % mode)
    case('tracksetup_models', 'fx:track', pokes=tm(*[(0x803B7CE4 + 0x48 * v, 4, 0x55) for v in range(lo + 1, hi, 2)], *[(TS_UL + v, 1, 1) for v in range(lo, hi)],
                                                   mode=mode, venue=2), stubs=TS_OBJ,
         note='mode %d every other arena has its object' % mode)
case('tracksetup_models', 'fx:track', pokes=tm(mode=5, venue=7), note='mode 5: nothing')
# the set-up with the venue-models loader run as ROM code in mode 0 (resource / allocator stubs, 2 segments)
case('tracksetup', 'fx:track', pokes=ts((0x803B7CD8, 4, 2), mode=0), stubs=TS_RES, note='mode 0, 0x8038CD14 as ROM')

# ---- stale values (mutation): every output pre-set to garbage; callees stubbed with their arguments logged
TS_STALE = [(0x803BA85A, 2, 0x5A5A), (0x803BA878, 2, 0x5A5A), (0x803BA910, 1, 0x5A), (0x803BAC78, 4, 0x5A5A5A5A), (0x803B7CD4, 1, 0x5A),
            (0x803BAC90, 4, 0x5A5A5A5A), (0x803BACCC, 4, 0x5A5A5A5A), (0x803BAE10, 4, 0x5A5A5A5A), (0x803BAE14, 4, 0x5A5A5A5A),
            (0x803BAE18, 4, 0x5A5A5A5A), (0x803BA222, 2, 0x5A5A), (0x803BA852, 2, 0x5A5A), (0x803B7CD0, 4, 0x5A5A5A5A)] + \
           [(0x803BA918 + 0x18 * i + o, 4, 0x5A5A5A5A) for i in range(19) for o in (0, 4, 8, 0xC, 0x10, 0x14)] + \
           [(0x8014611D + i, 1, 0x5A) for i in range(20)] + [(0x803BA8B0 + 2 * i, 2, 0x5A5A) for i in range(21)]
TS_LOG = ['800C9BE0', '800B8374', '8038C93C', '800B37E8:77/4', '8038A634/1', '800B821C/1', '800B811C', '800B6138', '800CDC3C:3/2', '800CDAE0/3', '800B4B94:5/2']
for mode in (0, 4, 5, 6, 3):
    for n in (1, 2):
        case('tracksetup', 'fx:track', pokes=ts(*TS_STALE, (0x80142726, 1, 2), (0x803BA220, 2, 0x7FE), (0x80154628, 1, 1), (0x801543DD, 1, 4), mode=mode, n=n),
             stubs=TS_CD14 + TS_LOG, note='stale outputs, mode %d players %d, callees logged' % (mode, n))
for v in (0, 9, 10, 18):
    case('tracksetup', 'fx:track', pokes=ts(*TS_STALE, mode=1), stubs=TS_CD14 + TS_LOG[:-3] + ['800CDC3C:%X/2' % v, '800CDAE0/3', '800B4B94:5/2', '8038B834:1/1'],
         note='stale outputs, every venue accepted, venue %d' % v)
OBJ_STALE = [(0x803B6B14 + o, 4, 0x5A5A5A5A) for o in range(0xA80, 0xC00, 4) if o & 0x3F not in (0, 4)] + [(0x803B7714, 4, 0x5A), (0x803B7718, 4, 0x5A)]
OBJ_LOG = ['800B24EC:4567/5', '8008D870/3', '800B5898/2fx', '8008B32C/3', '800B5940/2fx', '80007C68/3', '800B82C8']
for lang in (1, 3):
    case('tracksetup_objects', 'fx:track', pokes=[GFX, (0x80140BDC, 1, lang), (0x803B6B14 + 4, 4, 0xFFFFFFFF), (0x803B6B14 + 0x44, 4, 0xFFFFFFFF)] + OBJ_STALE,
         stubs=OBJ + OBJ_LOG, note='stale outputs, callees logged, language %d' % lang)
MOD_LOG = ['80092E2C:1234/4', '8008E398:99/4', '8008B32C/3', '800B5898/2fx', '800F7644:1/1']
MOD_STALE = [(0x80700000 + 4 * i, 4, 0x5A5A5A5A) for i in range(0x30)] + [(0x803BAAE8 + 4 * i, 4, 0x5A5A5A5A) for i in range(28)] + \
            [(0x803BAAE0, 1, 0x5A), (0x803B7CE0, 4, 0x5A5A5A5A), (0x803B7CDC, 4, 0x5A5A5A5A)]
for lang in (1, 3):
    for segs in (2, 3):
        case('tracksetup_models', 'fx:track', pokes=tm(*MOD_STALE, (0x80140BDC, 1, lang), (0x803B7CD8, 4, segs), (0x803B7CE4, 4, 0xFFFFFFFF), (0x803B823C, 4, 0xFFFFFFFF)),
             stubs=TS_RES + MOD_LOG + ['800BA61C:%X/1' % (segs * 7)], note='stale outputs, callees logged, language %d, %d segments' % (lang, segs))
for mode in (4, 6):
    case('tracksetup_models', 'fx:track', pokes=tm((0x80140BDC, 1, 2), (0x803BAAE0, 1, 0x5A), (0x803B7CE0, 4, 0x5A5A5A5A),
                                                   *[(0x803B7CE4 + 0x48 * v, 4, 0xFFFFFFFF) for v in range(19)], mode=mode, venue=0x11),
         stubs=MOD_LOG, note='mode %d stale outputs, callees logged' % mode)
