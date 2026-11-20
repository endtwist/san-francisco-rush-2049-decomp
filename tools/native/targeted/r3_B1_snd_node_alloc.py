"""Seeds for snd_node_alloc (0x80092278), which no session calls: the free list with one or more nodes, the waiting list empty or with nodes, the
generation counter below, at and above the wrap limit, other shift and mask values. Entry only (made up from the C, no ROM data); the reference
records the result (seed_cases.py).

The layout it reads: the node free list 0x80143FF8 and the wait list 0x80144C50 (flag bytes indirect 0 / doubly 1, count +4, head +8, tail +12; the
wait list's head is the word 0x80144C58), nodes of 68 bytes (next +0, prev +4, owner +8, tag +12), the handle shift 0x801460F8 and mask 0x80146104,
the generation counter 0x80110254.

    python3 tools/native/targeted/seed_cases.py --cases CASES --ref-tree REF/game --tree game --fn snd_node_alloc \
        --spec tools/native/targeted/r3_B1_snd_node_alloc.py
"""
import struct

TEMPLATE = {'addr': 0x80092278, 'sym': b'snd_node_alloc', 'ret': 'i'}
FREE, WAIT, WAIT_HEAD = 0x80143FF8, 0x80144C50, 0x80144C58
SHIFT, MASK, SERIAL = 0x801460F8, 0x80146104, 0x80110254
NODES = 0x80310000        # node k at NODES + 68 * k


def node(k):
    return NODES + 68 * k


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    for nfree in (1, 2, 3):
        for wait in (0, 1, 2):
            for shift, mask in ((4, 0xF), (0, 0xFF), (8, 0xFF), (35, 0x3F)):
                limit = (~mask & 0xFFFFFFFF) >> ((shift + 1) & 31)
                for serial in (1, 3, limit - 1, limit, limit + 1, 0xFFFFFFFF):
                    serial &= 0xFFFFFFFF
                    w = {}
                    w[FREE] = 0x00010000
                    w[FREE + 4] = nfree + 3
                    w[FREE + 8] = node(0)
                    w[FREE + 12] = node(nfree - 1)
                    for k in range(nfree):
                        w[node(k) + 0] = node(k + 1) if k + 1 < nfree else 0
                        w[node(k) + 4] = node(k - 1) if k else 0
                        w[node(k) + 8] = FREE
                        w[node(k) + 12] = 0x00000A00 + k * 0x1111
                        w[node(k) + 32] = fbits(7.0)
                        w[node(k) + 36] = fbits(1.0)
                        w[node(k) + 40] = fbits(2.0)
                        w[node(k) + 44] = fbits(3.0)
                        w[node(k) + 48] = fbits(4.0)
                        w[node(k) + 64] = 0x80320000
                    w[WAIT] = 0x00010000
                    w[WAIT + 4] = wait
                    w[WAIT_HEAD] = node(10) if wait else 0
                    w[WAIT + 12] = node(10 + wait - 1) if wait else 0
                    for k in range(wait):
                        w[node(10 + k) + 0] = node(10 + k + 1) if k + 1 < wait else 0
                        w[node(10 + k) + 4] = node(10 + k - 1) if k else 0
                        w[node(10 + k) + 8] = WAIT
                    w[SHIFT], w[MASK], w[SERIAL] = shift, mask, serial
                    out.append({'args': [], 'words': w, 'kids': []})
    return out
