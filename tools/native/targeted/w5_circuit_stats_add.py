"""Seeds for circuit_stats_add (0x800F43B8) over a Controller Pak profile as the game holds one: the seeds of r3_u4_circuit_stats_add.py (the current
player, the circuit kind, the placing, the score and the best time on both sides of the stored values, the elimination rule), with each player's
profile where pak_note_open and the profile load put it. A profile read from a Controller Pak is the note image, the payload of the note's image
block in the default heap (pak_create: the image handle 0x8017A6B0 names 0x8028A580): the profile's data link and the note's image handle both name
that payload, and the record the commit marks dirty lies in it. r3_u4_circuit_stats_add.py had the note's image name the player's profile body
(0x8013A028 + 2064 i, the profile of a player without a pak), which no note image is. Here the four profiles' bytes are those of the four bodies,
moved to the payloads at 0x80310000 + 0x1000 i (inside the default heap, which the harness makes at 0x8017A640 with the RAM's end); the data handles
(0x801392F0 + 4 i) and the image slots (0x80300200 + 4 i) name them. The call is profile_circuit_commit. Entry only; the reference records the result
(seed_cases.py)."""
import r3_u4_circuit_stats_add as C
import r3_u4_stats as S

TEMPLATE = C.TEMPLATE
IMAGE = 0x80310000          # the note image of player i: IMAGE + 0x1000 * i
BODY_BYTES = 2064


def phys(a):
    return a & 0x1FFFFFFF


def to_heap(w):
    out = {}
    for a, v in w.items():
        moved = None
        for i in range(4):
            b = phys(S.body(i))
            if b <= phys(a) < b + BODY_BYTES:
                moved = IMAGE + 0x1000 * i + (phys(a) - b)
        out[moved if moved is not None else a] = v
    for i in range(4):
        S.put(out, S.DATA_REFS + 4 * i, IMAGE + 0x1000 * i, 4)
        S.put(out, C.NOTE_SLOTS + 4 * i, IMAGE + 0x1000 * i, 4)
    return out


def seeds(D):
    out = []
    for s in C.seeds(D):
        s = dict(s)
        s['words'] = to_heap(s['words'])
        out.append(s)
    return out
