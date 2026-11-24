"""Seeds for dma_list_start (0x8010FD1C): no session calls it (the musyx service hook of the sound system). Arguments: the request array, the request
count, the completion queue. A count of 0 changes nothing and returns 1; any other count stores the array (+8), the count (u16, +2), the queue (+12), next
index 0 and the active flag 1 in the list descriptor at 0x80153F10 and calls dma_list_next (0x8008ABE4, declared: it starts request 0 and moves the next
index to 1 when the stored count is not 0, and answers 0 with no change when the stored 16-bit count is 0 although the argument was not, e.g. 0x10000).
The array is the slot table words of the model (0x80156D38) with distinct values per request (the source words are plain cartridge offsets that name
no bank byte, the destination is a zero-filled RAM block). The descriptor starts from zero or junk (active, a count, a next index past the count, other
array and queue words); counts 1 to 6, 0x7FFF, 0xFFFF, 0x10000, 0x10001, 0x7FFFFFFF and all ones (-1); queues 0, 0x80153E68 and other words; arrays at
other addresses. Entry only; the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x8010FD1C, 'sym': b'dma_list_start', 'ret': 'i', 'sp': 0x8081A000}
NEXT = 0x8008ABE4
D0 = 0x80153F10          # +0 active byte, +2 count (u16), +4 next index (u16), +8 request array, +12 queue
REQS = 0x80156D38


def seed(D, count, reqs=REQS, queue=0x80153E68, junk=False, nxt=0, active=0, old_count=0):
    w = {}
    if junk:
        w[D0] = (active << 24) | (old_count & 0xFFFF)
        w[D0 + 4] = (nxt & 0xFFFF) << 16
        w[D0 + 8] = 0x80154000
        w[D0 + 12] = 0x80153F00
    for i in range(6):
        e = reqs + 12 * i
        w[e] = 0x100 * (i + 1) + 1                     # size
        w[e + 4] = 0x00A00000 + 0x1000 * (i + 1)       # cartridge address
        w[e + 8] = 0x80300000 + 0x400 * (i + 1)        # RAM address
    kids = []
    if count != 0:
        stored = count & 0xFFFF
        if stored != 0:
            kids.append(D.kid(NEXT, [], 1, [(D0 + 4, 1 << 16)]))
        else:
            kids.append(D.kid(NEXT, [], 0))
    return {'args': [reqs, count, queue], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    for count in (0, 1, 2, 3, 4, 5, 6, 0x7FFF, 0xFFFF, 0x10000, 0x10001, 0x7FFFFFFF, 0xFFFFFFFF):
        out.append(seed(D, count))
    for count in (0, 1, 3, 0x10000, 0x20003):
        for queue in (0, 0x80154000, 0xFFFFFFFF):
            out.append(seed(D, count, queue=queue))
        out.append(seed(D, count, junk=True, nxt=9, active=1, old_count=2))
        out.append(seed(D, count, junk=True, nxt=0xFFFF, active=0x7F, old_count=0xFFFF))
        out.append(seed(D, count, junk=True, nxt=0, active=0, old_count=0))
        out.append(seed(D, count, reqs=REQS + 12))
        out.append(seed(D, count, reqs=REQS + 36))
    return out
