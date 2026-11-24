"""Seeds for voice_manager_shutdown (0x800C8918), which no recorded session calls: the running flag of the voice manager (snd_manager.running, the byte at 0x8011023C) clear: the function returns at once (state unchanged), with the surrounding bytes of its word and the command pool held at other values. With the flag set the function posts the music stop and stop-all commands and waits for the audio thread to free them (no other thread in the harness, a fault by design); that path is not seeded.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800C8918, 'sym': b'game/audio/voice_manager_shutdown.c', 'ret': 'v', 'sp': 0x8081A000}

RUNNING = 0x8011023C


def seeds(D):
    out = []
    for n, v in enumerate((0, 0, 0, 0)):
        w = {}
        L.put(w, RUNNING, 1, v)
        w[0x80142DD8 + 4 * n] = 0x12340001 + n
        out.append({'args': [], 'words': w})
    return out
