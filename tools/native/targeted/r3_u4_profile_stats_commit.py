"""Seeds for profile_stats_commit (0x800CD8EC): every mode class at its boundaries (0, 5 | 6, 13 | 14, 17 | 18 | 19, 24 | 25 and further up to the end of the
note image), three data patterns each. pak_block_checksum and pak_note_mark_dirty are native (dc-inline); the reference runs them for real, so the declared log holds
the registry calls of its port (mark, dirty mark). Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800CD8EC, 'sym': b'game/save/profile_stats_commit.c', 'ret': 'v', 'sp': 0x8081A538}


def span(mode):
    if mode < 6:
        return 140 + mode * 96, 96
    if 19 <= mode < 25:
        return mode * 96 - 1108, 96
    if 6 <= mode < 14:
        return 1476 + mode * 12, 12
    if 14 <= mode < 18:
        return 396 + mode * 64, 64
    return 1212 + mode * 24, 24


def seeds(D):
    out = []
    for mode in list(range(0, 36)):
        off, ln = span(mode)
        if off + ln > P.LEN:
            continue
        for salt in (0, 1, 2):
            w, nh = P.scene(salt=salt * 5 + mode, k=(mode + salt) % 16, port=salt, fil=(mode * 3 + salt) % 16)
            out.append({'args': [P.H, mode], 'words': w, 'kids': P.chk(D, off + 4, ln - 4) + P.marks(D, nh, off, ln)})
    return out
