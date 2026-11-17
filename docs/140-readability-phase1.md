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
