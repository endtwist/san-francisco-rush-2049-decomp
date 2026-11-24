"""Seeds for vid_next_id (0x8001EAEC), which no recorded session calls: the next voice id (0x80050A4C): the function returns it and increments it, skipping 0xFFFFFFFF (a value of 0xFFFFFFFF is skipped once: the counter then holds 1 more than the skipped id, and 0xFFFFFFFE wraps to 0xFFFFFFFF).
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x8001EAEC, 'sym': b'game/audio/musyx/vid_next_id.c', 'ret': 'i', 'sp': 0x8081A000}

NEXT = 0x80050A4C


def seeds(D):
    out = []
    for v in L.WORDS + (0xFFFFFFFD, 0x00FFFFFF, 0x7FFFFFFE):
        out.append({'args': [], 'words': {NEXT: v, NEXT - 4: 0xA5A5A5A5, NEXT + 4: 0x5A5A5A5A}})
    return out
