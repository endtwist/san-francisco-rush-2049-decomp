# gamecore/debugmenu — STATUS

Doc: `docs/055-debug-menu-path-editor.md`. Test: `./test.sh` (178 checks, PASS).

| function | addr | size | tier | validation | state |
|---|---|---|---|---|---|
| main_menu_item_active | 0x8038F744 (ovl1) | 88 | T1 hand | 51 ROM-vs-C scenarios (all items x L x unlock, patched table); 100% instr | done |
| cheat_seq_step | 0x8038F648 (ovl1) | 236 | T1 hand | 16 scenarios (multi-step, timeout at deadline, foreign press, extra held/edge, completion); emulator replay of the real L+R+CU+CR,Z unlock; 100% | done |
| cheat_seq_select | 0x8038FF90 (ovl1) | 64 | T1 hand | 5 scenarios; 100%. No static caller (cheat menu inlines it at 0x8039CA60/0x8039CB9C) | done |
| main_menu_handler | 0x80390418 (ovl1) | 1552 | T1 hand | 56 scenarios + 33 emulator-replay frames (ROM vs C: calls, args, RDRAM); port == emulator trace for sel/next/unlock on 34 events; 386/388 instr (2 unreachable delay-slot copies 0x80390500, 0x803905D0) | done |
| set_next_game_state | 0x800B5570 (main) | 12 | T1 hand | executed by oracle inside the handler scenarios; 100% | done |
| snd_cmd1 / snd_cmd7 | 0x800C87F4 / 0x800C878C (main) | 104 each | T1 hand | 2 scenarios; 100% | done |
| midway_screen_draw (build stamp) | 0x803A6A28 (ovl1) | 296 | T1 hand | 5 scenarios on the emulator dump with all C held + perturbations; stamp text == emulator screenshot (docs/055-midway-build-stamp.png); 100% | done |

Mutation checks (manual, code restored): DEBUG target state, DEBUG L mask, cheat
timeout `<=`→`<`, a non-empty WEB SITE case, build-stamp exact match→any-bit,
selection wrap 10→9, EXIT GAME second sound command: each makes test.sh FAIL.

External callees are reached through `dm_call_hook` (default: loud
`STUB: debugmenu external call 0x...` once per address): sound effects
0x800B5FC4/F88/F4C, screen setup 0x8038FFD8, item animation 0x8038F79C, object
frees 0x800B358C/0x800B557C/0x80090254, volume 0x800C92DC/0x800C9194, message
queue 0x80007270/0x800075E0/0x80091B00, text/box draws 0x800B65B4.. (see
debugmenu.c). The validation models them as logged no-ops (0x80091B00 returns
a fixed message pointer).

Not ported (no code exists in the ROM): any DEBUG screen (state 0x10000000 has
no handler), any PATH EDITOR or WEB SITE screen (empty jump-table cases).
