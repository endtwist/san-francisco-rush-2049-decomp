TEMPLATE = {'addr': 0x800A7AE4, 'sym': b'scene_node_reparent', 'ret': 'v'}
M = 0x8012E700
ROOT = 0x8015B254


def put(words, addr, v):
    """an s16 at addr, inside the 32-bit big-endian cell the harness holds"""
    a = addr & ~3
    cur = words.get(a, 0)
    sh = 16 if (addr & 2) == 0 else 0
    words[a] = (cur & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


def seeds(D):
    out = []
    for node in (0, 2, 7):
        for parent in (-1, 0, 3, 5):
            for p in (-1, 0, 3, 5, 9):
                for q in (-1, 0, 4):
                    for root in (node, 6):
                        w = {}
                        put(w, ROOT, root)
                        for n, ch, sb in ((node, 11, 12), (p, 13, 14), (q, 15, 16)):
                            if 0 <= n < 12:
                                put(w, M + 68 * n + 22, ch + n)
                                put(w, M + 68 * n + 24, sb + n)
                        kids = [D.kid(0x8009002C, [node], ret=p & 0xFFFFFFFF)]
                        if not (p != -1 and p == parent):
                            if p < 0 and node != root:
                                kids.append(D.kid(0x8008FFD0, [node], ret=q & 0xFFFFFFFF))
                            kids.append(D.kid(0x8008E19C, [node, parent]))
                        out.append({'args': [node, parent], 'words': w, 'kids': kids})
    return out
