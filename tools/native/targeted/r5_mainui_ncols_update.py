"""Seeds for mainui_ncols_update (0x800D9058), which no recorded session calls: the player count nplayers (s16, the top half of the word at 0x80151AD0) 0 .. 4, whose row of
the height table (row 0: the word at 0x80113E8C; rows 1 .. 4: the `height` word of every fourth entry of results_layout, 0x80113EEC + 96 * (n - 1)) holds heights that give
12, 13 (the number of enabled columns plus 2) and 14 columns and values at the boundaries of the signed division by 16 (below 24, negative, 0x7FFFFFFF, 0x80000000), and
gstate (0x801174B4) with none, one and every bit of the mask 0x7C03FFFE and with only bits outside it. The previous ncols (the top half of the word at 0x8014A108; the other
half is the s16 ncols itself) is a random value. The calls are the graphics lock's receive and send (registry calls: the declared log); text_font_set(11) and the callees it runs (res_slot_find, text_font_tables_refresh) are `dc-direct`
(dc_headers.tsv) with a resource table that holds the font and texture slots; the player count 0 is not seeded (it reads the row below results_layout). Entry only; the
reference records the result (seed_cases.py)."""
TEMPLATE = {'addr': 0x800D9058, 'sym': b'game/ai/mainui_ncols_update.c', 'ret': 'v', 'sp': 0x8081A000}

NPLAYERS, GSTATE, NCOLS = 0x80151AD0, 0x801174B4, 0x8014A108
ROW0 = 0x80113E8C
RESULTS = 0x80113EE4
RECV, SEND, FONT = 0x80007270, 0x800075E0, 0x800B4200
LOCK = 0x801461D0
SLOTS, HANDLE, FONT_ADDR = 0x80156D38, 0x80300100, 0x80300200


def seeds(D):
    out = []
    heights = [0, 23, 24, 25, 39, 40, 41, 24 + 16 * 10, 24 + 16 * 11, 24 + 16 * 12, 24 + 16 * 13, 24 + 16 * 14, 24 + 16 * 15, 400, 0xFFFFFFFF, 0xFFFFFFF0, 0x7FFFFFFF,
               0x80000000, 0x80000018, 24 + 16 * 0x7FFF, 24 + 16 * 0x8000, 24 + 16 * 0x10000, 24 + 16 * 0x12345]
    gstates = (0, 1, 2, 0x7C03FFFE, 0x80000000, 0x7C000000, 0x00040000, 0x00000004, 0x00020000, 0x04000000, 0x80040001, 0xFFFFFFFF, 0x7C03FFFF)
    n = 0
    for players in range(1, 5):          # nplayers 0 reads the row below results_layout: outside the native table (a fault by design), the game never has no player
        for h in heights:
            for g in gstates[(players * 5 + heights.index(h)) % len(gstates)::5][:3] + (0,):
                n += 1
                words = {NPLAYERS: (players << 16) << 0 & 0xFFFF0000 | 0x5A5A, GSTATE: g, NCOLS: 0x1234ABCD ^ (n << 16 & 0xFFFF0000)}
                words[NPLAYERS] = (players & 0xFFFF) << 16 | 0x5A5A
                for q in range(5):
                    words[ROW0 + 96 * q if q == 0 else RESULTS + 8 + 96 * (q - 1)] = h if q == players else (h + 0x20 * (q + 1)) & 0xFFFFFFFF
                # text_font_set(11) runs for real on both sides (dc-direct with its callees): the font slot (type 49) and the texture slot (type 33) are in the
                # resource table, the font block at FONT_ADDR is an all-zero header (no glyphs); the font in force is 11
                words[0x80149DA0] = 11 << 24            # the font in force is already 11 (no force: the table refresh finds the installed font; a forced refresh hands the state a host glyph array the export cannot map)
                words[SLOTS + 4] = 0x00003100
                words[SLOTS + 12] = HANDLE
                words[SLOTS + 20 + 4] = 0x00002100
                words[SLOTS + 20 + 12] = HANDLE + 4
                words[0x801497F0] = FONT_ADDR           # text.bank: the font already installed (the same block the font slot names)
                words[HANDLE] = FONT_ADDR
                words[HANDLE + 4] = FONT_ADDR + 0x400
                kids = [D.kid(RECV, [LOCK, 0, 1], 0), D.kid(SEND, [LOCK, 0, 0], 0)]
                out.append({'args': [], 'words': words, 'kids': kids})
    return out
