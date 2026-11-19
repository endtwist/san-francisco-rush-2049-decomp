"""Seeds for game_load_overlay (0x800A11E4), which no session calls as itself (playgame_state_change has its own copy): the loaded flag
clear (the load: heap claim, lock, inflate, bss clear, flag set), set to 1 and set to -1 (nothing happens), for both flag bytes and
for a name pointer of 0 (the original's frame-slot test never fired). Entry only; the reference records the result (seed_cases.py);
the callee log of a loading seed is declared and checked against what the reference calls."""
TEMPLATE = {'addr': 0x800A11E4, 'sym': b'game_load_overlay', 'ret': 'v', 'sp': 0x8081A000}
HEAP_ALLOC_AT, USE_COUNT_ADJUST, INFLATE, BZERO = 0x800A0FDC, 0x800962D4, 0x800026C0, 0x80008590


def seeds(D):
    out = []
    dst, end, bss_s, bss_e = 0x8038A400, 0x803BB380, 0x80394F70, 0x8039B440
    for flag_addr, rom_word in ((0x8011ED04, 0x00BE4C70), (0x8011ED00, 0x00BDA100)):
        for name in (0x80123860, 0):
            args = [dst, name, end, bss_e, 0x1234, bss_s, flag_addr, rom_word]
            kids = [D.kid(HEAP_ALLOC_AT, [dst, end - dst], dst + 32), D.kid(USE_COUNT_ADJUST, [dst + 32, 0]),
                    D.kid(INFLATE, [rom_word, dst, 1]), D.kid(BZERO, [bss_s, bss_e - bss_s])]
            out.append({'args': args, 'words': {flag_addr: 0}, 'kids': kids})
        for v in (1, 0xFF):
            out.append({'args': [dst, 0x80123860, end, bss_e, 0, bss_s, flag_addr, rom_word],
                        'words': {flag_addr: v << 24}, 'kids': []})
    # an empty bss range
    out.append({'args': [dst, 0x80123860, end, bss_s, 0, bss_s, 0x8011ED04, 0x00BE4C70], 'words': {0x8011ED04: 0},
                'kids': [D.kid(HEAP_ALLOC_AT, [dst, end - dst], dst + 32), D.kid(USE_COUNT_ADJUST, [dst + 32, 0]),
                         D.kid(INFLATE, [0x00BE4C70, dst, 1]), D.kid(BZERO, [bss_s, 0])]})
    return out
