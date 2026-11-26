"""Seeds from the session reference images (image_state.py) for functions no recorded session keeps a call of.

W_FN=<name> selects the function. Each seed is the whole memory of a recorded session at a field where the game is in the state that makes the call,
with the arguments that call site passes; the reference runs it with its callees running for real (seed_cases.py, DC_SEED_TOUCHED=1).

  options_defaults_init (0x800DE45C)  game_late_init at boot; it posts a music fade to the sound thread, so the recorded calls are tainted. Images: the
                                      start-up screen (state 2), the options screen (0x200), the end of a ghost race (0x2000000), the totals screen (0x2000).
  synthKillAllVoices (0x8001FAE4)     sndSilence (audio_init before the sound system restarts, voice_manager_shutdown): every voice is keyed off; the
                                      sound thread runs during the call. Images: races and the attract demo (voices playing), the title.
"""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from image_state import image_words  # noqa: E402

FUNCS = {
    'options_defaults_init': ({'addr': 0x800DE45C, 'sym': b'', 'ret': 'v', 'sp': 0x8083C300},
                              [('attract', 0x2, [[]]), ('menu_options', 0x200, [[]]), ('pak_create', 0x2, [[]]), ('pak_ghost', 0x2000000, [[]]), ('pt_totals', 0x2000, [[]])]),
    'synthKillAllVoices': ({'addr': 0x8001FAE4, 'sym': b'', 'ret': 'v', 'sp': 0x8083C300},
                           [('race', 0x400000, [[0]]), ('attract', 0x8, [[0]]), ('battle', 0x400000, [[0]]), ('title', 0x40000000, [[0]])]),
}
FN = os.environ.get('W_FN', 'options_defaults_init')
TEMPLATE, SCREENS = FUNCS[FN]


def seeds(D):
    out = []
    for session, state, arglists in SCREENS:
        w = image_words(session, state)
        for args in arglists:
            out.append({'args': list(args), 'words': w, 'kids': []})
    return out
