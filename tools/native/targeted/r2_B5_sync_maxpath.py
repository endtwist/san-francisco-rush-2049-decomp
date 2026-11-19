"""Seeds for sync_maxpath_to_checkpoint (0x800A133C), which no recorded session calls: the front-end overlay load. With the loaded flag byte
(0x8011ED00) zero the function reserves the overlay area (heap_alloc_at), locks the block, inflates the image, zeroes the bss and sets the
flag; with any other value it does nothing. The callee log is stated for the load (the block address heap_alloc_at answers: a block, and
the zero a failed reservation gives); the reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800A133C, 'sym': b'', 'ret': 'v'}

FLAG = 0x8011ED00


def seeds(D):
    out = []
    for flag in (0x01, 0x02, 0x7F, 0x80, 0xFF):
        out.append({'args': [], 'words': {FLAG: flag << 24}, 'kids': []})
    for blk in (0x8038A420, 0, 0x80100000):
        kids = [D.kid(0x800A0FDC, [0x8038A400, 0x30F80], blk),
                D.kid(0x800962D4, [blk, 0], 0),
                D.kid(0x800026C0, [0, 0x8038A400, 1], 0),
                D.kid(0x80008590, [0x803B9A50, 0x13D0], 0)]
        out.append({'args': [], 'words': {FLAG: 0}, 'kids': kids})
        out.append({'args': [], 'words': {FLAG: 0x00123456}, 'kids': list(kids)})      # only the first byte is the flag
    return out
