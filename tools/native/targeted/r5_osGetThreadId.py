"""Seeds for osGetThreadId (0x8000BE50): a thread record (id at +0x14) of the u8 block lang_data, or of a caller's frame; the argument NULL (the
running thread: the record __osRunningThread names), the running thread itself, and another thread; ids 0, 1, 2, 5, 0x7FFFFFFF, 0x80000000,
0xFFFFFFFF and random, the other fields of the record random, the running thread and the argument naming different ids. Entry only; the
reference records the result (seed_cases.py)."""
import random
import r5_u9_lib as L

TEMPLATE = {'addr': 0x8000BE50, 'sym': b'osGetThreadId', 'ret': 'i', 'sp': 0x8081A000}
RUNNING = 0x8002C3E0


def seeds(_):
    rnd = random.Random(0xBE50)
    out = []
    ids = [0, 1, 2, 5, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x100, 0x12345678] + [rnd.getrandbits(32) for _ in range(4)]
    homes = [L.BASE + 0x200, L.BASE + 0x1A4, L.BASE + 0x3000, L.BASE + 0x308C, 0x8081A100]
    for i, tid in enumerate(ids):
        for run in homes:
            other = homes[(homes.index(run) + 1 + i) % len(homes)]
            for arg in (0, run, other):
                m = {}
                for home, v in ((run, tid), (other, tid ^ 0x55AA55AA if arg == other else rnd.getrandbits(32))):
                    for k in range(0, 0x20, 4):
                        m[home + k] = rnd.getrandbits(32)
                    m[home + 0x14] = v
                m[RUNNING] = run
                if arg:
                    m[RUNNING] = run
                out.append({'args': [arg], 'words': m, 'kids': []})
    return out
