"""Seeds for entity_hierarchy_update (0x80091F34), which no recorded session calls: under the command lock it posts a sound parameter command
that changes only the fourth float (w, +48) of the node a handle names (the handle's low bits index the 68-byte node table whose address is the
word at 0x80110244, mask at 0x80146104; the node's tag at +12 must equal the handle). The handle -1 and a stale handle post nothing; a w of -2.0
or the node's own value posts nothing; the command block is the first free one of the pool of 128 at 0x80142DD8 (busy byte at +3), so seeds
with the first blocks busy are included. Entry only; the reference records the result (seed_cases.py).
"""
import struct

TEMPLATE = {'addr': 0x80091F34, 'sym': b'entity_hierarchy_update', 'ret': 'v'}

RECV, SEND = 0x80007270, 0x800075E0
LOCK, CMDQ = 0x80142728, 0x801427A8
NODE_TABLE_PTR, INDEX_MASK = 0x80110244, 0x80146104
POOL = 0x80142DD8


def fbits(f):
    return struct.unpack('>I', struct.pack('>f', f))[0]


def seeds(D):
    out = []
    table, mask = 0x80310000, 15
    for h in (0xFFFFFFFF, 3, 0x10003, 19, 0, 15):
        for w in (-2.0, 0.0, 0.5, 0.25, 1.0, -0.5, 3.5):
            for pos_w in (0.5, 0.0):
                for busy, stale in ((0, 0), (1, 0), (2, 0), (0, 1)):
                    idx = h & mask if h != 0xFFFFFFFF else 0
                    node = table + idx * 68
                    tag = (h ^ (0x20 if stale else 0)) & 0xFFFFFFFF
                    words = {NODE_TABLE_PTR: table, INDEX_MASK: mask, node + 12: tag, node + 48: fbits(pos_w), node + 24: 0x00010200}
                    for k in range(busy):
                        words[POOL + 24 * k] = 0x00000001
                    kids = [D.kid(RECV, [LOCK, 0, 1], 0)]
                    found = h != 0xFFFFFFFF and tag == h
                    if found and w != -2.0 and w != pos_w:
                        kids.append(D.kid(SEND, [CMDQ, POOL + 24 * busy, 0], 0))
                    kids.append(D.kid(SEND, [LOCK, 0, 0], 0))
                    out.append({'args': [h, ('f', fbits(w))], 'words': words, 'kids': kids})
    return out
