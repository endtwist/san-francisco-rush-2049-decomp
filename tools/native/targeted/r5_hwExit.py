"""Seeds for hwExit (0x800144F0), which no recorded session calls: the engine flag (the byte at 0x8002C630) 0: the function does nothing. An initialised engine runs the seven hardware layer teardown functions (heap frees, waits for the audio thread): not seeded here.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800144F0, 'sym': b'game/audio/musyx/hwExit.c', 'ret': 'v', 'sp': 0x8081A000}
INIT = 0x8002C630               # snd_engine.initialized (byte)


def seeds(D):
    out = []
    for n, init in enumerate((0, 0, 0, 0)):
        w = {}
        L.put(w, INIT, 1, init)
        for i in range(6):
            w[0x8002C5DC + 4 * (i - 1)] = (0x01010101 * (i + n + 1)) & 0xFFFFFFFF if i != 1 else (1, 2, 3, 0)[n]      # the engine lock depth is the word at 0x8002C5DC
        out.append({'args': [], 'words': w})
    return out
