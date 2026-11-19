"""Seeds of profile_track_option_get (0x800B4B00, never called in the 22 sessions): see r2_b7_save.py."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r2_b7_save as S  # noqa: E402

TEMPLATE = {'addr': 0x800B4B00, 'sym': b'profile_track_option_get', 'ret': 'i', 'sp': 0x8081A000}


def seeds(D):
    return S.track_option(D)
