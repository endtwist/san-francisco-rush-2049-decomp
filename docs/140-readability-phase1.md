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
