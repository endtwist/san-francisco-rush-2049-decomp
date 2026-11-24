"""Seeds for sndSilence (0x80020274), which no recorded session calls: the engine flag (the byte at 0x8002C630) 0: the function does nothing (with the engine lock word at 0x8002C5DC and its neighbours holding other values). An initialised engine runs seqKillAllInstances, s3d_emitters_remove_all and synthKillAllVoices under the engine lock: the whole synthesizer state, not seeded here.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80020274, 'sym': b'game/audio/musyx/sndSilence.c', 'ret': 'v', 'sp': 0x8081A000}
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
