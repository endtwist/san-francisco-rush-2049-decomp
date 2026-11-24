"""Seeds for inpSetExCtrl (0x8002165C), which no recorded session calls: a voice of the voice table given by address, the controller number (the translated LFO controllers 130 / 131 and the others), the value clamped to 0 .. 16383 (negative, small, large, the s16 extremes) with the voice channel 255 (no MIDI controller is written: the state does not change); a voice with another channel would call inpSetMidiCtrl14 (MIDI controller tables): not seeded.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x8002165C, 'sym': b'game/audio/musyx/inpSetExCtrl.c', 'ret': 'v', 'sp': 0x8081A000}

VT, ES = 0x8004BEB8, 416


def seeds(D):
    out = []
    n = 0
    for vi in (0, 31):
        for ctrl in (0, 7, 64, 128, 129, 130, 131, 132, 133, 160, 255):
            for val in (0, 1, 16383, 16384, 0x7FFF, 0x8000, 0xFFFF, 0xFFFE, 100, 0x4001):
                n += 1
                base = VT + ES * vi
                w = {}
                L.put(w, base + 0x170, 2, 0x1111)
                L.put(w, base + 0x4A, 1, 255)
                L.put(w, base + 0x4B, 1, 3)
                out.append({'args': [base, ctrl, val], 'words': w})
    return out
