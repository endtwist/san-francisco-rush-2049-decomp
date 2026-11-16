# coverage/2/capture — how the new fixtures were captured

Private emulator copy at `/tmp/m64-cov2` (one emulator at a time), built from the
battle workstream's headless driver (`/tmp/m64-battle/m64b.c` + input plugin)
with the control dir moved: `m64cov.c`, `m64covin.c` (cc -I/opt/homebrew/include;
the plugin as -dynamiclib). `nav.py` = start/load/dump/poke/shot/press/hold.
Savestates were copied (read-only source) from the other workstreams' copies:
tracksel/carsel/battlesel/battle_after/modesel_unlocked (m64-stunt/content),
battle_start/modesel_2p (m64-battle), stunt/ghost/player1/abc_created (m64-modes).

- `cap2.py IDX:TAG[:mb] ...` — track select savestate, poke the track index in its
  6 mirrors (recipe from tools/content/capture.py), A, A, then dumps at load/grid/
  go/steer/L-trigger/brake/pause/pause-menu/pause-submenu (AUDIO)/late+C-up.
  Run: `1:t2 2:t3 3:t4 4:t5 5:t6 14:s1 0:t1b:mb` (idx 15 hung the emulator).
- `cap3.py results1 results2 battle stunt ghost 2p attract` — results: at the
  grid poke laps-to-win (0x80152734), car0 lap-armed (+0x7DC) and next cp = finish
  (+0x7E4) so the first crossing ends the race (name entry, BEST LAPS); battle (both
  players driving/firing), stunt arena, ghost race, 2-player split-screen race,
  attract demo after reset.

Dumps are mupen word-swapped; `tools/select_fixtures.py --write` de-swaps and
gzips the chosen ones into `../fixtures/` (20 of 219 captured).
