# Fix round 1, group G10: harness build errors, NOSRC entries, NOCASES lists, mutation-bar rows

Branch native/fix-1-g10 (from native/fix-1, f5a1b160). Everything below was measured on this tree with `tools/native/diffcheck` (library built from the tree,
real callees, cases from the recorded sessions of the test phase and from the targeted seed scripts).

## Harness compile and link errors and the NOSRC entries (13 functions)

| function | cause | fix | diffcheck |
|---|---|---|---|
| memcmp | the C function is `libc_memcmp`, the harness looks for `memcmp` / `pp_memcmp` / `nat_memcmp` | renamed to `pp_memcmp` (nothing else referenced it) | PASS, 91 cases |
| ui_box_move | the C function is `pp_ui_box_move_record` | `ui_box_move_record` named on the ROM line of the file | PASS, 23 cases |
| track_coin_collected | the C function is `track_coin_collected_of_player` | named on the ROM line | PASS, 113 cases (45 perturbed cases skipped, see below) |
| trk_surface_probe | the C function is `trk_surface_probe_poly` | named on the ROM line | PASS, 33 cases (27 perturbed cases skipped) |
| car_visuals_hide | duplicate `battle_player_hud`: `dc-direct` named `battle/src/battle_hud3.c`, which the library also holds inside battle.o; then the light object that car_light_tex_select fills was a token | `dc-direct` names `battle/battle.c`; `dc-objects: car_model_slots.data` | PASS, 4 cases |
| frame_callbacks_run | the callback `text_pulse_update` is a table entry called through a pointer; the wrapper macro renamed its declaration | `dc-inline: 0x800947F0` | PASS, 16 recorded cases (11 perturbed cases skipped) |
| PhysicsObjectList_Update | same, for the table of eleven effect-node callbacks | `dc-inline` of the eleven entries | builds; 96 of 98 cases fail in the callees (skid_marks_fade of G2: 0xFFF0FFF0 vs 0x03F003F0 in every case; object_rotate_by_velocity_update of G7) |
| coin_object_update | `(pp_rotateuv)(...)` call: the wrapper macro renamed the declaration | plain call; `entity` is the Target view of the pool record the link names (`nat_obj_at(NAT_SID_Target, ...)`; the cast of the pool record crashed every case) | builds; 68 of 90 recorded cases pass; 22 fail in callees (res_record_find_by_name returns -1 in the harness: G3; scene_node_create picks another slot; the pool unlink after the Target view took over the pool bytes) |
| player_conditional_check, snd_layer_state_init (NOSRC: SndLayerRef by value) | no entry for a record passed by value | hand entries `pp_player_conditional_check.c`, `pp_snd_layer_state_init.c` (the five words into locals, references to the locals) | PASS 3 cases, PASS 12 cases |
| trk_poly_segment_test (NOSRC: 11 native parameters, 9 registry) | vertex table and index stream are state in the original | hand entry `pp_trk_poly_segment_test.c` (gathers the polygon's index stream and the vertices it names) | PASS, 123 cases |
| record_top_flag_set (a NOCASES function, found on the way) | the generated entry marshals the record as host words, the function reads halfwords | hand entry `pp_record_top_flag_set.c` | PASS, 23 seeded cases |

Perturbed cases left out by hash (`fix1-G10-skips.tsv`): track_coin_collected 45 (player index -3..-1), trk_surface_probe 27 (variants with no grid: the real callee loops on an
all-zero node), frame_callbacks_run 11 (the reference replayed the callee's recorded effect, the native code runs it, tick_dt is not in the variant).

## NOCASES (145 functions of dc-2, dc-3-r4, dc-4/5, dc-6): `fix1-G10-nocases.tsv`

Run through the targeted seed scripts (`seed_cases.py` with the reference tree = merge base + recorder, or the multi-function generators plus `diffcheck --perturb 24`).
Measured: 35 PASS, 61 FAIL, 49 without usable seeds (25 no generator names the function, 22 generators wrote nothing for it, 1 no variant, 1 case file unusable).
The FAIL rows are of three kinds: seeds written for the replayed-callee harness (their fabricated callee answers differ from what the real callee computes from the words
the seed carries: `extra call`, crashes in the callee on missing state such as heap_handle_alloc without a heap), typed pointer chains the import leaves as tokens
(need `dc-objects` rows per function), and seed domains outside the native model (a thread struct in the emulated stack range for osGetThreadId).

## Mutation-bar rows

- vec3_mul_mat3_signed: the mutation run could not find the function (the registry thunk file runtime/shims/lib_thunks.c names its address and was taken as the target); dc.py now
  ignores runtime/shims for a function it finds by its own definition: 8/8 killed (100%), archived.
- car_sound_reset: the unmutated build failed (the registry leftover runtime/audio_ports_wave1.c replaced the native file as mutation target): fixed in dc.py; the function has no
  mutation site (straight-line stores): `no killable mutant`.
- mat3_scale_rows 3/4 -> 4/4 (seed spec `fix1_g10_mat3_scale_rows.py`, non-zero source matrix, distinct scales), archived.
- PointInBody 2/6 -> 6/6 (seed spec `fix1_g10_point_in_body.py`, the point on every limit), archived.
- Manual equivalents added to tools/port/data/mutation/equivalent_manual.tsv: synth_mcmd_add_age_count (value 0), effect_node_alloc (count == peak), unl_tire_unlocked and
  unl_trans_unlocked (the guard of rows >= 4 / columns >= bound that the original does not have; every caller stays in range).
- 0 executed mutation sites because the function is straight-line code with no operator the tool mutates: hw_frame_callback_install, heap_alloc_top, sndMasterVolume,
  snd_fx_volume, synth_mcmd_key_off (measured again: `no killable mutant`), inpGetPedal, track_bounds_compute.
- Still below 80% (boundary `<` to `<=` and `>=` to `>` survivors that need a seed per function): unl_cheat_code_step 2/7, strncpy 2/3 (the destination of every recorded call is a
  stack frame, no case sees the copy), race_slot_configs_assign 6/8, visual_part_show_set 0/1, track_point_list_advance 4/6, tanf 6/8, voices_stop_all 0/2 (the loop bound mutant
  reads a slot the original never touches, and the image of a case holds only the words the original touched: not observable by construction), heap_handle_alloc 2/4,
  pak_note_mark_dirty 0/1, profile_stats_commit 5/8, battle_hud_attach 0/1, RaceStateMachine_Update 3/5, anim_object_sound_start_b 1/4, scene_chain_visible 1/2,
  blink_resurrecting_cars 6/8, dl_relocate 6/8, stats_totals_accumulate 6/8.
