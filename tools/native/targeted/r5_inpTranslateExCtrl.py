"""Seeds for inpTranslateExCtrl (0x80021548), which no recorded session calls: the controller number over every u8 value (the six translated controllers 128 .. 133 and their neighbours, all others unchanged).
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80021548, 'sym': b'game/audio/musyx/inpTranslateExCtrl.c', 'ret': 'i', 'sp': 0x8081A000}

def seeds(D):
    return [{'args': [v]} for v in range(256)]
