# 140 — readability refactor, phase 1: syntax, comment paths, names

Plan: docs/121 sec. 5 phase 1. Tools: docs/131 (rewriter), docs/132 (function names), docs/129 (gates), docs/138 (single
tree). Every step is proven identical to the commit before it: G-obj for object code, G-ram for RDRAM, and the whole-game
gates. Checkpoint 1 is syntax and comments; checkpoint 2 is names.

## 1. Checkpoint 1: syntax and comment paths

### 1.1 What ran

| step | tool | result |
|---|---|---|
| syntax passes | `tools/refactor/run.py --gate` (passes `stmtexpr,casts,parens,hexfloat`, object compare per file) on a scratch copy of `game/` | 1,860 `.c` files: 1,523 rewritten, 327 unchanged, 10 not parsed |
| stmtexpr skipped | the gate drops pass c, file by file, where it changes the object code | the same 18 files as docs/131 sec. 7.1, now at their `game/` paths (below) |
| comment paths | `tools/refactor/fix_comment_paths.py` | 2,127 lines named `gamecore/...` in `game/**/*.[ch]`; 2,122 fixed, 5 left (below) |
| evidence | `tools/refactor/carry_evidence.py` | 1,320 re-stamps, 0 refused (sec. 2) |

Files rewritten: 1,523. Characters in the `.c` files 12,685,943 -> 11,783,699 (-7.1 %); `((` 139,790 -> 17,035;
`(u32)(` 64,882 -> 10,531; hex float literals 2,885 -> 1 (inside a comment); `({ u32 _t` statement expressions
2,609 -> 1,446 (value-used increments, addresses that contain a load, the 18 skipped files). Line counts do not change.

Files the parser could not read (they include headers from outside the repo; unchanged): `physics/tools/wall_dumps.c`,
`tests/oracle/coverage/1/tools/emu/{cov1cap,cov1input,cov1nullvideo,m64cov,m64covinput}.c`,
`tests/oracle/coverage/2/capture/{m64cov,m64covin}.c`, `tests/oracle/coverage/3/tools/emu/{m64c,m64fakeinput}.c`.

The 18 files that keep `casts,parens,hexfloat` without `stmtexpr` (owner decision 2026-11-15; handled in phase 2 under
G-ram): `audio/{audio_channel_setup,audio_effect_setup,camera_target_track,entity_flags_apply,func_80092278,high_scores_display}.c`,
`audio/musyx/{func_8001671C,func_8001D944,func_8001DA74}.c`, `inflate/{car_crash_detect,car_crash_response,car_spawn_at_checkpoint,func_800A9054,func_800A9710}.c`,
`memory/func_80091FBC.c`, `modes/championship_standings.c`, `race/{func_800D1AB0,race_drone_catchup}.c`.

Headers (`.h`) are not rewritten (the rewriter parses `.c` units); their comment paths are fixed.

### 1.2 Comment paths: `fix_comment_paths.py`

A C scanner finds the spans of `/* */` and `//` comments (string and character literals and preprocessor lines are
skipped) and only those spans are rewritten, so code and string literals cannot change; line numbers cannot move. Checked
independently: with comments blanked, every `.c` and `.h` under `game/` equals the rewriter's output (1,910 files, 0
differences outside comments). Resolution of `gamecore/<path>`, first match wins:

1. `layout_map.tsv` through `repoint.py` (653 paths: tracked files, directories that moved whole, globs);
2. a per-function path (`ported/gen/<g>/f.c`, `ported/overrides/f.c`, `wave2/<b>/{gen,overrides,unvalidated}/f.c`):
   the file of that name in `game/` (1,418 paths; all names unique);
3. a porting-era directory with no single successor (`ported/overrides/`, `ported/hand/`, `wave2/<b>`, ...): the
   comment's own directory for the per-function directories, `tests/oracle_<b>` for a batch, `runtime` for `ported/rt` (68).

Left: 5 lines in string literals (`gc_test_summary("gamecore/input")` and the like: labels the suites print; never touched).
Fixed by hand because the tool's pattern ignores a flag prefix: 1 (`-Igamecore/ported/rt`), and 8 old-layout paths that
had no `gamecore/` in front (`ported/overrides/sign_extend_call.c`, `ported/test/ipa_maps.txt`, ...). The batch labels
`batch: wave2/loop` in the generated headers are provenance, not paths, and stay.

## 2. Evidence follows source only where G-obj proves it: `carry_evidence.py`

The mutation archives (`tools/port/data/mutation/*.json`: `src`, `src_sha` per function) and `hand_x.tsv`
(`body_sha256` per function body) are tied to source text: a rewritten file makes its entries stale and the function
drops from V3 (`tools/port/report.py` counts an entry only while the hash matches; `engine_rpm_calc`, docs/138).

Rule: evidence carries to a rewritten file only when G-obj proves its object code identical (checkpoint 1) or identical
modulo the rename map (checkpoint 2). `carry_evidence.py --proof gobj.json --base-rev REV [--apply]` reads a
`gobj.py --json` result and, per archive entry whose file changed since the base revision:

- clears the file only if it is a production unit of the proof and every compile pair of the unit is SAME;
- leaves an entry that was already stale at the base (carrying it would launder it; there were 0);
- refuses a changed file G-obj did not clear (different, error, unchecked, not a unit): its entries stay stale and the
  tool exits 1 listing them.

Every decision is logged (`tools/refactor/carry/cp1_restamps.tsv`: part, function, old and new path and hash, decision,
proof id), and the proof's unit table is kept next to it (`cp1_gobj_units.tsv`). Negative control: with the proof edited
so that `race/race.c` is DIFF and `math/math_utility.c` missing, the tool refuses 6 entries and exits 1.
Checkpoint 1: 1,320 re-stamps (wave1 741, wave2-musyx 378, wave2-loop 60, wave2-vehicle 52, wave2-world 47, wave2-ui 37,
hand_x 5), 0 refused, 0 stale at base.

## 3. Checkpoint 1 acceptance

Baseline = main at f3d021aa.

| | result |
|---|---|
| A1 `game/run_all.sh -j 5` | 21 pass, 0 fail, 2 skip (ai: no test.sh; track: legacy dumps absent); 447 s; skipped case lines: vehicle 108, world 282, all other suites 0 |
| A2 | regcheck 1525 registry entries, 250 hand entries, 0 errors; `voidret.py` 0 unreviewed |
| A3 | `hwonly.py scan` 845 rows in 133 functions; `hwonly.tsv` byte-identical to the committed file |
| A4 | `levels.tsv`, `evidence.tsv`, `shipped.tsv`, `dispatch.tsv`, `reachmap.md` byte-identical to the baseline after the whole pipeline (so every class by address is unchanged); `reachmap.py report` 1664 / 1664 (V3 1391 with 109 HWONLY, NOMUT 120, NOOUT 7, EMPTY 7, REPLACED 139); `shipped.sh` PASS, the same 14 reviewed findings (8 INSIDE, 6 WRAPPER) |
| A5 | playthrough gate 6/6, `run --modes` PASS, `no_rom.sh --strict` PASS (51,833 accesses, 0 ROM opens), `pak.sh` PASS; Mac `build.sh` and `app_selftest.sh` ALL PASS (1,681 objects) |
| A6 | `gate.sh`: G-ram 22 of 22 sessions identical every field (140,876 fields); G-obj: 1,817 compile pairs identical, 0 different, 0 compile errors, 95 unchecked (units no production build compiles: 63 unshipped MusyX drafts and 32 test drivers that do not compile alone; each rewritten one was object-compared by the rewriter's own gate with its own command) |

## 4. Checkpoint 2: the function names (docs/132 applied)

### 4.1 Lookup: old name -> new name

`tools/refactor/function_names.tsv` is the key (columns `image addr current proposed`; the address never changes). Old docs
(0xx-139), the lane tables and the archived reports keep the names of their day: to read one, look the old name up in
`current` (or in `tools/refactor/function_names_aliases.tsv`, the other names the ledgers gave an address). Old paths: `layout_map.tsv`
gives the path at the layout move, `tools/refactor/layout_rename.tsv` the file's new name (935 rows);
`layout.py` / `repoint.py` chain the two, so `ported/gen/render/set_catchup.c` still resolves.

### 4.2 What was applied

| | |
|---|---|
| table | 1,071 rows with a proposed name (every confidence), 47 blanks stay; check_function_names.py clean; plus 1 forced row (4.4) |
| chained renames | the 24 of docs/132 (`__isnan`/`__isinf`, `osSendMesg`/`osJamMesg`, ...), applied in one pass; tested on `tests/cases/swap.c` (exchange and a -> b -> c) and refused on a real collision (`collide.c`) |
| C identifiers | the rewriter's rename pass (`pp_<name>`, `pp_info_<name>`, `pp_thunk_<name>`, and the hand functions `fe_car_803...`): 1,006 files, 10,319 occurrences |
| name strings | 1,004 kinds / 5,652 registry strings (pp_call debug names, `PPPortInfo`/`INFO`/`HI` names, shim tables), 7 `E()` registrations; the list is `tools/refactor/carry/cp2_name_strings.tsv` |
| comments, data, scripts | placeholder names (`func_XXXXXXXX`, `fe_car_...`) and `pp_` forms in comments (795 kinds); every name in the data (case files, manifests, build lists, evidence data: 244 files); quoted names in 33 scripts |
| files | 935 function files renamed (git mv); 6 got a `_generated` suffix because the hand file of that name is the production port (`crash/crash_detect.c`, `ai/ai_drive.c`, `ai_path_nearest`, `ai_path_search`, `ai_steer_target`, `race/race_countdown.c`): `crash_detect_generated.c`, `ai_drive_generated.c`, ... Objects are named by file basename in the libraries, so the name had to be free in the whole tree |
| layout data | `layout_rename.tsv` (second map) + `layout.py` chain; `ports.mk`, `sources.mk`, `manifest.tsv` and the test lists carry the new paths |
| evidence | `carry_evidence.py --names`: 1,202 re-stamps under the rename proof (wave1 632, wave2-musyx 365, loop 59, vehicle 52, world 46, ui 37, hand_x 11), 0 refused; archive keys, logged text, `equivalent_manual.tsv`, `names.tsv`/`functable.json` (only the evidence name; their symbol keys stay) follow; `plan/inventory/functions.csv` (the ledger-name source) and `lane_evidence.py` (names of the history tables, by address) follow |

How names reach the registry data: the ledgers are regenerated from the build (`dispatch.tsv`) and from the inventory; the data inputs
keyed by name were rewritten by this step; `levels.tsv` after the whole pipeline equals the checkpoint-1 file with the name
column replaced by address (the only other differences are 21 `level_source` texts that quote renamed functions, e.g. `inside osSpTaskLoad`).

### 4.3 Rules the tool follows (and why)

- A string next to a ROM address is decided by the ADDRESS, not the old text: the shipped boot code already carried the
  corrected libultra names (`E(osJamMesg, 0x80007440u, ...)`) while the ledgers carry the decomp's, so name-keyed replacement
  would have undone them. A name that is both an old and a new name (the 24) is resolved by the address on its line; without one
  it is left and listed (comments and prose of the history files).
- Strings that are not names of that function are never changed: test targets (`"phase_a"`, `"layers"`), fixtures and scenario labels next to an
  address stay (a first version changed them and the physics, race and frontend suites caught it). The call debug labels
  (`pp_call_i(0x800CC3C0u, "ii", "heap_alloc", ...)`) take the new name of the callee's address; those whose old label named another function
  are listed as `registry-forced` (131 kinds, 274 sites in `cp2_name_strings.tsv`; each is a callee name).
- `game/race/test`: `countdown` is a test-local target there (0x800FBF2C), not the ledger's `countdown` (0x800FBF88): kept.
- Decomp paths (`SFRush2049-decomp/src/blob/<name>.c`) are not ours and keep their names.

String literals changed that are not function names: none. Every changed string is a function name (an old name, an alias of the same address,
or a callee label at that address); the list is `cp2_name_strings.tsv`, and G-obj accepts no other `__cstring` difference.

### 4.4 Found while applying, and decided

- `set_catchup`: the table names 0x800DE860 `set_catchup`, but a dead function (0x800A2CE4, docs/083 class a, compiled and registered) carries that
  name, so both would be `pp_set_catchup`. The dead function became `set_catchup_800A2CE4` (`function_names_extra.tsv`). **For review.**
- `fe_attract_anim` (the hand C function of fe10_attract.c, 0x800C0AC0): its new name `anim_object_update` is a global of `race/anim_path.c` (the second hand port of the
  same function), so the C identifier stays; its registration name did change. **For review.**
- Rewriter: the rename pass applied its map once per fixed-point round, which breaks exchanges and chains (it is a one-shot map now); rules are indexed by
  name (the 3,200-row map runs over the whole tree in 5 s).
- `tools/port/data/{names.tsv,functable.json}` are keyed by the decomp symbol (docs/059 sec. 14.2; `rename.py --check` enforces it): only their `name` follows.

### 4.5 Not renamed

- The 47 blank rows (no supported name), by subsystem (directory of the production file):
  ai 4 (0x800D6E7C `drone_collision_avoid`, 0x800D71D0 `drone_pathfind_main`, 0x800D8154, 0x800D9058); audio 5 (0x80014CF4, 0x80014D14, 0x80023710, 0x800BF01C, 0x800D6E00);
  camera 2 (0x800F8E90, 0x800FAEE4); frontend 6 (0x800DCCE0, 0x800DCD58, 0x800DD0C0, 0x800DD45C, 0x800FC9F8, 0x8010E8B4); hud 1 (0x8010B9C8); input 1 (0x800D52CC);
  math 2 (0x8008C544, 0x800FD7E8 `random_seed_init`); memory 4 (0x80092D80, 0x800B0580, 0x8010FC60, 0x8010FC70);
  objects 8 (0x800CD748 `object_data_allocate`, 0x8010D680, 0x8010D85C, 0x8010DAF8, 0x8010DBB8, 0x8010DF90, 0x8010E694, 0x8010E828); physics 1 (0x800B90F8);
  render 10 (0x8008B640, 0x8008C874, 0x80092B80, 0x80092BC8, 0x800966D8, 0x800A79B8, 0x800ABB58, 0x800AC8D4, 0x800B08FC, 0x800DDFAC `display_settings`); track 3 (0x800B9284, 0x800C4078, 0x800C4C9C).
- The two exceptions of 4.4 (C identifier of `fe_attract_anim`, the dead `set_catchup` extra row).
- Names in comments that are plain words (`countdown`, `draw_text`, the 24 chained names without an address): comments and the history docs are not rewritten.
- `tools/plan`, `tools/port2`, `tools/harvest` (porting-era inputs and generators), the archived `reports/` under `tests/oracle/coverage`, and `docs/`.
- Test-local target tables and fixture file names.

### 4.6 Checkpoint 2 acceptance

Base: checkpoint 1 (2cf408ab).

| | result |
|---|---|
| A1 | 21 pass, 0 fail, 2 skip (443 s); skipped case lines vehicle 108, world 282, all others 0 |
| A2 | regcheck 1525 / 250 entries, 0 errors; `voidret.py` 0 unreviewed |
| A3 | `hwonly.py scan` 845 rows in 133 functions, the same keys |
| A4 | `reachmap.py report` 1664 / 1664 (V3 1391 with 109 HWONLY, NOMUT 120, NOOUT 7, EMPTY 7, REPLACED 139); `shipped.sh` PASS, the same 14 reviewed findings; `levels.tsv` equals checkpoint 1 by (image, address) except the names (renamed) and 21 `level_source` texts |
| A5 | playthrough 6/6, `run --modes`, `no_rom.sh --strict`, `pak.sh` PASS; Mac `build.sh` and `app_selftest.sh` ALL PASS |
| A6 | G-ram 22 of 22 sessions identical every field (140,876 fields). G-obj with the rename maps: 1,769 compile pairs identical, 0 different, 0 compile errors, 48 unchecked (no production build compiles them): `.text` and data identical with symbol names mapped (`cp2_symbol_renames.tsv`, 6,592 names incl. compiler-derived `.cold.N`, `l_switch.table.<name>`), and `__cstring` equal modulo exactly the pairs of `cp2_string_renames.tsv` (1,138) |

`gobj.py --path-renames` pairs renamed units, `--string-renames` allows the string pairs, `--renames` pairs symbols (applied to the base side only, so
an exchange is not undone). References to string literals are compared by their content.

## 5. Checkpoint 3: the last `func_XXXXXXXX` names

Owner approved 2026-11-17. Baseline = main at 4741f340. Every live function that still carried a placeholder or a wrong name
now has a descriptive lower_snake_case name; `find game -name 'func_*.c'` is empty and no C identifier of `game/` contains
`func_XXXXXXXX` any more (strings and comments are listed in 5.4).

### 5.1 What was named

| | |
|---|---|
| live blanks of `function_names.tsv` | 42 (the rows lane D left blank, docs/132: placeholder `func_XXXXXXXX`); filled in the table with source, confidence, summary, evidence |
| live blanks with a wrong name | 5 (`drone_collision_avoid`, `drone_pathfind_main`, `object_data_allocate`, `display_settings`, `random_seed_init`: the code showed they do something else, kind misnomer); filled too |
| dead functions that live code still carries | 34 (never-entered ROM functions, docs/083 class a, that the ports keep as file-local static copies `pp_func_XXXXXXXX`, or as a file: `math/func_8008B2B4.c`, `libc/func_800A5560.c`); rows in `function_names_extra.tsv` |
| stale ledger name | 1: 0x800AD4C8 `race_frame_edge_near` (levels.tsv and the hand port had the name; the static copy in `input/input_process_controller.c` was still `pp_func_800AD4C8`) |
| C identifier | `fe_attract_anim` (0x800C0AC0, `frontend/fe10_attract.c`) -> `anim_object_update`: the duplicate that held the name is gone (docs/141) |

Method of docs/140 sec. 4, applied to these rows only. `apply_names.py` takes `APPLY_NAMES_ROWS=FILE` (a table of the rows to apply): a second
pass over the whole table would swap back the chained renames of sec. 4 (`osSendMesg` / `osJamMesg` ...), so the pass reads only the 83
new rows (and, with the file, `files` appends to `layout_rename.tsv` instead of rewriting it). Order: `rules` -> rewriter rename pass on a
scratch copy of `game/` (102 files; identifiers `pp_`, `pp_info_`, `pp_thunk_` and the hand function) -> `c` (name strings and comments: 140 files)
-> `data` (93 files) and `text` (9) -> `symkeyed` -> `files` (49 files renamed, rows added to `layout_rename.tsv`, no `_generated` suffix needed) ->
`carry_evidence.py --names` (124 re-stamps, 0 refused; archives must be re-stamped from their base paths, so the mutation archives are not
passed through `data`). Maps of this checkpoint: `tools/refactor/carry/cp3_*` (identifier rules, symbol renames incl. `l_switch.table.<name>`,
string renames, path renames, name-string report, re-stamp log, G-obj unit table).

Names follow the vocabulary of the neighbours: `prompt_box_*` (the per-player message boxes of `pak_error_box` 0x800DE20C and
`control_settings`), `mainui_*` (the 12-column name board of `fe10_mainui.c`), `audio_options_*`, `track_prop_*` / `target_*` (the object
descriptor table 0x80117530), `scene_node_*`, `car_*`, `heap_*`, `profile_option_*_{get,set}` (the three field blocks of the profile at +100 / +116 / +136).
Where the exact purpose is not known the name says what the code does (`record_set_flag_8000`, `scene_node_fields_1a_1c_set`,
`model_record_f10_get`, `synth_mcmd_set_flag_40000`, the empty hooks `*_noop`); confidence `low` only for `track_point_list_advance` and
`car_path_point_from_section`. From rushtherock (names only, behaviour compared): `interp` (0x800E2CC0, `game/drivetra.c`: same arguments
and result); `rand` / `rand_r` are the libc recurrence (rushtherock `LIB/fmath.c` `Random` calls `rand() & 0x7FFF`).

### 5.2 Live functions (47)

| address | old | new | what it does |
|---|---|---|---|
| 0x80014CF4 | `func_80014CF4` | `hw_data_init_noop` | empty function (jr ra; nop), the hardware hook dataInit calls before it clears the data tables |
| 0x80014D14 | `func_80014D14` | `hw_voices_update_done_noop` | empty function (jr ra; nop), the hardware hook synth_voices_update calls after the last voice |
| 0x80023710 | `func_80023710` | `synth_mcmd_set_flag_40000` | SoundMacro handler for opcode 0x35: ORs 0x40000 into the voice flag word at +0x24 (no reader of that flag found) |
| 0x8008B640 | `func_8008B640` | `scene_node_orient_place` | scene node idx: builds the 3x3 orientation from direction (x,y,z) through vector_normalize_length, then stores ... |
| 0x8008C544 | `func_8008C544` | `vec3_mul_mat3_signed` | out = v * M with the sign of the row-0 / column-0 terms flipped (out0 = v0*m0 - v1*m3 - v2*m6, out1 = -v0*m1 + v1*m4 ... |
| 0x8008C874 | `func_8008C874` | `record_set_flag_8000` | ORs 0x8000 into the u16 at +2 of a record |
| 0x80092B80 | `func_80092B80` | `car_model_texture_get` | returns the u16 texture id of car player: table 0x801427C0[player*3], or the fixed entry 0x801428FA when kind == 13 |
| 0x80092BC8 | `func_80092BC8` | `scene_node_color2_set` | stores the 32-bit value at *src in scene node idx +0x40 (second colour word; scene_node_color_set 0x8008E06C writes ... |
| 0x80092D80 | `func_80092D80` | `res_slot_loaded_get` | returns resource slot idx byte +3 when the slot has data (+12) and is loaded (+1), else 0 |
| 0x800966D8 | `func_800966D8` | `dl_vtx_records_mark` | walks the 16-byte vertex records of a G_VTX block (continuation bit 0x8000 at +6), marks each 0x4000 once and, with ... |
| 0x800A79B8 | `func_800A79B8` | `scene_node_fields_1a_1c_set` | stores s16 +0x1A and u32 +0x1C of scene node idx (68-byte record 0x8012E700) |
| 0x800ABB58 | `func_800ABB58` | `model_record_f10_get` | returns f32 +0x10 of the 88-byte model record for a model id (group id>>10 in tables 0x801161F4, index id&1023); 0 ... |
| 0x800AC8D4 | `func_800AC8D4` | `car_part_slots_init` | per car (0x80152818+i*952): installs the five slot callbacks 0x8008BD9C..0x8008B964 with the model ids of record ... |
| 0x800B0580 | `func_800B0580` | `poly_pool_reset` | frees every node of pool 0x80155220 (data released with poly_record_free), re-initialises it (100 x 36 B at ... |
| 0x800B08FC | `func_800B08FC` | `car_anim_slot_init` | per car slot idx (car+704+idx*24): installs callback 0x80091874 (entity_anim_texture) and a model instance ... |
| 0x800B90F8 | `func_800B90F8` | `player_xform_table_clear` | zeroes the s32 table 0x80124FD0 (one transform pointer per human player, count s16 0x80151AD0) |
| 0x800B9284 | `func_800B9284` | `track_point_list_advance` | advances a per-track rotating index 0x801613D0 (track 0..5, +6 with 0x80152570) modulo count 0x80117408 and loads s16 ... |
| 0x800BF01C | `func_800BF01C` | `voice_slot_hook_noop` | empty function (jr ra; nop) called with a voice slot (Entity.cam) under the audio lock |
| 0x800C4078 | `func_800C4078` | `car_path_point_from_section` | sets car+826 from the path section table 0x80151D18, indexed by car+828 and a per-player value |
| 0x800C4C9C | `func_800C4C9C` | `car_route_marker_init` | initialises the per-car timed route record (car+0xEC+552): value 20.0, 0.0, time = clock 0x801543CC, point argument, ... |
| 0x800CD748 | `object_data_allocate` | `pak_note_block_checksum_update` | recomputes the checksum (word at +0x6F4) of the 72 bytes after it in the 76-byte profile block of a pak handle and ... |
| 0x800D52CC | `func_800D52CC` | `node_hook_noop` | empty function (jr ra; nop) taking a node argument |
| 0x800D6E00 | `func_800D6E00` | `snd_cmd_music_fade_post` | posts sound-thread command 11 (music node kind 4 with the argument as value, handled by gfx_setup_e700 0x800954A8) ... |
| 0x800D6E7C | `drone_collision_avoid` | `audio_options_layout_measure` | audio options screen: measures the row texts (widths via text_width, line height) and stores the box x / width / ... |
| 0x800D71D0 | `drone_pathfind_main` | `audio_options_setup` | audio options screen setup: layout (0x800D6E7C), scene nodes for the 0x801102B4 records, textures, matrices, ... |
| 0x800D8154 | `func_800D8154` | `mainui_column_enabled` | returns 0 when the board column is 8, else 1 |
| 0x800D9058 | `func_800D9058` | `mainui_ncols_update` | under the UI lock sets the visible column count 0x8014A10A (ncols) from the layout height table (height - 24) / 16, ... |
| 0x800DCCE0 | `func_800DCCE0` | `prompt_box_mark_done` | marks prompt box slot (player, i) of 0x80153FD8 done (byte 0 = 1), calling 0x800B5FC4 first when its flags & 7 |
| 0x800DCD58 | `func_800DCD58` | `prompt_box_toggle_enable` | toggles the enabled byte (+1) of prompt box slot (player, i) when its flags & 0xC00, plays sound 37 and marks it done ... |
| 0x800DD0C0 | `func_800DD0C0` | `prompt_box_text_draw` | draws the text of prompt box slot (row, col) in its rectangle (heading line, plus two selector lines when the wide ... |
| 0x800DD45C | `func_800DD45C` | `prompt_box_mode_clear` | clears the mode word (+20) of the newest active prompt box slot of a player |
| 0x800DDFAC | `display_settings` | `prompt_box_open` | opens a prompt box slot for a player (0x80153FD8 + p*88: mode, deadline, saved ANY-enable and stick-dpad flags, ... |
| 0x800F8E90 | `func_800F8E90` | `view_vec_clear` | zeroes the 12-byte vector 0x801526A8[v] (a per-view camera vector also written by steady_move_cam) |
| 0x800FAEE4 | `func_800FAEE4` | `view_float_tables_reset` | sets the 6 floats 0x80151510[] and the 6 floats 0x801515D8[] to 1.0 |
| 0x800FC9F8 | `func_800FC9F8` | `screen_point_lists_scroll` | scrolls the four point lists 0x80114628[] by per-list velocities (0x80114264, per player count) and wraps points past ... |
| 0x800FD7E8 | `random_seed_init` | `player_record_activate` | (player, force): marks the player record 0x8014A118[p] (76 bytes) active, copies the profile pointer and slot data ... |
| 0x8010B9C8 | `func_8010B9C8` | `pause_confirm_draw` | blit callback for pause panel kinds >= 7 (confirm): shows/hides itself, draws the heading (text +0x360) and the two ... |
| 0x8010D680 | `func_8010D680` | `track_prop_car_match_update` | object callback (handle, on): off -> free the effect node; else, when the node is shown, picks a car index by type ... |
| 0x8010D85C | `func_8010D85C` | `track_prop_sound_init` | object init callback: loads the sound bank chosen by the model name (BLU / GRN / other), stores it as the entity ... |
| 0x8010DAF8 | `func_8010DAF8` | `target_hit_stationary_start` | target hit: state 12, visual node on list 0x801391F0, hit sound (no motion) |
| 0x8010DBB8 | `func_8010DBB8` | `target_hit_turn_start` | target hit: state 7, visual node on list 0x801391F0, turns the target by pi (mat3_rotate_y) when the car velocity ... |
| 0x8010DF90 | `func_8010DF90` | `target_pickup_collect` | per-car pickup hit: hides the pickup nodes for that car, clears the car bit in the pickup mask (+72), flags the ... |
| 0x8010E694 | `func_8010E694` | `object_rotate_by_velocity_update` | object callback: off -> free the effect node; else rotates the model matrix by the angle vector (+108) times the ... |
| 0x8010E828 | `func_8010E828` | `object_rotate_countdown_update` | object callback: while the counter (+90) is non-zero rotates the matrix by the angle vector (+108) and decrements it; ... |
| 0x8010E8B4 | `func_8010E8B4` | `notice_box_create_once` | blit callback: once (flag 0x8011AD38) creates the notice boxes from the pad state 0x80156CF0 (connected byte of the ... |
| 0x8010FC60 | `func_8010FC60` | `audio_frame_callback_set` | stores the argument in the audio-thread callback word 0x8011EAA8 (cb_frame) and returns 0 |
| 0x8010FC70 | `func_8010FC70` | `audio_frame_callback_clear` | clears the audio-thread callback word 0x8011EAA8 (cb_frame) |

### 5.3 Dead functions and the ledger row (35)

| address | old | new | what it does |
|---|---|---|---|
| 0x8008A6FC | `func_8008A6FC` | `pak_lock_init` | sets 0x8011194C, creates the one-message queue 0x801497D0 and posts the token |
| 0x8008A774 | `func_8008A774` | `pak_lock_release` | posts the token to the queue 0x801497D0 |
| 0x8008B2B4 | `func_8008B2B4` | `rand` | LCG on 0x8011735C (seed*1103515245 + 12345), returns (seed >> 16) & 0x7FFF |
| 0x8008B3F4 | `func_8008B3F4` | `inv_sqrt_clamped` | 1 / sqrtf(value) with value clamped below at 0.0001 |
| 0x8008E098 | `func_8008E098` | `vec3_length_xyz` | sqrtf(x*x + y*y + z*z) of three scalars |
| 0x80095198 | `func_80095198` | `clock_deadline_passed` | with deadline = x + delta (minus 14400 when the clock 0x80152748 is below x), returns deadline < clock |
| 0x80095CF4 | `func_80095CF4` | `heap_lock_take` | osRecvMesg (blocking) on the heap lock queue 0x80152770 |
| 0x80095CFC | `func_80095CFC` | `heap_lock_release` | osSendMesg on the heap lock queue 0x80152770 |
| 0x800960CC | `func_800960CC` | `heap_free_with_lock` | takes the heap lock, heap_free(address, 0), releases it (the same body as heap_free_locked at 0x800960D4) |
| 0x80097468 | `func_80097468` | `heap_resolve_arg` | returns the heap argument, or the default heap 0x801527C8 when it is 0 |
| 0x800986DC | `func_800986DC` | `clock_elapsed_scaled` | (clock 0x80152748 - arg0, plus 14400 when the clock is below arg0) / arg1 |
| 0x800A370C | `func_800A370C` | `list_head_clear` | clears the +4, +8 and +12 words of a list head |
| 0x800A44E8 | `func_800A44E8` | `list_head_init` | sets the two bytes (+0, +1) of a list head and clears it (list_head_clear) |
| 0x800A51D8 | `func_800A51D8` | `heap_resolve_arg_compact` | returns the heap argument, or the default heap 0x801527C8 when it is 0 |
| 0x800A5560 | `func_800A5560` | `fill_color_set` | stores the 16-bit colour twice in the packed fill word 0x80124FC8 |
| 0x800AB7D0 | `func_800AB7D0` | `sound_node_state_assign` | assigns the node state pointer from the per-category pool 0x80150E98 / 0x80118DDC (element size table 0x80117510) ... |
| 0x800AC660 | `func_800AC660` | `scene_node_flags_get` | returns the flag word (+0) of scene node id |
| 0x800AD4C8 | `func_800AD4C8` | `race_frame_edge_near` | the live function already carries this name in levels.tsv and the hand port; its static copy in ... |
| 0x800AFB30 | `func_800AFB30` | `skid_mark_alloc` | allocates a skid effect object (obj_pool_alloc on pool 0x80155220), evicting the object farthest from the view when ... |
| 0x800AFD54 | `func_800AFD54` | `skid_tire_update` | per tire, extends the current skid segment (skid_quad_init, midpoint store, skid_segment_update) when the wheel has ... |
| 0x800B0F60 | `func_800B0F60` | `scene_node_sound_set` | stores the descriptor word in scene node id +56 (Ent.sound) |
| 0x800B4720 | `func_800B4720` | `profile_option_primary_set` | stores an option byte for selectors 23, 28-30, 37-40 in the profile block at +100 and refreshes its checksum |
| 0x800B4728 | `func_800B4728` | `profile_option_secondary_set` | stores an option byte for selectors 23, 28-30, 32-35 in the profile block at +116 and refreshes its checksum |
| 0x800B4730 | `func_800B4730` | `profile_option_fallback_set` | stores an option byte for selectors 23, 28-30 in the profile block at +136 and refreshes its checksum |
| 0x800B4AE8 | `func_800B4AE8` | `profile_option_primary_get` | reads the option byte of selectors 23, 28-30, 37-40 from the profile block at +100 |
| 0x800B4AF0 | `func_800B4AF0` | `profile_option_secondary_get` | reads the option byte of selectors 23, 28-30, 32-36 from the profile block at +116 |
| 0x800B4AF8 | `func_800B4AF8` | `profile_option_fallback_get` | reads the option byte of selectors 23, 28-30 from the profile block at +136 |
| 0x800BAF90 | `func_800BAF90` | `heap_free_bytes_sum` | sums the sizes of the unused blocks of a heap |
| 0x800BDEB0 | `func_800BDEB0` | `text_gap_get` | returns the s8 at 0x80149B70 (the text spacing byte the text routines read) |
| 0x800C15FC | `func_800C15FC` | `scene_node_model_id_set` | stores a u16 in scene node slot +0x14 (model id) |
| 0x800D0A1C | `func_800D0A1C` | `traction_type_factor_get` | returns f32 0x8011121C[traction type] (stored as rolling resistance) |
| 0x800D50E4 | `func_800D50E4` | `rand_r` | the rand() LCG on a caller-supplied seed word (*seed*1103515245 + 12345), returns (seed >> 16) & 0x7FFF |
| 0x800E2CC0 | `func_800E2CC0` | `interp` | a + (b - a) * rem / total as s16 |
| 0x800E6AE8 | `func_800E6AE8` | `car_manual_gear_update` | manual transmission: reverse / down / up gear from the mapped pad buttons (gear +1840, -1, 1, up to 4), unless auto ... |
| 0x800E7D04 | `func_800E7D04` | `heap_region_init` | sets the default heap 0x801527C8 to the 32-byte aligned arena at 0x8017A640 with end = RAM top (0x80000318), and ... |

### 5.4 Not renamed (exceptions)

- Debug-label strings: 113 string literals in 47 files (`pp_call*(0xADDR, "sig", "func_XXXXXXXX", ...)`, `CV(...)`, the `ovl1_func_XXXXXXXX` labels of `frontend/fe10_ptpg.c`) name
  66 live functions whose name in the ledgers is already right (`osRecvMesg`, `viEnableAccum`, `race_frame_human_visibility`, ...), because docs/132 never had a row for
  them. They are labels in a call trace, not identifiers; the registry name of every address is correct. Fixing them needs one `ledger` row per address and a G-obj string map; not done here.
- `frontend/fe_ext.c` labels `"fe_post_state_a"` for 0x800FC9F8 (a front-end local label, not a registry name), and the test-local targets `attract`, `anim`, `edge_near`.
- The battle overlay's call wrappers `ext_<ROM address>` (35 `static inline` wrappers in `battle/src/bx_ext.h`; their ROM address is the dispatch key, the callee names are in the ledgers).
- Comments, docs, `tools/plan`, `tools/port2`, `tools/harvest`, the archived `reports/` (as in 4.5): the decomp paths `SFRush2049-decomp/src/blob/func_XXXXXXXX.c` keep their names.
- `tools/port/report.py` finds the `subsystem` column of `evidence.tsv` by function name in porting-era files (`tools/port2/triage.json`): six of the renamed rows now say `unknown` there (the same effect as the 660 rows of 4.2); no class depends on it.

### 5.5 Acceptance

Baseline: main at 4741f340. Build directories fresh.

| | result |
|---|---|
| A1 `game/run_all.sh -j 5` | 21 pass, 0 fail, 2 skip (441 s); skipped case lines: vehicle 84, world 282, all others 0 |
| A2 | regcheck 1172 registry entries, 240 hand entries, 0 errors; `voidret.py` 926 void ports, 0 unreviewed |
| A3 | `hwonly.py scan` 824 rows in 128 functions; `hwonly.tsv` byte-identical to the baseline (the keys are the same) |
| A4 | `reachmap.py report` 1664 / 1664 (V3 1391 with 109 HWONLY, NOMUT 120, NOOUT 7, EMPTY 7, REPLACED 139); `shipped.sh` PASS, the same 14 reviewed findings; `levels.tsv`: 2132 rows both, 0 class changes, only the names of 81 rows differ; `dispatch.tsv`, `shipped*.tsv`, `reachmap.md`, `lane_evidence.tsv`, `replaced.tsv`, `dead.tsv` equal the baseline once the old names are mapped; `evidence.tsv` differs in the `subsystem` text of 6 rows (5.4). First pass of the pipeline without the re-stamps showed 43 functions at V2: the proof that the archives' hashes decide the class |
| A5 | playthrough 6/6, `run --modes` PASS (11 modes), `no_rom.sh --strict` PASS (51,833 accesses, 0 ROM opens), `pak.sh` PASS; Mac `build.sh` (1,328 objects) and `app_selftest.sh` ALL PASS |
| A6 | `gate.sh` with the maps of this checkpoint (`--all`): G-obj 1,418 compile pairs identical, 0 different, 0 compile errors, 7 unchecked (the validation registries and one test support file, which no build compiles alone: the same units as before); G-ram 22 of 22 sessions identical every field (140,876 fields) |
