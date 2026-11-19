"""Seeds for car_visuals_hide (0x800B1F30): no recorded session reaches it on the reference tree. Entry only (made up from the C, no ROM data): the
car (0..5), the pose node word of its game record (negative: nothing is done), the player's main scene object id, and the 21 slots of the car:
a slot with a callback has it called with the slot address and op 0, one without a callback and a handle >= 0 gets the node hidden and the handle
cleared. The callee log is stated by a mirror of the control flow (`trace`); the reference port records the result (seed_cases.py).
"""
import random
import r2_b4_lib as L
import dcc_lib as D

TEMPLATE = {'addr': 0x800B1F30, 'sym': b'car_visuals_hide', 'ret': 'v'}
GAME_CAR = 0x80152818
SLOTS = GAME_CAR + 272
PARTS = 0x80139320
HIDE = 0x8008AE8C
CBS = (0x800924F4, 0x8008D93C, 0x800B0A88, 0x8008BD9C)


def kid(addr, args):
    return L.kid_args(D, addr, [('i', a) for a in args])


def seed(car, pose, main_id, slots):
    gc = GAME_CAR + 952 * car
    w = {gc + 244: pose & 0xFFFFFFFF, PARTS + 64 * car: main_id & 0xFFFFFFFF}
    kids = []
    if pose >= 0:
        kids.append(kid(HIDE, [main_id, 2, 15]))
    for k, (cb, handle) in enumerate(slots):
        a = SLOTS + 952 * car + 24 * k
        w[a + 4] = (0x1234 << 16) | (handle & 0xFFFF)
        w[a + 20] = cb
        if pose < 0:
            continue
        if cb != 0:
            kids.append(kid(cb, [a, 0]))
        elif handle >= 0:
            kids.append(kid(HIDE, [handle, 1, 15]))
    return {'args': [car], 'words': w, 'kids': kids}


def seeds(_):
    rnd = random.Random(2049)
    out = []
    for car in range(6):
        for pose in (-1, 0, 7, -65536):
            slots = [(0, -1)] * 21
            out.append(seed(car, pose, 0x40 + car, slots))
            slots = [(CBS[k % 4], k) for k in range(21)]
            out.append(seed(car, pose, 0x50 + car, slots))
            slots = [(0, k) for k in range(21)]
            out.append(seed(car, pose, 0x60 + car, slots))
    for _ in range(300):
        car = rnd.randrange(6)
        slots = []
        for k in range(21):
            cb = rnd.choice([0, 0, CBS[rnd.randrange(4)]])
            handle = rnd.choice([-1, -1, 0, 1, 0x7FFF, 0x100 + k])
            slots.append((cb, handle))
        out.append(seed(car, rnd.choice([-1, 0, 1, 12345]), rnd.randrange(1, 0x300), slots))
    return out
