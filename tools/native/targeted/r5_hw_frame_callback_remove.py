"""Seeds for hw_frame_callback_remove (0x80014140), which no recorded session calls: the function sets the frame callback drain counter (the halfword at 0x80038362) to the AI buffer count
(the halfword at 0x80038292), waits until the audio thread has counted it down to 0 or below, and clears the audio frame callback slot (cb_frame, 0x8011EAA8, audio_frame_callback_clear, a `dc-direct`
callee). A positive count would wait for the audio thread for good (no other thread in the harness: a fault by design), so the seeds hold counts whose s16 value is 0 or negative (0, 0x8000, 0x8001,
0xC000, 0xFFFE, 0xFFFF) with the drain counter and the callback slot held at other values. Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80014140, 'sym': b'game/audio/musyx/hw_frame_callback_remove.c', 'ret': 'v', 'sp': 0x8081A000}
DRAIN, COUNT = 0x80038362, 0x80038292
CB = 0x8011EAA8
REMOVE_FN = 0x8003800C          # hw.frame_callback_remove_fn: the ROM address of audio_frame_callback_clear, which the original calls through it


def seeds(D):
    out = []
    for cnt in (0, 0x8000, 0x8001, 0xC000, 0xFFFE, 0xFFFF):
        for drain in (0, 1, 5, 0x7FFF, 0x8000, 0xFFFF):
            for cb in (0, 0x80013DEC, 0x12345678, 0xFFFFFFFF):
                w = {CB: cb, REMOVE_FN: 0x8010FC70}
                L.put(w, COUNT, 2, cnt)
                L.put(w, DRAIN, 2, drain)
                out.append({'args': [], 'words': w})
    return out
