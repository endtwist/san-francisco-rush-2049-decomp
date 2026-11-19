"""Seeds of ghost_record_insert (0x800CB748, never called in the 22 sessions): see r2_b7_save.py."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2_b7_save as S  # noqa: E402

TEMPLATE = {'addr': 0x800CB748, 'sym': b'ghost_record_insert', 'ret': 'v', 'sp': 0x8081A000}


def seeds(D):
    return S.ghost_insert(D)
