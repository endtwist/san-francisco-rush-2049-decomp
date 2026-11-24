"""Seeds for hwGlobalActivity (0x800146AC), which no recorded session calls: no input (the function answers 0 whatever the state): one case with the hardware block (hw, 0x80038008) holding distinct words.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800146AC, 'sym': b'game/audio/musyx/hwGlobalActivity.c', 'ret': 'i', 'sp': 0x8081A000}

def seeds(D):
    return [{'args': [], 'words': {0x80038008 + 4 * i: (0x01010101 * (i + 1)) & 0xFFFFFFFF for i in range(8)}}, {'args': []}]
