# Fix round 1, group G10 (third attempt): harness build errors, NOSRC entries, gates

Branch native/fix-1-G10-r3, built on native/fix-1-G10-r2 (base 0bfd928f). Every number below was measured on this tree with
`tools/native/diffcheck -t 2 -j 1 --perturb 8`, the library built from this tree (`make -C game/runtime lib` through dc.py), recorded cases from the 22 sessions
(copied from an earlier recording of the same reference revision c6757b7a), perturbed variants made by the reference tree (c6757b7a plus the recorder), and
`--skip` with only the hashes of `tools/native/skips_allowed/fix1-G10.tsv`.

## Review of the r2 commits against the fix rules

Kept: the harness entries (`harness/entries/pp_*`), the NOSRC hand entries, `dc.py` (symbol lookup excludes the registry thunks of runtime/shims; the mutation target of a function found by its own
definition is its own file: neither changes what is compared), the `dc_headers.tsv` rows of r2, the regcheck allow-list cleanup, the `render_view` host hook (NULL in the headless runner: the original's
cull), the `platform_test` expectations (they follow the preemption rule of nat_platform.c, a woken thread of higher priority runs at once), the `callbacks_stub.c` links of core_tests,
the equivalent_manual.tsv rows and the mutation archive of mat3_scale_rows / PointInBody / vec3_mul_mat3_signed.

Reverted or rewritten:

- `coin_object_update`: r2 gave the pool entry back through `nat_map_n64` / `nat_peek_u32` / `nat_poke_u32` and took the Target view with `nat_obj_at(.., nat_map_n64(link))`. That is address-indexed
  access to game state (end_state_audit bridge 0 -> 5 for the file). The game code is the base's again (the only change is the plain `pp_rotateuv(...)` call); the node's link is given the Target view
  the venue made (`venue_object_node_activate: animation->link = node`) by two `dc-pre` rows, and the callees whose input words the perturbed variants do not carry are answered from the recording on both sides (`dc-answer`).
- `memcmp` / `memmove`: r2 renamed the functions `pp_memcmp` / `pp_memmove`; the audit's `pp_mem\w*` pattern counted them (addr 0 -> 2 per file). They are `nat_memcmp` / `nat_memmove` (addr stays 0).
- The skip files `fix1-G10-skips.tsv` (3 rows, 83 hashes: track_coin_collected 45, trk_surface_probe 27, frame_callbacks_run 11) and `fix1-G10-r2-skips.tsv` (1 row, 22 hashes: ctrl_map_entry_valid) are deleted: 4 rows
  dropped. trk_surface_probe (27) was class B and is fixed in the harness, frame_callbacks_run (11) no longer fails, track_coin_collected and ctrl_map_entry_valid are rewritten as per-case rows
  (class C, below). Skips now: tools/native/skips_allowed/fix1-G10.tsv, 213 rows (track_coin_collected 45, ctrl_map_entry_valid 168), none of a recorded case.

## Result per function

| function | class | cause | fix | cases | skipped |
|---|---|---|---|---|---|
| frame_callbacks_run | B | compile: the callback entry of the table is called through a pointer, the wrapper macro renamed its declaration | `dc-inline: 0x800947F0` (r2); r3 measured: no skip needed | PASS 29 | 0 |
| car_visuals_hide | B | duplicate `battle_player_hud` (dc-direct named battle_hud3.c), the light object a token | `dc-direct` names battle.c, `dc-objects: car_model_slots.data` (r2) | PASS 4 (0 valid variants of 32) | 0 |
| ui_box_move | B | no entry for `ui_box_move_record` | name on the ROM line (r2) | PASS 23 (0 valid variants of 184) | 0 |
| player_conditional_check | B | NOSRC (record by value); the variants lacked the layer value words the inlined snd_layer_state_init writes | hand entry (r2); `dc-inline: 0x800D54BC` | PASS 18 | 0 |
| track_coin_collected | C | file named by ROM line (r2); 45 perturbed variants hold a player index of -1, -2, -3 | per-case rows in skips_allowed | PASS 113 | 45 |
| trk_surface_probe | B | the variants carry none of the grid words the real coll_cell_find reads (all-zero node: loop) | `dc-inline: 0x800ACA9C`: both sides run the callee, a variant without grid words is no case | PASS 33 (0 valid variants of 264) | 0 |
| PhysicsObjectList_Update | B | the callbacks are table entries: the harness could not wrap them, the real callees (skid_marks_fade of G2, object_rotate_by_velocity_update of G7, ...) failed their own checks inside this one | new `dc-wrapptr` (dc.py renames the symbol, so the table holds the trampolines) and `dc-answer` for skid_marks_fade and the eleven callbacks | PASS 98 | 0 |
| trk_poly_segment_test | B | NOSRC: 11 native parameters, 9 registry | hand entry (r2) | PASS 861 | 0 |
| memcmp | B | no entry symbol | renamed `nat_memcmp` | PASS 91 | 0 |
| coin_object_update | B | `(pp_rotateuv)(..)` renamed by the wrapper; link imported as the pool root where the game has the Target; variants answered callees from the recording | plain call; `dc-pre` Target view; `dc-answer` for res_record_find_by_name, track_coin_collected, scene_node_create, scene_node_free, scene_node_hide, effect_node_free, rotateuv, pool_node_remove | PASS 598 | 0 |
| snd_layer_state_init | B | NOSRC (record by value) | hand entry (r2) | PASS 107 | 0 |
| event_alloc | B | event nodes are heap blocks (tokens); variants lack the list words list_remove reads | `dc-objects` (r2); `dc-inline: 0x8009211C` | PASS 11 | 0 |
| event_post | B | NOSRC (variadic); same list words | hand entry (r2); `dc-inline: 0x800D18D8, 0x80091FBC` | PASS 4 (0 valid variants of 24) | 0 |
| record_top_flag_set | B | the generated entry marshals halfwords as host words | hand entry (r2); seeds regenerated with seed_cases.py (23 seeds) | PASS 137 | 0 |
| memmove | B | no entry symbol | renamed `nat_memmove` | PASS 9 | 0 |
| voice_position_set | - | passes | none | PASS 567 | 0 |
| ctrl_map_entry_valid | C | NOSRC (hand entry r2); 168 of 379 cases hold an index no writer stores | per-case rows in skips_allowed | PASS 211 | 168 |
| game_load_overlay | - | NOSRC (6 against 8 parameters), hand entry written (r2); no recorded call, no seed (the original is dead: playgame_state_change has its own copy) | - | NOCASES | 0 |

Class C rows: field, legal range and the writers with file:line are in the rows. track_coin_collected: the player index (0..3: coin_object_update.c:112 loop counter, target_pickup_collect.c:27 slot); ctrl_map_entry_valid:
the player index (127 cases of -6..-1, 4..18), players[car].port (12: 6, 254, 255), player_board_cursor (18: -1, 68, 256, 1024, 2052, -32766, -32767) and a ctrl_config byte (11: -128, -9, -1, 38, 46, 50, 51).
All 168 failing cases of ctrl_map_entry_valid were decoded (car, port, cursor, kind) and each one violates one of these four; none is unexplained.

## Gates

- regcheck (`make -C game/runtime regcheck`): 0 errors.
- core_tests.sh (with the resources folder and the ROM image of the main checkout): exit 0, platform_test 699890 checks 0 failed, codec_check 134/134 and 48/48.
- not re-run in this attempt: run_all, gram, playthru_gate, playable run modes, no_rom, pak_gate, reachmap, mac_build (fixed in r2, `swift build` not run again).

## Not done

- The NOCASES lists (dc-2 36, dc-3-r4 37, dc-4/5 34, dc-6 38, dc-7 36, dc-10 39 functions) and the mutation-bar rows: not regenerated in this attempt. `fix1-G10-nocases.tsv` keeps the measurements of the first attempt
  (35 PASS, 61 FAIL, 49 without usable seeds), taken with the retired replay harness and without perturbed variants; the 61 FAIL rows have not been analysed against the fix rules.
  Seeds need `seed_cases.py` per function (a reference run of about 90 seconds each under the CPU cap) and each failing seed set needs its class decided.
- Mutation-bar functions and the equivalent_manual.tsv rows of r2 (synth_mcmd_add_age_count, effect_node_alloc, unl_tire_unlocked, unl_trans_unlocked): kept as r2 left them; the unl_* rows argue from the callers' domain.
