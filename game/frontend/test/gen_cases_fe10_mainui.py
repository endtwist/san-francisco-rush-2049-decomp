# gen_cases_fe10_mainui.py — cases of gamecore/frontend/fe10_mainui.c (the name-entry board
# 0x800D91A0 and its IPA statics 0x800D816C / 0x800D8C58 / 0x800D7D40 / 0x800D7DC4); exec'd by
# gen_cases_fe10.py with its globals (case, d, out).
#
# Base states: the front-end players-screen dump (gamecore/frontend/fixtures/players.bin.gz,
# state 0x20, board never set up) and race dumps (gamecore/battle/fixtures/race_t1.bin.gz one
# player, battle_k1.bin.gz two players; state 0x400000). Every captured state has the board
# idle (set-up 0, no player active), so the board paths are driven by designed pokes: set-up
# flag, active / shown bytes, pad edge words (record +4), cursor / scroll / marks, the name
# bytes, the profile bytes 0x80144031 / 0x80144036, the column records of 0x80111998.
# Stubbed on both sides (arguments logged): the menu sound 0x80092360 (message-queue wait,
# eret in mipsi; also reached from 0x800B5FC4), 0x800D9058 (osRecvMesg) where the set-up runs,
# and the object / text allocators where the dump has no live pool for them.
MU = 'mainui'
PLY = '${DUMPS}/../gamecore/frontend/fixtures/players.bin.gz'
RACE = '${DUMPS}/../gamecore/battle/fixtures/race_t1.bin.gz'
BAT = '${DUMPS}/../gamecore/battle/fixtures/battle_k1.bin.gz'
STATE, NPL, ACT, SETUP, SND, DONE = 0x801174B4, 0x80151AD0, 0x8015418C, 0x80113ED4, 0x80113ED8, 0x80113EDC
SHOWN, NCOLS, LINK = 0x8014A10C, 0x8014A10A, 0x80157244
REC = lambda i: 0x8014A118 + 0x4C * i
CUR = lambda i: 0x8014A0F8 + 2 * i
TOP = lambda i: 0x8014A100 + 2 * i
SEL = lambda i: 0x80149DA8 + 10 * i
DUP = lambda i: 0x80149DD4 + i
NAME = lambda k: 0x8013C068 + 10 * k
PRS = lambda k: 0x80144036 + 0x304 * k
BOARD = lambda p: 0x80111998 + 0x440 * p
BUILT = lambda p: 0x80154618 + 4 * p
SNAP = lambda p: 0x80154630 + 4 * p
SND92 = '80092360/4'
SETUPSTUB = ['800D9058']


def mc(fn, dump, pokes=None, stubs=None, args=None, note=''):
    case(fn, 'fx:track', pokes=pokes, stubs=[SND92] + (stubs or []), args=args, note=note)
    out[-1] = out[-1].replace(d('fx:track'), dump, 1)


def act(*pk, i=0, state=0x20, cur=0, top=0, pad=0, prof=0, dup=0, sel=None, name=None, ncols=7, prs=1, n=1):
    """set-up done, player i's board active and shown (no first-frame init), cursor cur, pad edge
    word, profile prof, marks, name bytes (10), columns shown, profile byte 0x80144036"""
    q = [(SETUP, 1, 1), (STATE, 4, state), (NPL, 2, n), (ACT + i, 1, 1), (SHOWN + i, 1, 1), (CUR(i), 2, cur), (TOP(i), 2, top),
         (REC(i) + 4, 4, pad), (REC(i) + 1, 1, prof), (DUP(i), 1, dup), (NCOLS, 2, ncols), (PRS(prof), 1, prs), (LINK, 1, 0), (DONE, 4, 0)]
    for k in range(10):
        q.append((SEL(i) + k, 1, (sel or [0] * 10)[k]))
    nm = name or [0, 1, 2, 3, 4, 5, 6, 7, 10, 11]
    for k in range(10):
        q.append((NAME(prof) + k, 1, nm[k]))
    return q + list(pk)


# ---- set-up ------------------------------------------------------------------------------------
mc(MU, PLY, stubs=SETUPSTUB, note='players screen as captured (set-up)')
mc(MU, RACE, stubs=SETUPSTUB, note='race as captured: set-up returns, no board active')
mc(MU, BAT, stubs=SETUPSTUB, note='battle as captured')
for n in (0, 1, 2, 3, 4, 5, -1):
    mc(MU, PLY, pokes=[(NPL, 2, n)], stubs=SETUPSTUB, note='set-up, %d players' % n)
for n in (1, 2, 3):
    for a in ((1, 0, 0, 0), (0, 0, 0, 1), (2, 0, 0, 0), (0, 1, 1, 1)):
        mc(MU, PLY, pokes=[(NPL, 2, n)] + [(ACT + k, 1, a[k]) for k in range(4)], stubs=SETUPSTUB + ['800D8C58/0k'],
           note='front-end set-up %d players active %s' % (n, a))
for n in (0, -1, 4, 5):
    mc(MU, RACE, pokes=[(NPL, 2, n)], stubs=SETUPSTUB, note='race set-up %d players' % n)
# race state: a pad bit 2 activates an inactive board (0x7C0000 states only)
for state in (0x400000, 0x40000, 0x800000, 0x20):
    for pad in (2, 1, 0xFFFFFFFD):
        mc(MU, RACE, pokes=[(SETUP, 1, 1), (STATE, 4, state), (ACT, 1, 0), (REC(0) + 4, 4, pad)], note='activate state %X pad %X' % (state, pad))
mc(MU, PLY, pokes=[(SETUP, 1, 1)], note='set up, nobody active')
mc(MU, PLY, pokes=[(SETUP, 1, 0x80)], note='set-up flag 0x80')

# ---- first frame of a board (init: name copied, objects built in a race-side state) -----------
for dump, i, n in ((PLY, 0, 1), (BAT, 1, 2), (RACE, 0, 1)):
    for state in (0x20, 0x400000, 0x40000):
        for car in (None, 0):
            pk = act(i=i, n=n, state=state, cur=3, top=2, dup=1, sel=[1] * 10) + [(SHOWN + i, 1, 0)]
            if car is not None:
                pk.append((REC(i) + 0x48, 4, car))
            mc(MU, dump, pokes=pk, stubs=['800D8C58/0k'], note='init player %d state %X car %s' % (i, state, car))
mc(MU, BAT, pokes=act(i=1, n=2, state=0x400000) + [(SHOWN + 1, 1, 0)], note='init, 0x800D8C58 as ROM')

# ---- cursor: validity, up / down, skipping -----------------------------------------------------
for cur in (0, 5, 7, 8, 9, 10, 11, 12, -1, 30):
    for prs in (0, 1):
        for pad in (0, 0x400, 0x800, 0xC00):
            mc(MU, PLY, pokes=act(cur=cur, prs=prs, pad=pad), note='cursor %d prs %d pad %X' % (cur, prs, pad))
SELP = [1, 0, 0, 1, 0, 0, 0, 0, 0, 1]
for cur in (0, 1, 3, 8, 9, 10, 11):
    for pad in (0, 0x400, 0x800):
        for dup in (0, 1, 2):
            mc(MU, PLY, pokes=act(cur=cur, pad=pad, dup=dup, sel=SELP, name=[1, 2, 3, 1, 4, 5, 6, 7, 10, 1]),
               note='marks cursor %d pad %X dup %d' % (cur, pad, dup))
# ---- scroll window ------------------------------------------------------------------------------
for ncols in (0, 1, 3, 7, 11, 12):
    for cur in (0, 4, 9, 11):
        for top in (-3, 0, 2, 6, 11):
            mc(MU, PLY, pokes=act(cur=cur, top=top, ncols=ncols), note='scroll ncols %d cursor %d top %d' % (ncols, cur, top))
# ---- edit ---------------------------------------------------------------------------------------
CARR = 0x807F0300
for pad in (2, 0x1000, 0x2000, 0x3000, 0x1002):
    for cur in (0, 4, 9, 10, 11):
        for v in (0, 1, 0x18, 0x19, 0x1A, -1, 0x7F):
            nm = [v, 1, 2, 3, v, 5, 6, 7, 0x0C, v]
            mc(MU, BAT, pokes=act(cur=cur, pad=pad, name=nm, state=0x20) + [(REC(0) + 0x48, 4, CARR), (CARR, 4, CARR + 0x10),
                                                                           (CARR + 0x10 + 0x2B, 1, v & 0xFF)],
               note='edit pad %X cursor %d value %d' % (pad, cur, v))

# ---- duplicate letters --------------------------------------------------------------------------
for nm in ([1, 2, 3, 4, 5, 6, 7, 10, 11, 12], [1, 1, 3, 4, 5, 6, 7, 10, 11, 12], [8, 0x15, 3, 4, 5, 6, 7, 10, 11, 12],
           [0x15, 8, 3, 4, 5, 6, 7, 10, 11, 12], [9, 0x16, 3, 4, 5, 6, 7, 10, 11, 12], [0x16, 9, 3, 4, 5, 6, 7, 10, 11, 12],
           [0x13, 0x13, 0x19, 0x19, 5, 6, 7, 10, 11, 12], [8, 9, 0x15, 0x16, 5, 6, 7, 10, 11, 12], [2, 3, 4, 5, 6, 7, 10, 11, 12, 2],
           [0x16, 8, 9, 0x15, 5, 6, 7, 10, 11, 12], [0x15, 9, 8, 0x16, 0x13, 6, 0x19, 10, 11, 12]):
    for pad in (0, 5, 1, 4):
        mc(MU, PLY, pokes=act(cur=3, pad=pad, name=nm, sel=[1] * 10, dup=1), note='marks name %s pad %X' % (nm, pad))
# ---- closing ------------------------------------------------------------------------------------
# A / START without duplicates: 0x800B5FC4 (sound stubbed), name compare 0x800A1910 (ROM), 0x800D7E88, 0x800D7D40
for car in (0, 0x807F0300):
    for same in (0, 1):
        nm = [1, 2, 3, 4, 5, 6, 7, 10, 11, 12]
        pk = act(cur=3, pad=1, name=nm, prof=0) + [(REC(0) + 0x48, 4, car), (0x807F0300, 4, 0x807F0400)]
        if same:
            pk += [(0x807F0400 + 0x21 + k, 1, nm[k]) for k in range(10)] + [(0x80146150, 4, 0x807F0400)]
        else:
            pk += [(0x807F0400 + 0x21 + k, 1, 0x30 + k) for k in range(10)] + [(0x80146150, 4, 0x807F0400)]
        for dump in (PLY, BAT):
            mc(MU, dump, pokes=pk, note='close car %X same name %d' % (car, same))
mc(MU, BAT, pokes=act(i=1, n=2, cur=3, pad=4, prof=1, name=[1, 2, 3, 4, 5, 6, 7, 10, 11, 12]), note='close player 2 START')
mc(MU, PLY, pokes=act(cur=3, pad=1, prof=2, name=[1, 2, 3, 4, 5, 6, 7, 10, 11, 12]) + [(REC(0) + 0x48, 4, 0)], note='close profile 2')
# race side: the car's object record says close (0x80144031 [idx] == 0)
OBJ = 0x807F0500
for idx_b in (0, 1):
    for o in (0, OBJ + 0x40):
        for car in (0, 0x807F0300):
            pk = act(state=0x20, cur=3, pad=0) + [(REC(0) + 0x48, 4, car), (0x807F0300, 4, OBJ), (OBJ + 8, 4, o),
                                                      (OBJ + 0x40, 4, OBJ + 0x80), (OBJ + 0x80 + 0x10, 1, 3), (0x80144031 + 0x304 * 3, 1, idx_b)]
            mc(MU, RACE, pokes=pk, note='front-end close test idx byte %d o %X car %X' % (idx_b, o, car))
# ---- the end of the frame ----------------------------------------------------------------------
for link in (0, 1):
    for done in (0, 2):
        for n in (0, 1, 2):
            for a in (0, 1, 2):
                mc(MU, PLY, pokes=[(SETUP, 1, 1), (LINK, 1, link), (DONE, 4, done), (NPL, 2, n), (ACT, 1, a), (ACT + 1, 1, 0), (REC(0) + 1, 1, 5),
                                    (REC(1) + 1, 1, 5), (SND, 4, 0)],
                   note='end link %d done %d players %d act %d' % (link, done, n, a))
for state in (0x20, 0x400000):
    mc(MU, PLY, pokes=[(SETUP, 1, 1), (STATE, 4, state), (DONE, 4, 2), (REC(0) + 1, 1, 5), (SND, 4, 0)],
       stubs=['800B45BC/1', '800B4FB0/1'] if state == 0x400000 else [], note='end close state %X' % state)
mc(MU, RACE, pokes=[(SETUP, 1, 1), (DONE, 4, 2), (REC(0) + 1, 1, 5), (SND, 4, 0)], note='end close, race dump, callees as ROM')

# ---- cursor loops: wrap, refused columns 8 / 10 while stepping -----------------------------------
SEL1 = 0x80149DA8 + 10   # player 2's marks follow player 1's: sel[10..] of player 1
for cur, sel, extra, prs, pad in ((12, [0] * 10, [(SEL1 + 2, 1, 0)], 1, 0), (7, [1, 1, 1, 1, 1, 1, 1, 0, 1, 1], [], 1, 0),
                                   (9, [1] * 9 + [0], [(SEL1, 1, 1)], 0, 0), (9, [1] * 9 + [0], [(SEL1, 1, 0)], 0, 0),
                                   (7, [1, 1, 1, 1, 1, 1, 1, 0, 1, 1], [], 1, 0x800), (9, [1] * 10, [(SEL1, 1, 1)], 0, 0x800),
                                   (11, [1] * 10, [(SEL1, 1, 1)], 0, 0x400), (0, [1] * 10, [(SEL1, 1, 1)], 0, 0x400),
                                   (9, [1] * 10, [(SEL1, 1, 1)], 1, 0x800), (11, [1] * 10, [(SEL1, 1, 1)], 1, 0x400)):
    for dup in (1, 0):
        mc(MU, PLY, pokes=act(*extra, cur=cur, sel=sel, dup=dup, prs=prs, pad=pad, name=[1, 1, 3, 4, 5, 6, 7, 10, 11, 12]),
           note='cursor loop %d marks %s dup %d prs %d pad %X' % (cur, sel, dup, prs, pad))

# ==== 0x800D8C58 (build the board objects; player = the caller's word sp+0) ====================
for dump in (PLY, BAT):
    for p in (0, 1):
        mc('mainui_setup', dump, args=[p], note='set-up player %d' % p)
# designed: some records already built (+4 != -1), every string id class, players count 1 / 2
for ids in ((0, 1, 2, 9, 10, 3), (4, 5, 6, 7, 8, 3)):
    for npl in (1, 2):
        pk = [(NPL, 2, npl)] + [(BOARD(0) + 0x40 * k, 4, ids[k % 6]) for k in range(17)] + [(BOARD(0) + 0x40 * k + 4, 4, 0xFFFFFFFF) for k in range(17)]
        pk += [(BOARD(0) + 0x40 * 3 + 4, 4, 5), (BOARD(0) + 0x40 * 16 + 4, 4, 0x10000)]
        mc('mainui_setup', PLY, pokes=pk, args=[0], note='set-up ids %s players %d' % (ids, npl))
for lang in (1,):
    mc('mainui_setup', PLY, pokes=[(0x80140BDC, 1, lang), (NPL, 2, 3)], args=[0x100], note='set-up language %d, player word 0x100' % lang)

# ==== 0x800D816C (the board update; player in t2) ==============================================
BPLY = '${DUMPS}/fedraw/mainui_built_ply.bin.gz'
BBAT = '${DUMPS}/fedraw/mainui_built_bat.bin.gz'
FT = 0x8002EB94
def fl(x):
    import struct
    return struct.unpack('>I', struct.pack('>f', x))[0]
mc('mainui_board', PLY, args=[0], note='board not built: returns')
for dump, ps in ((BPLY, (0,)), (BBAT, (0, 1))):
    for p in ps:
        for cur in (0, 3, 8, 10, 11):
            for snap in (1, 0):
                mc('mainui_board', dump, pokes=[(CUR(p), 2, cur), (SNAP(p), 4, snap)], args=[p], note='board player %d cursor %d snap %d' % (p, cur, snap))
# moving: lifts mid-way, scroll speeds, frame time, origin far from the target
for dt in (0.0167, 0.1, 1.5):
    for spd in (0.0, 5.0, 1e4):
        for lift in (0.0, 0.3, 50.0, -1.0):
            pk = [(CUR(0), 2, 4), (SNAP(0), 4, 0), (FT, 4, fl(dt)), (0x80154648, 4, fl(spd)), (0x80154FC0, 4, fl(spd)),
                  (BOARD(0) + 0x3B4, 4, fl(-300.0)), (BOARD(0) + 0x388, 4, fl(lift * 3))]
            pk += [(BOARD(0) + 0x40 * k + 8, 4, fl(lift)) for k in range(12)]
            pk += [(BOARD(0) + 0x40 * k + 0x34, 4, fl(lift * 100 - 50)) for k in range(12)]
            mc('mainui_board', BPLY, pokes=pk, args=[0], note='board moving dt %g speed %g lift %g' % (dt, spd, lift))
# layout extremes: shown window, alpha ramps
for y0, y1 in ((120.0, -120.0), (95.0, -120.0), (10.0, -10.0), (-50.0, 50.0)):
    for cur in (0, 6, 11):
        for top in (0.0, -200.0, 200.0):
            pk = [(CUR(0), 2, cur), (SNAP(0), 4, 1), (0x80112AA8, 4, fl(y0)), (0x80112AAC, 4, fl(y1))]
            pk += [(BOARD(0) + 0x40 * k + 0x34, 4, fl(top + 20 * k)) for k in range(12)]
            mc('mainui_board', BPLY, pokes=pk, args=[0], note='board layout %g %g cursor %d top %g' % (y0, y1, cur, top))
            pk[1] = (SNAP(0), 4, 0)
            mc('mainui_board', BPLY, pokes=pk, args=[0], note='board layout %g %g cursor %d top %g moving' % (y0, y1, cur, top))
# the full frame on a built board (0x800D816C as ROM through the IPA map)
for dump, i, n in ((BPLY, 0, 1), (BBAT, 1, 2)):
    for pad in (0, 0x800, 0x2000, 1):
        mc(MU, dump, pokes=[(SETUP, 1, 1), (NPL, 2, n), (REC(i) + 4, 4, pad), (CUR(i), 2, 3)], note='frame on a built board player %d pad %X' % (i, pad))

# ==== 0x800D7D40 (release a board; player in s4) / 0x800D7DC4 (close every board) ==============
for dump in (BPLY, BBAT, PLY):
    for p in (0, 1, 0x101):
        mc('mainui_clear', dump, args=[p], note='clear player word %X' % p)
    for snd in (0, 0x8004):
        mc('mainui_close', dump, pokes=[(SND, 4, snd)], stubs=['800B358C/1'], note='close, sound %X' % snd)
mc('mainui_close', BPLY, note='close, callees as ROM')
# window taller than the columns (f0 >= f10) and a negative column spacing (the alpha ramps go
# below 0: the float->unsigned conversion's negative arm gives 0xFFFFFFFF)
for y0, y1, sp in ((2000.0, -2000.0, 40.0), (120.0, -120.0, -40.0), (-120.0, 120.0, -40.0), (50.0, -50.0, -4.0)):
    for cur in (0, 11):
        pk = [(CUR(0), 2, cur), (SNAP(0), 4, 1), (0x80112AA8, 4, fl(y0)), (0x80112AAC, 4, fl(y1)), (0x80112AA0, 4, fl(sp))]
        mc('mainui_board', BPLY, pokes=pk, args=[0], note='board layout %g %g spacing %g cursor %d' % (y0, y1, sp, cur))

# ==== designed against the mutation survivors (dumps/fedraw/mutation_mainui.txt) ==============
GARB = [(0x80112A98 + 4 * k, 4, 0x41414141 + k) for k in range(8)]
# set-up over garbage layout floats / done word / shown bytes, every player count
for n in (1, 2, 3, 4):
    mc(MU, PLY, pokes=GARB + [(NPL, 2, n), (ACT + n - 1, 1, 1), (DONE, 4, 7)], stubs=SETUPSTUB + ['800D8C58/0k'], note='set-up over garbage, %d players' % n)
    mc(MU, RACE, pokes=GARB + [(NPL, 2, n), (DONE, 4, 7)] + [(SHOWN + k, 1, 0x11 + k) for k in range(5)], stubs=SETUPSTUB,
       note='race set-up over garbage, %d players' % n)
mc(MU, PLY, pokes=[(NPL, 2, 0), (ACT, 1, 1)], stubs=SETUPSTUB, note='front-end set-up, 0 players, board 0 active')
mc(MU, RACE, pokes=[(SETUP, 1, 1), (STATE, 4, 1), (ACT, 1, 0), (REC(0) + 4, 4, 2)], note='state 1, pad 2: no activation')
# first frame: name source per profile, distinct car / profile-table sources, the next name's first byte
for prof in (0, 1, 2):
    for car in (0, 0x807F0300):
        pk = act(prof=prof, cur=0) + [(SHOWN, 1, 0), (REC(0) + 0x48, 4, car), (0x807F0300, 4, 0x807F0600),
                                      (0x8014A0D0, 4, 0x807F0700), (0x80146150 + 4 * prof, 4, 0x807F0400)]
        pk += [(0x807F0600 + 0x21 + k, 1, 0x40 + k) for k in range(12)] + [(0x807F0400 + 0x21 + k, 1, 0x60 + k) for k in range(12)]
        pk += [(0x807F0700 + 0x21 + k, 1, 0x70 + k) for k in range(12)] + [(NAME(prof + 1), 1, 0x55)]
        mc(MU, PLY, pokes=pk, stubs=['800D8C58/0k'], note='first frame profile %d car %X' % (prof, car))
# the profile byte 0x80144036 of profiles 1 / 2 on column 10 (record +2 a different profile)
for prof in (1, 2):
    for prs in (0, 1):
        for cur in (9, 10):
            mc(MU, PLY, pokes=act(prof=prof, prs=prs, cur=cur, pad=0x800) + [(REC(0) + 2, 1, 3), (PRS(3), 1, 1 - prs), (PRS(0), 1, 1 - prs)],
               note='profile %d byte %d cursor %d' % (prof, prs, cur))
# column 11 with pad 1 (A is bit 2); car colour 2 + 1; letters at the wrap with 0x800D8078 forced to accept
mc(MU, PLY, pokes=act(cur=11, pad=1), stubs=['800B5FC4/1'], note='column 11, pad 1')
for v, pad in ((2, 0x2000), (0, 0x1000), (3, 0x1000)):
    mc(MU, BAT, pokes=act(cur=10, pad=pad) + [(REC(0) + 0x48, 4, CARR), (CARR, 4, CARR + 0x10), (CARR + 0x10 + 0x2B, 1, v)],
       note='colour %d pad %X' % (v, pad))
for v, pad in ((1, 0x1000), (0, 0x1000), (0x19, 0x2000), (0x18, 0x2000)):
    mc(MU, PLY, pokes=act(cur=2, pad=pad, name=[0, 1, v, 3, 4, 5, 6, 7, 10, 11]), stubs=['800D8078:1/1'], note='letter %d pad %X, accepted' % (v, pad))
# closing: marks outside the 10 (the next player's first mark, bytes before), profile 6, the changed flag clear
for pk, note in (([(SEL1, 1, 1)], 'next player mark'), ([(SEL(0) - 1 - k, 1, 1) for k in range(10)], 'bytes before the marks')):
    mc(MU, PLY, pokes=act(cur=3, pad=1, name=[1, 2, 3, 4, 5, 6, 7, 10, 11, 12]) + pk, stubs=['800B5FC4/1'], note='close, ' + note)
for prof in (0, 1, 6):
    for same in (0, 1):
        nm = [1, 2, 3, 4, 5, 6, 7, 10, 11, 12]
        src = 0x807F0400 if same else 0x807F0800
        pk = act(cur=3, pad=1, name=nm, prof=prof) + [(REC(0) + 0x48, 4, 0x807F0300), (0x807F0300, 4, src), (0x8014A0D0, 4, 0x807F0700),
                                                      (0x80146150 + 4 * prof, 4, 0x807F0900), (0x80139300 + prof, 1, 0), (0x80139301 + prof, 1, 0)]
        pk += [(0x807F0400 + 0x21 + k, 1, nm[k]) for k in range(10)] + [(0x807F0400 + 0x21 + 10, 1, 0x33)]
        pk += [(0x807F0800 + 0x21 + k, 1, nm[k] + (k == 9)) for k in range(10)]
        pk += [(NAME(prof) + 10, 1, 0x44)]
        # 0x800D7E88 (0) consumes the changed flags 0x80139300 (stubbed, argument logged, so the flag stays visible)
        mc(MU, PLY, pokes=pk, stubs=['800B5FC4/1', '800D7E88/1'], note='close profile %d same %d' % (prof, same))
        mc(MU, PLY, pokes=pk + [(REC(0) + 0x48, 4, 0)], stubs=['800B5FC4/1', '800D7E88/1'], note='close profile %d same %d, profile table' % (prof, same))
# end of frame: player 2 active only, one more byte after the players
for n, a0, a1 in ((2, 0, 1), (1, 0, 1), (2, 1, 0)):
    mc(MU, PLY, pokes=[(SETUP, 1, 1), (DONE, 4, 2), (NPL, 2, n), (ACT, 1, a0), (ACT + 1, 1, a1), (REC(0) + 1, 1, 5), (REC(1) + 1, 1, 5), (SND, 4, 0)],
       note='end %d players act %d %d done 2' % (n, a0, a1))
# board with language 2 (text column 1)
mc('mainui_board', BPLY, pokes=[(CUR(0), 2, 3), (0x80140BDC, 1, 2)], args=[0], note='board, language 2')
# first frame with the bytes around player 1's marks set (the clears of the marks must stay inside them)
for i, n in ((0, 1), (1, 2)):
    pk = act(i=i, n=n, cur=0) + [(SHOWN + i, 1, 0)] + [(0x80149DA0 + k, 1, 0x55) for k in range(0x34) if not (SEL(i) <= 0x80149DA0 + k < SEL(i) + 10)]
    mc(MU, PLY, pokes=pk, stubs=['800D8C58/0k'], note='first frame player %d, neighbour marks set' % i)
