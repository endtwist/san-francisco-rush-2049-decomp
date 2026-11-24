"""Seeds for inpGetExCtrl (0x800215A8), which no recorded session calls: a voice of the voice table (0x8004BEB8, 416 bytes each) given by address, and the controller number over the translated controllers (130 -> 160 and 131 -> 161: the two LFO values, 0x170 and 0x17C halfwords, as value * 2 + 8192) and the others with the voice channel 255 (the result is 0); a voice with another channel would read the MIDI controller tables (inpGetMidiCtrl): not seeded.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800215A8, 'sym': b'game/audio/musyx/inpGetExCtrl.c', 'ret': 'i', 'sp': 0x8081A000}

VT, ES = 0x8004BEB8, 416


def seeds(D):
    out = []
    n = 0
    for vi in (0, 5, 31):
        for ctrl in (0, 1, 7, 64, 127, 128, 129, 130, 131, 132, 133, 134, 160, 161, 255):
            for lfo in (0, 1, 0x1000, 0x7FFF, 0x8000, 0xFFFF, 0x2000, 0xE000):
                n += 1
                base = VT + ES * vi
                w = {}
                L.put(w, base + 0x170, 2, lfo)
                L.put(w, base + 0x17C, 2, (lfo * 3 + 1) & 0xFFFF)
                L.put(w, base + 0x4A, 1, 255)
                L.put(w, base + 0x4B, 1, (0, 1, 7)[n % 3])
                out.append({'args': [base, ctrl], 'words': w})
    return out
