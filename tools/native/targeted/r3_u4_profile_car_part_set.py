"""Seeds for profile_car_part_set (0x800C7578): cars 0, 1, 7 and 12 (the last record of the note image) with the options 0, 5, 11 and 15 (the byte past the 12 option
bytes, still inside the 16-byte record), a value equal to the stored byte and different (negative included). Entry only; the reference records the result (seed_cases.py)."""
import r3_u4_prof as P

TEMPLATE = {'addr': 0x800C7578, 'sym': b'game/save/profile_car_part_set.c', 'ret': 'v', 'sp': 0x8081A538}


def seeds(D):
    out = []
    for car in (0, 1, 7, 12):
        for field in (0, 5, 11, 15):
            for kind in range(3):
                w, nh = P.scene(salt=car * 4 + field + kind, k=(car + field) % 16, port=kind, fil=(car * 3 + kind) % 16)
                off = 1856 + car * 16
                cur = (car * 31 + field * 7 + 3) & 0xFF
                P.put(w, P.BLK + off + 4 + field, cur, 1)
                value = [cur, (cur + 1) & 0xFF, 0x80][kind]
                kids = [] if value == cur else P.chk(D, off + 4, 12) + P.marks(D, nh, off, 16)
                out.append({'args': [P.H, car, field, value], 'words': w, 'kids': kids})
    return out
