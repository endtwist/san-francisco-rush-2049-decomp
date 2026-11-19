"""Seeds for prim_alloc (0x800A78BC): the first polygon record (88 bytes at 0x8015B268, vertex count in the high half of the first word, 0 =
free) below the pool count (0x801613B4) that is free, else the record at the count (stale contents), is taken when its index is below 200;
the count and the high-water mark (0x8014269C) follow, the flags are stored and poly_record_set is called (declared as the one callee call).
The sessions never fill the pool (index 200), never leave a used record at the count and never have the mark equal to the grown count. The
seeds use counts 0, 1, 3, 199, 200, a gap at the front or in the middle, a stale used or free record at the count, marks below / at / above
the grown count, both values of `indexed`. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800A78BC, 'sym': b'', 'ret': 'i'}
POOL = 0x8015B268
COUNT = 0x801613B4
MARK = 0x8014269C
SET = 0x8008C074


def seeds(D):
    out = []
    for c in (0, 1, 3, 199, 200):
        for gap in [None] + ([0] if c else []) + ([c // 2] if c > 2 else []):
            for stale in ((0, 5) if c < 200 else (0,)):
                for hw in (c, c + 1, c + 9):
                    for indexed in (0, 1):
                        words = {COUNT: c, MARK: hw}
                        for k in range(min(c, 200)):
                            words[POOL + 88 * k] = (0 if k == gap else 3) << 16
                        if c < 200:
                            words[POOL + 88 * c] = (stale << 16) | 0x00AA
                        i = gap if gap is not None else c
                        args = [4, 0x8011AD90, 0x3C07, 0x8011AD8C, 0x820F, indexed]
                        kids = []
                        if i < 200:
                            kids.append(D.kid(SET, [POOL + 88 * i, 4, 0x8011AD90, 0x3C07, 0x8011AD8C, 0, indexed], 0))
                        out.append({'args': args, 'words': words, 'kids': kids})
    return out
