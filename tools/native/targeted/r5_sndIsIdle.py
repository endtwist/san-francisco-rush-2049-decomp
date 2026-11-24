"""Seeds for sndIsIdle (0x800202C4), which no recorded session calls: the engine flag (the byte at 0x8002C630: 0, 1, 2), the voice count (the byte at 0x8004FA18: 0 .. 32) and the active byte of each hardware voice (the first byte of the 104-byte entries at 0x801A8540): every voice idle, one active at the first, in the middle and at the last position below the count, active beyond the count only; the result is 1 when the engine is not initialised or no voice below the count is active; the allocator lock byte (0x8004BE94) is left set to 0 at the end. hwGlobalActivity (always 0) and hwIsActive are `dc-direct`.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800202C4, 'sym': b'game/audio/musyx/sndIsIdle.c', 'ret': 'i', 'sp': 0x8081A000}

FLAG, COUNT, LOCK = 0x8002C630, 0x8004FA18, 0x8004BE94
AV, ES = 0x801A8540, 104
SLOTS = 0x80038294


def seeds(D):
    out = []
    n = 0
    for init in (0, 1, 2, 0xFF):
        for cnt in (0, 1, 2, 7, 16, 31, 32):
            for pat in range(6):
                n += 1
                w = {SLOTS: AV}
                L.put(w, FLAG, 1, init)
                L.put(w, COUNT, 1, cnt)
                L.put(w, LOCK, 1, (0, 1, 5)[n % 3])
                act = [None, 0, cnt // 2, cnt - 1, 31, 'all'][pat]
                for v in range(32):
                    on = 0
                    if act == 'all':
                        on = 1
                    elif act is not None and v == act:
                        on = (1, 2, 0x80, 0xFF)[n % 4]
                    elif act is None and v >= cnt and v % 3 == 0:
                        on = 1                  # active, but not below the count
                    w[AV + ES * v] = on << 24 | 0x00AABBCC
                out.append({'args': [], 'words': w})
    return out
