"""Seeds for synth_mcmd_pitch_sweep (0x8002300C), which no recorded session calls (record_calls.py over the 22 sessions: no call).
The 80 old targeted seeds (native-fix-1-G10__targeted/8002300C.dcc: arguments and entry words kept) left the mixer rate (synth.mixer_rate,
0x8004F800) at 0, so the real hwFrq2Pitch divided by zero (NaN -> float->unsigned FPE) and H's regeneration dropped all of them. Here each old
seed gets the mixer rate sndInit stores (hwInit's rate: 32000 and 22050, the game's two settings); the callee log is left to the reference
(real callees). Entry only; the reference records the result (seed_cases.py)."""
import os
import sys
sys.path.insert(0, '/Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/agent-a0c86a6bd014cdc78/tools/native/targeted')
import dcc_lib

TEMPLATE = {'addr': 0x8002300C, 'sym': b'game/audio/musyx/synth_mcmd_pitch_sweep.c', 'ret': 'i', 'sp': 0x80800000}
OLD = '/tmp/native-merge2/cases/native-fix-1-G10__targeted/8002300C.dcc'
MIXER_RATE = 0x8004F800


def seeds(D):
    out = []
    for n, r in enumerate(dcc_lib.read(OLD)):
        words = {0x80000000 | a: e for a, e, x in r['w']}
        words[MIXER_RATE] = 32000 if n % 2 == 0 else 22050
        out.append({'args': [v for k, v in r['args']], 'words': words})
    return out
