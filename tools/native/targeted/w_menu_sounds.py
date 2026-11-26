"""Seeds for the three menu navigation sounds, which no recorded session keeps: each plays its sound through snd_play, which posts a command to the
sound thread, so every recorded call is tainted by that thread (pp_registry.c: a call during which another thread touches memory is dropped).
  menu_input_sound_updown (0x800B5F4C): the audio options screen and the players screen on an up / down press (bit 0x400: sound 40, else 39)
  menu_input_sound_leftright (0x800B5F88): left / right on the audio options, players and track screens (bit 0x1000: sound 41, else 42)
  menu_input_sound_play_two_way (0x800FEC60): the circuit screen (bit 0: sound 46, else 38)
The game state is the memory of the recorded session at that screen (image_state.py); the seeds state the pad masks the screens pass.
W_MENU_FN=updown|leftright|two_way selects the function."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from image_state import image_words  # noqa: E402

FN = os.environ.get('W_MENU_FN', 'updown')
TEMPLATES = {
    'updown': {'addr': 0x800B5F4C, 'sym': b'', 'ret': 'v', 'sp': 0x8083C300},
    'leftright': {'addr': 0x800B5F88, 'sym': b'', 'ret': 'v', 'sp': 0x8083C300},
    'two_way': {'addr': 0x800FEC60, 'sym': b'', 'ret': 'v', 'sp': 0x8083C300},
}
TEMPLATE = TEMPLATES[FN]
# (session, game state) of the screens that make the call, and the masks they pass: the edge word of the pad (down 0x400, up 0x800, left 0x1000, right 0x2000)
SCREENS = {
    'updown': [('menu_audio', 0x800, [0x400, 0x800]), ('battle', 0x20, [0x400, 0x800, 0xC00])],
    'leftright': [('menu_audio', 0x800, [0x1000, 0x2000]), ('battle', 0x20, [0x1000, 0x2000]), ('battle', 0x80, [0x1000, 0x2000, 0x3000])],
    'two_way': [('pt_circuit', 0x4000, [0x0, 0x1, 0x8000, 0x8001])],
}


def seeds(D):
    out = []
    for session, state, masks in SCREENS[FN]:
        w = image_words(session, state)
        for m in masks:
            out.append({'args': [m], 'words': w, 'kids': []})
    return out
