"""Seeds for voice_play_3d (0x800AED64), which no session calls: the lists it works on, the clamps and the early returns. Entry only (made up from
the C, no ROM data); the reference records the result (seed_cases.py) and the declared callee log is checked.

The layout it reads: the node free list 0x80143FF8 and the wait list 0x80144C50 (flags bytes indirect 0 / doubly 1, count +4, head +8, tail +12; the
wait list's head is the word 0x80144C58), the active entity list 0x801461E8, nodes of 68 bytes (next +0, prev +4, owner +8, tag +12), entities of 44
bytes (next +0, prev +4, active byte +8, queued byte +9), the handle shift 0x801460F8 and mask 0x80146104, the generation counter 0x80110254."""
import struct

TEMPLATE = {'addr': 0x800AED64, 'sym': b'voice_play_3d', 'ret': 'i'}
LOCK = 0x80142728
QUEUE = 0x801427A8
RECV, SEND = 0x80007270, 0x800075E0
ENTITY_ALLOC, CMD_ALLOC = 0x800AED20, 0x80091B00
FREE, WAIT, ACTIVE = 0x80143FF8, 0x80144C50, 0x801461E8
WAIT_HEAD = 0x80144C58
CMD0 = 0x80142DD8
VM = 0x80110260
SHIFT, MASK, SERIAL = 0x801460F8, 0x80146104, 0x80110254
CODES = 0x8011F5CC
POS = 0x80140100
NODES = 0x80310000        # node k at NODES + 68 * k
ENTS = 0x80320000         # entity k at ENTS + 44 * k


def fbits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def node(k):
    return NODES + 68 * k


def ent(k):
    return ENTS + 44 * k


def seeds(D):
    out = []
    for nfree in (1, 2):
        for wait in (0, 1):
            for act in (0, 1, 2):
                for entity_active in (0, 1):
                    for xy in ((-0.5, 2.0), (0.25, 0.75), (1.0, -0.0)):
                        for serial in (3, 15):
                            for index in (0, 5, 40):
                                w = {}
                                w[VM] = 0x80300000
                                w[POS], w[POS + 4], w[POS + 8] = fbits(1.5), fbits(-2.0), fbits(3.25)
                                # free list: nfree nodes 0 .. nfree-1
                                w[FREE] = 0x00010000
                                w[FREE + 4] = nfree + 3
                                w[FREE + 8] = node(0)
                                w[FREE + 12] = node(nfree - 1)
                                for k in range(nfree):
                                    w[node(k) + 0] = node(k + 1) if k + 1 < nfree else 0
                                    w[node(k) + 4] = node(k - 1) if k else 0
                                    w[node(k) + 12] = 0x00000A00 + k
                                # wait list: `wait` nodes 10 ..
                                w[WAIT] = 0x00010000
                                w[WAIT + 4] = wait
                                w[WAIT_HEAD] = node(10) if wait else 0
                                w[WAIT + 12] = node(10) if wait else 0
                                if wait:
                                    w[node(10) + 0] = 0
                                    w[node(10) + 4] = 0
                                # active entity list: `act` entities 5 ..
                                w[ACTIVE] = 0x00010000
                                w[ACTIVE + 4] = act
                                w[ACTIVE + 8] = ent(5) if act else 0
                                w[ACTIVE + 12] = ent(5 + act - 1) if act else 0
                                for k in range(act):
                                    w[ent(5 + k) + 0] = ent(5 + k + 1) if k + 1 < act else 0
                                    w[ent(5 + k) + 4] = ent(5 + k - 1) if k else 0
                                # the entity to be used
                                e = ent(0)
                                w[e + 0] = 0
                                w[e + 4] = 0
                                w[e + 8] = (entity_active << 24)
                                w[SHIFT], w[MASK], w[SERIAL] = 4, 0xF, serial
                                w[CODES + (index & ~3)] = 0x01020304
                                cmd = CMD0 + 24 * 3
                                kids = [D.kid(RECV, [LOCK, 0, 1], 0),
                                        D.kid(ENTITY_ALLOC, [], e),
                                        D.kid(CMD_ALLOC, [], cmd, [(cmd, 0xFFFF0001)]),
                                        D.kid(SEND, [LOCK, 0, 0], 0),
                                        D.kid(SEND, [QUEUE, cmd, 0], 0),
                                        D.kid(RECV, [LOCK, 0, 1], 0),
                                        D.kid(SEND, [LOCK, 0, 0], 0)]
                                out.append({'args': [POS, 7, ('f', fbits(0.5)), ('f', fbits(9.0)), ('f', fbits(xy[0])), ('f', fbits(xy[1])),
                                                     index, 77, 0x1234, 3],
                                            'words': w, 'kids': kids})
    # the early returns: no voice-manager buffer; no free entity
    base = {VM: 0}
    out.append({'args': [POS, 0, ('f', 0), ('f', 0), ('f', 0), ('f', 0), 0, 0, 0, 0], 'words': dict(base), 'kids': []})
    out.append({'args': [POS, 0, ('f', 0), ('f', 0), ('f', 0), ('f', 0), 0, 0, 0, 0], 'words': {VM: 0x80300000},
                'kids': [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(ENTITY_ALLOC, [], 0), D.kid(SEND, [LOCK, 0, 0], 0)]})
    return out
