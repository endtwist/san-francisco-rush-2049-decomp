"""Seeds for init_view (0x800FADE0): the sessions run one or two views, so the view counts 0, 3 and 4 (the hold time of the third view and of the
fourth, which shares its word with the first entry of the car squash table) and the player of a view that is not its index are targeted.
All callees are direct (init_view3, init_steady_move_cam and what it calls): the reference runs them for real."""
import r3_b4_lib as L

TEMPLATE = {'addr': 0x800FADE0, 'sym': b'init_view', 'ret': 'v'}


def seeds(D):
    out = []
    for n in range(0, 5):
        for perm in ((0, 1, 2, 3), (3, 2, 1, 0), (5, 1, 4, 2), (2, 5, 0, 3)):
            for gs in (0, 8):
                w = {}
                L.put16(w, 0x80151AD0, n)
                w[0x801174B4] = gs
                for i in range(4):
                    L.put8(w, L.VIEWS0 + 152 * i + 0x94, perm[i])
                    p = perm[i]
                    mat = L.IDENT if (p + i) % 2 == 0 else L.TILT
                    L.car_record(w, p, (10.0 * p + 1.0, 5.0 + p, -20.0 * p - 3.0), mat, L.IDENT, mode=3, slot=7)
                    L.putf(w, 0x801106B4 + 4 * i, 9.0 + i)                      # the hold times: arbitrary entry values
                for k in range(6):
                    L.put8(w, 0x80110680 + k, 1 + k)
                out.append({'args': [], 'words': w, 'kids': []})
    return out
