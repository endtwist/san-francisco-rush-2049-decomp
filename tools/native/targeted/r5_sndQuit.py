"""Seeds for sndQuit (0x800109C0), which no recorded session calls: the engine flag (the byte at 0x8002C630) 0: the function does nothing. An initialised engine runs hwExit (the frame callback, the task wait, the delay, DMA, codebook and sample caches and the voice buffers, each freed from the heap): not seeded here.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800109C0, 'sym': b'game/audio/musyx/sndQuit.c', 'ret': 'v', 'sp': 0x8081A000}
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
