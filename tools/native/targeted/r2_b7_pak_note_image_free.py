"""Seeds of pak_note_image_free (0x800A25C0, never called in the 22 sessions): see r2_b7_save.py."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2_b7_save as S  # noqa: E402

TEMPLATE = {'addr': 0x800A25C0, 'sym': b'pak_note_image_free', 'ret': 'v', 'sp': 0x8081A000}


def seeds(D):
    return S.image_free(D)
