# Fix round 1, group G10 (second attempt): harness build errors, NOSRC entries, gates

Branch native/fix-1-G10-r2 on 0bfd928f. The first attempt (native/fix-1-g10, f5a1b160) was cherry-picked (conflict only in dc_headers.tsv: both sides kept).
Everything below was measured on this tree: `tools/native/diffcheck -t 2 -j 1 --recorded-only` against the recorded cases (library built from this tree,
real callees), the gates by their own command.

## diffcheck

| function | state | note |
|---|---|---|
| memcmp | PASS 91 | pp_memcmp (first attempt) |
| ui_box_move | PASS 23 | |
| track_coin_collected | PASS 113 | 45 perturbed variants skipped (fix1-G10-skips.tsv) |
| trk_surface_probe | PASS 33 | 27 perturbed variants skipped |
| car_visuals_hide | PASS 4 | |
| frame_callbacks_run | PASS 29 | |
| trk_poly_segment_test | PASS 861 | hand entry |
| snd_layer_state_init | PASS 107 | hand entry |
| player_conditional_check | PASS 3 (recorded) | hand entry |
| voice_position_set | PASS 114 | |
| memmove | PASS 1 | the C function is now pp_memmove (the harness looks for memmove / pp_memmove / nat_memmove; libc_memmove was none of them) |
| event_alloc | PASS 1 | `dc-objects: event_free_list.head, event_list.head` (the event nodes are heap blocks the import leaves as tokens: the list removal crashed) |
| event_post | PASS 4 | hand entry pp_event_post.c (variadic: the argument words after the fifth recorded argument), same dc-objects row |
| coin_object_update | PASS 90 | was 22 of 90 failing: (1) `dc-answer: 0x80092E2C` (res_record_find_by_name reads the resource directory the harness does not load), (2) the pool entry is released through its link words with nat_peek_u32 / nat_poke_u32: the entry is the Target view of the pool bytes, so the LevelObject root element that nat_pool_node_remove wrote was the dormant view and its writes were lost (the entry's own link word, the neighbour's link) |
| ctrl_map_entry_valid | PASS 51 | hand entry (rows = ctrl_config as fe10_mainui passes them); 22 seeded cases outside the domain skipped (fix1-G10-r2-skips.tsv) |
| game_load_overlay | entry written, NOCASES | no recorded call, no seed (the original of this function is dead: playgame_state_change has its own copy) |
| PhysicsObjectList_Update | builds; 35 of 40 recorded cases fail | all in the callees: skid_marks_fade (group G2: 0xFFF0FFF0 for 0x03F003F0 in the skid quads) and object_rotate_by_velocity_update (group G7); both fail their own diffcheck on this tree |

## Gates

- regcheck (`make -C game/runtime regcheck`): 0 errors. The seven stale INLSIG allow-list lines are removed.
- core_tests.sh: all programs pass (platform_test 699890 checks, 0 failed; codec_check 134/134 and 48/48 with the ROM image of the main checkout). Two causes: the platform_test and
  codec_check links had no callback table (`callbacks_stub.c` added); platform_test still expected the old rule (a woken thread does not preempt) in two places while nat_platform
  implements the one its header documents and the earlier platform commit made (a woken or started thread of higher priority runs at once): expectations follow the rule.
- mac_build: `_rdl_scenery_cull_hook` had no definition since the cleanup removed it from trk_scenery_cull.c together with its only reader, which had been dead. render_view now takes the
  hook (the app sets it to rdl_host_scenery_cull_rom; NULL in the headless runner: the cull is the original's). libgamecore_app.a defines it, `swift build` completes.
- headless runner (`tools/playable/run --build-only`) links.

## Not done in this attempt

- The NOCASES lists (dc-2, dc-3-r4, dc-4/5, dc-6, dc-7, dc-10), the mutation-bar rows, U8-U11 evidence rows: the 145 functions of the first attempt keep its table (fix1-G10-nocases.tsv: 35 PASS, 61 FAIL, 49 without usable seeds). The seeds that
  produce cases need the reference tree of the merge base with the recorder; they were not regenerated.
- run_all, gram, playthru_gate, playable run modes, no_rom, pak_gate, reachmap: the suites and scripts fail in functions of other groups (run_all: the six ROM-vs-port oracle suites do not build
  against the converted tree, e.g. tests/oracle names physics/road_node_section_find.c, which no longer exists), or need the other groups' fixes first; not re-run.
