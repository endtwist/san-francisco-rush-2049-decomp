"""Seeds for unl_any_circuit (0x800F7564): no session calls it. The argument is the circuit field 0 to 3; from the first num_humans players (s16 at 0x8014A108,
the high half of its word) the call looks at byte `field` of the four-byte row of the player at 0x80150E88 + 4 * player and answers 1 if any is non-zero,
else 0; a field outside 0 to 3 (unsigned compare) answers 0 without reading. Fields -1, 0, 1, 2, 3, 4, 5, 0x7FFFFFFF, 0x80000000 and all ones; player counts 0 to 4 and a
negative count (no loop); one flag byte set (1, 2, 0x7F, 0x80, 0xFF) in every row and field, including rows at or beyond num_humans and the other fields of a row.
Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800F7564, 'sym': b'unl_any_circuit', 'ret': 'i', 'sp': 0x8081A000}
HUMANS, ROWS = 0x8014A108, 0x80150E88


def seed(field, humans, row=None, col=None, val=1, fill=0):
    w = {HUMANS: (humans & 0xFFFF) << 16}
    for r in range(4):
        v = [fill] * 4
        if r == row:
            v[col] = val
        w[ROWS + 4 * r] = int.from_bytes(bytes(x & 0xFF for x in v), 'big')
    return {'args': [field], 'words': w}


def seeds(_):
    out = []
    for field in (0, 1, 2, 3):
        for humans in range(0, 5):
            out.append(seed(field, humans))
            for row in range(4):
                for col in range(4):
                    out.append(seed(field, humans, row, col, 1))
        for val in (2, 0x7F, 0x80, 0xFF):
            out.append(seed(field, 4, 3, field, val))
            out.append(seed(field, 1, 0, field, val))
        out.append(seed(field, -1, 0, field, 1))
        out.append(seed(field, 4, 2, field, 1))
    for field in (-1, 4, 5, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x100, 8):
        for humans in (0, 2, 4):
            out.append(seed(field, humans, 0, 0, 1))
            out.append(seed(field, humans, 1, 3, 1))
    return out
