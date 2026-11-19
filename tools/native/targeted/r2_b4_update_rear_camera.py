"""Seeds for update_rear_camera (0x800E92C8): no session calls it through the registry (the camera files hold a private copy), so every
branch is a targeted case. The car is game_car[2] with the velocity (dir_14), the model words V_A4[1..2] and the identity matrix; the car's
mode byte (render_state, +0x35D) is 8, 4 or another; the speed is at the limits 0, 1 (not above), 1.5, 100 (the first test yes, interpolate
no), 101 and the 3-4-5 triples. Entry only (seed_cases.py); the callee log of each call carries the arguments the function must pass (the
frame addresses are stack addresses) and an answer."""
import r2_b4_lib as L

TEMPLATE = {'addr': 0x800E92C8, 'sym': b'', 'ret': 'v'}
SLOT = 2
CAR = 0x80152818 + 952 * SLOT      # game_car[2]
STATE_WORD = CAR + 0x35C           # slot_35C, render_state, saved_render_state, hidden
MAT = CAR + 44
VEL = CAR + 20
VA4 = CAR + 0xA4
BLEND = 0x80152720                 # rear_view_blend[slot].blend (written; the entry value is arbitrary)
D_ = None


def one(vx, vz, mode, ab, AB, vy=2.0, va=(5.0, 7.0), ans=None, slot=SLOT):
    """ans: the answers the callees give, by call order (3 floats each)"""
    fp = L.fp_of(80)
    OUT = L.SP + 0x60
    car = 0x80152818 + 952 * slot
    words = {car + 0x35C: (slot << 24) | (mode << 16), car + 20: L.fb(vx), car + 24: L.fb(vy), car + 28: L.fb(vz),
             car + 0xA4 + 4: L.fb(va[0]), car + 0xA4 + 8: L.fb(va[1]), BLEND + 4 * slot: 0}
    mat = car + 44
    for i, x in enumerate(L.IDENT):
        words[mat + 4 * i] = L.fb(x)
    mag = L.f32((vx * vx + vz * vz) ** 0.5) if mode != 8 else 0.0
    kids = []
    it = iter(ans or [])

    def nxt():
        return next(it, [1.0, 2.0, 3.0])

    def vmm(src, dst):
        kids.append(L.kid_vec(D_, L.VEC3_MUL_MAT3, fp + src, fp + dst, mat, nxt()))

    def mmv(src, dst):
        kids.append(L.kid_vec(D_, L.MAT3_MUL_VEC3, fp + src, fp + dst, mat, nxt()))
    if mag <= 100.0 and mode != 8:
        vmm(0, 24)
    if mag > 1.0:
        if mode == 4:
            vmm(0, 12)
        else:
            mmv(12, 0)
            vmm(0, 12)
        if mag < 100.0:
            o = nxt()
            kids.append(L.kid_args(D_, L.INTERPOLATE, [('i', fp + 24), ('i', fp + 12), ('i', 3), ('f', 1.0), ('f', 100.0), ('f', mag),
                                                       ('i', fp + 12)], [(fp + 12 + 4 * i, L.fb(o[i])) for i in range(3)]))
    return {'args': [car, ('f', L.fb(ab)), ('f', L.fb(AB)), OUT], 'words': words, 'kids': kids}


def seeds(D):
    global D_
    D_ = D
    L.use_sp(0x800E92C8)
    out = []
    A = [[1.0, -2.0, 3.0], [4.0, 5.0, -6.0], [7.0, 8.0, 9.0], [-1.0, 2.0, -3.0], [0.5, 4.0, 0.25]]
    out.append(one(3.0, 4.0, 8, 4.0, 2.0, ans=A))
    out.append(one(0.0, 0.0, 3, 4.0, 2.0, ans=A))
    out.append(one(0.0, 0.0, 3, -4.0, 2.0, ans=[[1.0, -9.0, 3.0]]))
    for vx, vz in ((1.0, 0.0), (0.0, 1.0), (1.5, 0.0), (3.0, 4.0), (30.0, 40.0), (60.0, 80.0), (100.0, 0.0), (101.0, 0.0), (0.0, -250.0)):
        for ab in (4.0, -4.0):
            out.append(one(vx, vz, 3, ab, 2.0, ans=A))
            out.append(one(vx, vz, 4, ab, 2.0, ans=A))
    n = 0
    # the horizontal length b of the scaled vector at the 0.001 limit and around it (the answer of the second call is the vector)
    for ans in ([[0.0, 3.0, 0.0], [0.0, 1.0, 0.0], [0.0, 4.0, 0.0]], [[0.0005, 3.0, 0.0005], [0.5, 1.0, 0.5], [0.0, 4.0, 0.0]],
                [[0.001, 3.0, 0.0], [0.5, 1.0, 0.5], [0.0, 4.0, 0.0]], [[0.002, 3.0, 0.0], [0.5, 1.0, 0.5], [0.0, 4.0, 0.0]]):
        ab_ = 4.5 + 0.5 * n          # a different height per group: the harness counts cases of equal arguments and words once
        n += 1
        out.append(one(3.0, 4.0, 3, 4.0, ab_, ans=ans))
        out.append(one(0.0, 0.0, 4, 4.0, ab_, ans=ans))
        out.append(one(30.0, 40.0, 4, 4.0, ab_, ans=ans))
    # b exactly 0.001f: x of the velocity answer found so that sqrtf((x * fact)^2) == 0.001f for fact = f32(4 / 50)
    fact = L.f32(4.0 / 50.0)
    base = L.fb(0.001 / float(fact))
    xs = []
    for k in range(-300, 300):
        x = L.bf(base + k)
        v0 = L.f32(-x)
        v0 = L.f32(-v0)
        v0 = L.f32(v0 * fact)
        b = L.f32((L.f32(v0 * v0)) ** 0.5)
        xs.append((b - L.f32(0.001), x))
    exact = [x for d, x in xs if d == 0.0]
    below = max((x for d, x in xs if d < 0), default=None)
    above = min((x for d, x in xs if d > 0), default=None)
    for j, x in enumerate([e for e in exact[:1]] + [below, above]):
        if x is not None:
            out.append(one(30.0, 40.0, 4, 4.0, 6.0 + 0.5 * j, ans=[[1.0, 2.0, 3.0], [x, 1.0, 0.0], [1.0, 2.0, 3.0]]))
    for mode in (0, 2, 5, 7, 9):
        out.append(one(30.0, 40.0, mode, 4.0, 2.0, ans=A))
    for slot in (0, 1, 3, 4):
        out.append(one(30.0, 40.0, 3, 4.0, 2.0, ans=A, slot=slot))
    return out

