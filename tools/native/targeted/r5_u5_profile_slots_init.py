"""Seeds for profile_slots_init (0x800CDEEC): the sessions call it once, with the expansion pak flag set (36 ghost records). The entry is the flag byte 0x80156994
(clear: 3 records, any other value: 36) and the two heap blocks the heap_alloc calls hand out (addresses in the free part of the heap, a block header apart or not). The calls
are profile_init, sprintf and strcpy per slot, then heap_alloc, heap_block_use_count_adjust, memset, heap_alloc, heap_block_use_count_adjust (the declared log). Entry only; the
reference records the result (seed_cases.py)."""

PROFILE_INIT, SPRINTF, STRCPY = 0x800CCCCC, 0x80004990, 0x800A473C
HEAP_ALLOC, USE_COUNT, MEMSET = 0x80097470, 0x800962D4, 0x80002790
TEMPLATE = {'addr': 0x800CDEEC, 'sym': b'game/frontend/profile_slots_init.c', 'ret': 'v', 'sp': 0x8083C2B0}


def seeds(D):
    out = []
    blocks = [(0x8017A7A0, 0x8017AE00), (0x80180000, 0x80181000), (0x8018A5C0, 0x8018AC40), (0x8019F800, 0x801A0000)]
    for flag in (0, 1, 2, 0x7F, 0x80, 0xFF):
        for a, b in blocks:
            n = 3 if flag == 0 else 36
            kids = []
            for i in range(4):
                slot = 0x801391F8 + 48 * i
                body = 0x8013A028 + 2064 * i
                kids += [D.kid(PROFILE_INIT, [0x80146150 + 4 * i]), D.kid(SPRINTF, [slot + 20, 0x801211B0, i + 1], 8),
                         D.kid(STRCPY, [body + 13, slot + 20], body + 13)]
            kids += [D.kid(HEAP_ALLOC, [0, n * 44], a), D.kid(USE_COUNT, [a, 0]), D.kid(MEMSET, [a, 0, n * 44], a),
                     D.kid(HEAP_ALLOC, [0, n * 4], b), D.kid(USE_COUNT, [b, 0])]
            out.append({'args': [], 'words': {0x80156994: flag << 24}, 'kids': kids})
    return out
