"""Seeds for synth_mcmd_start_sample (0x80022874): the start offset by mode (fixed value, scaled by (127 - velocity) / 127, scaled by velocity / 127, zero) with a
non-zero velocity (the sessions have zero, where `127 - v` and `127 + v` agree), and the clamp below the sample length at offset - 1, equal to and above the length
(a mutant `>=` -> `>` leaves the offset at the length). The lookup callee is declared with the SampleInfo words it fills; hwInitSamplePlayback is declared with the
arguments it must get (the voice number, the SampleInfo address, the default-envelope flag from state flag 0x200). Entry only; the reference records the result
(seed_cases.py)."""
TEMPLATE = {'addr': 0x80022874, 'sym': b'synth_mcmd_start_sample', 'ret': 'i', 'sp': 0x8081A000}
GET = 0x80016CF0
INIT = 0x800146B4
INFO = 0x80056208
STATE = 0x8004BEB8 + 416 * 3
CMD = 0x80056228
LENGTH = 1000


def seeds(D):
    out = []
    for mode in (0, 1, 2, 3):
        for value in (0, 500, LENGTH - 1, LENGTH, LENGTH + 1, 4000):
            for vol in (0, 0x400000, 0x7F0000):
                for flags in (0, 512):
                    words = {CMD: (mode << 24) | (0x123 << 8) | 0x10, CMD + 4: value,
                             STATE + 0x30: vol, STATE + 0x60: 0x1234567 + 3, STATE + 0x24: flags | 0x40,
                             STATE + 0x5C: 0xAAAAAAAA, STATE + 0x58: 0xBBBBBBBB}
                    kids = [D.kid(GET, [0x123, INFO], 0, [(INFO, 22050), (INFO + 4, 0xB0040000), (INFO + 8, 0), (INFO + 12, LENGTH),
                                                           (INFO + 16, 0), (INFO + 20, 0), (INFO + 24, 3 << 24)])]
                    off = {0: value, 1: value * (127 - (vol >> 16)) // 127, 2: value * (vol >> 16) // 127}.get(mode, 0) & 0xFFFFFFFF
                    if off >= LENGTH:
                        off = LENGTH - 1
                    kids.append(D.kid(INIT, [(0x1234567 + 3) & 255, INFO, 1 if (flags & 512) == 0 else 0]))
                    out.append({'args': [STATE, CMD], 'words': words, 'kids': kids})
    return out
