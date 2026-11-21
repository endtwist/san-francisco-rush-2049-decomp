"""Seeds for circuit_code_apply (0x800FE080): no session calls it. The code string address (CODE), the current player (0..3: the player table and the
profile chain of r3_u4_stats.scene), the limit table at 0x80111784 (four words), the weight table at 0x8011176C (six words), and the nine field reads
of code_bits_read declared as the callee log with the value each writes into the frame (the frame slots at ((sp - 72) & ~7) + 0, 4, 8, 12, 16, 20 ..).
Covered: code_string_decode failing; every limit index 0..3; multipliers 0, 1..12, one below, at and above four times the limit; a valid ranking in six
orders (ties included); the largest value at, one above the weight 0 bound; the sum one below, equal, one above; flag, word and byte fields of several
values; the six values above 255 (stored as s16 halves); the session record bytes and the per-port tables as the scene leaves them.
Entry only; the reference records the result (seed_cases.py)."""
import random
import r3_u4_stats as S

TEMPLATE = {'addr': 0x800FE080, 'sym': b'game/race/circuit_code_apply.c', 'ret': 'i', 'sp': 0x8081A538}
CODE = 0x80300400
CUR, LIMITS, WEIGHTS = 0x801543D4, 0x80111784, 0x8011176C
BEGIN, DECODE, READ, RECORD, REBUILD = 0x800DC628, 0x800DC248, 0x800DC57C, 0x800FDF88, 0x800F34D8
FRAME = (0x8081A538 - 72) & ~7
W = [40, 30, 20, 15, 10, 5]
L = [6, 7, 9, 12]
BITS = [3, 1, 5, 20, 3, 9, 9, 9, 9, 9, 9]


def seeds(D):
    rnd = random.Random(0xFE080)
    out = []

    def make(cur, decode_ok, fields, limits=L, weights=W, salt=0):
        w = S.scene(2, 0, salt, (1, 1, 1, 1), (1, 1, 1, 1))
        S.put(w, CUR, cur, 1)
        for i in range(4):
            w[LIMITS + 4 * i] = limits[i]
        for i in range(6):
            w[WEIGHTS + 4 * i] = weights[i]
        for i in range(4):
            S.put(w, CODE + i, 0x41 + i + salt, 1)
        w[CODE + 4] = 0
        for i in range(8):
            S.put(w, 0x80155140 + i, 0x60 + i, 1)
        for i in range(24):
            S.put(w, 0x80155148 + 2 * i, 0x1000 + 17 * i + salt, 2)
        kids = [D.kid(BEGIN, [86, 14]), D.kid(DECODE, [CODE], 1 if decode_ok else 0)]
        if decode_ok:
            # the harness tells cases apart by arguments, entry words and callee calls (not the words a callee writes): the function ignores the result
            # of code_bits_read, so the last read's result (1 for a success) carries a tag of the fields, which keeps seeds that differ only in the
            # fields apart
            tag = 1 + 2 * (1 + len(out))
            for k, v in enumerate(fields):
                kids.append(D.kid(READ, [FRAME + 4 * k, BITS[k]], tag if k == len(fields) - 1 else 1, [(FRAME + 4 * k, v)]))
        return w, kids

    def reaches(fields, limits, weights):
        idx, m, vals = fields[0], fields[2], fields[5:]
        if m == 0 or m >= limits[idx] * 4:
            return False
        if weights[0] * m < max(vals):
            return False
        return sum(vals) == sum(weights) * m

    def add(cur, fields, ok=True, salt=0, **kw):
        w, kids = make(cur, ok, fields, salt=salt, **kw)
        if ok and reaches(fields, kw.get('limits', L), kw.get('weights', W)):
            kids = kids + [D.kid(RECORD, [fields[0]]), D.kid(REBUILD, [])]
        out.append({'args': [CODE], 'words': w, 'kids': kids})

    def valid(m, shift=0, order=None):
        v = [x * m for x in W]
        if shift:
            v[0] -= shift
            v[5] += shift
        if order is not None:
            v = [v[i] for i in order]
        return v

    orders = [None, [5, 4, 3, 2, 1, 0], [2, 0, 4, 1, 5, 3], [1, 0, 2, 3, 4, 5], [0, 2, 1, 3, 5, 4], [3, 5, 1, 4, 0, 2]]
    k = 0
    add(0, [0] * 11, ok=False)
    add(2, [0] * 11, ok=False, salt=3)
    for idx in range(4):
        for m in (0, 1, 2, 5, 12, L[idx] * 4 - 1, L[idx] * 4, L[idx] * 4 + 1, 31):
            for oi, order in enumerate(orders):
                vals = valid(m if m else 1, order=order) if m <= 12 else valid(12, order=order)
                add(k % 4, [idx, k & 1, m, (0xABCDE + 977 * k) & 0xFFFFF, k % 8] + vals, salt=k % 5)
                k += 1
    for m in (1, 3, 7, 12):
        for variant in range(10):
            v = valid(m)
            if variant == 1:
                v[0] += 1                      # the largest over its bound (the sum is also off by one)
            elif variant == 2:
                v[0] += 1
                v[5] -= 1                      # the largest one over its bound, the sum right
            elif variant == 3:
                v[3] += 1                      # the sum one over
            elif variant == 4:
                v[3] -= 1                      # the sum one under
            elif variant == 5:
                v[0], v[1] = v[1] + 3, v[0] - 3     # moves weight between the two largest: still equal in sum
            elif variant == 6:
                v = [x for x in v]
                v[5], v[4] = v[4] + 1, v[5] - 1
            elif variant == 7:
                v = [v[0]] * 6                 # ties
            elif variant == 8:
                v = [0, 0, 0, 0, 0, 0]
            elif variant == 9:
                v = [rnd.randrange(512) for _ in range(6)]
            add(variant % 4, [variant % 4, variant & 1, m, 0xFFFFF if variant & 1 else 0, 7 if variant & 2 else 0] + v, salt=variant)
    # the value over its bound (the sum right, so only the bound check rejects it) at each of the six positions: the ranking has to bring it to the front
    for pos in range(6):
        for m in (2, 5, 12):
            for other in range(6):
                if other == pos:
                    continue
                v = valid(m)
                over = W[0] * m + 1 - v[pos]
                v[pos] += over
                v[other] -= over
                if v[other] < 0:
                    continue
                add((pos + m) % 4, [pos % 4, other & 1, m, 100 * pos + other, (pos + other) % 8] + v, salt=pos + other)
    # large values (above 255, above 32767 cannot happen with 9 bits): a plain valid code with the largest at 400..511
    for k2 in range(8):
        v = [400 + 10 * k2, 300 - 10 * k2, 200, 100, 50, 25]
        wt = [v[0], v[1], v[2], v[3], v[4], v[5]]
        add(k2 % 4, [k2 % 4, 1, 1, 12345 + k2, k2 % 8] + v, weights=wt, salt=k2)
    return out
