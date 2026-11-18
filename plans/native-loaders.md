# Native resource loaders

Stage 1, lane S1-loaders of the native-state work (`plans/refactor.md`, phases 2 and 3). The decompiled game keeps all
state in an emulated 8 MB RDRAM image; the owner decided the end state is ordinary C with native structs, real typed
pointers and no emulated memory for game state. This lane builds the part that turns the ROM's data into that form:
a loader for every resource format of the ROM.

Everything is new files: `game/native/loaders/` (the library), `tools/loaders/` (the acceptance tools) and this page. Nothing
else under `game/` is changed (`git diff --stat` against the base shows only those paths), so the G-obj / G-ram results of the
base carry over unchanged.

## What a loader is

A loader takes the decoded resource file (`res/NNN_*.bin` of the resources folder, which the web build ships; nothing
reads the ROM) and builds native C structs from it:

- fields are converted from big-endian when read (`nl_be16/32/f32`), never by reinterpreting bytes;
- offsets and addresses inside the file become host pointers into other native arrays or byte runs of the same
  resource; the structs store no N64 address;
- every native array and byte run is registered in an address map (`NlAddrMap`) with the N64 address it had in the
  original game, so a pointer converts to its N64 address (`nl_res_n64`) and an address back to a pointer
  (`nl_map_host`), for the renderer's display-list words, desync hashing and serialization;
- display lists stay byte command buffers (output for the GPU, not game state), in the relocated form the original
  loader leaves; the renderer resolves their address words through the map;
- records are described once in `tools/loaders/layouts.spec`; `tools/loaders/gen_layouts.py` generates the structs and
  their big-endian readers and writers (`game/native/loaders/nl_gen.h`, 35 record types; bytes no field covers are kept as
  `pad_XX` runs so `write(read(x)) == x` always). Records with pointers and the loader logic are hand-written next to
  their format. The layouts come from `references/` and the game code that reads each field (named in the file headers),
  not from the access-trace record tables, which only cover fields the code touches.

`nl_res_load(id, file, size, params, &err)` returns an `NlRes`; typed access is `nl_res_objs / strings / fontmetrics /
placement / road / route / sdir / proj / pool / song / samples`. `nl_res_serialize_loaded()` writes the bytes the game's
`res_load` leaves in RDRAM, `nl_res_serialize()` the bytes after the format's second-stage loader (below).
`NlLoadParams` carries what the original relocation reads from game state: the block's base address, the relocation mask
(players, detail option) and the mirror flag.

| format | ids | native structs |
|---|---|---|
| OBJS container | 22-37 fonts, 54-87 front end / HUD / effects / props, 88-100 cars, 101-119 levels | `NlObjs`: chunk table, `NlModel` (OBHD, 4 levels each with display list and vertex pool pointers), `NlTexture` (TXHD), `NlPalette` (PLHD), `NlPathHead` / `NlPathKey` (PTHD / PATH), IMAG / TXLD / OBJS byte runs |
| strings | 0-5 | `NlStrings`: six tables (three string pointer tables, three u16 tables) and the text |
| font metrics | 38-53 | `NlFontMetrics`: header, glyph records, kerning matrix |
| placement | 120-138 | `NlPlacement`: chunk table, WHDR (`NlWorldHead`), `NlWObj` instances, GTLD indices, `NlGCell` cells |
| road | 139-157 | `NlRoad`: header, `NlRoadSeg`, `NlRoadNode`, `NlRoadPoly`, `NlRoadVert`, `NlRoadMover`, packed vertex-index and poly lists |
| route | 158-182 | `NlRoute`: checkpoint header and ten sections, the path-graph net (sections, points), four AI paths |
| MusyX | 6 proj, 7 pool, 8 sdir | `NlProj` (groups, SFX entries), `NlPool` (macro and table objects with commands), `NlSdir` (sample directory) |
| songs | 10-21 | `NlSong`: header, track slots and segments, region index and headers, channel map, event streams as byte runs |
| samples | 9 | `NlSamples`: the extent; the pool is streamed from the cartridge range, never resident |
| resource directory | the 183-entry tables in the data sections | `NlResDir` (`nl_data.h`) |
| player profile | the 0x810-byte pak note | `NlProfile` (`nl_save.h`): 11 record types over 0x810 bytes, each block checksum natively verified |
| ghost save | pak note block | `NlGhost`: 88-byte header and the inflated frames |

### Second stage

Four formats are not final after `res_load`; the game parses them with its own code. The final form is what
`nl_res_serialize()` writes and what the acceptance run compares:

- strings: `lang_text_parse` adds the block address to the pointers of tables 0, 2 and 5 and fills the text context;
- placement: the venue loader makes the chunk table absolute (`res_chunks_init`) and relocates the WHDR entry pointers;
- route: `road_data_load` stores each section's point-array address in its record (file value: a stale address);
- sample directory and project: `audio_init` pushes the sample groups. `nl_audio_push_group()` is the native sample part of
  `sndPushGroup` (reference counts reset on first push, cartridge address set on a sample's first reference); the SFX
  entries' byte 9 becomes 0x1F.

Not reproduced, and said so: the byte at +8 of each route section record. `road_graph_link_build` derives it from the
checkpoint crossings (`gate_cross_indices_update`), which need the road resource and the level set-up; the acceptance run
ignores exactly those bytes (one per section, `route_mask` in `tools/loaders/capture.c`). The placement GTLD words
become object pointers when the venue's objects are created, and the road and route blocks pick up per-frame state (poly
marks, route node state): that is game state, not loading, and is outside the loaders.

## Acceptance

`tools/loaders/run_sessions.py` builds the headless runner with `tools/loaders/capture.c` and plays the 22 gate sessions
(modes, playthrough, Controller Pak scripts, as `tools/refactor/gram.py`). The hook wraps the game's loaders through
hand-table entries (the game's code is not changed): after the game's own `res_load` has put a resource into RDRAM it loads the
same file natively for the same base address and relocation parameters, serializes, and compares every byte plus the
per-slot tables; after each second-stage loader it compares again. Run:

    GC_BUILD_DIR=/tmp/<yours> tools/loaders/run_sessions.py                                  # the 22 sessions
    NL_EXHAUSTIVE=1 GC_BUILD_DIR=/tmp/<yours> tools/loaders/run_sessions.py --only race       # + all 183 resources
    tools/loaders/test_standalone.sh                                                          # the library alone, ASan + UBSan
    python3 tools/loaders/coverage.py --sessions DIR --exhaustive DIR/race.nl

Measured (this tree, November 2026):

- 22 sessions: 1,273 resource loads of 87 distinct resources, all 1,273 byte-identical to the game's result (and the
  per-slot OBHD / TXHD / PLHD / PTHD tables identical).
- Second-stage checks in the sessions: `lang_text_parse` 44 of 44 (plus the text context, 44 of 44), venue WHDR 18 of 18,
  `road_tables_init` pointers 19 of 19, `road_data_load` 51 of 51 (route section bytes ignored as above), `audio_init`
  66 of 66 (project, pool, and the sample directory after replaying the engine's group stack).
- Resource directory: the four tables, language byte and overlay offsets equal RDRAM at the first load, 22 of 22 sessions.
- Player profile: 15 profile images parsed and written back identically; the native block-checksum check agrees with the
  game's `pak_note_check_repair` (no repair) on all 15 (14 of them find the header block bad, as the game does).
- Exhaustive pass (291 checks, all ok): all 183 resources load and round-trip; 82 OBJS containers against the game's own
  `res_slot_fixup` run in scratch memory under all 12 relocation parameter sets (players 0 / 1 / 2, detail option, mirror
  on / off): 984 fixup runs, block bytes and tables identical; 6 languages against `lang_text_parse`; 19 roads against
  `road_tables_init`; a synthetic ghost note against the game's `inflate_ram`.
- Mutation check of the acceptance: 7 deliberate faults in the loaders (dropped mask test, dropped vertex mirror
  adjustment, dropped winding flip, dropped image rebase, off-by-one texture pointer, unrelocated string pointers,
  unrelocated WHDR pointers) were each caught.
- Standalone: all 183 resource files load under AddressSanitizer and UBSan with `-Wall -Wextra -Werror` and no runtime linked;
  two loads at different base addresses differ only in address words (by exactly the base delta).

The sessions never load with mirror mode on, with player count 0, or any movable OBJS block; those parameters are covered
by the exhaustive differential only.

### Coverage by format

How the bytes of each file are held: typed struct fields; image data (OBJS texel and palette data) and display lists with
vertex pools (OBJS), which are byte buffers by design; other byte runs (song event streams, string text, the road's packed
vertex-index and poly lists, sample data).

| format | resources | loaded in the sessions | session loads (verified) | file bytes | typed fields | image data | display lists, vertex pools | other byte runs | pointers | game-loader differentials (ok / run) |
|---|---|---|---|---|---|---|---|---|---|---|
| strings | 6 | 2 | 44 (44) | 73885 | 17480 (23.7%) | 0 | 0 | 56405 | 4088 | 6 / 6 |
| musyx-pool | 3 | 3 | 66 (66) | 24856 | 20032 (80.6%) | 0 | 0 | 4824 | 0 | 0 / 0 |
| samples | 1 | 0 | 0 (0) | 2959920 | 0 (0.0%) | 0 | 0 | 2959920 | 0 | 0 / 0 |
| song | 12 | 4 | 42 (42) | 909576 | 10956 (1.2%) | 0 | 0 | 898620 | 966 | 0 / 0 |
| objs | 82 | 49 | 724 (724) | 12086192 | 242992 (2.0%) | 5572026 | 6270376 | 798 | 5361 | 82 / 82 |
| fontmetrics | 16 | 14 | 311 (311) | 27028 | 27028 (100.0%) | 0 | 0 | 0 | 0 | 0 / 0 |
| placement | 19 | 4 | 18 (18) | 168216 | 168104 (99.9%) | 0 | 0 | 112 | 95 | 0 / 0 |
| road | 19 | 4 | 18 (18) | 3419327 | 2713752 (79.4%) | 0 | 0 | 705575 | 0 | 19 / 19 |
| route | 25 | 7 | 50 (50) | 522808 | 522808 (100.0%) | 0 | 0 | 0 | 80 | 0 / 0 |

### Coverage by resource

| id | resource | format | bytes | typed | image | display lists | other | pointers | sessions: loads (sessions) | game-loader differentials |
|---|---|---|---|---|---|---|---|---|---|---|
| 0 | strings_english | strings | 11938 | 2912 | 0 | 0 | 9026 | 681 | 22 (22) | lang_text_parse-differential ok |
| 1 | strings_spanish | strings | 12519 | 2912 | 0 | 0 | 9607 | 681 | - | lang_text_parse-differential ok |
| 2 | strings_italian | strings | 11757 | 2912 | 0 | 0 | 8845 | 681 | - | lang_text_parse-differential ok |
| 3 | strings_german | strings | 12439 | 2920 | 0 | 0 | 9519 | 683 | - | lang_text_parse-differential ok |
| 4 | strings_dutch | strings | 12389 | 2912 | 0 | 0 | 9477 | 681 | - | lang_text_parse-differential ok |
| 5 | strings_french | strings | 12843 | 2912 | 0 | 0 | 9931 | 681 | 22 (22) | lang_text_parse-differential ok |
| 6 | musyx_bank_a | musyx-pool | 6856 | 2052 | 0 | 0 | 4804 | 0 | 22 (22) | - |
| 7 | musyx_bank_b | musyx-pool | 12536 | 12520 | 0 | 0 | 16 | 0 | 22 (22) | - |
| 8 | musyx_bank_c | musyx-pool | 5464 | 5460 | 0 | 0 | 4 | 0 | 22 (22) | - |
| 9 | musyx_samples | samples | 2959920 | 0 | 0 | 0 | 2959920 | 0 | - | - |
| 10 | song00 | song | 51512 | 920 | 0 | 0 | 50592 | 80 | 10 (9) | - |
| 11 | song01 | song | 97916 | 920 | 0 | 0 | 96996 | 80 | - | - |
| 12 | song02 | song | 174040 | 880 | 0 | 0 | 173160 | 79 | - | - |
| 13 | song03 | song | 68852 | 840 | 0 | 0 | 68012 | 78 | - | - |
| 14 | song04 | song | 64252 | 880 | 0 | 0 | 63372 | 79 | - | - |
| 15 | song05 | song | 56560 | 1164 | 0 | 0 | 55396 | 90 | 7 (6) | - |
| 16 | song06 | song | 45696 | 1232 | 0 | 0 | 44464 | 92 | 22 (20) | - |
| 17 | song07 | song | 119544 | 840 | 0 | 0 | 118704 | 78 | - | - |
| 18 | song08 | song | 83320 | 920 | 0 | 0 | 82400 | 80 | 3 (3) | - |
| 19 | song09 | song | 121312 | 800 | 0 | 0 | 120512 | 77 | - | - |
| 20 | song10 | song | 6492 | 720 | 0 | 0 | 5772 | 75 | - | - |
| 21 | song11 | song | 20080 | 840 | 0 | 0 | 19240 | 78 | - | - |
| 22 | font_monaco9 | objs | 2816 | 116 | 2689 | 0 | 11 | 7 | 21 (21) | fixup-differential ok |
| 23 | font_quiver16 | objs | 800 | 116 | 673 | 0 | 11 | 7 | 12 (12) | fixup-differential ok |
| 24 | font_quiver12 | objs | 1408 | 116 | 1281 | 0 | 11 | 7 | 13 (13) | fixup-differential ok |
| 25 | font_quiver7 | objs | 464 | 116 | 337 | 0 | 11 | 7 | 12 (12) | fixup-differential ok |
| 26 | font_quiver20 | objs | 1760 | 116 | 1633 | 0 | 11 | 7 | 12 (12) | fixup-differential ok |
| 27 | font_hud_p16 | objs | 1712 | 116 | 1585 | 0 | 11 | 7 | 12 (12) | fixup-differential ok |
| 28 | font_hud_p12 | objs | 1856 | 116 | 1729 | 0 | 11 | 7 | 12 (12) | fixup-differential ok |
| 29 | font_hud_p7 | objs | 640 | 116 | 513 | 0 | 11 | 7 | 12 (12) | fixup-differential ok |
| 30 | font_hud_p20 | objs | 2144 | 116 | 2017 | 0 | 11 | 7 | 12 (12) | fixup-differential ok |
| 31 | font_hud_p24 | objs | 2432 | 116 | 2305 | 0 | 11 | 7 | 12 (12) | fixup-differential ok |
| 32 | font_aero_plain12 | objs | 4208 | 116 | 4081 | 0 | 11 | 7 | 51 (22) | fixup-differential ok |
| 33 | font_aero_plain10 | objs | 2864 | 116 | 2737 | 0 | 11 | 7 | 60 (22) | fixup-differential ok |
| 34 | font_aero_plain7 | objs | 3456 | 116 | 3329 | 0 | 11 | 7 | 36 (20) | fixup-differential ok |
| 35 | font_aero_plain16 | objs | 7120 | 152 | 6961 | 0 | 7 | 8 | 34 (20) | fixup-differential ok |
| 36 | font_geneva10 | objs | 2768 | 116 | 2641 | 0 | 11 | 7 | - | fixup-differential ok |
| 37 | font_aero_plain7b | objs | 3456 | 116 | 3329 | 0 | 11 | 7 | - | fixup-differential ok |
| 38 | fontmetrics_monaco9 | fontmetrics | 17936 | 17936 | 0 | 0 | 0 | 0 | 21 (21) | - |
| 39 | fontmetrics_quiver16 | fontmetrics | 184 | 184 | 0 | 0 | 0 | 0 | 12 (12) | - |
| 40 | fontmetrics_quiver12 | fontmetrics | 196 | 196 | 0 | 0 | 0 | 0 | 13 (13) | - |
| 41 | fontmetrics_quiver7 | fontmetrics | 196 | 196 | 0 | 0 | 0 | 0 | 12 (12) | - |
| 42 | fontmetrics_quiver20 | fontmetrics | 184 | 184 | 0 | 0 | 0 | 0 | 12 (12) | - |
| 43 | fontmetrics_hud_p16 | fontmetrics | 380 | 380 | 0 | 0 | 0 | 0 | 12 (12) | - |
| 44 | fontmetrics_hud_p12 | fontmetrics | 380 | 380 | 0 | 0 | 0 | 0 | 12 (12) | - |
| 45 | fontmetrics_hud_p7 | fontmetrics | 380 | 380 | 0 | 0 | 0 | 0 | 12 (12) | - |
| 46 | fontmetrics_hud_p20 | fontmetrics | 380 | 380 | 0 | 0 | 0 | 0 | 12 (12) | - |
| 47 | fontmetrics_hud_p24 | fontmetrics | 380 | 380 | 0 | 0 | 0 | 0 | 12 (12) | - |
| 48 | fontmetrics_aero_plain12 | fontmetrics | 1072 | 1072 | 0 | 0 | 0 | 0 | 51 (22) | - |
| 49 | fontmetrics_aero_plain10 | fontmetrics | 1072 | 1072 | 0 | 0 | 0 | 0 | 60 (22) | - |
| 50 | fontmetrics_aero_plain7 | fontmetrics | 1072 | 1072 | 0 | 0 | 0 | 0 | 36 (20) | - |
| 51 | fontmetrics_aero_plain16 | fontmetrics | 1072 | 1072 | 0 | 0 | 0 | 0 | 34 (20) | - |
| 52 | fontmetrics_geneva10 | fontmetrics | 1072 | 1072 | 0 | 0 | 0 | 0 | - | - |
| 53 | fontmetrics_aero_plain7b | fontmetrics | 1072 | 1072 | 0 | 0 | 0 | 0 | - | - |
| 54 | fe_menu_art | objs | 285256 | 2664 | 252129 | 30456 | 7 | 77 | 29 (22) | fixup-differential ok |
| 55 | empty_objs_stub | objs | 88 | 80 | 1 | 0 | 7 | 6 | - | fixup-differential ok |
| 56 | fe_garage | objs | 89032 | 2508 | 18337 | 68176 | 11 | 67 | 12 (12) | fixup-differential ok |
| 57 | fe_trophies | objs | 117352 | 1360 | 9505 | 106480 | 7 | 41 | 1 (1) | fixup-differential ok |
| 58 | fe_options_widgets | objs | 13136 | 1700 | 11425 | 0 | 11 | 60 | 29 (22) | fixup-differential ok |
| 59 | fe_screen_frames | objs | 99192 | 1880 | 97305 | 0 | 7 | 66 | 29 (22) | fixup-differential ok |
| 60 | fe_track_icons | objs | 390064 | 3188 | 343841 | 43024 | 11 | 90 | 13 (13) | fixup-differential ok |
| 61 | fx_explosions | objs | 219288 | 5764 | 175105 | 38408 | 11 | 149 | 30 (15) | fixup-differential ok |
| 62 | race_fx_hud | objs | 93296 | 3088 | 55585 | 34616 | 7 | 85 | 30 (15) | fixup-differential ok |
| 63 | battle_hud | objs | 13736 | 828 | 1569 | 11328 | 11 | 27 | 2 (2) | fixup-differential ok |
| 64 | hud_gauges_lg | objs | 16416 | 980 | 15425 | 0 | 11 | 36 | 18 (15) | fixup-differential ok |
| 65 | hud_player_logo | objs | 39632 | 200 | 39425 | 0 | 7 | 10 | 2 (2) | fixup-differential ok |
| 66 | hud_gauges_md | objs | 2632 | 320 | 2305 | 0 | 7 | 14 | 2 (2) | fixup-differential ok |
| 67 | stunt_icons | objs | 16416 | 1444 | 5985 | 8976 | 11 | 39 | 2 (2) | fixup-differential ok |
| 68 | coins | objs | 9448 | 256 | 8321 | 864 | 7 | 10 | 18 (15) | fixup-differential ok |
| 69 | results_screen | objs | 30248 | 980 | 27457 | 1800 | 11 | 36 | - | fixup-differential ok |
| 70 | hud_text_english | objs | 13288 | 524 | 11793 | 960 | 11 | 21 | - | fixup-differential ok |
| 71 | hud_text_spanish | objs | 13288 | 524 | 11793 | 960 | 11 | 21 | - | fixup-differential ok |
| 72 | hud_text_italian | objs | 13288 | 524 | 11793 | 960 | 11 | 21 | - | fixup-differential ok |
| 73 | hud_text_german | objs | 13288 | 524 | 11793 | 960 | 11 | 21 | - | fixup-differential ok |
| 74 | hud_text_dutch | objs | 13288 | 524 | 11793 | 960 | 11 | 21 | - | fixup-differential ok |
| 75 | hud_text_french | objs | 13288 | 524 | 11793 | 960 | 11 | 21 | - | fixup-differential ok |
| 76 | battle_weapons | objs | 139192 | 4764 | 66337 | 68080 | 11 | 143 | 2 (2) | fixup-differential ok |
| 77 | wings_flames | objs | 34232 | 1244 | 11369 | 21608 | 11 | 33 | 18 (15) | fixup-differential ok |
| 78 | flags_triggers_full | objs | 48600 | 2140 | 11289 | 35160 | 11 | 53 | 14 (11) | fixup-differential ok |
| 79 | flags_triggers_lite | objs | 15360 | 380 | 9577 | 5392 | 11 | 13 | - | fixup-differential ok |
| 80 | wheels_rims_full | objs | 30440 | 1608 | 21121 | 7704 | 7 | 58 | 30 (15) | fixup-differential ok |
| 81 | wheels_rims_lite | objs | 4304 | 288 | 1761 | 2248 | 7 | 14 | - | fixup-differential ok |
| 82 | props_TRACK1 | objs | 67160 | 2768 | 41377 | 23008 | 7 | 74 | 13 (10) | fixup-differential ok |
| 83 | props_TRACK2 | objs | 87144 | 5020 | 51905 | 30208 | 11 | 131 | - | fixup-differential ok |
| 84 | props_TRACK3 | objs | 68640 | 3180 | 41537 | 23912 | 11 | 86 | - | fixup-differential ok |
| 85 | props_TRACK4 | objs | 63920 | 2008 | 44417 | 17488 | 7 | 56 | - | fixup-differential ok |
| 86 | props_TRACK5 | objs | 41880 | 1808 | 23137 | 16928 | 7 | 50 | - | fixup-differential ok |
| 87 | props_TRACK6 | objs | 56192 | 1884 | 35905 | 18392 | 11 | 53 | - | fixup-differential ok |
| 88 | car00_FORMULA_1 | objs | 30080 | 1196 | 14593 | 14280 | 11 | 38 | 2 (2) | fixup-differential ok |
| 89 | car01_8-BALL | objs | 37168 | 1448 | 18433 | 17280 | 7 | 45 | 9 (9) | fixup-differential ok |
| 90 | car02_ROCKET_ZX | objs | 30664 | 1196 | 14849 | 14608 | 11 | 38 | 40 (12) | fixup-differential ok |
| 91 | car03_MAGNUM | objs | 32424 | 1304 | 15617 | 15496 | 7 | 41 | - | fixup-differential ok |
| 92 | car04_SUPER_GT | objs | 35072 | 1376 | 15553 | 18136 | 7 | 43 | 6 (6) | fixup-differential ok |
| 93 | car05_BRUISER | objs | 36680 | 1412 | 14529 | 20728 | 11 | 44 | 8 (8) | fixup-differential ok |
| 94 | car06_LOCUST_LX | objs | 30376 | 1232 | 13953 | 15184 | 7 | 39 | 11 (9) | fixup-differential ok |
| 95 | car07_GX-2 | objs | 29488 | 1232 | 14593 | 13656 | 7 | 39 | 3 (3) | fixup-differential ok |
| 96 | car08_MINI_XS | objs | 32128 | 1232 | 16641 | 14248 | 7 | 39 | 3 (3) | fixup-differential ok |
| 97 | car09_VENOM | objs | 36456 | 1412 | 18689 | 16344 | 11 | 44 | 8 (8) | fixup-differential ok |
| 98 | car10_CRUSHER | objs | 40048 | 1052 | 19073 | 19912 | 11 | 34 | 8 (8) | fixup-differential ok |
| 99 | car11_EURO_LX | objs | 37288 | 764 | 15361 | 21152 | 11 | 26 | 1 (1) | fixup-differential ok |
| 100 | car12_PANTHER | objs | 31232 | 1016 | 14081 | 16128 | 7 | 33 | 2 (2) | fixup-differential ok |
| 101 | geom_TRACK1 | objs | 1194272 | 18012 | 518281 | 657968 | 11 | 335 | 13 (10) | fixup-differential ok |
| 102 | geom_TRACK2 | objs | 1080504 | 19436 | 434033 | 627024 | 11 | 357 | - | fixup-differential ok |
| 103 | geom_TRACK3 | objs | 1051744 | 18992 | 410801 | 621944 | 7 | 363 | - | fixup-differential ok |
| 104 | geom_TRACK4 | objs | 1194888 | 22304 | 486641 | 685936 | 7 | 341 | - | fixup-differential ok |
| 105 | geom_TRACK5 | objs | 1125912 | 19156 | 387929 | 718816 | 11 | 329 | - | fixup-differential ok |
| 106 | geom_TRACK6 | objs | 1578064 | 30724 | 444393 | 1102928 | 19 | 396 | - | fixup-differential ok |
| 107 | geom_DM1 | objs | 90896 | 972 | 53809 | 36104 | 11 | 29 | 2 (2) | fixup-differential ok |
| 108 | geom_DM2 | objs | 68568 | 204 | 46857 | 21496 | 11 | 9 | - | fixup-differential ok |
| 109 | geom_DM3 | objs | 139728 | 1240 | 98041 | 40440 | 7 | 35 | - | fixup-differential ok |
| 110 | geom_DM4 | objs | 213504 | 2880 | 172673 | 37944 | 7 | 78 | - | fixup-differential ok |
| 111 | geom_DM5 | objs | 156040 | 2788 | 106209 | 47032 | 11 | 83 | - | fixup-differential ok |
| 112 | geom_DM6 | objs | 124120 | 1396 | 81761 | 40952 | 11 | 45 | - | fixup-differential ok |
| 113 | geom_DM7 | objs | 134920 | 944 | 92001 | 41968 | 7 | 26 | - | fixup-differential ok |
| 114 | geom_DM8 | objs | 150976 | 3176 | 105833 | 41960 | 7 | 93 | - | fixup-differential ok |
| 115 | geom_STUNT1 | objs | 150768 | 2816 | 55273 | 92672 | 7 | 69 | 2 (2) | fixup-differential ok |
| 116 | geom_STUNT2 | objs | 148080 | 3168 | 51145 | 93760 | 7 | 77 | - | fixup-differential ok |
| 117 | geom_STUNT3 | objs | 184488 | 4420 | 79161 | 100896 | 11 | 112 | - | fixup-differential ok |
| 118 | geom_STUNT4 | objs | 200944 | 3108 | 70737 | 127088 | 11 | 75 | - | fixup-differential ok |
| 119 | geom_OBSTACLE1 | objs | 446744 | 12016 | 138433 | 296280 | 15 | 190 | 1 (1) | fixup-differential ok |
| 120 | place_TRACK1 | placement | 17040 | 17036 | 0 | 0 | 4 | 5 | 13 (10) | - |
| 121 | place_TRACK2 | placement | 34936 | 34932 | 0 | 0 | 4 | 5 | - | - |
| 122 | place_TRACK3 | placement | 15048 | 15040 | 0 | 0 | 8 | 5 | - | - |
| 123 | place_TRACK4 | placement | 23720 | 23712 | 0 | 0 | 8 | 5 | - | - |
| 124 | place_TRACK5 | placement | 13304 | 13296 | 0 | 0 | 8 | 5 | - | - |
| 125 | place_TRACK6 | placement | 16912 | 16908 | 0 | 0 | 4 | 5 | - | - |
| 126 | place_DM1 | placement | 2592 | 2584 | 0 | 0 | 8 | 5 | 2 (2) | - |
| 127 | place_DM2 | placement | 1840 | 1836 | 0 | 0 | 4 | 5 | - | - |
| 128 | place_DM3 | placement | 2712 | 2704 | 0 | 0 | 8 | 5 | - | - |
| 129 | place_DM4 | placement | 3440 | 3436 | 0 | 0 | 4 | 5 | - | - |
| 130 | place_DM5 | placement | 3520 | 3512 | 0 | 0 | 8 | 5 | - | - |
| 131 | place_DM6 | placement | 2256 | 2252 | 0 | 0 | 4 | 5 | - | - |
| 132 | place_DM7 | placement | 2688 | 2680 | 0 | 0 | 8 | 5 | - | - |
| 133 | place_DM8 | placement | 3200 | 3192 | 0 | 0 | 8 | 5 | - | - |
| 134 | place_STUNT1 | placement | 4968 | 4964 | 0 | 0 | 4 | 5 | 2 (2) | - |
| 135 | place_STUNT2 | placement | 5392 | 5384 | 0 | 0 | 8 | 5 | - | - |
| 136 | place_STUNT3 | placement | 6248 | 6244 | 0 | 0 | 4 | 5 | - | - |
| 137 | place_STUNT4 | placement | 5384 | 5380 | 0 | 0 | 4 | 5 | - | - |
| 138 | place_OBSTACLE1 | placement | 3016 | 3012 | 0 | 0 | 4 | 5 | 1 (1) | - |
| 139 | road_TRACK1 | road | 351450 | 287540 | 0 | 0 | 63910 | 0 | 13 (10) | road_tables_init-differential ok |
| 140 | road_TRACK2 | road | 446217 | 362056 | 0 | 0 | 84161 | 0 | - | road_tables_init-differential ok |
| 141 | road_TRACK3 | road | 522887 | 389492 | 0 | 0 | 133395 | 0 | - | road_tables_init-differential ok |
| 142 | road_TRACK4 | road | 314553 | 259984 | 0 | 0 | 54569 | 0 | - | road_tables_init-differential ok |
| 143 | road_TRACK5 | road | 447255 | 367052 | 0 | 0 | 80203 | 0 | - | road_tables_init-differential ok |
| 144 | road_TRACK6 | road | 468148 | 389008 | 0 | 0 | 79140 | 0 | - | road_tables_init-differential ok |
| 145 | road_DM1 | road | 19061 | 14856 | 0 | 0 | 4205 | 0 | 2 (2) | road_tables_init-differential ok |
| 146 | road_DM2 | road | 18282 | 13752 | 0 | 0 | 4530 | 0 | - | road_tables_init-differential ok |
| 147 | road_DM3 | road | 35546 | 26056 | 0 | 0 | 9490 | 0 | - | road_tables_init-differential ok |
| 148 | road_DM4 | road | 11899 | 9212 | 0 | 0 | 2687 | 0 | - | road_tables_init-differential ok |
| 149 | road_DM5 | road | 19398 | 15220 | 0 | 0 | 4178 | 0 | - | road_tables_init-differential ok |
| 150 | road_DM6 | road | 36337 | 26256 | 0 | 0 | 10081 | 0 | - | road_tables_init-differential ok |
| 151 | road_DM7 | road | 16336 | 12768 | 0 | 0 | 3568 | 0 | - | road_tables_init-differential ok |
| 152 | road_DM8 | road | 34312 | 26120 | 0 | 0 | 8192 | 0 | - | road_tables_init-differential ok |
| 153 | road_STUNT1 | road | 157711 | 100304 | 0 | 0 | 57407 | 0 | 2 (2) | road_tables_init-differential ok |
| 154 | road_STUNT2 | road | 101012 | 78924 | 0 | 0 | 22088 | 0 | - | road_tables_init-differential ok |
| 155 | road_STUNT3 | road | 122407 | 97428 | 0 | 0 | 24979 | 0 | - | road_tables_init-differential ok |
| 156 | road_STUNT4 | road | 136031 | 103644 | 0 | 0 | 32387 | 0 | - | road_tables_init-differential ok |
| 157 | road_OBSTACLE1 | road | 160485 | 134080 | 0 | 0 | 26405 | 0 | 1 (1) | road_tables_init-differential ok |
| 158 | route_TRACK1 | route | 30626 | 30626 | 0 | 0 | 0 | 10 | 21 (10) | - |
| 159 | route_TRACK2 | route | 40120 | 40120 | 0 | 0 | 0 | 8 | 8 (8) | - |
| 160 | route_TRACK3 | route | 38628 | 38628 | 0 | 0 | 0 | 6 | 8 (8) | - |
| 161 | route_TRACK4 | route | 39606 | 39606 | 0 | 0 | 0 | 7 | 8 (8) | - |
| 162 | route_TRACK5 | route | 36352 | 36352 | 0 | 0 | 0 | 6 | - | - |
| 163 | route_TRACK6 | route | 56120 | 56120 | 0 | 0 | 0 | 5 | - | - |
| 164 | route_DM1 | route | 4890 | 4890 | 0 | 0 | 0 | 0 | 2 (2) | - |
| 165 | route_DM2 | route | 4416 | 4416 | 0 | 0 | 0 | 0 | - | - |
| 166 | route_DM3 | route | 1894 | 1894 | 0 | 0 | 0 | 0 | - | - |
| 167 | route_DM4 | route | 4764 | 4764 | 0 | 0 | 0 | 0 | - | - |
| 168 | route_DM5 | route | 5192 | 5192 | 0 | 0 | 0 | 0 | - | - |
| 169 | route_DM6 | route | 4578 | 4578 | 0 | 0 | 0 | 0 | - | - |
| 170 | route_DM7 | route | 1840 | 1840 | 0 | 0 | 0 | 0 | - | - |
| 171 | route_DM8 | route | 1798 | 1798 | 0 | 0 | 0 | 0 | - | - |
| 172 | route_STUNT1 | route | 2952 | 2952 | 0 | 0 | 0 | 0 | 2 (2) | - |
| 173 | route_STUNT2 | route | 4990 | 4990 | 0 | 0 | 0 | 0 | - | - |
| 174 | route_STUNT3 | route | 2044 | 2044 | 0 | 0 | 0 | 0 | - | - |
| 175 | route_STUNT4 | route | 2362 | 2362 | 0 | 0 | 0 | 0 | - | - |
| 176 | route_OBSTACLE1 | route | 1218 | 1218 | 0 | 0 | 0 | 0 | 1 (1) | - |
| 177 | route_back_TRACK1 | route | 28758 | 28758 | 0 | 0 | 0 | 7 | - | - |
| 178 | route_back_TRACK2 | route | 39108 | 39108 | 0 | 0 | 0 | 6 | - | - |
| 179 | route_back_TRACK3 | route | 39224 | 39224 | 0 | 0 | 0 | 7 | - | - |
| 180 | route_back_TRACK4 | route | 39672 | 39672 | 0 | 0 | 0 | 8 | - | - |
| 181 | route_back_TRACK5 | route | 35828 | 35828 | 0 | 0 | 0 | 5 | - | - |
| 182 | route_back_TRACK6 | route | 55828 | 55828 | 0 | 0 | 0 | 5 | - | - |

## Left

- Heap-move relocation (`res_slot_fixup` with `first = 0`): it only runs for movable blocks (slot kind 1), and the only
  movable resources in the 22 sessions are the font metrics, which have no fix-up. A movable OBJS block is never requested; the
  native form would relocate by re-registering the address; not implemented.
- Packed lists kept as byte runs: road vertex-index and poly lists (705,575 bytes), song event streams (898,620 bytes), the
  string text, the ADPCM sample pool (never resident). Their structure is documented in `references/`; typing them is
  a separate piece.
- The data sections of the images (boot data, `data_8010FD80`, the overlay data: the game's initialised tables, strings and
  start-of-game state, about 100 KB): only the resource directory is typed. The rest belongs with the state map's work.
- The Controller Pak file system (libultra PFS notes and pages) is not parsed: the profile and ghost loaders take the bytes of
  one note. A ghost note from a real pak is only exercised through the synthetic differential, since the 22 sessions never
  load a saved ghost.
- Code images (the game image, overlays A and B): code is not shipped and has no native form.
- An N64 address allocator for new loads (the sessions give the loaders the game's own addresses): the core lane's.
- Route section byte (+8) and the sample directory's engine state are reproduced only as described above.
