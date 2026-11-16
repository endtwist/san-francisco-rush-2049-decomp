#!/usr/bin/env python3
"""gen_cases_fe10.py — writes the case file of oracle_fe10 (lane fe10, docs/076).

States: the front-end lane's emulator dumps of the SELECT TRACK and car-select
screens (gamecore/frontend/fixtures/track.bin.gz, car.bin.gz) and the archived
m64ctl front-end dumps, plus designed perturbations (input words, cursor row /
row kinds, option bytes, game mode, players, attract, venue, entry state,
sound handles, list contents) that drive every ROM branch outcome. Callees the
interpreter cannot run (display-list / text / object allocators on a dump
without a live pool) are stubbed identically on both sides with their
arguments logged (stub=ADDR[:V0]/N), so the compare covers the call sequence.
usage: python3 gen_cases_fe10.py > cases_fe10.txt"""
out = []


def d(name):
    if name.startswith('fx:'):
        return '${DUMPS}/../gamecore/frontend/fixtures/%s.bin.gz' % name[3:]
    return '${DUMPS}/m64ctl/%s.bin' % name


KEEPK = ['8038C5EC']   # the per-frame 0x8038C5EC rebuilds the row-kind table from the mode: stubbed (both sides) where a case sets a row kind


def case(fn, dump, args=None, pokes=None, stubs=None, note='', spin=None, ports=None):
    if fn == 'track' and pokes and any(a >= 0x803BA8B0 and a < 0x803BA8F0 for a, n, v in pokes):
        stubs = (stubs or []) + KEEPK
    s = '%s %s' % (fn, d(dump))
    if pokes:
        s += ' poke=' + ','.join('%08X:%d:%X' % (a, n, v & ((1 << (8 * n)) - 1)) for a, n, v in pokes)
    if args is not None:
        s += ' args=' + ','.join(a if isinstance(a, str) else '%X' % (a & 0xFFFFFFFF) for a in args)
    if stubs:
        s += ' stub=' + ','.join(stubs)
    if spin:
        s += ' spin=%d' % spin      # oracle_fe10 spin=N: the gfx-task count drops to 0 at its N-th read (batch 12)
    if ports:
        s += ' port=' + ','.join(ports)   # oracle_fe10 port=ADDR,..: CAND runs these callees as their production ports (docs/135)
    if note:
        s += '  # ' + note
    out.append(s)


# ---- SELECT TRACK handler 0x8038E5DC ------------------------------------------
EDGE, HELD, REP = 0x8015694C, 0x80156944, 0x80149784
ATTR, VENUE, MODE, NPL = 0x80156994, 0x8014978C, 0x8014A110, 0x8014A108
CUR, CNT, TOP, KIND = 0x803BA85A, 0x803BA898, 0x803BA878, 0x803BA8B0
OPT = 0x80146108
PROF0 = 0x80146150            # player 1's profile in the track dump
GFX = (0x8002EB70, 2, 0)      # no gfx task in flight (the dump has one: the leave would spin)
REC = lambda p: 0x8014A118 + 0x4C * p


def tk(*pk, cur=0, kind=None, attr=0, mode=0, venue=0, n=1, shown=0):
    """track state: cursor row cur with row kind `kind`, attract, mode, venue,
    players n (profiles = player 1's), venue shown"""
    q = [GFX, (ATTR, 1, attr), (MODE, 4, mode), (VENUE, 1, venue), (NPL, 2, n), (CUR, 2, cur), (0x803BA84E, 2, shown)]
    if kind is not None:
        q.append((KIND + 2 * cur, 2, kind))
    for i in range(1, n):
        q.append((REC(i) + 0x48, 4, PROF0))
    return q + list(pk)


case('track', 'fx:track', note='as captured')
case('track', 'fx:track', pokes=tk(), note='idle, not attract')
# entry state
case('track', 'fx:track', pokes=tk((0x801174BC, 4, 0x80)), note='entry == state -> 1')
case('track', 'fx:track', pokes=tk((0x801174BC, 4, 0x40)), note='entry != state -> 0x100')
# set-up (0x8038DFEC runs as ROM code)
# set-up 0x8038DFEC waits on a message queue (osRecvMesg: eret in mipsi): stubbed, its call logged
case('track', 'fx:track', pokes=tk((0x803B7CD4, 1, 0)), stubs=['8038DFEC'], note='set-up called')
case('track', 'fx:track', pokes=tk((0x803B7CD4, 1, 1)), stubs=['8038DFEC'], note='set-up not called')
# car record gone: 0x800A361C answers 1 (stubbed, argument logged)
for n in (1, 2):
    case('track', 'fx:track', pokes=tk(n=n), stubs=['800A361C:1/1'], note='car gone n %d' % n)
    case('track', 'fx:track', pokes=tk(n=n), stubs=['800A361C:0/1'], note='car kept n %d' % n)
CAR = [(0x807F0200, 4, 0x807F0210), (0x807F0210 + 8, 4, 0x807F0220), (0x807F0220, 4, 0x807F0230), (0x807F0230 + 0x10, 1, 7)]
for n in (1, 2, 3):
    for p in range(n):
        for v0 in (0, 1):
            case('track', 'fx:track', pokes=tk((REC(p) + 0x48, 4, 0x807F0200), *CAR, n=n), stubs=['800A361C:%d/1' % v0],
                 note='car node player %d of %d, 0x800A361C = %d' % (p, n, v0))
case('track', 'fx:track', pokes=tk((REC(0) + 0x48, 4, 0x807F0200), *CAR, (0x807F0218, 4, 0)), note='profile car node +8 = 0')
# link flag
case('track', 'fx:track', pokes=tk((0x80157244, 1, 1)), note='link flag')
# confirm (A / B), START
for e in (1, 2, 3):
    for attr, venue in ((0, 0), (0, 5), (1, 5), (0, 3)):
        for n in (1, 2, 4):
            case('track', 'fx:track', pokes=tk((EDGE, 4, e), attr=attr, venue=venue, n=n), note='edge %d attr %d venue %d n %d' % (e, attr, venue, n))
case('track', 'fx:track', pokes=tk((EDGE, 4, 1), n=0), note='confirm, 0 players')
for mode in (0, 3, 4):
    case('track', 'fx:track', pokes=tk((EDGE, 4, 4), mode=mode), note='START mode %d' % mode)
case('track', 'fx:track', pokes=tk((EDGE, 4, 5)), note='edge A|START: A wins')
# up / down (repeat word), cursor wrap
for rep in (0x400, 0x800, 0xC00):
    for cur in (0, 1, 4, 8):
        for attr, venue in ((0, 0), (0, 5), (1, 5)):
            case('track', 'fx:track', pokes=tk((REP, 4, rep), cur=cur, attr=attr, venue=venue), note='rep %X cur %d attr %d venue %d' % (rep, cur, attr, venue))
# visible window
for cur, top, cnt in ((0, 3, 9), (5, 0, 9), (8, 1, 9), (2, 2, 3), (1, 0, 2), (6, 6, 9), (3, 1, 9)):
    case('track', 'fx:track', pokes=tk((TOP, 2, top), (CNT, 2, cnt), cur=cur), note='window cur %d top %d cnt %d' % (cur, top, cnt))
# left / right: the skip conditions
for held in (0x1000, 0x2000, 0x80, 0x3080):
    for rep in (0x1000, 0x2000, 0x3000, 0):
        case('track', 'fx:track', pokes=tk((HELD, 4, held), (REP, 4, rep), kind=1), note='held %X rep %X kind 1' % (held, rep))
for mode in (2, 3):
    for kind in (2, 0x14, 1):
        for ext in (0, 1):
            for rep in (0x1000, 0):
                for f910 in (0, 1):
                    case('track', 'fx:track', pokes=tk((HELD, 4, 0x1000), (REP, 4, rep), (0x80154628, 1, ext), (0x803BA910, 1, f910), kind=kind, mode=mode),
                         note='skip test mode %d kind %X 4628 %d rep %X 910 %d' % (mode, kind, ext, rep, f910))
case('track', 'fx:track', pokes=tk((HELD, 4, 0x1000), (REP, 4, 0x2000), (0x8013F1D9, 1, 2), kind=1), note='negated d')
case('track', 'fx:track', pokes=tk((HELD, 4, 0x1000), (REP, 4, 0x2000), (0x8013F1D9, 1, 1), kind=2), note='d not negated')
# every row kind with d = -1 / +1 / 0 and the option byte at its edges
EDGES = {1: (0x19, (0, 1, 2)), 2: (0x15, (0, 1, 8, 9)), 3: (0x20, (0, 1, 2, 3)), 4: (0x21, (0, 1)), 5: (0x22, (0, 1, 100, 101)),
         6: (0x23, (0, 1, 20, 21)), 7: (0x24, (0, 1, 50, 51)), 8: (0x25, (0, 1)), 9: (0x26, (5, 9, 50, 46, 0)), 10: (0x27, (0, 1, 20, 21)),
         11: (0x28, (0, 1)), 12: (0x1B, (0, 1)), 13: (0x1C, (0, 1, 2)), 14: (0x1D, (0, 3, 4)), 15: (0x1E, (0, 4, 5)), 16: (0x17, (0, 3, 4)),
         17: (0x16, (0, 5, 6, 7)), 18: (0x18, (0, 5, 6)), 19: (0x1A, (0, 2, 3)), 20: (0x1F, (0, 1))}
for kind, (off, vals) in EDGES.items():
    for rep in (0x1000, 0x2000, 0):
        for v in vals:
            case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, rep), (OPT + off, 1, v), (0x803BA910, 1, 1), kind=kind),
                 note='kind %d rep %X opt+%X = %d' % (kind, rep, off, v))
case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, 0x1000), (OPT + 0x1C, 1, 0), (0x8014A120, 4, 0x3C000), (0x803BA910, 1, 1), kind=13), note='kind 13 all bits')
case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, 0x1000), (OPT + 0x1C, 1, 1), (0x8014A120, 4, 0x34000), (0x803BA910, 1, 1), kind=13), note='kind 13 3 bits')
case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, 0x2000), (0x803BA910, 1, 1), kind=21), note='kind 21 (default)')
case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, 0x2000), (0x803BA910, 1, 1), kind=0xFFFF), note='kind -1 (unsigned >= 21)')
# kind 20 in CIRCUIT: the option into the player's car object (fake chain at 0x807F0000)
CH = [(0x807F0000, 4, 0x807F0010), (0x807F0010 + 0x2C, 4, 0x807F0040), (0x807F0040, 4, 0x807F0100)]
for p in (0, 1):
    case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, 0x2000), (OPT + 0x1F, 1, 0), (0x80154628, 1, 0), (0x801543D4, 1, p),
                                       (REC(p) + 0x48, 4, 0x807F0000), *CH, kind=0x14, mode=3, n=2), note='kind 20 CIRCUIT player %d' % p)
# kind 0: the venue
for rep in (0x1000, 0x2000):
    for venue in (0, 1, 5, 6, 0x12, 13):
        for sub, cnt in ((0, 0x13), (0x12, 0x13), (3, 5)):
            case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, rep), (0x803BA856, 2, sub), (0x803BA852, 2, cnt), kind=0, venue=venue),
                 note='kind 0 rep %X venue %d sub %d cnt %d' % (rep, venue, sub, cnt))
    case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, rep), kind=0, venue=2, attr=1), note='kind 0 attract')
    case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, rep), kind=0, venue=2), stubs=['8038B834:0/1', '8038B834:1/1'], note='kind 0 venue rejected')
case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, 0), (0x803BA910, 1, 1), kind=0, venue=2), note='kind 0 d 0')
# the venue shown changed: the profile record per game mode / venue range
for mode in range(8):
    for venue in (-1, 0, 5, 6, 13, 14, 17, 18):
        case('track', 'fx:track', pokes=tk(mode=mode, venue=venue, shown=0x55, n=2), note='venue shown mode %d venue %d' % (mode, venue))
case('track', 'fx:track', pokes=tk(mode=0, venue=3, shown=0x55, n=0), note='venue shown, 0 players')
# 0x803BA908
for mode, ext, kind in ((3, 0, 0x14), (3, 1, 0x14), (3, 0, 1), (0, 0, 0x14)):
    case('track', 'fx:track', pokes=tk((0x80154628, 1, ext), kind=kind, mode=mode), note='908 mode %d ext %d kind %X' % (mode, ext, kind))

# ---- designed cases against the mutation survivors (docs/076 sec. 3) -----------------
STALE = [(0x8014611D + i, 1, 0x5A) for i in range(20)]     # option bytes 0x15..0x28, a value no profile holds
# confirm with stale option bytes: the 20 profile writes per player become visible; 0 players
for n in (0, 1, 2):
    case('track', 'fx:track', pokes=tk((EDGE, 4, 1), *STALE, n=n), stubs=['800B4818/3'], note='confirm, stale options, n %d (writes logged)' % n)
# held / repeat masks: bits next to the tested ones
for held, rep in ((1, 0x2000), (0x80, 1), (0x80, 0x2001), (0x80, 0x1001), (0, 1), (0, 0x401), (0, 0x801)):
    case('track', 'fx:track', pokes=tk((HELD, 4, held), (REP, 4, rep), (OPT + 0x15, 1, 4), (0x803BA910, 1, 1), kind=2),
         note='mask neighbours held %X rep %X' % (held, rep))
# d negation threshold (s8 0x8013F1D9 = 1 / 2 / 3, and its neighbour byte)
for v, nb in ((1, 0), (2, 0), (3, 0), (0, 2)):
    for rep in (0x1000, 0x2000):
        case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, rep), (OPT + 0x15, 1, 4), (0x8013F1D9, 1, v), (0x8013F1DA, 1, nb), kind=2),
             note='d negation F1D9 %d F1DA %d rep %X' % (v, nb, rep))
# kind 0: the venue wrap edges with every venue accepted (0x8038B834 answers 1), the secondary index
# edges, the option bytes reloaded from the profile over stale values, every reverb_setup call logged
# (venue 0 / 0x11 stepping to 0x12 / 0x10 with the test stubbed are left out: the stub drops 0x8038B834's frame, and
# the stack slot 0x8038A820 later reads as an alpha byte then keeps an older ROM register save, docs/076 sec. 3)
for venue, rep in ((0x12, 0x2000), (1, 0x1000)):
    case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, rep), *STALE, kind=0, venue=venue), stubs=['8038B834:1/1'],
         note='kind 0 wrap venue %X rep %X' % (venue, rep))
for sub, rep in ((1, 0x1000), (0, 0x1000), (0x12, 0x2000), (0x0101, 0x1000), (0x00FF, 0x2000), (0x0100, 0x1000)):
    case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, rep), (0x803BA856, 2, sub), (0x803BA852, 2, 0x13), (0x803BA858, 2, 0x0707), kind=0, venue=2),
         stubs=['8038B834:1/1'], note='kind 0 sub index %X rep %X' % (sub, rep))
# kind 13 with every bit set, kind 17 at 1
case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, 0x1000), (OPT + 0x1C, 1, 0), (0x8014A120, 4, 0x3FFFF), (0x803BA910, 1, 1), kind=13), note='kind 13 0x3FFFF')
for rep in (0x1000, 0x2000):
    case('track', 'fx:track', pokes=tk((HELD, 4, 0x80), (REP, 4, rep), (OPT + 0x16, 1, 1), (0x803BA910, 1, 1), kind=17), note='kind 17 at 1 rep %X' % rep)
# the visible window: a grid of cursor / first row / row count (the row-kind rebuild 0x8038C5EC stubbed so the count stays)
for cur in range(0, 9):
    for top in range(0, 7):
        for cnt in (2, 4, 5, 9):
            if cur < cnt:
                case('track', 'fx:track', pokes=tk((TOP, 2, top), (CNT, 2, cnt), (0x803BA87A, 2, 0x0505), cur=cur), stubs=KEEPK,
                     note='window cur %d top %d cnt %d' % (cur, top, cnt))
# the venue shown: odd-address neighbours
for shown, venue in ((0x0003, 3), (0x0300, 3), (0x0103, 3), (0x0002, 3)):
    case('track', 'fx:track', pokes=tk(mode=0, venue=venue, shown=shown, n=1), note='shown %04X venue %d' % (shown, venue))
# the end calls logged
case('track', 'fx:track', pokes=tk(), stubs=['800B821C/1', '800B811C', '8038A634/1'], note='end calls logged')
# stack residue (0x80092360 saves s0 = 0x8014A118 + 0x4C x players) with 0 / 2 / 3 / 4 players
for n in (0, 2, 3, 4):
    for rep in (0x400, 0x800):
        case('track', 'fx:track', pokes=tk((REP, 4, rep), cur=2, n=n), note='stack residue n %d rep %X' % (n, rep))

# ---- leave 0x8038B940 ------------------------------------------------------------
case('track_leave', 'fx:track', pokes=[GFX], note='as captured')
for st in (0x80, 0x1, 0x80000000):
    for loaded in (0, 1):
        for snd in (0, 0x1234):
            case('track_leave', 'fx:track', pokes=[GFX, (0x801174B4, 4, st), (0x803BAAE0, 1, loaded), (0x803B7CD0, 4, snd),
                                                   (0x803B6B14 + 4, 4, 7), (0x803B6B14 + 0x44, 4, 0xFFFFFFFF), (0x803B7714 - 0x3C, 4, 0x18001),
                                                   (0x803B8284, 4, 0x8005), (0x803B7CE4, 4, 3), (0x803B7CE4 + 0x48, 4, 0xFFFFFFFF),
                                                   (0x803B8284 - 0x48, 4, 0x8002), (0x803BABC8, 4, 0), (0x803BABE8, 4, 0)],
                 stubs=['80090254/1', '800B358C/1', '800960D4/1'], note='state %X loaded %d sound %X' % (st, loaded, snd))
SRCW = [(0x803BAB58 + 4 * i, 4, 0x10203040 + i) for i in range(28)]
for lang in (1, 2):
    case('track_leave', 'fx:track', pokes=[GFX, (0x803BAAE0, 1, 1), (0x80140BDC, 1, lang), (0x803B7714, 4, 0xFFFFFFFF), (0x801161F4, 4, 0x807F2000)] + SRCW,
         stubs=['80090254/1', '800960D4/1', '80092E2C:0/4'], note='glyph rows, language %d, stale 0x803B7714' % lang)
for k in range(7):
    case('track_leave', 'fx:track', pokes=[GFX, (0x803BAAE0, 1, 1), (0x803BABC8 + 4 * k, 4, 0x807F0000 + k), (0x803BABE8 + 4 * k, 4, 0x807F0100 + k),
                                           (0x803BAAE8 + 16 * k + 8, 4, 0x11), (0x803BAAE8 + 16 * k + 12, 4, 0x22)],
         stubs=['80090254/1', '800960D4/1'], note='objects row %d' % k)

# the car-select sections (one generator per source file, same helpers / globals)
import os
for part in ('car', 'carsetup', 'tracksetup', 'trackframe', 'carfns1', 'carfns2', 'cheats',
             'trackdraw', 'cardraw', 'plydraw', 'menudraw', 'mainui', 'video', 'attract',
             'ptres', 'ptrec', 'ptpg', 'ptcir', 'ptpak',    # lane b13a playthrough (docs/095)
             'ptend', 'ptcird', 'ptrum',                    # batch 14 post-race ports (docs/105)
             'ptu',                                        # batch 15 lane U (docs/110)
             'fF',                                         # batch 15 final pass lane F (docs/116)
             'c4'):                                        # cleanup lane C4 (docs/125)
    f = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'gen_cases_fe10_%s.py' % part)
    if os.path.exists(f):
        exec(compile(open(f).read(), f, 'exec'))

# ---- batch 12 (docs/087): second base state per target ---------------------------------------
# Every SELECT TRACK / car-select target above ran on ONE dump (fx:track / fx:car, perturbed). The
# first lines of each target are repeated on two more emulator captures of the same screen from
# power-on with pad input only (dumps/load10/emu, docs/077: SINGLE RACE c05, BATTLE v06), so each
# function is compared on >= 2 real states. Lines that cannot run there are listed in SECOND_SKIP.
SECOND = {'fx:track': ['../dumps/load10/emu/c05_track', '../dumps/load10/emu/v06_track'],
          'fx:car': ['../dumps/load10/emu/c05_car', '../dumps/load10/emu/v06_car']}
SECOND_TARGETS = ('track', 'track_leave', 'car', 'carsetup', 'tracksetup', 'tracksetup_venue_ok', 'tracksetup_row_ok',
                  'tracksetup_objects', 'tracksetup_models', 'tf_frame', 'tf_rows', 'tf_snd_stop', 'tf_snd_release',
                  'tf_venue_load', 'tf_venue_anim', 'tf_venue_draw', 'tf_light', 'car_leave', 'car_ghosts', 'car_d300',
                  'car_d494', 'car_e3bc', 'car_ff04', 'car_e200', 'car_156c', 'car_1470', 'car_d6a4', 'carfrm',
                  'carmodel', 'carsnd', 'cartint', 'carstats', 'carwheels', 'carsndrel', 'cheats')
# tracksetup_models on v06_track (BATTLE): the ROM faults at 0x8038D594 (null venue resource pointer of the
# perturbed track venues on an arena state): INVALID, left out
SECOND_SKIP = {('tracksetup_models', k, 'v06_track') for k in range(1, 5)}
_n = {}
for _l in list(out):
    _t = _l.split()
    if not _t or _t[0] not in SECOND_TARGETS:
        continue
    for _fx, _alts in SECOND.items():
        if _t[1] == d(_fx) and _n.get(_t[0], 0) < 4:
            _n[_t[0]] = _n.get(_t[0], 0) + 1
            for _a in _alts:
                _new = _l.replace(d(_fx), '${DUMPS}/' + _a[len('../dumps/'):] + '.bin.gz', 1)
                _new = _new.split('  # ')[0] + '  # second state %s' % os.path.basename(_a)
                if (_t[0], _n[_t[0]], os.path.basename(_a)) not in SECOND_SKIP:
                    out.append(_new)

print('\n'.join(out))
