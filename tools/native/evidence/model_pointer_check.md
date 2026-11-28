# Evidence: tools/native/model_pointer_check.py

The check reads images of the reference build (the original port at c6757b7a, big-endian RDRAM) of the 22 recorded sessions
(tools/refactor/gram.py: modes, playthru, pak) and checks every pointer word of the image against the native model
(tools/native/native_layout.tsv, native_raw.tsv): the forward checks (mid, str_kind, str_span, typed) and the reverse checks per root
(stride against the original code's indexed accesses, tools/refactor/scan.py over the reference tree; overlap: the forward findings
whose target lies in the root). See the tool's docstring for the definitions.

## Making the images

The images come from a reference runner (tools/playable/run built on a scratch checkout of c6757b7a) with this scratch-only harness
patch to tools/playable/run.c (not committed: the reference tree is not edited); then
`python3 tools/native/model_pointer_check.py --make-images DIR --ref-bin RUN_BIN --resources RES` and
`python3 tools/refactor/scan.py` over the reference tree for `--scan`.

```
277a278,292
> #include <zlib.h>
> /* scratch-only harness patch (native/run-model): RUN_MODEL_DUMP=PREFIX writes gzip images of the mirror 30 fields after
>  * every state change and every RUN_MODEL_DUMP_EVERY fields */
> static void model_dump(u32 field)
> {
>     static const char *pre; static u32 every, last_st = 0xFFFFFFFFu, due = 0xFFFFFFFFu; static int init;
>     if (!init) { init = 1; pre = getenv("RUN_MODEL_DUMP"); every = getenv("RUN_MODEL_DUMP_EVERY") ? (u32)atoi(getenv("RUN_MODEL_DUMP_EVERY")) : 0; }
>     if (!pre || !boot_stats.gfx_tasks) return;
>     u32 st = pp_ld_u32(0x801174B4u);
>     if (st != last_st) { last_st = st; due = field + 30; }
>     if (field == due || (every && field % every == 0)) {
>         char fn[1024]; snprintf(fn, sizeof fn, "%s_%06u_%08X.rdram.gz", pre, field, st);
>         gzFile g = gzopen(fn, "wb1"); if (g) { gzwrite(g, gc_rdram, GC_RDRAM_SIZE); gzclose(g); }
>     }
> }
280a296
>     model_dump(field);
```

## Before (native/run-model at e4d52d2d, 211 images, the raw-run scan not yet in the tool)

| check | pointer word | target root | images | first image | example |
|---|---|---|---|---|---|
| mid | blits.name (0x80146250) | countdown_texture_names (countdown_texture_names_t x1) | 96 | battle@392(00000010) | -> 0x801202B8 rem 48 |
| mid | dma_list_done (0x80153F1C) | hw (hw_t x1) | 172 | attract@332(00000004) | -> 0x800382B0 rem 680; a message queue: the native queues are platform handles (service_queues.h SERVICE_QUEUE_DMA), not model state |
| mid | frame_quad_blits.texname (0x801141F8) | countdown_texture_names (countdown_texture_names_t x1) | 633 | attract@56(00000002) | -> 0x801202B8 rem 48 |
| mid | models.pal (0x8013053C) | cheat_mines_abort (cheat_mines_abort_t x1) | 12 | battle@692(00000100) | -> 0x801402B8 rem 1004 |
| str_kind | board_blits_race.texname (0x80112AB8) | remap (remap_t x315) | 16880 | attract@56(00000002) | -> 0x8011FBA4 CONTROLS_LG |
| str_kind | board_blits_solo.texname (0x8011361C) | remap (remap_t x315) | 1688 | attract@56(00000002) | -> 0x8011FF64 CONTROLS_LG |
| str_kind | language_names.text (0x801164D0) | surface_curves (SurfaceCurve x6) | 844 | attract@56(00000002) | -> 0x80120F5C ENGLISH |
| str_span | code_symbols.chars (0x80116FE4) | code_symbol_chars (u8 x32) | 211 | attract@56(00000002) | -> 0x8012108C BCDFGHJKLMNPQRTVWXY123456789@#%?; a 32-character table the code indexes (code_string_encode: chars[acc & 31]), never read as a string |
| typed | audio_cache_nodes.prev_node (0x80215AE4) | voice_slots_view (VoiceSlotView x17) <- SampleCacheLine | 211 | attract@56(00000002) | -> 0x80215C80 target +0x0 (4 bytes) not a member of the root |
| typed | camera_list_ptrs.camera (0x8013C300) | level_objects (LevelObject x130) <- AnimObj | 390 | attract@632(00000008) | -> 0x8014E860 target +0xE (2 bytes) not a member of the root |
| typed | models.obj (0x8012E96C) | audio_options_hi (audio_options_hi_t x1) <- Xform | 3 | menu_audio@512(00000800) | -> 0x80110500 target +0x24 (4 bytes) not a member of the root |
| typed | models.obj (0x8012FFBC) | c_identity (c_identity_t x1) <- Xform | 84 | battle@692(00000100) | -> 0x8011418C target +0x4 (4 bytes) not a member of the root |
| typed | snd_voices.table (0x80144C48) | voice_slots_view (VoiceSlotView x17) <- VoiceSlot | 211 | attract@56(00000002) | -> 0x80215B00 target +0x2 (1 bytes) not a member of the root |

Reverse (before): stride battle_mount (a tool artefact: the stride 12 of MountRow.pos, flattened in native_layout.tsv; rule D now),
overlap audio_options_hi, c_identity, cheat_mines_abort, code_symbol_chars, countdown_texture_names, hw, level_objects, remap,
surface_curves, voice_slots_view. With the raw-run scan (words of the untyped runs in the last image of each session) it also found
car_shadow_stretch (CAR1 .. CAR13) and debris_accel (the ellipsis and the flipbook frame names AL_BARRIER1 .. FIREWALL10).

## Fixed on native/run-model

| finding | fix (commit) |
|---|---|
| blits.name, frame_quad_blits.texname -> countdown_texture_names +48 | text roots countdown_texture_names, background_texture_name_text (85a6ecf1) |
| models.pal -> cheat_mines_abort (0x801402B8) | car_model_slots 55 (85a6ecf1, and native/run-pak-battle) |
| board_blits_*.texname -> remap | remap 19, text root board_texture_name_text (85a6ecf1) |
| language_names.text -> surface_curves | surface_curves 4, text root language_name_text (85a6ecf1) |
| audio_cache_nodes.prev_node -> voice_slots_view | audio_cache_nodes 256 (85a6ecf1) |
| models.obj -> c_identity (Xform) | c_identity an Xform root (85a6ecf1) |
| raw 0x80118EE8.. (TexItem.name) -> debris_accel | debris_accel 3, text roots ellipsis_text, flipbook_frame_text (ee7f16dc) |
| raw 0x80110D3C.. -> car_shadow_stretch | car_shadow_stretch 14, text root car_model_name_text (ee7f16dc) |
| models.obj -> audio_options_hi (Xform of row 9) | audio_options_row_data 12, audio_options_hi root removed (bca5e856) |

## After (HEAD of native/run-model)

Images: 211 reference images (the original port, c6757b7a) of 22 recorded sessions, one 30 fields after every game-state change and every 3000 fields. Model: tools/native/native_layout.tsv (1892 roots), native_raw.tsv.

| session | image fields |
|---|---|
| attract | 56 236 332 632 |
| battle | 56 236 332 392 452 512 632 692 780 990 |
| menu_audio | 56 236 332 392 512 |
| menu_options | 56 236 332 392 492 |
| menu_video | 56 236 332 392 532 |
| obstacle | 56 236 332 392 628 1222 1402 1462 1622 1682 1790 2000 |
| pak_boot2 | 56 236 536 598 |
| pak_create | 56 236 536 598 680 1564 1718 |
| pak_ghost | 56 236 536 598 650 700 820 870 980 1190 3000 6000 9000 12000 14970 15000 15156 |
| pak_hotplug | 56 236 536 598 650 700 752 802 912 1122 3000 |
| pak_rumble | 56 236 358 658 720 816 1088 1184 1234 1344 1554 3000 |
| pakmgr | 56 |
| pt_battle2p | 56 236 298 428 512 612 662 796 1006 3000 6000 9000 12000 13906 14056 |
| pt_circuit | 56 236 298 364 414 568 648 700 808 1018 3000 6000 9000 12000 14622 14966 15000 |
| pt_ghost | 56 236 298 364 414 534 584 694 904 3000 6000 9000 12000 14684 14870 15000 |
| pt_race_end | 56 236 298 364 414 466 516 626 836 3000 6000 9000 12000 14230 14750 15000 15156 15366 16152 16250 16400 |
| pt_stunt | 56 236 298 364 414 602 652 762 972 3000 6000 9000 12000 15000 18000 19752 |
| pt_totals | 56 236 298 398 3000 6000 9000 |
| race | 56 236 332 392 452 512 572 632 720 930 |
| stunt | 56 236 332 392 452 512 652 712 800 1010 |
| title | 56 236 |
| title_menu | 56 236 332 392 |

## Forward: pointer words whose target no member holds

| check | pointer word | target root | images | first image | example |
|---|---|---|---|---|---|
| mid | dma_list_done (0x80153F1C) | hw (hw_t x1) | 172 | attract@332(00000004) | -> 0x800382B0 rem 680; a message queue: the native queues are platform handles (service_queues.h SERVICE_QUEUE_DMA), not model state |
| str_span | code_symbols.chars (0x80116FE4) | code_symbol_chars (u8 x32) | 211 | attract@56(00000002) | -> 0x8012108C BCDFGHJKLMNPQRTVWXY123456789@#%?; a 32-character table the code indexes (code_string_encode: chars[acc & 31]), never read as a string |
| typed | camera_list_ptrs.camera (0x8013C300) | level_objects (LevelObject x130) <- AnimObj | 390 | attract@632(00000008) | -> 0x8014E860 target +0xE (2 bytes) not a member of the root; a view: the level pool records are LevelObject, Target and AnimObj to different callers (level_obj.h; n64_ser.c dormant views) |
| typed | snd_voices.table (0x80144C48) | voice_slots_view (VoiceSlotView x17) <- VoiceSlot | 211 | attract@56(00000002) | -> 0x80215B00 target +0x2 (1 bytes) not a member of the root; a view: the voice table is VoiceSlot to the sound core and VoiceSlotView to the voice queries (n64_ser.c dormant views) |

## Reverse: roots the original code or the image disagree with

| root | check | evidence |
|---|---|---|
| (none) | | |
