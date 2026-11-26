"""Seeds for hw_ai_halt (0x80014D1C), reached only through snd_pre_nmi (the reset button's pre-NMI message), which the recorded sessions never reach.
The entry states are those of s2x1_snd_pre_nmi.py: the word that holds hw.ai_paused as each session reference image holds it, and the same word with
the flag already set (the second of the two pre-NMI calls of one reset). Entry only; the reference records the result (seed_cases.py)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import s2x1_snd_pre_nmi as P  # noqa: E402

TEMPLATE = {'addr': 0x80014D1C, 'sym': b'game/audio/musyx/hw_ai_halt.c', 'ret': 'v', 'sp': 0x8081A000}


def seeds(D):
    return [{'args': [], 'words': {P.AI_PAUSED_WORD: entry}} for w in P.image_words() for entry in sorted({w, P.with_flag_set(w)})]
