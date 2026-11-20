"""Seeds for profile_option_get (0x800B4B94): every selector 0..44 under the track indexes that pick each of the four option tables
(0 and 5 and 19 and 24: the table at +80; 6 and 13: +100; 14 and 17: +116; 18, 25, -1: +136), over a block whose every option byte holds a distinct
value (the general options at +32.., the four tables at +80, +100, +116, +136, the bytes between them different again). No callee.
Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800B4B94, 'sym': b'game/save/profile_option_get.c', 'ret': 'i', 'sp': 0x8081A538}
TRACK = 0x8014978C


def seeds(D):
    out = []
    for mode in (0, 5, 19, 24, 6, 13, 14, 17, 18, 25, -1):
        for sel in range(45):
            w, nh = P.scene(salt=mode + 3, k=2, port=0, fil=1)
            for i in range(28, 56):
                P.put(w, P.BLK + i, (0x80 + i * 5 + mode) & 0xFF, 1)       # the options' checksum word and the 21 option bytes (and the bytes after them)
            for i in range(72, 144):
                P.put(w, P.BLK + i, (0xA0 + i * 3 + mode * 7) & 0xFF, 1)    # the mode groups: bytes of the four tables
            P.put(w, TRACK, mode & 0xFF, 1)
            out.append({'args': [P.H, sel], 'words': w, 'kids': []})
    return out
