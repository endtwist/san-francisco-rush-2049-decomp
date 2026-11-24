"""Seeds for voiceInitPrioSort (0x8001EE34), which no recorded session calls: the voice count (the byte at 0x8004FA18: 0 .. 32; a count above the 32 entries of the table is a fault by design) with the 32 priority links (0x800504C8, 4 bytes each: previous, next, the active halfword), the 256 channel heads (0x80050548, one byte each) and the group list head (the halfword at 0x80050A48) holding other values: the first <count> links get active 0, every head 255 and the list head 0xFFFF.
Entry only; the reference records the result (seed_cases.py)."""
import random
import r5_u11_lib as L

TEMPLATE = {'addr': 0x8001EE34, 'sym': b'game/audio/musyx/voiceInitPrioSort.c', 'ret': 'v', 'sp': 0x8081A000}

COUNT, LINKS, HEADS, GROUP = 0x8004FA18, 0x800504C8, 0x80050548, 0x80050A48


def seeds(D):
    out = []
    n = 0
    for cnt in list(range(0, 33)) + [16, 31]:
        n += 1
        w = {}
        L.put(w, COUNT, 1, cnt)
        for i in range(32):
            w[LINKS + 4 * i] = (0x11 + i) << 24 | (0x40 + i) << 16 | (0x1000 + 0x111 * i + n) & 0xFFFF
        for i in range(64):
            w[HEADS + 4 * i] = (0x01010101 * (i + n)) & 0xFFFFFFFF
        L.put(w, GROUP, 2, (0, 1, 0x1234, 0xFFFF)[n % 4])
        out.append({'args': [], 'words': w})
    return out
