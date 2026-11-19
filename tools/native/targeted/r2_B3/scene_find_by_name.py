"""Seeds for scene_find_by_name (0x800A7C9C), which no recorded session calls: scan the live scene nodes (count 0x80156990, ModelRec at
0x8012E700, 68 bytes, id halfword at +20) and compare the name with strcmp against the model record the node's id selects (model table
id >> 10 at 0x801161F4, 8 bytes each: first word the table address; record = table + (id & 1023) * 88). Return the index of the first node
whose strcmp answers 0, else -1. The seeds vary the node count (0, 1, 2, 5, 17), the ids (table 0..3, record 0, 1, 1023), and which node
(none, first, middle, last) the strcmp calls answer 0 for; the declared strcmp log is what the scan has to make. Entry only; the reference
records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800A7C9C, 'sym': b'', 'ret': 'i'}

COUNT = 0x80156990
MODELS = 0x8012E700
TABS = 0x801161F4
STRCMP = 0x8008AD04
NAME = 0x8081A000 + 0x100            # the name string lives in the caller's stack frame
TABLE_BASE = {0: 0x80400000, 1: 0x80410000, 2: 0x80420000, 3: 0x80430000, 63: 0x80440000}


def seeds(D):
    out = []
    ids = [0x0000, 0x0001, 0x03FF, 0x0400, 0x0401, 0x07FF, 0x0C02, 0x0FFF, 0xFFFF]
    for n in (0, 1, 2, 5, 17):
        for hit in ([None] if n == 0 else [None, 0, n // 2, n - 1]):
            for variant in range(3):
                words = {COUNT: n, NAME: 0x42555454}
                for t, base in TABLE_BASE.items():
                    words[TABS + 8 * t] = base
                kids = []
                for i in range(n):
                    nid = ids[(i * 3 + variant * 2 + n) % len(ids)]
                    # ModelRec.id is the halfword at +20: the high half of the word
                    words[MODELS + 68 * i + 20] = nid << 16
                    record = TABLE_BASE[nid >> 10] + (nid & 1023) * 88
                    ret = 0 if hit == i else (1 if i % 2 else 0xFFFFFFFF)
                    kids.append(D.kid(STRCMP, [NAME, record], ret))
                    if hit == i:
                        break
                out.append({'args': [NAME], 'words': words, 'kids': kids})
    return out
