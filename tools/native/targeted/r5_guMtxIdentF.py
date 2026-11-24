"""Seeds for guMtxIdentF (0x80009394): no session calls it (the display setup builds its matrices through guOrtho / guPerspective, which call it
inside their own file). The function has no branch: it overwrites the 16 floats of the matrix at its argument with the identity. The seeds
state the argument (a matrix address in the heap block, word aligned, at different offsets inside the block) and the words the matrix holds
before the call (zero, ones, negative and non-finite floats, a pattern in the words next to the matrix that the call must leave alone).
Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x80009394, 'sym': b'runtime/shims/gen/guMtxIdentF.c', 'ret': 'v', 'sp': 0x8081A000}
BASE = 0x80300000


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def seeds(D):
    out = []
    pats = [
        [0.0] * 16,
        [1.0] * 16,
        [(-1.0) ** i * (i + 0.5) for i in range(16)],
        [float('inf'), float('-inf')] * 8,
        [3.4e38, -3.4e38, 1e-45, -1e-45] * 4,
        [(i * 0.25) for i in range(16)],
    ]
    for p in pats:
        for off in (0x0, 0x40, 0x1F0):
            a = BASE + off
            words = {a + 4 * i: fb(v) for i, v in enumerate(p)}
            words[a - 4] = 0xA5A5A5A5
            words[a + 64] = 0x5A5A5A5A
            out.append({'args': [a], 'words': words})
    # a matrix that is the identity already, and one that differs from it in a single element
    ident = [1.0 if i % 5 == 0 else 0.0 for i in range(16)]
    out.append({'args': [BASE], 'words': {BASE + 4 * i: fb(v) for i, v in enumerate(ident)}})
    for e in range(16):
        q = list(ident)
        q[e] = 2.0 if q[e] == 0.0 else 0.5
        out.append({'args': [BASE + 0x80], 'words': {BASE + 0x80 + 4 * i: fb(v) for i, v in enumerate(q)}})
    return out
