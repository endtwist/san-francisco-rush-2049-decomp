"""Seeds for exit_game_hook (0x800EE7AC), which no recorded session calls: the function does nothing: cases with words around the game state held at distinct values (no word may change).
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800EE7AC, 'sym': b'game/frontend/exit_game_hook.c', 'ret': 'v', 'sp': 0x8081A000}

def seeds(D):
    return [{'args': [], 'words': {0x80111950 + 4 * i: (0x01010101 * (i + 1) + n) & 0xFFFFFFFF for i in range(4)}} for n in range(3)] + [{'args': []}]
