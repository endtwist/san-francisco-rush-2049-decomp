"""Seeds for dataInsertLayer (0x80015A0C), which no recorded session calls: the layer table (0x8003CE20, ordered by id; the entry count is the word at 0x8003CE18) in shapes from empty to seven entries, with the id argument smaller than all, between, equal (the reference count goes up) and larger than all of them; the payload argument is 0 or an address and the parameter argument several halfwords.
Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80015A0C, 'sym': b'game/audio/musyx/dataInsertLayer.c', 'ret': 'i', 'sp': 0x8081A000}

LOCK_DEPTH = 0x8002C5DC          # hw_engine_lock.engine_lock_depth held at 1 or more: the irq lock calls make no OS call
DISABLE_IRQ, ENABLE_IRQ = 0x80014594, 0x800145DC


def irq(D):
    return [D.kid(DISABLE_IRQ), D.kid(ENABLE_IRQ)]


def shapes():
    base = [[], [5], [3, 5], [3, 5, 9], [1, 2, 3, 4, 5, 6], [0], [0xFFFF], [7, 8, 0xFFFE], [2, 4, 6, 8, 10, 12, 14]]
    out = []
    for ids in base:
        for arg in sorted({0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 13, 15, 0x7FFF, 0x8000, 0xFFFE, 0xFFFF} | set(ids)):
            out.append((ids, arg))
    return out

LY, COUNT = 0x8003CE20, 0x8003CE18


def seeds(D):
    out = []
    n = 0
    for ids, arg in shapes():
        n += 1
        w = {COUNT: len(ids), LOCK_DEPTH: (1, 4)[n % 2]}
        for i in range(10):
            idv = ids[i] if i < len(ids) else 0x7700 + i
            w[LY + 12 * i] = 0
            w[LY + 12 * i + 4] = idv << 16 | (0x4000 + i)
            w[LY + 12 * i + 8] = ((1, 2, 0xFFFF)[(n + i) % 3] if i < len(ids) else 0x0100 + i) << 16 | 0x1111
        payload = 0
        out.append({'args': [arg, payload, L.HALVES[n % len(L.HALVES)]], 'words': w, 'kids': irq(D)})
    return out
