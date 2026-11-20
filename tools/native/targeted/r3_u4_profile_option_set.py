"""Seeds for profile_option_set (0x800B4818): every selector 0..44 under the track indexes that pick each of the four option tables (0 5 19 24:
+80; 6 13: +100; 14 17: +116; 18 25 -1: +136), with a value equal to the stored bytes (nothing is written), a different one and a negative one, and a
handle whose object has no data link. The reference writes the byte, recomputes the checksum word and marks the table dirty in the note
(pak_note_mark_dirty, a registry call: the declared log); its own checksum is a private copy, so pak_block_checksum is not in the log.
Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800B4818, 'sym': b'game/save/profile_option_set.c', 'ret': 'v', 'sp': 0x8081A538}
TRACK = 0x8014978C
# the selectors each table has a byte for, and the table's checksum word / dirty length
TABLES = {
    0: ({21, 22, 23, 24, 26, 27, 28, 29, 30, 31}, 72, 20),
    1: ({23, 28, 29, 30, 37, 38, 39, 40}, 92, 16),
    2: ({23, 28, 29, 30, 32, 33, 34, 35, 36}, 108, 20),
    3: ({23, 28, 29, 30}, 128, 12),
}


def table_of(mode):
    if 0 <= mode < 6 or 19 <= mode < 25:
        return 0
    if 6 <= mode < 14:
        return 1
    if 14 <= mode < 18:
        return 2
    return 3


def seeds(D):
    out = []
    for mode in (0, 5, 19, 24, 6, 13, 14, 17, 18, 25, -1):
        for sel in range(45):
            for kind in range(3):
                w, nh = P.scene(salt=mode + 5, k=4, port=2, fil=3)
                for i in range(28, 144):
                    P.put(w, P.BLK + i, 0x22, 1)
                P.put(w, TRACK, mode & 0xFF, 1)
                value = [0x22, 0x33, 0xFB][kind]
                kids = []
                if kind > 0:
                    if sel < 21:
                        kids = P.marks(D, nh, 28, 25)
                    elif sel in TABLES[table_of(mode)][0]:
                        kids = P.marks(D, nh, TABLES[table_of(mode)][1], TABLES[table_of(mode)][2])
                out.append({'args': [P.H, sel, value], 'words': w, 'kids': kids})
    # a handle whose object has no data link
    w, nh = P.scene(salt=1, k=4, port=2, fil=3)
    P.put(w, P.OBJ + 44, 0, 4)
    out.append({'args': [P.H, 3, 0x33], 'words': w, 'kids': []})
    return out
