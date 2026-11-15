# gen_cases_fe10_fF.py — batch 15 final pass, lane F (docs/116): designed lines for the fe10 / ovl1 frontend rows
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
# only when the player count is 1, so the per-player strides are not exercised: docs/116.)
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
