# gen_cases_fe10_fF.py — batch 15 final pass, lane F: designed lines for the fe10 / ovl1 frontend rows
# (exec'd last by gen_cases_fe10.py with its globals: case, d, out and the carfns2 / tracksetup helpers).
# Every line is a real fixture / emulator dump with recorded pokes applied to both the ROM run and the port.

# ---- 0x8039ED20 fe_car_tint: the two tint words made distinct (the fixture has 0x803B3058 == 0x803B305C ==
# -1, so a wrong word / a misplaced frame slot left the model records unchanged)
for flag in (0, 1, 2):
    for car in (2, 5):
        case('cartint', 'fx:car', args=[flag], pokes=[F2_GFX, (F2_CAR, 1, car), (0x803B3054, 4, 0x11223344), (0x803B3058, 4, 0x55667788),
                                                      (0x803B305C, 4, 0x99AABBCC), (0x803B3050, 4, 0x0F1E2D3C)],
             note='fF: flag %d car %d, distinct tint words' % (flag, car))

# ---- 0x8039E444 fe_car_stats: the option bytes of neighbouring cars made distinct (table row / remainder), the
# language byte's neighbour poked. (s6 is always 0: the only caller 0x8039EF08 calls it inside its player loop
# only when the player count is 1, so the per-player strides are not exercised: references/front-end-screens.md.)
_OPT = (0x80111080, 0x80111230, 0x8011103C, 0x8011119C, 0x80110E78)
for car in (2, 3):
    pk = [(F2_ROW, 4, 2), (F2_CAR, 1, car)]
    for j, t in enumerate(_OPT):
        pk += [(t + 0xD + car, 1, 3 + j), (t + 0xD + car + 1, 1, 7 - j), (t + 13 + 0xD + car, 1, 9 - j)]
    case('carstats', 'fx:car', args=[0], pokes=[F2_GFX] + pk, note='fF: car %d, neighbouring option bytes distinct' % car)
for lang, nb in ((2, 4), (3, 1), (1, 3)):
    case('carstats', 'fx:car', args=[0], pokes=[F2_GFX, (F2_ROW, 4, 2), (0x80140BDC, 1, lang), (0x80140BDD, 1, nb), (0x803B25C8, 4, 0xFFFFFFFF)],
         note='fF: header string, language %d, next byte %d' % (lang, nb))

# ---- 0x80390D2C fe_car_snd_release: the resident wait. 0x800AC898 (resource resident?) answers 0 for the first
# N polls, then 1 (stub suffix ~N=V1, oracle_fe10: the status changes while the caller waits, as the resource
# DMA completes on hardware); every poll / release / stat call logged
for car, k, n in ((0, 0, 1), (3, 5, 2), (12, 15, 4)):
    cars = list(ALLM1); cars[k] = car
    case('carsndrel', 'fx:car', args=[car], pokes=snd_recs(cars), stubs=['800AC898:0~%d=1/1' % n, '80096130/1', '800FE4AC/1'],
         note='fF: snd release car %d record %d, resident after %d polls' % (car, k, n))

# ---- 0x8039A24C fe_pak_box_cb (new port): the channel's pak byte +0x30 / +0x35 (records 0x80144000 + 0x304 ch) and
# the message box 0x803B46B4, on the two real pak-screen entry captures (b104: power-on to the pak manager)
for _cap in ('bootstart_f803990D0_0', 'pakhotplug2_f803990D0_0'):
    _dm = '${DUMPS}/b104/ptpak/caps/%s.bin.gz' % _cap
    for ch in (0, 1, 3):
        _r = 0x80144000 + 0x304 * ch
        out.append('pakboxcb %s args=%X  # fF: as captured, channel %d' % (_dm, ch, ch))
        for p30, p35, box in ((1, 0, 0), (0x80, 0, 2), (0, 0, 2), (0, 1, 2), (0, 0xFF, 2), (0, 1, 1), (0, 1, 3), (0, 1, 0)):
            out.append('pakboxcb %s poke=%08X:1:%X,%08X:1:%X,803B46B4:4:%X args=%X  # fF: channel %d +30 %X +35 %X box %d'
                       % (_dm, _r + 0x30, p30, _r + 0x35, p35, box, ch, ch, p30, p35, box))

# ---- 0x803A6F2C fe_pak_draw_delete (new port): the delete-confirm panel on the real pak-draw captures that have
# fonts (the second capture of each session, as the pakdraw lines): the selected note (designed note list, NOTE ->
# node -> record), its name / extension (empty or not), the YES / NO choice; text calls run as ROM code
for b in [c for c in _qcaps(0x803A7918) if c.endswith("_1")]:
    for conf in (0, 1, -1, 2):
        for ext in (0, 0x41):
            for nm in (0x41424300, 0x5A00):
                qc('pakdel', b, pokes=[(CONF, 1, conf), (CTRL, 2, 1), (NOTE, 4, 0x807F0000)] + notes(1, [0, 1]) +
                   [(0x807F0020 + 0x35, 1, ext), (0x807F0020 + 0x36, 1, 0x42 if ext else 0), (0x807F0020 + 0x12, 4, nm)],
                   stubs=DRAWST[:1], note='fF: delete panel conf %d ext %X name %X' % (conf, ext, nm))
    qc('pakdel', b, pokes=[(CONF, 1, 0), (CTRL, 2, 1), (NOTE, 4, 0x807F0040)] + notes(1, [0, 1]), stubs=DRAWST[:1], note='fF: delete panel, second note')

# ---- 0x8039B214 fe_cir_code_input (new port): the code-entry dialog of the circuit screen, on the real circuit-screen
# captures (b104 ptcir, power-on to circuit select): cursor moves from every grid edge, typing, the delete key, the
# 20th character (the code check 0x800FE080 stubbed: 0 bad code, -1 the other message, 1 accepted; its buffer
# argument logged), leave. The menu sound 0x80092360 is stubbed (message queue), its arguments logged.
_CB = (_S1 + _S0)[:2]
EDGE, DLG, SNAP, SND0 = 0x8015694C, 0x803B3414, 0x803B33C4, ["80092360/4", "800B42F0/1"]
def _ccc(fn, cap, pokes=None, stubs=None, note="", grp="ptcir"):
    case(fn, "fx:x", pokes=pokes, stubs=stubs, note=note)
    out[-1] = out[-1].replace(d("fx:x"), "${DUMPS}/b104/%s/caps/%s.bin.gz" % (grp, cap), 1)
_CUR, _IDX, _BUF = 0x803B9A80, 0x803B9A82, 0x803BAD98
for b in _CB:
    for rep in (0x400, 0x800, 0x1000, 0x2000, 0x3C00, 0):
        for cur in (-2, 0, 7, 8, 11, 12, 13, 19, 20, 23, 24, 25, 30, 31, -5):
            _ccc('cir_code', b, pokes=[(0x80149784, 4, rep), (EDGE, 4, 0), (_CUR, 2, cur & 0xFFFF)], stubs=SND0,
               note='fF: %s: repeat %X cursor %d' % (b, rep, cur))
    for cur, idx in ((-2, 0), (-2, 1), (-2, 19), (-2, -1), (0, 0), (5, 3), (31, 18), (12, 20), (3, 25)):
        for e in (2, 3, 6):
            _ccc('cir_code', b, pokes=[(0x80149784, 4, 0), (EDGE, 4, e), (_CUR, 2, cur & 0xFFFF), (_IDX, 2, idx & 0xFFFF),
                                     (0x803B341C, 1, 1), (0x803B3420, 1, 1)] + [(_BUF + k, 1, 0x41 + k) for k in range(20)],
               stubs=SND0, note='fF: %s: edge %X cursor %d typed %d' % (b, e, cur, idx))
    for v in ((0, 0xFFFFFFFF, 1, 5) if b == _CB[0] else (0, 0xFFFFFFFF)):   # accepted code: unl_circuit_progress needs the progress record (0 on the second base)
        for cur in (4, 30):
            _ccc('cir_code', b, pokes=[(0x80149784, 4, 0x1000), (EDGE, 4, 2), (_CUR, 2, cur), (_IDX, 2, 19), (DLG, 1, 1)],
               stubs=SND0 + ['800FE080:%X/1' % v], note='fF: %s: 20th character, check = %X' % (b, v))
    for e in (1, 4, 5, 0x10, 0x8):
        _ccc('cir_code', b, pokes=[(0x80149784, 4, 0), (EDGE, 4, e), (DLG, 1, 1), (SNAP, 4, 0)], stubs=SND0, note='fF: %s: edge %X (leave?)' % (b, e))

# ---- 0x803A5658 fe_cir_standings (new port): on the real circuit-draw captures (cov10 session circuit, the ones the
# cird_draw lines use): the six circuit records 0x80154450 + 0x4C k with designed places (+1 overall, +4 + race per
# race), points (+2, +0x1C + race), names (+0 drone index), the race s16 0x803B9A84 against the progress record's race
# (s8 +9 of *0x803BAD90 = 0x8013A71C), 1..4 human players, a place >= 6 (the "no result" text)
_SR = 0x80154450
for c in _ecaps(0x803A5948)[1:3]:
    for race, done, npl in ((0, 0, 1), (1, 0, 2), (2, 2, 4), (3, 1, 1), (0, 5, 3)):
        pk = [(0x803B9A84, 2, race), (0x8013A71C + 9, 1, done), (0x8014A108, 2, npl), (0x807F0000, 4, 0x807F0100), (0x807F0114, 4, 0x41424300)]
        pk += [(0x8014A160 + 0x4C * p, 4, 0x807F0000) for p in range(1, npl)]   # players 2.. share a designed profile (name ABC)
        for k in range(6):
            r = _SR + 0x4C * k
            pk += [(r, 1, (k * 3) % 8), (r + 1, 1, (k + race) % 6), (r + 2, 2, 10 * k + race), (r + 4 + race, 1, (5 - k + race) % 6),
                   (r + 0x1C + race, 1, 3 * k + 1)]
        ec('cird_stand', c, pokes=pk, stubs=['800B42F0/1'], note='fF: standings race %d progress %d players %d' % (race, done, npl))
    for k, bad in ((0, 6), (3, 7), (5, 0xFF)):
        pk = [(0x803B9A84, 2, 1), (0x8013A71C + 9, 1, 0)] + [(_SR + 0x4C * j + 5, 1, j) for j in range(6)] + [(_SR + 0x4C * k + 5, 1, bad)]
        ec('cird_stand', c, pokes=pk, stubs=['800B42F0/1'], note='fF: standings, record %d place %d (no result)' % (k, bad))
    ec('cird_stand', c, stubs=['800B42F0/1'], note='fF: standings as captured')

# ---- RECORDS / TOTALS pages 7, 8, 11 (new ports 0x803AC7F4 / 0x803AC54C / 0x803AB5FC): on the real page-drawer captures
# of the TOTALS screen (b104 ptpg, the pgcounts bases: same screen, fonts loaded), RAM and pak record sets (fakepak:
# the designed pak record set of gen_cases_fe10_ptpg.py, record base 0x80150EFC), every field of the record distinct
TRK, SUB, PAK = 0x803BA858, 0x803BA860, 0x803BA800


def fakepak(base=0x80150EFC):
    """gen_cases_fe10_ptpg.py's fakepak (its notes() is shadowed by a later generator): one note link L at 0x807F0000
    -> node N (+0x2C -> R, *R = the record base); *0x803BA800 = L"""
    L, N, P, Dd = 0x807F0000, 0x807F0040, 0x807F0080, 0x807F00A0
    return [(L, 4, N), (N, 4, 0), (N + 4, 4, 0), (N + 8, 4, P), (P, 4, Dd), (Dd + 0x10, 1, 0), (N + 0x2C, 4, 0x807F0F00),
            (N + 0x14, 4, 0x4E4F5445), (N + 0x18, 4, 0x30000000), (0x807F0F00, 4, base), (PAK, 4, L)]


_PB = _gcaps(0x803ACD5C)
_PB = [_PB[1], _PB[-1]] if len(_PB) > 1 else _PB
for c in _PB:
    for tv in (0, 1, 3, 12, -1, -4):
        for pak in (0, 1):
            base = (0x80150EFC + 24 * tv + 0x42C) if pak else (24 * tv - 0x240 + 0x801515F8)
            q = (fakepak() if pak else []) + [(TRK, 1, tv & 0xFF), (base + 4, 4, _fw(61.5 + tv)), (base + 8, 4, _fw(3.25 * (tv + 2))),
                                              (base + 0xC, 2, 0x1234 + tv), (base + 0xE, 2, 0x0A0B + pak)]
            gc('pgp7', c, pokes=q, note='fF: page 7 track %d pak %d' % (tv, pak))
            base = (0x80150EFC + 28 * tv + 0x684) if pak else (28 * tv + 0x80151618)
            q = (fakepak() if pak else []) + [(SUB, 1, tv & 0xFF)] + [(base + 4 + 2 * k, 2, 0x111 * (k + 1) + tv) for k in range(7)] + \
                [(base + 0x14, 4, _fw(95.75 + tv)), (base + 0x18, 4, 0x55AA)]
            gc('pgp8', c, pokes=q, note='fF: page 8 row %d pak %d' % (tv, pak))
    gc('pgp7', c, pokes=[(TRK, 1, 2), (0x801515F8 + 48 - 0x240 + 4, 4, 0), (0x801515F8 + 48 - 0x240 + 8, 4, 0)], note='fF: page 7 zero times')
    gc('pgp11', c, note='fF: page 11 no pak (returns)')
    # unl_recompute 0x800F2A28 run as ROM code (it rebuilds the unlock table from the pak record, here none set), and
    # the same with it stubbed so the designed unlock bytes 0x80150E30 [6..12] stay (the call logged)
    for flags in (0, 0x7F, 0x01, 0x40, 0x2A, 0x55):
        q = fakepak() + [(0x80150E30 + k, 1, 1 if flags >> (k - 6) & 1 else 0) for k in range(6, 13)] + [(0x80150E30 + k, 1, 1) for k in range(6)]
        gc('pgp11', c, pokes=q, stubs=['800B42F0/1'], note='fF: page 11 unlocked %X, recomputed' % flags)   # font select: osRecvMesg (eret) on these states
        gc('pgp11', c, pokes=q, stubs=['800B42F0/1', '800F2A28/0'], note='fF: page 11 unlocked %X' % flags)
    # names of designed widths: 64 W (wider than the 0x14 start), one narrow glyph; the "nothing unlocked" text narrow
    _LS = 0x807F4000
    for k7, k9 in ((_LS, _LS + 0x100), (_LS + 0x100, _LS)):
        q = fakepak() + [(0x80150E30 + k, 1, 1 if k in (7, 9) else 0) for k in range(13)] + [(0x80110D70 + 4 * 7, 4, k7), (0x80110D70 + 4 * 9, 4, k9)]
        q += [(_LS + 4 * i, 4, 0x57575757) for i in range(16)] + [(_LS + 64, 4, 0), (_LS + 0x100, 4, 0x49000000)]
        gc('pgp11', c, pokes=q, stubs=['800B42F0/1', '800F2A28/0'], note='fF: page 11, names 64 W / I (order %X)' % k7)
    _cd = _gz.open(_os.path.join(_PGD, c + '.bin.gz')).read()
    _g4 = _st.unpack('>I', _cd[0x17A4E4:0x17A4E8])[0]
    q = fakepak() + [(0x80150E30 + k, 1, 0) for k in range(13)] + [(_LS + 0x100, 4, 0x49000000), (_g4 + 0xF4, 4, _LS + 0x100)]
    gc('pgp11', c, pokes=q, stubs=['800B42F0/1', '800F2A28/0'], note='fF: page 11, nothing unlocked, narrow text')
    # page 9 (0x803ABEC8): the pak record set R at a free page (designed: distance words, bit words, block words,
    # entry counters), km/h off / on; no pak (returns)
    gc('pgp9', c, stubs=['800B42F0/1'], note='fF: page 9 no pak (returns)')
    for seed, kmh in ((0, 0), (1, 1), (2, 0), (3, 1)):
        R = 0x807F2000
        q = fakepak(R) + [(0x80146111, 1, kmh)]
        q += [(R + 0x60 * t + 0xE4, 4, (1000 + 777 * t) * (seed + 1)) for t in range(12)]
        q += [(R + 0x60 * t + 0xE8, 2, (0x0F0F * (t + 1) + seed * 0x1111) & 0xFFFF) for t in range(12)]
        q += [(R + 0x40 * b + 0x518, 4, 5 + 3 * b + seed) for b in range(4)] + [(R + 0x40 * b + 0x548, 2, (0x3C81 >> b) ^ (seed << 12)) for b in range(4)]
        q += [(R + 12 * e + 0x614, 2, 0x1000 * (seed & 1) + 37 * e) for e in range(8)]
        gc('pgp9', c, pokes=q, stubs=['800B42F0/1'], note='fF: page 9 seed %d km/h %d' % (seed, kmh))
    # page 10 (0x803AB848): track unlock bytes 0x80150DD8 [0..18] / car bytes 0x80150E88 [0..3] patterns (a: tracks < 14,
    # b: tracks > 14 or cars), unl_recompute stubbed (logged) so the designed bytes stay, plus as ROM code
    gc('pgp10', c, stubs=['800B42F0/1'], note='fF: page 10 no pak (returns)')
    for lo, hi, cars in ((0, 0, 0), (0x30, 0, 0), (0, 0x78000, 0), (0, 0, 0xE), (0x3C30, 0x58000, 0xA), (0x3FFFF, 0x7FFFF, 0xF),
                         (0x10, 0, 2), (0x4000, 0, 0), (0x3CF, 0, 1)):
        bits = lo | hi
        q = fakepak() + [(0x80150DD8 + k, 1, 1 if bits >> k & 1 else 0) for k in range(19)] + [(0x80150E88 + k, 1, 1 if cars >> k & 1 else 0) for k in range(4)]
        gc('pgp10', c, pokes=q, stubs=['800B42F0/1', '800F2A28/0'], note='fF: page 10 tracks %X cars %X' % (bits, cars))
    gc('pgp10', c, pokes=fakepak(), stubs=['800B42F0/1'], note='fF: page 10, unlocks recomputed')
    q = fakepak() + [(0x80150DD8 + k, 1, 1 if k in (5, 15) else 0) for k in range(19)] + [(0x80150E88 + k, 1, 0) for k in range(4)]
    q += [(0x8011A8D8 + 4 * 5, 4, _LS), (0x8011A8D8 + 4 * 15, 4, _LS + 0x100)]
    gc('pgp10', c, pokes=q, stubs=['800B42F0/1', '800F2A28/0'], note='fF: page 10, names 64 W / I')
    # page 12 (0x803AAF0C): the four unlock lists 0x80150ED8 [3..8], 0x80150F40 [3..5], 0x80150EB8 [2..7], 0x80150F00 [1..4]
    gc('pgp12', c, stubs=['800B42F0/1'], note='fF: page 12 no pak (returns)')
    gc('pgp12', c, pokes=fakepak(), stubs=['800B42F0/1'], note='fF: page 12, unlocks recomputed')
    for l0, l1, l2, l3 in ((0, 0, 0, 0), (0x1F8, 0, 0, 0), (0, 0x38, 0, 0), (0, 0, 0xFC, 0), (0, 0, 0, 0x1E), (0x48, 0x10, 0x84, 0x12),
                           (0x1F8, 0x38, 0xFC, 0x1E), (0x8, 0, 0, 0x2)):
        q = fakepak() + [(0x80150ED8 + k, 1, l0 >> k & 1) for k in range(10)] + [(0x80150F40 + k, 1, l1 >> k & 1) for k in range(7)]
        q += [(0x80150EB8 + k, 1, l2 >> k & 1) for k in range(9)] + [(0x80150F00 + k, 1, l3 >> k & 1) for k in range(6)]
        gc('pgp12', c, pokes=q, stubs=['800B42F0/1', '800F2A28/0'], note='fF: page 12 lists %X %X %X %X' % (l0, l1, l2, l3))
