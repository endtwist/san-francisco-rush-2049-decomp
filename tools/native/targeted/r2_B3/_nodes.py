"""Scene-node pool helpers for the r2_B3 seed specs: ModelRec records of 68 bytes at 0x8012E700 (flags +0, id +0x14, child +0x16,
sibling +0x18, raw_1A +0x1A), the live count at 0x80156990, the root chain head (s16, high half of the word) at 0x8015B254."""
MODELS = 0x8012E700
COUNT = 0x80156990
ROOT = 0x8015B254
STRIDE = 68


def node_addr(i):
    return MODELS + STRIDE * i


def h16(v):
    return v & 0xFFFF


def put_node(words, i, flags=None, node_id=None, child=None, sibling=None, raw1a=0xFFFF):
    """the entry words of node i (None: leave unstated)"""
    a = node_addr(i)
    if flags is not None:
        words[a] = flags & 0xFFFFFFFF
    if node_id is not None or child is not None:
        words[a + 0x14] = (h16(node_id if node_id is not None else 0) << 16) | h16(child if child is not None else 0xFFFF)
    if sibling is not None:
        words[a + 0x18] = (h16(sibling) << 16) | h16(raw1a)


class Lcg:
    def __init__(self, seed):
        self.s = seed

    def next(self, n):
        self.s = (self.s * 1103515245 + 12345) & 0x7FFFFFFF
        return (self.s >> 8) % n
