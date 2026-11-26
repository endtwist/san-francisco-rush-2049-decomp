"""Seeds for synth_voices_update (0x8001A658): the old targeted seeds (native-fix-1-G10__targeted, arguments and entry words kept) left
hw.voice_slots (0x80038294) at 0, so the real hwIsActive read the null page and H's regeneration dropped all 18. Here the pointer is the
AudioSlot array at 0x801A8540 (audio_voices, where hwInit puts it in every session). Set SEED_ADDR=0x8001A658. Entry only."""
import os
import sys
sys.path.insert(0, '/Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/agent-a0c86a6bd014cdc78/tools/native/targeted')
import dcc_lib

ADDR = int(os.environ['SEED_ADDR'], 16)
OLD = '/tmp/native-merge2/cases/native-fix-1-G10__targeted/%08X.dcc' % ADDR
SLOTS = 0x80038294
_first = dcc_lib.read(OLD)[0]
TEMPLATE = {'addr': ADDR, 'sym': _first['sym'], 'ret': 'i', 'sp': _first['sp']}


def seeds(D):
    out = []
    for r in dcc_lib.read(OLD):
        words = {0x80000000 | a: e for a, e, x in r['w']}
        words[SLOTS] = words.get(SLOTS) or 0x801A8540       # audio_voices, the AudioSlot array hwInit allocates (every session holds it there)
        out.append({'args': [b for k, b in r['args']], 'words': words})
    return out
