"""Seeds for profile_circuit_commit (0x800CD6E0): every record kind from 0 to the last one inside the note image (13), two data patterns each. Entry only; the
reference records the result (seed_cases.py; pak_block_checksum and pak_note_mark_dirty are native, dc-inline: the reference's registry calls are the declared log)."""
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800CD6E0, 'sym': b'game/save/profile_circuit_commit.c', 'ret': 'v', 'sp': 0x8081A538}


def seeds(D):
    out = []
    for kind in range(0, 14):
        off = 1668 + kind * 28
        for salt in (0, 1):
            w, nh = P.scene(salt=salt * 9 + kind, k=(kind + salt) % 16, port=salt, fil=(kind * 3 + salt) % 16)
            out.append({'args': [P.H, kind], 'words': w, 'kids': P.marks(D, nh, off, 28)})
    return out
