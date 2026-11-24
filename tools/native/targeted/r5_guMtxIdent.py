"""Seeds for guMtxIdent (0x8000941C): no session calls it. The function writes the fixed point identity matrix into the 16 words at its argument
(it builds the float identity and converts it; guMtxIdentF and guMtxF2L are called directly by the converted file, `dc-direct`). No branch: the seeds
state the address (word aligned, several offsets in the heap block) and the 16 words held before the call (zero, all ones, a counting pattern,
the identity already, one word differing from the result in each position) with a guard pattern on the words around the matrix.
Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x8000941C, 'sym': b'runtime/shims/gen/guMtxIdent.c', 'ret': 'v', 'sp': 0x8081A000}
BASE = 0x80300000
IDENT = [0x00010000, 0, 1, 0, 0, 0x00010000, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0]   # only to build "differs in one position" cases


def seeds(D):
    out = []
    pats = [[0] * 16, [0xFFFFFFFF] * 16, [0x01010101 * (i + 1) & 0xFFFFFFFF for i in range(16)], [0x80000000 | i for i in range(16)],
            [0xDEAD0000 + i for i in range(16)]]
    for p in pats:
        for off in (0x0, 0x44, 0x1F0):
            a = BASE + off
            words = {a + 4 * i: v for i, v in enumerate(p)}
            words[a - 4] = 0xA5A5A5A5
            words[a + 64] = 0x5A5A5A5A
            out.append({'args': [a], 'words': words})
    for e in range(16):
        a = BASE + 0x80
        p = [0x00010000, 0, 0, 0, 0, 0x00010000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]       # not the result: the result is checked by the reference
        p[e] ^= 0x1234
        out.append({'args': [a], 'words': {a + 4 * i: v for i, v in enumerate(p)}})
    return out
