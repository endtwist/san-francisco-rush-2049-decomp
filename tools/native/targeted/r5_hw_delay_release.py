"""Seeds for hw_delay_release (0x80011074), which no recorded session calls: with a delay loop (hw.delay_loop, the pointer word at 0x800382E8) the function waits for the RSP task (hw_task_wait), frees the
loop block and clears the pointer; without one it does nothing. Only the second case is seeded: the wait for the RSP task is for the audio hardware, whose end no thread of the harness signals (a fault by
design), and the loop is a native object (AudioLoop) the state import cannot make from words. Cases: the pointer 0 with other words of the hardware block around it held at distinct values.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x80011074, 'sym': b'game/audio/musyx/hw_delay_release.c', 'ret': 'v', 'sp': 0x8081A000}
DELAY_LOOP = 0x800382E8


def seeds(D):
    out = []
    for n in range(4):
        w = {DELAY_LOOP: 0, DELAY_LOOP - 4: 0xA5A5A5A5 + n, DELAY_LOOP + 4: 0x5A5A5A5A + n, 0x8003801C: 0x8010FCC0}
        out.append({'args': [], 'words': w})
    return out
