"""Seeds for seq_id_counter_reset (0x800175A8), which no recorded session calls: the public sequence id counter (0x8004BE84) held at zero, small, large and the extreme values, with guard words around it.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800175A8, 'sym': b'game/audio/musyx/seq_id_counter_reset.c', 'ret': 'v', 'sp': 0x8081A000}

CTR = 0x8004BE84


def seeds(D):
    out = []
    for v in L.WORDS + (0x00FFFFFF, 0xFF000000):
        out.append({'args': [], 'words': {CTR: v, CTR - 4: 0xA5A5A5A5, CTR + 4: 0x5A5A5A5A}})
    return out
