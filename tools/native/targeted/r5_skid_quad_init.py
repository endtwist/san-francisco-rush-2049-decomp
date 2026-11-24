"""Seeds for skid_quad_init (0x800AF8C0), round 5 U10. No session draws a skid mark. Arguments slot (a skid mark), player, wheel and the colour (three bytes); it reads the twelve wheel
position floats of game_car[player], the four wheel heights of cars[player], the road lift constant (0x80123C08), timer_sec and the colour bytes, writes the mark's position and left
and right edge points and the effect object's start time and colour (alpha 192), and calls poly_record_set (dc-direct: it runs for real on both sides, writing the pool record) with the object's
handle, the mark's quad and the object's colour bytes. The unit-vector helper runs for real (dc-direct). Entry only: the six cars and the four wheels, the mark and its effect object
at several places of their tables, wheel positions and heights of both signs and several magnitudes (axle along each coordinate axis, a tilted axle, equal heights), the road lift
zero, negative and positive, the timer at zero and large, both colour tables, colour bytes at 0 and 255. The reference records the result (seed_cases.py with --dc-tree game)."""
import random
import r5_u10_lib as L

TEMPLATE = {'addr': 0x800AF8C0, 'sym': b'skid_quad_init', 'ret': 'v', 'sp': 0x8081A000}
NODES = 0x80155B30          # effect_objs, 36 bytes
MARKS = 0x80155290          # skid_marks, 92 bytes
GAME_CAR = 0x80152818       # 952 bytes; wheel positions at +116
CARS = 0x8014A250           # 2056 bytes; wheel heights at +1884
TIMER = 0x8002EB90
ROAD_LIFT = 0x80123C08
COLOR_A = 0x8011AD8C
COLOR_B = 0x80117438
POLY_POOL = 0x8015B268       # poly_records: 200 records of 88 bytes


def seeds(D):
    out = []
    rng = random.Random(0x5C1D)
    scales = (1.0, 30.0, 1000.0, 0.01)
    for player in range(6):
        for wheel in range(4):
            for variant in range(14):
                w = {}
                sc = scales[variant % 4]
                mode = variant // 4          # 0 random, 1 axis-aligned axle, 2 equal heights, 3 tilted
                for k in range(12):
                    w[GAME_CAR + player * 952 + 116 + 4 * k] = L.bits(rng.uniform(-1, 1) * sc)
                if mode == 1:
                    ax = rng.randrange(3)
                    for i in range(3):
                        lo = (wheel & 2) * 3 + i
                        hi = (wheel | 1) * 3 + i
                        base = rng.uniform(-5, 5) * sc
                        w[GAME_CAR + player * 952 + 116 + 4 * lo] = L.bits(base)
                        w[GAME_CAR + player * 952 + 116 + 4 * hi] = L.bits(base + (2.5 * sc if i == ax else 0.0))
                heights = [rng.uniform(-1, 1) for _ in range(4)]
                if mode == 2:
                    heights = [0.25] * 4
                for k in range(4):
                    w[CARS + player * 2056 + 1884 + 4 * k] = L.bits(heights[k])
                w[ROAD_LIFT] = L.bits(rng.choice((0.0, 0.05, -0.05, 1.5, 0.05)))
                w[TIMER] = L.bits(rng.choice((0.0, rng.uniform(0, 100), 12345.5)))
                color = (COLOR_A, COLOR_B)[variant % 2]
                for k in range(3):
                    L.put8(w, color + k, rng.choice((0, 255, rng.randrange(256))))
                mark = MARKS + 92 * rng.randrange(8)
                node = NODES + 36 * rng.randrange(60)
                w[mark] = node
                w[node + 12] = POLY_POOL + 88 * rng.choice((0, 1, 7, 100, 198, 199, rng.randrange(200)))   # the address of a record of the poly pool
                for off in (16, 20, 24, 68, 72, 76, 80, 84, 88):
                    w[mark + off] = rng.getrandbits(32)           # earlier values the function overwrites
                for off in (8, 28):
                    w[node + off] = rng.getrandbits(32)
                out.append({'args': [mark, player, wheel, color], 'words': w})
    return L.thin(out, 168)
