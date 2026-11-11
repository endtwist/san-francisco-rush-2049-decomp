# gen_cases_fe10_attract.py — cases of gamecore/frontend/fe10_attract.c (the animation task
# 0x800C0AC0 and its statics 0x800C00E0 / 0x800C04CC); exec'd by gen_cases_fe10.py with its globals
# (case, d, out).
#
# Base states: emulator captures of the attract race (state 8) made with controller input only
# from power-on (tools/gate/emu m64sf, program dumps/fedraw/emu_attract.prog: START once, then no
# input): dumps/fedraw/emu_attract_368.bin.gz (368 frames into state 8; 21 live animation tasks
# 0x80138880 + 0x18 k) and emu_attract_583.bin.gz (583 frames in). Designed perturbations: the
# control flags of each animation D (+0x10), its linked animation's flags, the state's key / flags /
# time, the key flags, the type record's frame-sound / spin fields, game state, mode 5 distances.
import struct as _st
A368 = '${DUMPS}/fedraw/emu_attract_368.bin.gz'
A583 = '${DUMPS}/fedraw/emu_attract_583.bin.gz'
TASKS = [0x80138880 + 0x18 * k for k in range(21)]
# entity, state, animation of each task in the 368 capture
E368 = [0x8014e860, 0x8014e7f0, 0x8014e780, 0x8014e710, 0x8014e6a0, 0x8014e630, 0x8014e5c0, 0x8014e550, 0x8014e4e0,
        0x8014e470, 0x8014e400, 0x8014e390, 0x8014e320, 0x8014e2b0, 0x8014e240, 0x8014e1d0, 0x8014e160, 0x8014e0f0,
        0x8014e080, 0x8014e010, 0x8014dfa0]
S368 = [0x80276000 + 0x48 * k for k in range(21)]
D368 = [0x804dec3c, 0x804dec18, 0x804debd0, 0x804deb64, 0x804deb40, 0x804deaf8, 0x804dead4, 0x804dea8c, 0x804dea68,
        0x804dea44, 0x804dea20, 0x804de9fc, 0x804de9d8, 0x804de9b4, 0x804de990, 0x804de96c, 0x804de948, 0x804de924,
        0x804de8dc, 0x804de8b8, 0x804de870]
FT = 0x8002EB94


def ac(fn, dump, args, pokes=None, stubs=None, note=''):
    case(fn, 'fx:track', args=args, pokes=pokes, stubs=stubs, note=note)
    out[-1] = out[-1].replace(d('fx:track'), dump, 1)


def f(x):
    return _st.unpack('>I', _st.pack('>f', x))[0]


# ---- as captured -----------------------------------------------------------------------------------
for dump in (A368, A583):
    for t in TASKS:
        ac('attract', dump, [t, 1], note='task %08X as captured' % t)
for t in TASKS[:3]:
    ac('attract', A368, [t, 0], note='a1 0: removal')
    ac('attract', A368, [t, 0x10000], note='a1 0x10000: (s16) 0')
for k in range(21):
    ac('att_rot', A368, [E368[k]], note='E %08X' % E368[k])
    ac('att_pos', A368, [E368[k]], note='E %08X' % E368[k])
# game-state gate / pause word
for gs in (0x8, 0x40000, 0x400000, 0x10, 0x4, 0x80000000):
    ac('attract', A368, [TASKS[9], 1], pokes=[(0x801174B4, 4, gs)], note='game state %X' % gs)
ac('attract', A368, [TASKS[9], 1], pokes=[(0x801170FC, 4, 1)], note='pause word set')

# ---- designed --------------------------------------------------------------------------------------
NKEYS = [2, 2, 2, 4, 4, 2, 2, 2, 2, 5, 2, 5, 4, 2, 2, 2, 7, 7, 2, 2, 2]
KEYS = {0: 0x804de7e8, 9: 0x804dde14, 19: None}


def keyw(i, k, off):
    """address of field off of key k of task i's animation (keys pointer read from the 368 capture)"""
    return KEYS[i] + 0x44 * k + off


T0, D0, S0, E0 = TASKS[0], D368[0], S368[0], E368[0]     # D2 = D368[20], its state S368[20]
D2, S2 = D368[20], S368[20]
T9, D9, S9, E9 = TASKS[9], D368[9], S368[9], E368[9]     # type 17 (spin), 5 keys
# control flags (D flag 0x40) on task 0
for sf in (4, 8, 0xC):
    for fx in (0, 0x400, 0x100, 0x200, 0x600, 0x700, 0x300, 0x500):
        ac('attract', A368, [T0, 1], pokes=[(D0 + 0x10, 4, 0x4040 | fx), (S0 + 0xE, 2, sf), (S0 + 4, 4, f(0.5))],
           note='ctrl 0x4000 | %X, S flags %X' % (fx, sf))
for d2f in (0x100, 0, 0x1100):
    for fx in (0x2000 | 0x100000, 0x2000 | 0x100000 | 0x8000, 0x2000, 0x100000 | 0x600):
        ac('attract', A368, [T0, 1], pokes=[(D0 + 0x10, 4, 0x40 | fx), (D2 + 0x10, 4, d2f)], note='ctrl %X, D2 flags %X' % (fx, d2f))
for d2f in (0x100, 0, 0x9d4):
    for s2f in (4, 8):
        for fx in (0x600, 0x1600, 0x201600, 0x200600, 0x209600, 0x9600, 0x1700, 0x400, 0x200):
            ac('attract', A368, [T0, 1], pokes=[(D0 + 0x10, 4, 0x40 | fx), (D2 + 0x10, 4, d2f), (S2 + 0xE, 2, s2f), (S2 + 4, 4, f(0.25))],
               note='ctrl %X, D2 flags %X, S2 flags %X' % (fx, d2f, s2f))
# key stepping on task 9 (5 keys, durations ~3 s)
for sf in (4, 8):
    for k in (0, 1, 3, 4):
        for dfl in (0x1d, 0x9d, 0x401d, 0x1c, 0x1f, 0x3d, 0x1e, 0x4002, 0x80):
            for tm in (3.0, 7.0, 40.0):
                ac('attract', A368, [T9, 1], pokes=[(S9 + 0xE, 2, sf), (S9 + 0xC, 2, k), (S9 + 4, 4, f(tm)), (D9 + 0x10, 4, dfl)],
                   note='step S %X key %d D %X time %s' % (sf, k, dfl, tm))
# a key with flag 0x40 (stop) after the current one; key flags at the end (2 / 0x10 / 4)
for k in (0, 2, 3):
    ac('attract', A368, [T9, 1], pokes=[(S9 + 0xC, 2, k), (S9 + 4, 4, f(3.5)), (keyw(9, k + 1, 0x40), 4, 0x54)], note='stop key after %d' % k)
for kf in (0, 2, 0x10, 0x14, 0x16, 0x12, 0x6, 0x4, 0x10000008, 0x8):
    for sf in (4, 8):
        pk = [(keyw(9, k, 0x40), 4, kf) for k in range(5)]
        ac('attract', A368, [T9, 1], pokes=pk + [(S9 + 0xE, 2, sf), (S9 + 4, 4, f(1.0))], note='key flags %X S %X' % (kf, sf))
        ac('attract', A368, [T9, 1], pokes=pk + [(S9 + 0xE, 2, sf), (S9 + 4, 4, f(1.0)), (D9 + 0x10, 4, 0x11d)], note='key flags %X S %X stopped' % (kf, sf))
# moved + stopped (0x100 set by a stop key): camera_fov_control
ac('attract', A368, [T9, 1], pokes=[(S9 + 0xC, 2, 2), (S9 + 4, 4, f(3.5)), (keyw(9, 3, 0x40), 4, 0x40)], note='stop key, moved')
# type record: frame animation (+0x14) and spin (+0x10 == 4)
T19, E19, D19 = TASKS[19], E368[19], D368[19]
TY19 = 0x80117530 + 19 * 0x30
for snd in (0x169, 0x16D, 0x100, -1):
    for tm in (0.01, 0.05, -1.0):
        for cnt, n5a in ((0, 8), (7, 8), (0x7FFF, 0x7FFF), (3, 0), (-2, 3)):
            ac('attract', A368, [T19, 1], pokes=[(TY19 + 0x14, 2, snd), (T19 + 0x10, 4, f(tm)), (T19 + 4, 2, cnt), (E19 + 0x5A, 2, n5a)],
               note='frames sound %X timer %s counter %d / %d' % (snd, tm, cnt, n5a))
for e50 in (0, 0x12, 0x13, -1):
    for dfl in (0x1d, 0x801d):
        ac('attract', A368, [T19, 1], pokes=[(T19 + 0x10, 4, f(0.0)), (T19 + 4, 2, 0), (E19 + 0x58, 2, 0x12), (E19 + 0x50, 2, e50), (D19 + 0x10, 4, dfl)],
           note='frame shown %d D %X' % (e50, dfl))
for ty10 in (4, 3, 5, 0x104):
    for sf in (4, 8):
        ac('attract', A368, [T19, 1], pokes=[(TY19 + 0x10, 2, ty10), (S368[19] + 0xE, 2, sf), (S368[19] + 0x10, 4, f(2.5))], note='type +0x10 %d S %X' % (ty10, sf))
# E+4 bit 2, D 0x8000
for b4 in (0x02, 0x03, 0x01, 0xFD):
    for dfl in (0x1d, 0x801d):
        ac('attract', A368, [T9, 1], pokes=[(E9 + 4, 1, b4), (D9 + 0x10, 4, dfl)], note='E+4 %X D %X' % (b4, dfl))

# ---- the statics ---------------------------------------------------------------------------------
MODE, CAM = 0x8014A110, 0x80152818
for i in (0, 3, 5, 9, 16):
    E, S, D = E368[i], S368[i], D368[i]
    for k in range(NKEYS[i]):
        for sf in (4, 8):
            for dfl in (0x1d, 0x1f, 0x9d, 0x9f, 0x3d, 0x1c):
                ac('att_rot', A368, [E], pokes=[(S + 0xC, 2, k), (S + 0xE, 2, sf), (S + 4, 4, f(0.75)), (D + 0x10, 4, dfl)],
                   note='rot E %d key %d S %X D %X' % (i, k, sf, dfl))
                ac('att_pos', A368, [E], pokes=[(S + 0xC, 2, k), (S + 0xE, 2, sf), (S + 4, 4, f(0.75)), (D + 0x10, 4, dfl)],
                   note='pos E %d key %d S %X D %X' % (i, k, sf, dfl))
for kf in (0x20, 0, 0x10000000, 0x8, 0x10000008):
    for sf in (4, 8):
        pk = [(keyw(9, k, 0x40), 4, kf) for k in range(5)]
        ac('att_rot', A368, [E9], pokes=pk + [(S9 + 0xE, 2, sf), (S9 + 4, 4, f(1.0))], note='rot key flags %X S %X' % (kf, sf))
        ac('att_pos', A368, [E9], pokes=pk + [(S9 + 0xE, 2, sf), (S9 + 4, 4, f(1.0))], note='pos key flags %X S %X' % (kf, sf))
# zero duration, speeds rising / falling
for k in range(4):
    ac('att_rot', A368, [E9], pokes=[(S9 + 0xC, 2, k), (keyw(9, k, 0x38), 4, 0)], note='rot zero duration key %d' % k)
    for v0, v1 in ((1.0, 5.0), (5.0, 1.0), (2.0, 2.0)):
        ac('att_pos', A368, [E9], pokes=[(S9 + 0xC, 2, k), (keyw(9, k, 0x3C), 4, f(v0)), (keyw(9, k + 1, 0x3C), 4, f(v1)), (keyw(9, k, 0x40), 4, 0)],
           note='pos speeds %s -> %s key %d' % (v0, v1, k))
# game mode 5: the distance gate (camera at the entity / far away)
for mode in (5, 4, 0):
    for cam in ((3825.0, 656.0, -619.0), (0.0, 0.0, 0.0), (3825.0 + 149.0, 656.0, -619.0), (3825.0 + 451.0, 656.0, -619.0)):
        pk = [(MODE, 4, mode)] + [(CAM + 8 + 4 * j, 4, f(cam[j])) for j in range(3)] + [(D9 + 0x10, 4, 0x3d)]
        ac('att_rot', A368, [E9], pokes=pk, note='rot mode %d camera %s' % (mode, cam))
        ac('att_pos', A368, [E9], pokes=pk, note='pos mode %d camera %s' % (mode, cam))
        ac('attract', A368, [T9, 1], pokes=pk, note='mode %d camera %s' % (mode, cam))
# designed for the last open outcomes: no 0x1000 + 0x200000 + 0x8000; the build-view path with D 0x20;
# the last key (the next key wraps to 0) in the scale step and the rotation step
ac('attract', A368, [T0, 1], pokes=[(D0 + 0x10, 4, 0x40 | 0x208600), (D2 + 0x10, 4, 0)], note='ctrl 0x208600')
for k in (0, 2, 3):
    ac('attract', A368, [T9, 1], pokes=[(S9 + 0xE, 2, 4), (S9 + 0xC, 2, k), (S9 + 4, 4, f(40.0)), (D9 + 0x10, 4, 0x3c)], note='step key %d D 0x3C' % k)
ZK = [(keyw(9, k, 0x40), 4, 0) for k in range(5)] + [(keyw(9, 4, 0x38), 4, f(5.0))]
for sf in (4, 8):
    ac('attract', A368, [T9, 1], pokes=ZK + [(S9 + 0xE, 2, sf), (S9 + 0xC, 2, 4), (S9 + 4, 4, f(0.1))], note='last key scale wrap S %X' % sf)
    for dfl in (0x1d, 0x1f):
        ac('att_rot', A368, [E9], pokes=ZK + [(S9 + 0xE, 2, sf), (S9 + 0xC, 2, 4), (S9 + 4, 4, f(0.1)), (D9 + 0x10, 4, dfl)], note='rot last key S %X D %X' % (sf, dfl))
# the statics on the second capture (same task / entity layout)
for k in range(21):
    ac('att_rot', A583, [E368[k]], note='583: E %08X' % E368[k])
    ac('att_pos', A583, [E368[k]], note='583: E %08X' % E368[k])

# ---- designed against the mutation survivors -----------------------------------------------------
# Callees whose effect does not reach RDRAM in these states (the sound / camera / matrix helpers)
# are stubbed with their arguments logged, so the decisions that lead to them are compared.
LOG = ['800B2D20/1', '800BF838/4', '800C0294/2', '800BFBE8/3', '8009079C/2', '800BF394/0a', '800BF1C8/0a', '800BF45C/0a']
# distinct scales per key (the captured keys all hold 1.469): the scale step's interpolation visible
SCL = [(keyw(9, k, 0x18 + 4 * j), 4, f(1.0 + 0.5 * k + 0.125 * j)) for k in range(5) for j in range(3)]
for k in range(5):
    for sf in (4, 8):
        for tm in (0.1, 0.3):
            ac('attract', A368, [T9, 1], pokes=SCL + [(S9 + 0xC, 2, k), (S9 + 0xE, 2, sf), (S9 + 4, 4, f(tm)), (keyw(9, k, 0x38), 4, f(1.0)),
                                                       (keyw(9, k, 0x40), 4, 0x4)], stubs=LOG, note='scale step key %d S %X time %s' % (k, sf, tm))
# the spin vector: S speed non-zero, axis non-zero, both directions
for sf in (4, 8):
    for k in (0, 1, 3):
        ac('attract', A368, [T9, 1], pokes=[(S9 + 0xC, 2, k), (S9 + 0xE, 2, sf), (S9 + 0x10, 4, f(2.5)), (S9 + 4, 4, f(0.05))], note='spin S %X key %d' % (sf, k))
# control flags with the neighbour bits set (bit 0 and the bits next to each tested one)
NB = 0x1 | 0x2 | 0x80 | 0x800 | 0x2000000
for sf in (4, 8):
    for fx in (0x4000, 0x4400, 0x4100, 0x4200, 0x4600, 0x2000 | 0x100000, 0x2000, 0x100000, 0x600, 0x1600, 0x201600, 0x200600, 0x209600, 0x208600, 0x8600, 0x400, 0x200):
        for d2f in (0x100, 0, 0x1100):
            ac('attract', A368, [T0, 1], pokes=[(D0 + 0x10, 4, 0x40 | fx | NB), (D2 + 0x10, 4, d2f | 0x1 | 0x80), (S0 + 0xE, 2, sf | 1), (S2 + 0xE, 2, sf | 1),
                                                 (S0 + 4, 4, f(0.5)), (S2 + 4, 4, f(0.25))], stubs=LOG, note='ctrl %X | neighbours, D2 %X, S %X' % (fx, d2f, sf))
# key stepping with every call logged (sound, build-view, camera) and the neighbour bits of the S / key flags
for sf in (4, 8, 5, 9):
    for k in (0, 1, 3, 4):
        for dfl in (0x1d, 0x9d, 0x401d, 0x1c, 0x1f, 0x3d, 0x3c, 0x4002, 0x80, 0x21, 0x23):
            ac('attract', A368, [T9, 1], pokes=[(S9 + 0xE, 2, sf), (S9 + 0xC, 2, k), (S9 + 4, 4, f(7.0)), (D9 + 0x10, 4, dfl), (D9 + 0x16, 2, 0x55)],
               stubs=LOG, note='step logged S %X key %d D %X' % (sf, k, dfl))
for k in (0, 2, 3):
    for kf in (0x40, 0x41, 0x1):
        ac('attract', A368, [T9, 1], pokes=[(S9 + 0xC, 2, k), (S9 + 4, 4, f(3.5)), (keyw(9, k + 1, 0x40), 4, kf)], stubs=LOG, note='key %X after %d logged' % (kf, k))
# exact boundaries: time + frame time == duration; the task timer reaching exactly 0
for sf in (4, 8):
    ac('attract', A368, [T9, 1], pokes=[(FT, 4, f(0.25)), (S9 + 0xE, 2, sf), (S9 + 0xC, 2, 2), (S9 + 4, 4, f(0.75)), (keyw(9, 2, 0x38), 4, f(1.0))],
       stubs=LOG, note='time reaches the duration exactly S %X' % sf)
for snd in (0x169, 0x16D, 0x100):
    ac('attract', A368, [T19, 1], pokes=[(FT, 4, f(0.25)), (T19 + 0x10, 4, f(0.25)), (TY19 + 0x14, 2, snd)], stubs=LOG, note='timer reaches 0 exactly, sound %X' % snd)
# the game-state gate (bit 0 / the bits next to 8 and 0x7C0000), the pause word's neighbours
for gs in (1, 9, 0x10, 0x800000, 0x20000, 7):
    ac('attract', A368, [TASKS[9], 1], pokes=[(0x801174B4, 4, gs)], stubs=LOG, note='game state %X logged' % gs)
for pw in ((0x80117100, 4, 1), (0x801170F8, 4, 0xFFFFFFFF), (0x801170FC, 4, 0x100)):
    ac('attract', A368, [TASKS[9], 1], pokes=[pw], stubs=LOG, note='pause word neighbourhood %X' % pw[0])
for t in TASKS[:2]:
    for a1 in (0, 0x10000, 1, 0x8000):
        ac('attract', A368, [t, a1], stubs=LOG, note='a1 %X, removal logged' % a1)
# the statics with their callees logged: distance gate in mode 5 (near / far / at the limit), wrap with
# D flag 2 / 3, key flags with bit 0 and 0x10000009, last key with D 0x80 / 0x82 / 0x81
for mode in (5, 6, 4):
    for dist in (0.0, 140.0, 160.0, 400.0, 460.0, 1000.0):
        E = E9
        pk = [(MODE, 4, mode), (CAM + 8, 4, f(3825.0 + dist)), (CAM + 0xC, 4, f(656.0)), (CAM + 0x10, 4, f(-619.0)),
              (E + 0x38, 4, f(3825.0)), (E + 0x3C, 4, f(656.0)), (E + 0x40, 4, f(-619.0)), (D9 + 0x10, 4, 0x3d), (D9 + 0x16, 2, 0x55)]
        ac('att_rot', A368, [E], pokes=pk, stubs=LOG, note='rot mode %d dist %s logged' % (mode, dist))
        ac('att_pos', A368, [E], pokes=pk + [(S9 + 0xC, 2, 2), (keyw(9, 2, 0x40), 4, 0x1e)], stubs=LOG, note='pos mode %d dist %s logged' % (mode, dist))
for k in range(5):
    for dfl in (0x1d, 0x1f, 0x9d, 0x9f, 0x9e, 0x3d, 0x83, 0x81):
        for kf in (0x1d, 0x10000009, 0x1, 0x14, 0x20):
            for sf in (4, 8):
                pk = [(S9 + 0xC, 2, k), (S9 + 0xE, 2, sf), (S9 + 4, 4, f(0.5)), (D9 + 0x10, 4, dfl)] + [(keyw(9, j, 0x40), 4, kf) for j in range(5)] \
                    + [(keyw(9, j, 0x38), 4, f(1.0 + j)) for j in range(5)] + [(keyw(9, j, 0x3C), 4, f(2.0 * j)) for j in range(5)] \
                    + [(keyw(9, j, 0x34), 4, f(0.5 + j)) for j in range(5)]
                ac('att_pos', A368, [E9], pokes=pk, stubs=LOG, note='pos key %d D %X key flags %X S %X' % (k, dfl, kf, sf))
                ac('att_rot', A368, [E9], pokes=pk, stubs=LOG, note='rot key %d D %X key flags %X S %X' % (k, dfl, kf, sf))
