"""Seeds for video_options_title_box_set (0x800B574C): see r4_u1_title_lib.py. Both branches of the title (the player string or the plain one), a box handle or none, widths of both
signs and odd values (the half rounds toward zero), player words 0 and 3."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r4_u1_title_lib as L  # noqa: E402

TEMPLATE = {'addr': 0x800B574C, 'sym': b'video_options_title_box_set', 'ret': 'v', 'sp': L.SP}


def seeds(D):
    return L.make(D, 0x8011AD6C, 0x8011AD68, 0x80122614, 0x3A4, 0xD4, 0x90, 0x44, 152, True, 1, 0,
                  widths=[0, 1, 2, 3, 101, 0xFFFFFFFF, 0xFFFFFFFD, 0x7FFFFFFF], handles=[0, 0x2A], flags=[0, 1], players=[0, 3])
