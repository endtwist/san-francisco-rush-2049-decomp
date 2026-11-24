"""Seeds for hw_ai_halt (0x80014D1C), which no recorded session calls: the AI paused flag (the byte at 0x80038291) at 0, 1, other values and with the surrounding bytes of its word set.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80014D1C, 'sym': b'game/audio/musyx/hw_ai_halt.c', 'ret': 'v', 'sp': 0x8081A000}

PAUSED = 0x80038291


def seeds(D):
    out = []
    for v in L.BYTES:
        w = {}
        L.put(w, PAUSED, 1, v)
        out.append({'args': [], 'words': w})
    return out
