# gen_cases_fe10_trackframe.py — cases of the SELECT TRACK per-frame statics
# (gamecore/frontend/fe10_trackframe.c); exec'd by gen_cases_fe10.py with its
# globals (case, GFX, ATTR, VENUE, MODE, NPL, REC, OPT, CUR, CNT, KIND).
#
# Base state: the SELECT TRACK dump (fx:track): rows set up (0x803B7714 = 1),
# venue models loaded (0x803BAAE0 = 1), venue 0 (records 0..3 and 19 with
# handles), vertex blocks of rows 0..3 and 6, 100 vertex rows, venue sounds
# 0x803B8288 / 0x803B828C live, name object 0x803B8284 = -1, mode 0. The gfx
# task count is poked 0 (GFX): a spin with tasks in flight needs a mid-frame
# interrupt (open outcome). Sound / allocator callees are stubbed on both
# sides with their arguments logged where noted.
import struct as _st


def _fw(v):
    return _st.unpack('>I', _st.pack('>f', v))[0]


def FP(a, v):
    return (a, 4, _fw(v))


TF = 'fx:track'
SND = ['800B358C/1', '80090254/1']

# ---- 0x8038AE50 ----------------------------------------------------------------
for a, b in ((0, 0), (0x80146710, 0), (0, 0x801466D0), (0x80146710, 0x801466D0)):
    case('tf_snd_stop', TF, pokes=[GFX, (0x803B8288, 4, a), (0x803B828C, 4, b)], stubs=['800B358C/1'], note='sounds %X %X' % (a, b))
# ---- 0x8038B388 ----------------------------------------------------------------
for h in (-1, 0x8005, 0x18001, 0):
    case('tf_snd_release', TF, pokes=[GFX, (0x803B8284, 4, h)], stubs=SND, note='name object %X' % (h & 0xFFFFFFFF))

# ---- 0x8038A634 ----------------------------------------------------------------
for a0 in (0, 1, 7):
    for lv in (0, 5, 0x12, 0x13, 0x20, -1):
        for venue in (0, 3):
            case('tf_light', TF, args=[a0], pokes=[GFX, (0x801427A0, 1, lv), (VENUE, 1, venue)], stubs=['80094EC8/1'],
                 note='light a0 %d lv %d venue %d' % (a0, lv, venue))
for cur in (0x00000000, 0xFFFFFF00, 0x80808000, 0x05F0A000):
    for s in (0, 1, -3, 0x7F):
        case('tf_light', TF, args=[0], pokes=[GFX, (0x803BA1E0, 4, cur), (0x8013F1D8, 1, s)], stubs=['80094EC8/1'],
             note='ease from %08X alpha %d' % (cur, s))
case('tf_light', TF, args=[0], pokes=[GFX, (0x803B828C, 4, 0)], note='no venue sound')
case('tf_light', TF, args=[1], pokes=[GFX, (0x803B828C, 4, 0)], note='no venue sound, snap')

# ---- 0x8038AEB0 ----------------------------------------------------------------
VL = ['800B358C/1', '800B3704:807F0000/3', '80094EC8/1']
for venue in (-1, 0, 5, 6, 13, 14, 17, 18, 19, 0x40):
    for ok in (0, 1):
        case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, venue), (0x803BAC90, 4, 0x40)], stubs=VL + ['8038ACB0:%d/2x' % ok],
             note='venue %d row 14 %d' % (venue, ok))
case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, 2), (0x803BAC90, 4, 0x40), (0x807F0034, 2, 3), (0x80140BF0 + 0x60 + 0x15, 1, 0x80)],
     stubs=VL + ['8038ACB0:2/2x'], note='row 14 answers 2, sound record 3')
for vc in (-1, 0, 3, 5, 6, 13, 17, 18, 0x13):
    for nm in (-1, 0x8003):
        # venues 4 / 5 have no arrays in the dump (null sources): row 0's arrays lent
        lend = [(0x803BABE8 + 4 * vc, 4, 0x802F0180), (0x803BABC8 + 4 * vc, 4, 0x802F1B00)] if vc in (4, 5) else []
        case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, 0x40), (0x803BAC90, 4, vc), (0x803B8284, 4, nm)] + lend,
             stubs=VL + ['8008E398:8007/4'], note='venue copy %d name %X' % (vc, nm & 0xFFFFFFFF))
case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, 0x40), (0x803BAC90, 4, 2), (0x803B823C, 4, 0xFFFFFFFF)], stubs=VL, note='venue 6 model gone')
for mode in (0, 2, 3, 4):
    for ext, b in ((0, 1), (1, 1), (0, 0), (1, 2)):
        for o1c in (0, 1):
            case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, 0x40), (0x803BAC90, 4, 1), (MODE, 4, mode), (0x80154628, 1, ext),
                                             (0x801543DA + 5 * ext, 1, b), (OPT + 0x1C, 1, o1c)], stubs=VL,
                 note='DL mode %d ext %d byte %d opt1C %d' % (mode, ext, b, o1c))
for n in (0, 1, 2, 3):
    case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, 0x40), (0x803BAC90, 4, 0), (OPT + 0x1C, 1, 1), (0x803B7CD8, 4, n)], stubs=VL,
         note='DL %d vertex rows' % n)

# ---- 0x8038B3EC ----------------------------------------------------------------
VA = ['800B358C/1', '80090254/1', '8038AEB0']
for shown, vc in ((0, 0), (0, 1), (3, 3), (18, 18), (1, 0)):
    for bl in (1.0, 0.5, 0.01, 0.2, 0.99, 1.5):
        case('tf_venue_anim', TF, pokes=[GFX, (0x803BAC78, 4, shown), (0x803BAC90, 4, vc), FP(0x803BACCC, bl)], stubs=VA,
             note='shown %d venue %d blend %g' % (shown, vc, bl))
for nm in (-1, 0x8004):
    case('tf_venue_anim', TF, pokes=[GFX, (0x803BAC78, 4, 0), (0x803BAC90, 4, 2), FP(0x803BACCC, 0.05), (0x803B8284, 4, nm)], stubs=VA,
         note='switch, name object %X' % (nm & 0xFFFFFFFF))
# the venue load as ROM code (not stubbed): it changes 0x803BAC78 under the caller
case('tf_venue_anim', TF, pokes=[GFX, (0x803BAC78, 4, 0), (0x803BAC90, 4, 2), FP(0x803BACCC, 0.05), (VENUE, 1, 0x40)],
     stubs=['800B358C/1', '80090254/1'], note='switch, load as ROM')
for spin in (0.0, 5.9, 6.28, 6.2, 100.0):
    case('tf_venue_anim', TF, pokes=[GFX, FP(0x803B8350, spin)], stubs=VA, note='spin %g' % spin)
for mode in range(8):
    for ext, b, o in ((0, 1, 0), (0, 0, 1), (0, 0, 0), (2, 1, 0)):
        case('tf_venue_anim', TF, pokes=[GFX, (MODE, 4, mode), (0x80154628, 1, ext), (0x801543DA + 5 * ext, 1, b), (OPT + 0x1C, 1, o)],
             stubs=VA, note='mirror mode %d ext %d byte %d opt %d' % (mode, ext, b, o))

# ---- 0x8038A820 ----------------------------------------------------------------
STK = 0x8083FF00 - 0x800 - 0x60 + 0x4C     # the colour word sp+0x4C (shadow stack, same slot on both sides)
case('tf_venue_draw', TF, pokes=[GFX, (0x803BAAE0, 1, 0)], note='models not loaded')
for venue in (0, 1, 3, 5, 6, 0x13):
    for o1b in (0, 1):
        for res in (0, 0xA5):
            case('tf_venue_draw', TF, pokes=[GFX, (VENUE, 1, venue), (OPT + 0x1B, 1, o1b), (STK, 4, res)],
                 note='venue %d mirror %d stack %X' % (venue, o1b, res))
for n in (1, 2, 3, 5):
    for ph in (0.0, 0.5, 0.99, 2.5, 1.0):
        case('tf_venue_draw', TF, pokes=[GFX, (0x803B7CD8, 4, n), FP(0x803B7CE0, ph), (STK, 4, 0x5A)], note='rows %d phase %g' % (n, ph))
for shown in (0, 1, 2, 3, 4, 6, 7):
    case('tf_venue_draw', TF, pokes=[GFX, (0x803BAC78, 4, shown), (0x803B7CD8, 4, 3)], note='heading colour shown %d' % shown)
# every row with a handle and a vertex block (rows 4, 5 point at row 0's block)
HB = [(0x803B7CE4 + 0x48 * k, 4, k) for k in range(20)]
VB = [(0x803BAAE8 + 16 * k + 8, 4, 0x802F1B00) for k in (4, 5)] + [(0x803BAAE8 + 16 * k + 12, 4, 0x802F0180) for k in (4, 5)]
for venue in (0, 4, 5, 6):
    case('tf_venue_draw', TF, pokes=[GFX, (VENUE, 1, venue), (0x803B7CD8, 4, 2)] + HB + VB, note='all rows venue %d' % venue)
case('tf_venue_draw', TF, pokes=[GFX, (0x803BAAE8 + 8, 4, 0), (0x803B7CD8, 4, 2)], note='row 0 vertex block absent')
case('tf_venue_draw', TF, pokes=[GFX, (0x803B7CD8, 4, 0)], note='no vertex rows')
case('tf_venue_draw', TF, pokes=[GFX, (0x803B7CD8, 4, -1)], note='negative vertex rows')

# ---- 0x8038BBB4 ----------------------------------------------------------------
case('tf_rows', TF, pokes=[GFX, (0x803B7714, 4, 0)], note='rows not set up')
for snap in (0, 1):
    for cur in (0, 3, 8):
        for cnt in (9, 3, 1):
            case('tf_rows', TF, pokes=[GFX, (0x803B7718, 4, snap), (CUR, 2, cur), (CNT, 2, cnt)], note='snap %d cur %d cnt %d' % (snap, cur, cnt))
# follow speeds / list y: origin far / near, speeds high / low
for y0 in (-500.0, 0.0, 200.0, -80.0):
    for sp in (0.0, 135.0, 1000.0):
        case('tf_rows', TF, pokes=[GFX, FP(0x803B7608, y0), FP(0x803BA85C, sp), FP(0x803BA87C, sp)], note='origin y %g speed %g' % (y0, sp))
for i, (y, sp) in enumerate(((-500.0, 0.0), (500.0, 0.0), (-108.0, 135.0))):
    case('tf_rows', TF, pokes=[GFX, FP(0x803B7608, y), FP(0x803BA87C, sp)] + [FP(0x803B6B14 + 0x40 * k + 0x34, y) for k in range(21)],
         note='row y %g speed %g' % (y, sp))
# the spin modulo, the highlights
for sp in (0.0, 6.27, 6.2831855):
    case('tf_rows', TF, pokes=[GFX, FP(0x803B75DC, sp)], note='spin %g' % sp)
for hl in (0.0, 0.5, 1.0, 5.0, -1.0):
    for cur, kind in ((0, 0), (2, 12), (1, 0x14)):
        for snap in (0, 1):
            case('tf_rows', TF, pokes=[GFX, (CUR, 2, cur), (KIND + 2 * cur, 2, kind), (0x803B7718, 4, snap)] +
                 [FP(0x803B6B14 + 0x40 * k + 8, hl) for k in range(21)], note='highlight %g cur %d kind %d snap %d' % (hl, cur, kind, snap))
for mode in (0, 2, 3, 4, 6):
    for ext in (0, 1):
        case('tf_rows', TF, pokes=[GFX, (MODE, 4, mode), (0x80154628, 1, ext)] + [FP(0x803B6B14 + 0x40 * k + 8, 0.7) for k in range(21)],
             note='mode %d ext %d' % (mode, ext))
# alpha: the window edges (row y around top 0x803B7728 / bottom 0x803B772C, pitch 40 x 0.75)
for y in (-60.0, -100.0, -110.0, -150.0, -170.0, -200.0, -130.0):
    case('tf_rows', TF, pokes=[GFX, (0x803B7718, 4, 1), (CUR, 2, 0), FP(0x803B7728, y + 30.0), FP(0x803B772C, y - 30.0)], note='window around %g' % y)
for cur in (0, 4, 8):
    case('tf_rows', TF, pokes=[GFX, (0x803B7718, 4, 1), (CUR, 2, cur), (CNT, 2, 21)], note='21 rows cur %d' % cur)

# ---- 0x8038C5EC ----------------------------------------------------------------
for a, b in ((0, 0), (1, 0), (0, 1), (1, 1)):
    for sky in (0.0, 0.001, 4.9, 6.28, 7.0):
        case('tf_frame', TF, pokes=[GFX, (0x80152570, 1, a), (0x80140A04, 1, b), FP(0x803B8290, sky)], stubs=['8038BBB4'],
             note='sky %d %d angle %g' % (a, b, sky))
for mode in (0, 2, 3, 4, 6):
    case('tf_frame', TF, pokes=[GFX, (MODE, 4, mode)], stubs=['8038BBB4'], note='kinds mode %d' % mode)
REC18 = lambda i: 0x803BA918 + 24 * i
for n in (19, 5, 1, 0, -2):
    for sub in (0, 3, 4):
        for x4, x10 in ((0.0, 0.0), (0.0, 600.0), (900.0, 0.0), (-200.0, 300.0), (40.0, -40.0)):
            pk = [GFX, (0x803BA852, 2, n), (0x803BA856, 2, sub), FP(REC18(sub) + 4, x4), FP(REC18(sub) + 0x10, x10)]
            case('tf_frame', TF, pokes=pk, stubs=['8038BBB4'], note='records n %d sub %d %g %g' % (n, sub, x4, x10))
# slots: stale slot bytes (== v1 / next / other), positions beyond +-50 n
for slot in (0, 1, 2, 4, -1):
    for x in (0.0, 260.0, -260.0, 240.0):
        pk = [GFX, (0x803BA852, 2, 5), (0x803BA856, 2, 1), FP(REC18(1) + 0x10, 100.0)]
        pk += [(REC18(i) + 0x14, 1, slot) for i in range(5)] + [FP(REC18(i) + 4, x) for i in (0, 2, 3, 4)]
        case('tf_frame', TF, pokes=pk, stubs=['8038BBB4'], note='slots %d x %g' % (slot, x))
for b0 in (0, 3, 7):
    case('tf_frame', TF, pokes=[GFX, (REC18(0), 1, b0), FP(0x803B9A94, 50.0)], stubs=['8038BBB4'], note='camera byte %d' % b0)
case('tf_frame', TF, pokes=[GFX], note='rows as ROM')

# ---- designed stale values (mutation) -------------------------------------------
# light: the venue-sound fields hold stale values (the dump already has the ROM's)
case('tf_light', TF, args=[0], pokes=[GFX, (0x803BA1E4, 4, 0xA5A5A5A5), (0x803BA1FC, 4, 0), (0x80146710 + 0x12, 2, 0x1234), (0x80146710 + 4, 4, 0)],
     stubs=['80094EC8/1'], note='stale venue-sound fields')
# venue load: stale bytes past the copied arrays, stale name positions, a fresh display-list buffer
for n in (1, 2):
    case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, 0x40), (0x803BAC90, 4, 0), (0x803B7CD8, 4, n), (0x802F0180 + 64 * n + 0x40, 1, 0xA5),
                                     (0x802F2B00 + 64 * n + 0x40, 1, 0x5A), (0x802F1B00 + 40 * n + 0x38, 1, 0xA5), (0x802F4480 + 40 * n + 0x38, 1, 0x5A),
                                     (0x803B7CE4 + 0x594, 4, 0), (0x803B7CE4 + 0x598, 4, 0), (0x803B7CE4 + 0x59C, 4, 0)], stubs=VL,
         note='stale bytes past the arrays, n %d' % n)
    case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, 0x40), (0x803BAC90, 4, 1), (0x803B7CD8, 4, n + 1), (OPT + 0x1C, 1, 1), (0x803BAB50, 4, 0x807F1000),
                                     (0x807F1008, 4, 0xA5A5A5A5), (0x807F100C, 4, 0xA5A5A5A5)],
         stubs=VL, note='display list into clear memory (first words stale), n %d' % (n + 1))
case('tf_venue_load', TF, pokes=[GFX, (VENUE, 1, 0x40), (0x803BAC90, 4, 9), (0x803BAC54, 4, 0), (0x803BAC58, 4, 0), (0x803BAC5C, 4, 0)],
     stubs=VL + ['80092E2C:807F0100/4', '8008E398:8007/4'], note='name text arguments logged, stale position')
# venue anim: exact boundaries (frame time 0.25)
DT25 = FP(0x8002EB94, 0.25)
case('tf_venue_anim', TF, pokes=[GFX, DT25, (0x803BAC78, 4, 0), (0x803BAC90, 4, 1), FP(0x803BACCC, 1.0)], stubs=VA, note='blend falls to exactly 0')
case('tf_venue_anim', TF, pokes=[GFX, DT25, FP(0x803BACCC, 0.0)], stubs=VA, note='blend rises to exactly 1')
case('tf_venue_anim', TF, pokes=[GFX, DT25, FP(0x803B92D8, 10.0), FP(0x803B8350, 9.75)], stubs=VA, note='spin reaches exactly the modulus')
# venue draw: phase reaches exactly 1; heading row absent (row 6 alone draws block 6)
case('tf_venue_draw', TF, pokes=[GFX, FP(0x8002EB94, 2.5), FP(0x803B7CE0, 0.5), (0x803B7CD8, 4, 2)], note='phase reaches exactly 1')
case('tf_venue_draw', TF, pokes=[GFX, (0x803B7CD8, 4, 2)] + HB[:19] + [(0x803B7CE4 + 0x48 * 19, 4, -1)] + VB, note='rows 0..18, no heading')
case('tf_venue_draw', TF, pokes=[GFX, (0x803B7CD8, 4, 2), (0x803B7CE4 + 0x48 * 7, 4, 7), (0x803B7CE4 + 0x48 * 19, 4, -1),
                                 (0x803BAAE8 + 16 * 7 + 8, 4, 0x802F1B00), (0x803BAAE8 + 16 * 7 + 12, 4, 0x802F0180)], note='row 7 with a block, no heading')
# rows: the set-up flag word read whole, the style word, stale second z, callee arguments logged
case('tf_rows', TF, pokes=[GFX, (0x803B7714, 4, 0), (0x803B7718, 4, 0x01000000)], note='rows not set up, snap word high byte')
case('tf_rows', TF, pokes=[GFX, (0x803B8398, 4, 0x11223344)] + [(0x803B6B14 + 0x40 * k + 0x38, 4, 0) for k in range(21)], note='style word, stale z')
case('tf_rows', TF, pokes=[GFX], stubs=['800B24EC:0/5', '8008D870/3', '8008AE8C/3', '8008B0D8/3'], note='text / model calls logged')
case('tf_rows', TF, pokes=[GFX, FP(0x8002EB94, 0.0)] + [(0x803B6B14 + 0x40 * k + 8, 4, 0x3FC90FDB) for k in range(21)], note='highlight == 0x803B92EC, dt 0')
# frame: the count word's neighbours, exact sky boundaries (dt 0), the sky calls logged
case('tf_frame', TF, pokes=[GFX, (CNT, 2, 0x109), (0x803BA89A, 2, 0x5A5A)], stubs=['8038BBB4'], note='stale count high byte')
case('tf_frame', TF, pokes=[GFX, FP(0x8002EB94, 0.0), (0x80152570, 1, 1), FP(0x803B8290, 0.0)], stubs=['8038BBB4'], note='sky exactly 0, falling')
case('tf_frame', TF, pokes=[GFX, FP(0x8002EB94, 0.0), FP(0x803B8290, 6.2831855)], stubs=['8038BBB4'], note='sky exactly the modulus, rising')
case('tf_frame', TF, pokes=[GFX], stubs=['8038BBB4', '8008D6B0/2', '80090E9C/2fx', '800FD754/5'], note='sky transform calls logged')
# release: a stale word next to the gfx task count (the count is read as s16 at 0x8002EB70)
case('tf_snd_release', TF, pokes=[GFX, (0x8002EB72, 1, 1)], stubs=SND, note='byte after the gfx task count')
# batch 12 (HWONLY rule, docs/056 sec. 9: force the status where cheap): gfx tasks in flight at entry; the count
# drops to 0 at its 2nd read (wait entered, inner loop not taken) / 3rd read (the bnel spin taken once)
for n in (2, 3):
    for h in (-1, 0x8005):
        case('tf_snd_release', TF, pokes=[(0x8002EB70, 2, 1), (0x803B8284, 4, h)], stubs=SND, spin=n,
             note='gfx task in flight, count drops at read %d, name object %X' % (n, h & 0xFFFFFFFF))
case('tf_rows', TF, pokes=[GFX, (0x803B7718, 4, 1), FP(0x803B771C, 2.0), (CNT, 2, 2), (CUR, 2, 1)], note='scale 2, 2 rows, cursor 1')
case('tf_rows', TF, pokes=[GFX, FP(0x8002EB94, 0.0), FP(0x803B75DC, 6.2831855)], note='spin exactly the modulus')
case('tf_rows', TF, pokes=[GFX, FP(0x803B7608, -71.0), FP(0x803BA85C, 60.0), FP(0x803B6B14 + 0x34, -98.0), FP(0x803BA87C, 60.0)],
     note='follow speeds equal to 6 x distance')
