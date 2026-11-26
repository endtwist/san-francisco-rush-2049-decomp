"""Seeds for the macro commands whose tick branch calls sndConvertTicks (synth_mcmd_portamento 0x800239A4, synth_volume_ramp_start
0x800233B0): the old targeted seeds (native-fix-1-G10__targeted/<addr>.dcc, arguments and entry words kept) left the tick-rate table
synth_tick_rate (0x8004FA20, 9 x u32) at 0, so the real synthGetTicksPerSecond returned 0 and sndConvertTicks divided by zero: H's
regeneration dropped exactly the seeds of the tick branch. Here every entry gets the rate the engine starts with (sndInit / synthSetBpm:
120 BPM, 0x1800), a value the table holds in every session. Set ADDR in the environment (SEED_ADDR=0x800239A4). Entry only."""
import os
import sys
sys.path.insert(0, '/Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/agent-a0c86a6bd014cdc78/tools/native/targeted')
import dcc_lib

ADDR = int(os.environ['SEED_ADDR'], 16)
OLD = '/tmp/native-merge2/cases/native-fix-1-G10__targeted/%08X.dcc' % ADDR
TICKS = 0x8004FA20
_first = dcc_lib.read(OLD)[0]
TEMPLATE = {'addr': ADDR, 'sym': _first['sym'], 'ret': 'i', 'sp': _first['sp']}


def seeds(D):
    out = []
    for r in dcc_lib.read(OLD):
        words = {0x80000000 | a: e for a, e, x in r['w']}
        for k in range(9):
            words[TICKS + 4 * k] = words.get(TICKS + 4 * k) or 0x1800
        out.append({'args': [b for k, b in r['args']], 'words': words})
    return out
