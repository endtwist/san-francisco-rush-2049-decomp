"""Seeds for anim_object_sound_start_a (0x800BF394), anim_object_sound_start_b (0x800BF1C8) and anim_object_sound_update (0x800BF45C) of round 3
batch B5. The sessions call them with the first track of the object model -1 or the looping track -1 or 1 only, so the paths that start a
voice are never taken (the survivors of the mutation run: `trackA != -1`, the track tests, the sound-enabled byte). The seeds name a pool entry of
the level objects (0x8014D280 + 112 * k: model index +0x10, position +0x38, handle +0x60, state +0x64, control record pointer +0x6C), its
object-model entry (0x80117530 + 48 * model: first track +0x1C, loop track +0x20, second track +0x24, value +0x28, volume +0x2C), the
sound-enabled byte (0x8010FFC0) and the callee log the function is expected to make. Entry only: the reference records the result (seed_cases.py).

    seed_cases.py ... --spec r3_B5_anim_object_sound.py --entry seeds_a|seeds_b|seeds_update
"""
import struct

KIND_F = 102
POOL = 0x8014D280
MODELS = 0x80117530
SFX = 0x8010FFC0
LISTENER = 0x801141B0
RELEASE = 0x800BF024
PLAYING = 0x800BF148
PLAY3D = 0x800AED64
POSSET = 0x800BF2B8
START_A = 0x800BF394
CTRL = 0x80461000
TEMPLATES = {
    'seeds_a': {'addr': START_A, 'sym': b'', 'ret': 'v'},
    'seeds_b': {'addr': 0x800BF1C8, 'sym': b'', 'ret': 'v'},
    'seeds_update': {'addr': 0x800BF45C, 'sym': b'', 'ret': 'v'},
}
TEMPLATE = None            # set per entry by the generator: see entry()

M32 = 0xFFFFFFFF


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def fkid(D, addr, args, ret=0):
    k = D.kid(addr, [], ret)
    k['args'] = [((KIND_F, a[1]) if isinstance(a, tuple) else (D.KIND_I, a & M32)) for a in args]
    return k


def model_words(model, a, loop, b, value, volume):
    t = MODELS + 48 * model
    return {t + 0x1C: a & M32, t + 0x20: loop & M32, t + 0x24: b & M32, t + 0x28: value & M32, t + 0x2C: fb(volume)}


def obj_words(k, model, handle, state, extra=0):
    o = POOL + 112 * k
    return o, {o + 0x10: (model & 0xFFFF) << 16, o + 0x60: handle & M32, o + 0x64: ((state & 0xFF) << 24) | extra,
               o + 0x38: fb(1.5), o + 0x3C: fb(-2.0), o + 0x40: fb(3.25)}


def play_kid(D, o, track, value, volume, handle):
    return fkid(D, PLAY3D, [o + 0x38, LISTENER, ('f', fb(volume)), ('f', fb(0.0)), ('f', fb(1.0)), ('f', fb(0.0)), track, 0, value, 128], handle)


def clip_kid(D, h, o, a, b):
    return fkid(D, POSSET, [h, o + 0x38, LISTENER, ('f', fb(a)), ('f', fb(b))])


def start_voice(D, o, sfx, track, value, volume, newh):
    """the kids of camera_track_entry"""
    if sfx == 0 or track == -1:
        return []
    return [play_kid(D, o, track, value, volume, newh)]


def seeds_a(D):
    out = []
    for model in (0, 7, 93, 130):
        for track in (-1, 0, 5, 0x30):
            for sfx in (0, 1):
                for state in (0, 1, 2):
                    for handle in (-1, 0x1234):
                        k = (model + track) & 3
                        o, w = obj_words(k, model, handle, state)
                        w.update(model_words(model, track, 3, 9, 77, 1.25))
                        w[SFX] = sfx << 24
                        kids = [D.kid(RELEASE, [handle])] + start_voice(D, o, sfx, track, 77, 1.25, 0x5A5A)
                        out.append({'args': [o], 'words': w, 'kids': kids})
    return out


def seeds_b(D):
    out = []
    for model in (0, 7, 93, 130):
        for track in (-1, 0, 5, 0x30):
            for sfx in (0, 1):
                for state in (0, 1, 2, 3):
                    for handle in (-1, 0x1234):
                        for playing in (0, 1):
                            k = (model + track) & 3
                            o, w = obj_words(k, model, handle, state)
                            w.update(model_words(model, 3, 4, track, 78, 0.5))
                            w[SFX] = sfx << 24
                            kids = []
                            go = True
                            if state != 2:
                                if state == 0:
                                    kids.append(D.kid(PLAYING, [handle], playing))
                                    go = playing == 0
                            else:
                                go = False
                            if go:
                                kids.append(D.kid(RELEASE, [handle]))
                                kids += start_voice(D, o, sfx, track, 78, 0.5, 0x6B6B)
                            out.append({'args': [o], 'words': w, 'kids': kids})
    return out


def seeds_update(D):
    out = []
    # state 1: the voice is moved; the factors depend on the model's loop track
    for model in (0, 7, 93, 130):
        for mode in (0, 1, 3, 0x12, 0x61, 0x62):
            for handle in (-1, 0x1234):
                for num, den in ((73.0, 73.4), (0.0, 0.0), (-8.9, 3.2), (5.0, 0.0), (2.0, 30.0), (100.0, 1.0), (-3.0, -3.0)):
                    k = (model + mode) & 3
                    o, w = obj_words(k, model, handle, 1)
                    w.update(model_words(model, -1, mode, -1, 0, 1.0))
                    w[o + 0x6C] = CTRL + 0x100 * k
                    w[CTRL + 0x100 * k + 0x10] = fb(num)
                    w[CTRL + 0x100 * k + 0x14] = fb(den)
                    kids = []
                    if handle != -1:
                        f0 = 1.0
                        if mode == 1:
                            v1 = int(den)
                            a0 = int(num)
                            if v1 == 0:
                                v1 = a0 if a0 != 0 else 1
                            r = f32(f32(f32(abs(a0)) / f32(abs(v1))) * 0.5)
                            r = f32(r + 0.5)
                            f0 = 0.0 if r < 0.0 else (1.0 if 1.0 < r else r)
                        if mode == 0x12:
                            kids.append(clip_kid(D, handle, o, struct.unpack('<f', struct.pack('<I', 0x3F4CCCCD))[0], 1.0))
                        elif mode == 0x61:
                            kids.append(clip_kid(D, handle, o, 1.0, 0.75))
                        else:
                            kids.append(clip_kid(D, handle, o, f32(f32(0.75 * f0) + 0.25), f0))
                    out.append({'args': [o], 'words': w, 'kids': kids})
                    if mode != 1:
                        break      # the control record is read in mode 1 only
    # state 2: the first voice is started again
    for model in (0, 93):
        o, w = obj_words(2, model, 0x1234, 2)
        w.update(model_words(model, -1, 3, -1, 0, 1.0))
        out.append({'args': [o], 'words': w, 'kids': [D.kid(START_A, [o])]})
    # any other state: the looping voice is restarted once the old one has stopped
    for model in (0, 7, 93, 130):
        for loop in (-1, 0, 1, 5, 0x61):
            for sfx in (0, 1):
                for state in (0, 3, -1):
                    for handle in (-1, 0x1234):
                        for playing in (0, 1):
                            k = (model + loop) & 3
                            o, w = obj_words(k, model, handle, state)
                            w.update(model_words(model, 4, loop, 4, 79, 0.9))
                            w[SFX] = sfx << 24
                            kids = [D.kid(PLAYING, [handle], playing)]
                            if playing == 0:
                                kids.append(D.kid(RELEASE, [handle]))
                                if loop != -1:
                                    newh = 0x7C7C
                                    if sfx:
                                        kids.append(play_kid(D, o, loop, 79, 0.9, newh))
                                    else:
                                        newh = -1
                                    if loop == 1:
                                        kids.append(clip_kid(D, newh, o, 0.0, 1.0))
                            out.append({'args': [o], 'words': w, 'kids': kids})
    return out
