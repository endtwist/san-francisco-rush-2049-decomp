"""Seeds for dma_list_next (0x8008ABE4) that start a read but whose PI read callee (declared) writes nothing: the recorded calls that start
one all have the callee write cartridge data into RDRAM words outside the model, so they are left out of the replay (r2_b9_skips.txt)
and the argument order of the PI call, the entry stride and the index arithmetic went unchecked. The request array is placed in the
model's resource slot table (0x80156D38, words the model maps) with distinct values per field; next index 0, 1, 2 and the last one,
a count of 0 and next == count (nothing starts), next > count. Entry only; the reference records the result (seed_cases.py); the callee
log is declared and checked against what the reference calls."""
TEMPLATE = {'addr': 0x8008ABE4, 'sym': b'dma_list_next', 'ret': 'i', 'sp': 0x8081A000}
DMA = 0x80008630
D0 = 0x80153F10          # +0 active byte, +2 count (u16), +4 next index (u16), +8 request array, +12 queue
REQS = 0x80156D38


def seed(D, count, nxt, reqs=REQS):
    w = {D0: 1 << 24 | count << 8 & 0xFFFF00 >> 0, D0 + 4: nxt << 16, D0 + 8: reqs, D0 + 12: 0x80153E68}
    # word D0: byte 0 = active, bytes 2..3 = count (u16 at +2)
    w[D0] = (1 << 24) | (count & 0xFFFF)
    for i in range(6):
        e = reqs + 12 * i
        w[e] = 0x100 * (i + 1) + 1                     # size
        w[e + 4] = 0x00A00000 + 0x1000 * (i + 1)       # cartridge address
        w[e + 8] = 0x80300000 + 0x400 * (i + 1)        # RAM address
    kids = []
    if nxt < count:
        e = reqs + 12 * nxt
        kids.append(D.kid(DMA, [0x80161438, 1, 0, w[e + 4], w[e + 8], w[e], 0x80153E68], 0))
    return {'args': [], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    for count, nxt in ((4, 0), (4, 1), (4, 2), (4, 3), (4, 4), (4, 5), (0, 0), (1, 0), (2, 1), (6, 5)):
        out.append(seed(D, count, nxt))
    return out
