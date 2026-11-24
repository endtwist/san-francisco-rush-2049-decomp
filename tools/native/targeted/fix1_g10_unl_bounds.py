"""Seeds for unl_tire_unlocked (0x800F75D0) and unl_trans_unlocked (0x800F75EC) at the edges of their bounds (fix round 1, group G10: the mutants `>=` to `>` of the row and
column tests survived the recorded calls, which only ask row 0 column 0).

Every byte of the table is 1 and the byte after the table (the next member of the model: catchup_mode after unlock_tires, unlock_engines after unlock_trans) is 1 too, so a
bound that lets row 4 (or column 5 / 8, which names the first byte of the next row) through returns 1 where the original returns 0. The arguments run over rows -1 .. 5 and
columns -1 .. one past the row, with the signed values the unsigned compare of the original sees as huge. Entry only; the reference records the result (seed_cases.py).

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn unl_tire_unlocked --spec tools/native/targeted/fix1_g10_unl_bounds.py --entry tire_seeds
    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn unl_trans_unlocked --spec tools/native/targeted/fix1_g10_unl_bounds.py --entry trans_seeds
"""
TEMPLATE = {'addr': 0x800F75D0, 'sym': b'unl_tire_unlocked', 'ret': 'i', 'sp': 0x8081A000}


def _seeds(base, size, cols):
    words = {}
    for a in range(base, base + size + 8, 4):
        words[a] = 0x01010101
    out = []
    for row in range(-1, 6):
        for col in range(-1, cols + 2):
            out.append({'args': [row, col], 'words': dict(words)})
    return out


def tire_seeds(D):
    return _seeds(0x80150F00, 20, 5)


def trans_seeds(D):
    return _seeds(0x80150EB8, 32, 8)


def seeds(D):
    return tire_seeds(D)
