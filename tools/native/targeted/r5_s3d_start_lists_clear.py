"""Seeds for s3d_start_lists_clear (0x8001D928), which no recorded session calls: the three counters it clears (group count 0x8004FF20, start queue count 0x800502A8, running entry count 0x80050430: bytes) at 0, 1, small, large and 0xFF in every combination of the first values, with the surrounding bytes of their words set.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x8001D928, 'sym': b'game/audio/musyx/s3d_start_lists_clear.c', 'ret': 'v', 'sp': 0x8081A000}

GROUPS, STARTQ, RUNNING = 0x8004FF20, 0x800502A8, 0x80050430


def seeds(D):
    out = []
    n = 0
    for a in L.BYTES:
        for b in (0, 1, 0x7F, 0xFF):
            for c in (0, 1, 0x80, 0xFF):
                n += 1
                w = {}
                L.put(w, GROUPS, 1, a)
                L.put(w, STARTQ, 1, b)
                L.put(w, RUNNING, 1, c)
                out.append({'args': [], 'words': w})
    return out
