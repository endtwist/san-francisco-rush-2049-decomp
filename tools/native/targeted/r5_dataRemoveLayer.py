"""Seeds for dataRemoveLayer (0x80015C0C), which no recorded session calls: the layer table (0x8003CE20, 12 bytes per entry: payload, the id and a parameter as halfwords, the reference count as a halfword; the entry count is the word at 0x8003CE18) in shapes from empty to six entries, with the id argument present (reference count 1: removed, the rest shifts down; otherwise decremented), absent, 0 and 0xFFFF.
Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80015C0C, 'sym': b'game/audio/musyx/dataRemoveLayer.c', 'ret': 'i', 'sp': 0x8081A000}

LOCK_DEPTH = 0x8002C5DC          # hw_engine_lock.engine_lock_depth: held at 1 or more, so the irq lock calls (hwDisableIrq / hwEnableIrq) make no OS call
DISABLE_IRQ, ENABLE_IRQ = 0x80014594, 0x800145DC


def irq(D):
    return [D.kid(DISABLE_IRQ), D.kid(ENABLE_IRQ)]


def table_cases(rnd, ids_pool):
    out = []
    shapes = [[], [(5, 1)], [(5, 2)], [(5, 0)], [(5, 0xFFFF)], [(3, 1), (5, 1)], [(3, 1), (5, 2), (9, 1)], [(3, 1), (3, 1), (9, 1)], [(1, 1), (2, 1), (3, 1), (4, 1), (5, 1), (6, 1)],
              [(0, 1), (0xFFFF, 1)], [(7, 3), (8, 1), (9, 2)]]
    for sh in shapes:
        ids = sorted({i for i, _ in sh} | {0, 1, 4, 5, 6, 9, 10, 0x8000, 0xFFFF})
        for arg in ids:
            out.append((sh, arg))
    return out

LY, COUNT = 0x8003CE20, 0x8003CE18


def seeds(D):
    rnd = random.Random(2)
    out = []
    for sh, arg in table_cases(rnd, None):
        w = {COUNT: len(sh), LOCK_DEPTH: (1, 2)[arg % 2]}
        for i in range(10):
            idv, refs = sh[i] if i < len(sh) else (0x7700 + i, 0x0100 + i)
            w[LY + 12 * i] = 0
            w[LY + 12 * i + 4] = idv << 16 | (0x4000 + i)
            w[LY + 12 * i + 8] = refs << 16 | 0x1111
        out.append({'args': [arg], 'words': w, 'kids': irq(D)})
    return out
