"""Seeds for battle_kill_credit (0x800C55E4): the original port calls it directly (battle_apply_damage on a kill: source car, target car, 1), so no
session records a call. Per reference image of the battle sessions and of the stunt and race sessions (modes 6, 4 and others: the mode gate), the kill
of car 1 by car 0 and of car 0 by the last car of the arena (num_cars - 1, at most 3)."""
import s2x2b_lib as L

TEMPLATE = {'addr': 0x800C55E4, 'sym': b'battle_kill_credit', 'ret': 'v', 'sp': 0x8081A000}
IMAGES = L.images(('battle', 'pt_battle2p', 'stunt', 'pt_stunt', 'race'), L.PRE_GO | L.RACING | L.FINISHED)
NUM_CARS = 0x80152744


def seeds(D):
    out = []
    for f in L.selected(IMAGES):
        w = L.words(f)
        last = max(1, min(L.byte(w, NUM_CARS), 4) - 1)
        for a, b in sorted({(0, 1), (last, 0)}):
            out.append({'args': [a, b, 1], 'words': w, 'kids': []})
    return out
