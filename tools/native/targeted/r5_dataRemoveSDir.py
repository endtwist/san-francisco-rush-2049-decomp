"""Seeds for dataRemoveSDir (0x800161A0), which no recorded session calls: the sample directory table (entries whose record pointers are all 0) with the entry count from 0 to 6 and the record pointer argument 0: the first entry matches when there is one (it is removed, the rest shifts down, the result is 1), nothing otherwise (result 0). Non-zero record pointers are not seeded: the table holds pointers into the sample data, which the harness cannot give the native objects for.
Entry only; the reference records the result (seed_cases.py)."""
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800161A0, 'sym': b'game/audio/musyx/dataRemoveSDir.c', 'ret': 'i', 'sp': 0x8081A000}

SAMPLE_COUNT = 0x800385A0       # data_sample_registry.sample_dir_count

def seeds(D):
    out = []
    for cnt in range(7):
        for depth in (1, 3):
            kids = [D.kid(0x80014594), D.kid(0x800145DC)] if cnt > 0 else []        # hwDisableIrq / hwEnableIrq (registry calls of the reference; the native callees run for real)
            out.append({'args': [0], 'words': {SAMPLE_COUNT: cnt, 0x8002C5DC: depth}, 'kids': kids})
    return out
