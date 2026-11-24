"""Seeds for osScAddClient (0x800005D4): the scheduler of the boot code (0x8002E8E8, client list head at +608) and a scheduler record inside the u8 block
lang_data; the client record (next, queue) in lang_data or in a caller's frame, with old words zero or random addresses; the list head empty, or naming
another client; the queue the platform queues of the boot code (0x8002ECF8, 0x8002E928, 0x80037AB0), a frame address, a lang_data address and 0.
The two interrupt-mask calls are declared: osSetIntMask(1) returns the old mask (0, 1, 0x3F01, 0xFFFFFFFF, ...), osSetIntMask(old) is called back with
it. Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L

TEMPLATE = {'addr': 0x800005D4, 'sym': b'osScAddClient', 'ret': 'v', 'sp': 0x8081A000}
SETMASK = 0x800071D0


def seeds(D):
    rnd = random.Random(0x05D4)
    out = []
    scheds = [0x8002E8E8, L.BASE + 0x400]
    clients = [L.BASE + 0x1000, L.BASE + 0x1008, L.BASE + 0x2001 + 3, 0x8081A030, 0x8081A038]
    queues = [0x8002ECF8, 0x8002E928, 0x80037AB0, 0x8081A0C0, L.BASE + 0x2800, 0]
    masks = [0, 1, 0x3F01, 0xFFFFFFFF, 0x12345678]
    for sc in scheds:
        for ci, ca in enumerate(clients):
            for head in (0, clients[(ci + 1) % len(clients)], clients[(ci + 2) % len(clients)]):
                for old in ((0, 0), (clients[(ci + 3) % len(clients)], queues[1]), (rnd.getrandbits(32) & ~3, rnd.getrandbits(32))):
                    q = queues[(ci + len(out)) % len(queues)]
                    mask = masks[len(out) % len(masks)]
                    words = {sc + 608: head, ca: old[0], ca + 4: old[1]}
                    kids = [D.kid(SETMASK, [1], mask), D.kid(SETMASK, [mask], 1)]
                    out.append({'args': [sc, ca, q], 'words': words, 'kids': kids})
    for q in queues:
        for mask in masks:
            sc, ca = 0x8002E8E8, clients[3]
            out.append({'args': [sc, ca, q], 'words': {sc + 608: 0, ca: 0xFFFF0000, ca + 4: 0xFFFF0004},
                        'kids': [D.kid(SETMASK, [1], mask), D.kid(SETMASK, [mask], 1)]})
    return out
