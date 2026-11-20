"""Seeds for car_engine_sound_update (ROM 0x800E0050): the sessions reach the sound mode 2 path and the extra-voice path only in part. The seeds state
the entry only (arguments, the words the call reads, the callee log written from the C with the float arithmetic done in 32 bits); the reference
records the result (seed_cases.py).

What a seed holds: a car (record 0..5 of the car table, the sound slot and mode, the engine speed and load), the sound set of its slot
(0x80140420 + 84 * slot: definition pointer, handles, cached pitch and volume of the two layers, the extra handle), the definition
(0x8010FD80 + 64 * k: per layer two reference rpm values, three breakpoints, three pitches), the sound flag, the game state word, the game mode, the
player count and the halfword at 0x80152032. The callee log follows the original's order: per layer, mode 2: [osRecvMesg, snd_params_set,
osSendMesg] when the volume changed, snd_volume_set when the pitch changed; other modes: the extra voice (player_conditional_check, or
voice_is_playing / rand_float_max / voice_play_3d / voice_position_set), then voice_position_set for the layer.

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn car_engine_sound_update \
        --spec tools/native/targeted/r4_B1_car_engine_sound_update.py
"""
import random
import struct

TEMPLATE = {'addr': 0x800E0050, 'sym': b'car_engine_sound_update', 'ret': 'v'}

CARS, CAR_STRIDE = 0x8014A250, 2056
SETS, SET_STRIDE = 0x80140420, 84
DEFS, DEF_STRIDE = 0x8010FD80, 64
SFX, GSTATE, GAME_MODE, NUM_HUMANS, HALF = 0x8010FFC0, 0x801174B4, 0x8014A110, 0x8014A108, 0x80152030
REF = 0x801141B0
LOCK = 0x80142728
RECV, SEND = 0x80007270, 0x800075E0
PARAMS, VOLUME = 0x80091CA4, 0x80091E5C
IS_PLAYING, POSITION, COND, PLAY3D, RANDF = 0x800BF148, 0x800BF2B8, 0x800D54E0, 0x800AED64, 0x8008B2E4
KIND_F = 102


def r32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def bf(b):
    return struct.unpack('<f', struct.pack('<I', b & 0xFFFFFFFF))[0]


def fkid(D, addr, args, ret=0, retf=None):
    """a callee call whose arguments are ints or ('f', value); retf is a float return value"""
    k = D.kid(addr, [], ret)
    k['args'] = [((KIND_F, fb(a[1])) if isinstance(a, tuple) else (D.KIND_I, a & 0xFFFFFFFF)) for a in args]
    if retf is not None:
        k['ret'] = (0, 0, fb(retf), 0)
    return k


def layer_values(rpm, load, layer):
    """vol and pitch of one layer before the mode scaling, in 32-bit arithmetic as the original"""
    r0, r1, b0, b1, b2, p0, p1, p2 = layer
    f = r32
    p0, p1, p2 = f(p0), f(p1), f(p2)
    vol = f(f(f(r0) / f(r1)) * f(f(f(rpm) / f(r0)) - 1.0)) + 1.0
    vol = f(vol)
    vol = 0.0 if vol < 0.0 else (2.0 if vol > 2.0 else vol)
    if rpm < b0:
        pitch = p0
    elif rpm < b1:
        t = f(f(rpm - b0) / f(b1 - b0))
        pitch = f(f(f(p1 - p0) * t) + p0)
    elif rpm < b2:
        t = f(f(rpm - b1) / f(b2 - b1))
        pitch = f(f(f(p2 - p1) * t) + p1)
    else:
        pitch = p2
    mult = f(f(0.85) + f(f(f(load + 200.0) / 900.0) * f(0.15)))
    return vol, f(pitch * mult)


def seeds(D):
    rnd = random.Random(20261120)
    out = []
    layers_pool = [
        (1400, 3000, 600, 1500, 3000, 0.5, 1.0, 1.75), (2000, 2000, 400, 900, 2500, 0.4, 0.9, 1.5), (900, 1800, 500, 1000, 1200, 0.6, 1.2, 2.0),
        (1200, 4000, 100, 2000, 6000, 0.3, 0.8, 1.1), (600, 600, 800, 1600, 2400, 1.0, 1.5, 0.25)]
    for n in range(2400):
        sfx = 0 if n % 40 == 0 else 1
        car = rnd.randrange(6)
        slot = rnd.randrange(6)
        kind = rnd.choice((2, 2, 0, 1, 3, 0))
        race = rnd.choice((0, 1))
        gstate = (0x400000 if race else 0) | rnd.choice((0, 0x8, 0x10, 0x20000))
        rpm_raw = rnd.choice((0, 1, -1, 400, -400, 890, 889, 891, 1000, -2500, 3000, 6500, -32768, 32767, rnd.randrange(-9000, 9000)))
        load = rnd.choice((0.0, -200.0, 700.0, 100.0, -50.5, 1234.5, rnd.uniform(-300, 800)))
        d = rnd.randrange(9)      # the model holds 9 definitions (the table ends at the sound flag 0x8010FFC0)
        defn = [rnd.choice(layers_pool) for _ in range(2)]
        mode = rnd.choice((2, 1, 0))
        humans = rnd.choice((1, 2, 3, 4))
        half = rnd.choice((0, 1, 2, -1, 100))
        handles = [rnd.choice((-1, 0x1234, 7, 0x20000)) if rnd.random() < 0.15 else rnd.choice((0x1234, 7, 0x20000)) for _ in range(2)]
        extra = rnd.choice((-1, -1, 0x55, 9))
        playing = rnd.choice((0, 1))
        draw5 = rnd.choice((0.0, 0.5, 1.0, 4.5))
        draw3 = rnd.choice((0.0, 1.0, 2.5))
        newh = rnd.choice((0x4321, -1, 3))
        a = CARS + CAR_STRIDE * car
        s = SETS + SET_STRIDE * slot
        dd = DEFS + DEF_STRIDE * d
        words = {}
        words[a + 0x7C4] = ((rnd.randrange(1 << 16)) << 16) | slot
        words[a + 0x7CC] = (kind & 0xFF) << 24
        words[a + 0x7D0] = (rpm_raw & 0xFFFF) << 16
        words[a + 0x404] = fb(load)
        words[SFX] = sfx << 24
        words[GSTATE] = gstate
        words[GAME_MODE] = mode
        words[NUM_HUMANS] = (humans & 0xFFFF) << 16
        words[HALF] = half & 0xFFFF
        words[s] = dd
        words[s + 64] = extra & 0xFFFFFFFF
        for i in range(2):
            r0, r1, b0, b1, b2, p0, p1, p2 = defn[i]
            o = dd + 32 * i
            words[o + 4] = (r0 << 16) | r1
            words[o + 8] = (b0 << 16) | b1
            words[o + 12] = b2 << 16
            words[o + 16], words[o + 20], words[o + 24] = fb(p0), fb(p1), fb(p2)
            words[s + 4 + 20 * i] = handles[i] & 0xFFFFFFFF
        # the original's rpm
        rpm = float(-rpm_raw if rpm_raw < 0 else rpm_raw)
        if not (gstate & 0x400000) and kind != 2 and not (rpm < 890.0):
            rpm = 890.0
        kids = []
        cache = {}
        ok = sfx != 0
        if ok:
            handle = list(handles)
            ex = extra
            for i in range(2):
                if handle[i] == -1:
                    break
                vol, pitch = layer_values(rpm, r32(load), defn[i])
                # cached values: equal to the computed value, or not
                if kind == 2:
                    pitch = r32(pitch * r32(r32(0.8) - r32(r32(0.05) * float(1 if mode == 2 else humans))))
                    cv, cp = rnd.choice((vol, 1.5)), rnd.choice((pitch, 0.25))
                else:
                    pitch = r32(pitch * 0.75)
                    cv, cp = rnd.choice((vol, 1.5)), rnd.choice((pitch, 0.25))
                words[s + 12 + 20 * i] = fb(cv)       # cached volume (style)
                words[s + 8 + 20 * i] = fb(cp)        # cached pitch (level)
                if kind == 2:
                    if vol != cv:
                        kids += [D.kid(RECV, [LOCK, 0, 1], 0), fkid(D, PARAMS, [handle[i], ('f', -2.0), ('f', -2.0), ('f', -2.0), ('f', vol)]),
                                 D.kid(SEND, [LOCK, 0, 0], 0)]
                    if pitch != cp:
                        kids.append(fkid(D, VOLUME, [handle[i], ('f', pitch)]))
                else:
                    pos = a + 556
                    if gstate & 0x400000:
                        if ex != -1:
                            kids.append(D.kid(COND, [s + 64, 1], 0))
                    elif 0.75 < float(half):
                        check = True
                        if ex != -1:
                            kids.append(D.kid(IS_PLAYING, [ex], playing))
                            check = playing == 0
                        if check:
                            kids.append(fkid(D, RANDF, [('f', 5.0)], retf=draw5))
                            if int(draw5) == 0:
                                kids.append(fkid(D, RANDF, [('f', 3.0)], retf=draw3))
                                idx = int(r32(draw3 + 98.0))
                                kids.append(fkid(D, PLAY3D, [REF, REF, ('f', 400.0), ('f', 0.0), ('f', 1.0), ('f', 0.0), idx, slot, 0, 128],
                                                 newh))
                                ex = newh
                                kids.append(fkid(D, POSITION, [ex, pos, REF, ('f', 0.8), ('f', -2.0)]))
                    sendv = vol
                    if vol == cv:
                        sendv = -2.0
                    kids.append(fkid(D, POSITION, [handle[i], pos, REF, ('f', pitch), ('f', sendv)]))
        out.append({'args': [a], 'words': words, 'kids': kids})
    return out
