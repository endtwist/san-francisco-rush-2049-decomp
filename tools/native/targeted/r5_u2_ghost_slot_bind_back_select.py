"""Seeds for ghost_slot_bind_back_select (0x800CC804): no session calls it. Three entries of the pool (first, a middle one, the last) and both results of the
call ghost_slot_bind(h, 1, 1) it makes; the reference records the result (seed_cases.py)."""
import r5_u2_ghost_slot_bind as B

TEMPLATE = {'addr': 0x800CC804, 'sym': b'ghost_slot_bind_back_select', 'ret': 'i', 'sp': 0x8081A000}


def seeds(D):
    return B.back_select_seeds(D)
