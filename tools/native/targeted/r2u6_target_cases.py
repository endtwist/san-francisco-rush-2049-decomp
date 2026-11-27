"""Seeds for the target units of round 2 task U6: target_hit_stationary_start (0x8010DAF8), target_hit_turn_start (0x8010DBB8),
target_knockdown_start (0x8010D9CC), target_visual_start (0x8010E72C), target_pickup_collect (0x8010DF90). No session calls them.
Entry only: a target record in the heap (offsets: flags +4 byte, node +12, type +16 half, matrix +20, sound position +56, state +90 half,
slot +92 byte, coin data pointer +108), the object model entries it names (0x80117530 + 48 type: animation +12, track +28), the car
direction (game_car[slot] +20), the effect node the pool hands out, and the callee log each function is expected to make; the reference
records the result (seed_cases.py)."""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

# the templates of the functions of this spec (no session records them: seed_cases.py takes the one of --fn)
TEMPLATES = {a: {'addr': a, 'sym': ('game/objects/%s.c' % n).encode(), 'ret': 'v', 'sp': 0x8081A538}
             for a, n in ((0x8010D9CC, 'target_knockdown_start'), (0x8010DAF8, 'target_hit_stationary_start'), (0x8010DBB8, 'target_hit_turn_start'),
                          (0x8010E72C, 'target_visual_start'), (0x8010DF90, 'target_pickup_collect'))}
ALLOC = 0x80090284
SFX = 0x800FEA00
LOOK = 0x8008B4C4
ROTY = 0x80090E9C
COPY = 0x8008D6B0
COIN_TEST = 0x800F7A98
COIN_MARK = 0x800F7C20
HIDE = 0x8008AE8C
MODELS = 0x80117530
GAME_CAR = 0x80152818
FREELIST = 0x801391F0
NODE_POOL = 0x80138880
F_STATIONARY = 0x801249C0
F_KNOCK = 0x801249BC
T = 0x80500000
DATA = 0x80500400
STACK_VEC = 0x8081A5E0
KIND_F = 102


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def fkid(D, addr, args, ret=0):
    k = D.kid(addr, [], ret)
    k['args'] = [((KIND_F, a[1]) if isinstance(a, tuple) else (D.KIND_I, a & 0xFFFFFFFF)) for a in args]
    return k


def target_words(flags, ttype, uv, sound, state, slot, node=0, data=0):
    w = {T + 4: (flags & 0xFF) << 24, T + 12: node, T + 16: (ttype & 0xFFFF) << 16, T + 88: state & 0xFFFF,
         T + 92: (slot & 0xFF) << 24, T + 108: data}
    for k in range(9):
        w[T + 20 + 4 * k] = fb(uv[k])
    for k in range(3):
        w[T + 56 + 4 * k] = fb(sound[k])
    return w


def model_words(ttype, animation, track):
    return {MODELS + 48 * ttype + 12: animation, MODELS + 48 * ttype + 28: track}


def car_words(slot, d, slot35c=None):
    w = {GAME_CAR + 952 * slot + 20 + 4 * k: fb(d[k]) for k in range(3)}
    if slot35c is not None:
        w[GAME_CAR + 952 * slot + 0x35C] = (slot35c & 0xFF) << 24
    return w


UV = [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.5, -0.25, 2.0]
SOUND = [3.0, 4.0, 5.0]


def common(D, fn, ttype, slot, flags, node, freelist, car_d, unk_f, with_node=True):
    w = target_words(flags, ttype, UV, SOUND, 99, slot)
    w.update(model_words(ttype, 0x80123400 + ttype, 100 + ttype))
    w.update(car_words(slot, car_d))
    w[FREELIST] = freelist
    w[F_STATIONARY] = fb(unk_f)
    w[F_KNOCK] = fb(unk_f * 2)
    if with_node:
        w[node] = 0x80000001
    return w


def variants():
    for ttype in (2, 7):
        for slot in (0, 3):
            for flags in (0xFF, 0x06, 0x00, 0x81):
                for node_ok, freelist in ((True, 0), (True, NODE_POOL + 24 * 9), (False, 0)):
                    yield ttype, slot, flags, node_ok, freelist


def sfx_kid(D, ttype, slot):
    return D.kid(SFX, [100 + ttype, slot, T + 56, 2], 0)


def stationary(D):
    out = []
    for ttype, slot, flags, node_ok, freelist in variants():
        node = NODE_POOL + 24 * 4
        w = common(D, 'stationary', ttype, slot, flags, node, freelist, (0.0, 0.0, 0.0), 0.0333)
        kids = [D.kid(ALLOC, [], node if node_ok else 0)]
        if node_ok:
            kids.append(sfx_kid(D, ttype, slot))
        out.append({'args': [T], 'words': w, 'kids': kids})
    return out


def turn(D):
    out = []
    pi = struct.unpack('<f', struct.pack('<f', 3.1415927))[0]
    for car_d in ((1.0, 0.0, 0.0), (-1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0), (0.5, 0.25, 0.5), (2.0, 4.0, -0.0)):
        for ttype, slot, flags, node_ok, freelist in variants():
            node = NODE_POOL + 24 * 4
            w = common(D, 'turn', ttype, slot, flags, node, freelist, car_d, 0.0)
            kids = [D.kid(ALLOC, [], node if node_ok else 0)]
            if node_ok:
                dot = (car_d[0] * 0.5 + car_d[1] * -0.25) + car_d[2] * 2.0
                if dot > 0.0:
                    kids.append(fkid(D, ROTY, [('f', fb(pi)), T + 20]))
                kids.append(sfx_kid(D, ttype, slot))
            out.append({'args': [T], 'words': w, 'kids': kids})
    return out


def knockdown(D):
    out = []
    for car_d in ((1.0, 2.0, 3.0), (-0.5, 0.0, 8.0)):
        for ttype, slot, flags, node_ok, freelist in variants():
            node = NODE_POOL + 24 * 4
            w = common(D, 'knock', ttype, slot, flags, node, freelist, car_d, 0.0)
            kids = [D.kid(ALLOC, [], node if node_ok else 0)]
            if node_ok:
                chg = [(T + 20 + 4 * k, fb(0.1 * (k + 1))) for k in range(9)]
                kids.append(D.kid(LOOK, [STACK_VEC, T + 20], 0, chg))
                kids.append(sfx_kid(D, ttype, slot))
            out.append({'args': [T], 'words': w, 'kids': kids})
    return out


def visual(D):
    out = []
    for car_d in ((1.0, 2.0, 3.0), (-0.5, 0.0, 8.0)):
        for ttype, slot, flags, node_ok, freelist in variants():
            node = NODE_POOL + 24 * 4
            w = common(D, 'visual', ttype, slot, flags, node, freelist, car_d, 0.0)
            kids = [D.kid(ALLOC, [], node if node_ok else 0)]
            if node_ok:
                local = [(STACK_VEC + 4 * k, fb(0.25 * (k + 1))) for k in range(9)]
                kids.append(D.kid(LOOK, [GAME_CAR + 952 * slot + 20, STACK_VEC], 0, local))
                kids.append(D.kid(COPY, [STACK_VEC, T + 20], 0, [(T + 20 + 4 * k, fb(0.25 * (k + 1))) for k in range(9)]))
                kids.append(sfx_kid(D, ttype, slot))
            out.append({'args': [T], 'words': w, 'kids': kids})
    return out


def pickup(D):
    out = []
    for ttype, slot in ((2, 0), (7, 3)):
        for flags in (0xFF, 0x04, 0x00):
            for s35c in (-1, 0, 5, 31):
                for coin_hit in (0, 1):
                    for mask in (0xFFFF, 0x0001, 0x0020, 0x0000):
                        w = common(D, 'pickup', ttype, slot, flags, 0, 0, (0.0, 0.0, 0.0), 0.0, with_node=False)
                        w.update(target_words(flags, ttype, UV, SOUND, 99, slot, node=0x77, data=DATA))
                        w.update(car_words(slot, (0.0, 0.0, 0.0), s35c))
                        w[DATA] = 0x1234
                        w[DATA + 72] = (mask << 16) | 9
                        kids = []
                        if s35c >= 0:
                            kids.append(D.kid(COIN_TEST, [slot, 9], coin_hit))
                            if not coin_hit:
                                kids.append(D.kid(COIN_MARK, [slot, 9], 0))
                                bit = (1 << (s35c & 31)) & 0xFFFFFFFF
                                kids.append(D.kid(HIDE, [0x77, 1, bit], 0))
                                kids.append(D.kid(HIDE, [0x1234, 1, bit], 0))
                                kids.append(sfx_kid(D, ttype, slot))
                        out.append({'args': [T], 'words': w, 'kids': kids})
    return out
