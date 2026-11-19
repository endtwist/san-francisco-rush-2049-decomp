"""Seeds for overlay_b_load (0x800A1244), which no session calls: flag byte 0x8011ED04 clear (the load, with the ROM pointer word at
0x8002B024 of several values) and set (nothing happens). Entry only; the reference records the result (seed_cases.py); the callee
log of a loading seed is declared and checked against what the reference calls (the original's own copy of game_load_overlay)."""
TEMPLATE = {'addr': 0x800A1244, 'sym': b'overlay_b_load', 'ret': 'v', 'sp': 0x8081A000}
HEAP_ALLOC_AT, USE_COUNT_ADJUST, INFLATE, BZERO = 0x800A0FDC, 0x800962D4, 0x800026C0, 0x80008590
ROMPTR = 0x8002B024


def seeds(D):
    out = []
    dst, end, bss_s, bss_e = 0x8038A400, 0x803BB380, 0x80394F70, 0x8039B440
    for rom in (0x00BE4C70, 0x00BDA100, 0, 0xFFFFFFFF):
        kids = [D.kid(HEAP_ALLOC_AT, [dst, end - dst], dst + 32), D.kid(USE_COUNT_ADJUST, [dst + 32, 0]),
                D.kid(INFLATE, [rom, dst, 1]), D.kid(BZERO, [bss_s, bss_e - bss_s])]
        out.append({'args': [], 'words': {0x8011ED04: 0, ROMPTR: rom}, 'kids': kids})
    for v in (1, 0xFF):
        out.append({'args': [], 'words': {0x8011ED04: v << 24, ROMPTR: 0x00BE4C70}, 'kids': []})
    return out
