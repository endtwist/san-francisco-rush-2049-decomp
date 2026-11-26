"""Seeds for mainui_column_enabled (0x800D8154): the controls board (fe_mainui_board, fe_mainui_frame) calls it directly for its column cursor, so no
session records a call (and no session opens the board). It reads no state: one seed per column the board has (0 .. 11)."""

TEMPLATE = {'addr': 0x800D8154, 'sym': b'mainui_column_enabled', 'ret': 'i', 'sp': 0x8081A000}
IMAGES = [None]


def seeds(D):
    return [{'args': [c], 'words': {}, 'kids': []} for c in range(12)]
