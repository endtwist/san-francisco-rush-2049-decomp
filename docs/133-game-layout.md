# 133 — updated version, phase 1 step 1: the game/ tree by subsystem

Scope: docs/121 phase 1 step 1 (owner decision 2026-11-15, "just do step 1"): reorganise `game/` by subsystem
and drop the build-history split (one copy per function). **Files are moved, not merged** (merging one function
per file into modules stays in phase 4), and no function is renamed (that is the rewriter's later step). The only
content changes are include paths, build lists, and paths in comments and scripts. `gamecore/` is untouched; the
reference gets the same layout in its own lane afterwards, then `reference-v1` is re-tagged on the relaid-out
reference (owner decision; sec. 8 lists what that lane has to update).

## 1. Result

| | |
|---|---|
| layout | 28 top-level directories: 25 subsystems + `core/`, `runtime/` and `tests/` (sec. 2); no `ported/`, no `wave2/` |
| map | `tools/refactor/layout_map.tsv`: 2,587 rows, tree-relative (the same for `gamecore/` and `game/`): 470 same, 2,043 move, 61 delete, 5 generated, 8 dir |
| duplicates deleted | **61** files (sec. 3): 38 `gen/` or `overrides/` copies of a function whose other copy production compiles, 22 drafts of functions production runs from a hand port, 1 second draft that nothing compiles |
| generators | `game/` no longer runs `tools/port` / `tools/port2` to build: the merged registry, its source list, manifest and log, the hand-lane registration and the libgamecore source list are checked-in build files (sec. 4) |
| G-obj | `tools/refactor/gobj.py --base-rev 249d54e` (the tree before the move): **1769 of 1769 production compile pairs identical** (the count before the move: 1769 pairs over 1690 units; ported 1615, lib 130, runner 24 units), plus 17 changed non-production C files: 14 identical, 3 validation registries that only lost the entries of deleted duplicates (checked at source level). **PASS** |
| G-ram | gamecore/ vs game/: **22 / 22 sessions identical every field** (140,876 fields) |
| `tools/refactor/gate.sh` | **PASS** (phase 1: G-obj 47 s against the merge base d15493d, G-ram 168 s) |
| `game/run_all.sh -j 5` | **21 pass, 0 fail, 2 skip** (ai: no test.sh; track: legacy dumps absent), 542 s wall, fresh build dir; the same 23 suites as before the move (21 / 0 / 2) |
| runner from `game/` | playthrough gate **PASS** (6/6), `run --modes` **PASS**, `tools/gate/pak.sh` **PASS** |
| apps | Mac `GC_TREE=game ./build.sh`: builds and links `.gamecore-game/libgamecore_app.a` (1,681 objects, hand lanes as before); Windows: syntax-checked |
| reference | `gamecore/` unchanged (0 files); with the shared tools changed, gamecore's playthrough gate **PASS** and `run --modes` **PASS** |

## 2. The layout

```
game/
  ai/ audio/ battle/ boot/ camera/ cars/ crash/ debugmenu/ frontend/ hud/ inflate/ input/ libc/ libultra/
  math/ memory/ modes/ objects/ physics/ race/ render/ save/ track/ unlocks/     the subsystems
  audio/musyx/          the MusyX sound library (the static image's hw*/snd*/seq*/synth*/s3d* ...)
  <sub>/unshipped/      ported functions production does not run (validation-only; sec. 3)
  core/                 platform shim (unchanged)
  runtime/              the port runtime: pp_rt.h, pp_registry.c, the call machinery, pp_fallback_*, mipsi, the
                        oracle driver, survey; shims/ (host shims of libultra/libc callees, shims/gen); hand_adapters.c
                        (the hand-table machinery); the production port library's Makefile and its checked-in build
                        lists ports.mk, registry_prod.c, manifest.tsv, merge.log, hand_discovered.c
  tests/oracle/         the wave-1 port oracle suite (was ported/: test.sh, test/, coverage/, known_failures.txt,
                        STATUS.md, STUBS.md, stubs.sh, the validation lists sources.mk + registry.c + manifest.json)
  tests/oracle_<batch>/ the batch port oracle suites, batch = loop musyx ui vehicle world (was wave2/<batch>/:
                        Makefile, test.sh, case files, known_failures, STATUS.md, rt/, test/, registry, sources.mk)
  tests/oracle_all.sh   runs every batch suite (was wave2/test.sh)
  lib.mk                the sources of libgamecore.a (was the glob <sub>/*.c)
  Makefile CMakeLists.txt run_all.sh README.md
```

Counts (tracked files after the move; ports = ported functions, one per file):

| dir | files | ports | | dir | files | ports |
|---|---|---|---|---|---|---|
| ai | 23 | 18 | | math | 49 | 49 |
| audio (with musyx) | 605 | 517 (+63 unshipped) | | memory | 69 | 68 (+1 unshipped) |
| audio/musyx | | 361 | | modes | 40 | 30 |
| battle | 36 | 4 | | objects | 96 | 77 |
| boot | 36 | 9 | | physics | 151 | 100 |
| camera | 54 | 54 | | race | 153 | 75 |
| cars | 13 | 13 | | render | 124 | 107 |
| crash | 16 | 1 | | save | 94 | 94 |
| frontend | 279 | 137 | | track | 66 | 48 |
| hud | 49 | 38 | | unlocks | 19 | 10 |
| inflate | 25 | 25 | | core | 6 | |
| input | 41 | 33 | | runtime | 39 | |
| libc | 15 | 15 | | tests | 400 | |
| libultra | 3 | 3 | | (top) | 4 | |

1,525 production ports (the merged registry, unchanged) + 64 unshipped = 1,589 port files; 2,518 tracked files
(2,574 before: 61 deleted, 5 generated build files checked in, `lib.mk` and two batch source lists added).

**How each function's subsystem was decided** (`tools/refactor/make_layout_map.py`, per function, in this order;
the map's `why` column records which rule decided):

1. `manual` — `tools/refactor/data/layout_overrides.tsv` (81 rows): reviewed corrections where a rule below got
   it wrong (e.g. `update_model` -> cars, `AnimateSpeed` -> hud, `positions` -> physics).
2. `range` — the static image's MusyX library, 0x80010450..0x8002C000 -> `audio/musyx` (425 functions).
3. `name` — a prefix rule on the reviewed name (docs/132 `proposed`, else the current name): `os*`/`__os*` ->
   libultra, the C library names -> libc, `pak_`/`profile_`/`ghost_` -> save, `scene_`/`poly_`/`model_` -> render,
   `text_`/`menu_` -> frontend, `hud_` -> hud, `heap_`/`res_` -> memory, ... (618 functions).
4. `kw` — the leftmost subsystem keyword in the reviewed name and the docs/132 summary (256).
5. `group` — the porting generator's group (`ported/gen/<group>`), when it named a subsystem (102).
6. `nbr` — the remaining unnamed stubs and thunks take the subsystem of their nearest classified neighbour by
   ROM address in the same image (functions are laid out by source module) (176).

The hand-written subsystem directories stay where they were; the ports join them. The hand-adapter lanes moved to
their subsystem (`audio_adapters` -> audio, `battle` -> battle, `crash10` -> crash, `fe10` and `playthru` ->
frontend, `load10`, `race`, `raceframe`, `snapfree` -> race, `physai` -> physics, `render` -> render).
One name clash: the production port `ported/gen/physics/race_init.c` and the hand-written `race/race_init.c` are
two implementations of 0x800EC2F8 (the hand port shadows the port at run time); the port became
`race/race_init_port.c` (a file name only; nothing in it changed).

**Tests**: the hand-written subsystems keep their `test.sh` / `test/` where they were. The port oracle suites go
to `tests/`: they are organised by porting batch by nature (their case files, known-failure lists, STATUS
verdicts and the evidence data in `tools/coverage/data` are keyed by part: `wave1`, `wave2/<batch>`), and each
validates ports from many subsystems. Splitting them by subsystem is evidence work for phase 4.

## 3. Duplicates deleted and what stays

The rule: production's copy stays (the merged registry's source list, `tools/port/merge.py`; or, for functions
production runs from a hand port, that hand port: `tools/coverage/data/shipped_ports.tsv`). Every other copy of a
function goes. The map's `delete` rows name the copy that stays in `kept` (a new path; `@<file>` = the hand-adapter
registration of the hand port that runs).

| what | n | where |
|---|---|---|
| the other copy of a gen/overrides pair; production compiles the override (wave 1, loop, musyx, vehicle, world) or the gen copy (ui: production uses gen/, its overrides/ were unused) | 38 | ported/gen 9, wave2/loop/gen 3, wave2/musyx/gen 5, wave2/ui/overrides 16, wave2/vehicle/gen 1, wave2/world/gen 4 |
| drafts of functions production runs from a hand port (`audio_frame_sync` -> boot's `resource_request`, `game_loop`, `mode_select_input` ...) | 22 | ported/gen 2, wave2/loop/gen 2, wave2/musyx/gen 4, wave2/ui/overrides 1, wave2/ui/unvalidated 13 |
| a second draft nothing compiled (`wave2/musyx/gen/func_8001989C.c`; the oracle's copy stays, unshipped) | 1 | |

38 of these were compiled by no build at all; the other 23 (the hand-port drafts and the second loop/musyx copies)
were compiled only by their batch oracle, whose registry loses those entries (the cases naming them are now
ignored, "not in the registry"). `wave2/ui/unvalidated/` is empty afterwards.

**Kept although not shipped (64)**: validation-only ports of functions production does not dispatch at all (63
MusyX `func_8001xxxx`..`func_800263xx` in the musyx oracle, UNTESTED there and never reached; loop's
`func_800E7A98`). They are not duplicates, so they stay, under `<sub>/unshipped/` so no one mistakes them for
production code.

**Not removed here — decision for the owner**: 60 production ports are registered in the merged registry but
shadowed at run time by a hand port (production compiles both, runs the hand port; e.g. `race_init`). Removing
them changes the registry and the object code, so it cannot pass phase 1's G-obj; it belongs to a step that may
change code (phase 2 or 4), with G-ram. Proposal: do it in phase 4 with the registry -> direct calls work.

## 4. Build: checked-in lists, no generators

| file | was | content |
|---|---|---|
| `runtime/Makefile` | `ported/Makefile` | the production port library and the wave-1 validation targets; reads the lists below; no `merge.py` call, no glob discovery of hand lanes (`HAND_ADAPTERS` and the `.mk` includes are listed) |
| `runtime/ports.mk` | `$BUILD/ported/merge/sources.mk` | `PP_PROD_SRCS`, tree-relative, same order |
| `runtime/registry_prod.c`, `manifest.tsv`, `merge.log` | `$BUILD/ported/merge/` | byte-identical `registry_prod.c` (same object code); manifest sources mapped to the new paths |
| `runtime/hand_discovered.c` | `$BUILD/ported/gen_hand/` | byte-identical (keys in the old glob order; the label strings still say `gamecore/ported/hand/...`: they are string literals, and changing them would change the object code) |
| `lib.mk` | the glob `<sub>/*.c` minus `test_*.c` / `main()` files | `LIB_SRCS`, the same 130 files; `Makefile` and `CMakeLists.txt` read it |
| `tests/oracle/sources.mk`, `registry.c`, `manifest.json` | `ported/gen/` | the wave-1 oracle's lists, tree-relative |
| `tests/oracle_{loop,musyx,vehicle}/sources.mk`, `tests/oracle_{ui,world}/sources.mk` | `gen/sources.mk` / batch globs | each batch oracle's ports, tree-relative |
| `<sub>/*_adapters.mk` | `ported/hand/*_adapters.mk` | the wildcards over `physics/pa_*`, `ai/ai_*`, `crash/crash_*` frozen into lists (the directories now also hold ports) |

The build subdirectory under `$GC_BUILD_DIR` keeps the name `ported` (`$GCB/ported/libgamecore_ported.a`): the
runner, the apps and the suites look there. Object paths: `obj/<tree path>.o` for ports, `obj/hand/` for the
adapters, `obj/rt/` for the runtime, `host/` for the hand-port sources (archive member names are unchanged except
`race_init_port.o`).

## 5. The tools

- `tools/refactor/make_layout_map.py` — builds the map from a tree in the porting-era layout (sec. 2 rules).
- `tools/refactor/apply_layout.py [--tree T] [--dry-run]` — applies the map to a tree: (1) runs `merge.py` and the
  hand-lane discovery once and checks their outputs in; (2) rewrites every `#include "..."` whose text would no
  longer reach the same file (63 files: `ported/rt/pp_rt.h` -> `runtime/pp_rt.h`, adapter includes of hand ports
  ...); (3) `git mv` / `git rm`, moves the untracked fixture links along their directory rules; (4) rewrites the
  build lists (tree-relative, deleted files dropped), drops the batch-registry entries no remaining source defines
  (and lowers `pp_registry_count` by as many), freezes the adapter `.mk` wildcards. Commit `abeed17` is exactly its
  output on `game/` (plus a .gitignore fix). The rest was done by hand (sec. 6).
- `tools/refactor/layout.py` — the lookup the repo tools use so one tool works on both layouts:
  `layout.path(tree, 'ported/rt')`, `layout.glob(tree, 'wave2/ui/gen/*.c')`, `layout.old(tree, path)`,
  `layout.is_new(tree)`; shell: `layout.py path|glob|old|is-new TREE ARG`.
- `tools/refactor/tree.sh` — now also sets `GC_LAYOUT` (old | subsystem), `GC_PROD` (the port-library Makefile
  dir), `GC_RT`, `GC_RT_IFLAGS`, `GC_SHIMS`, and `gc_batch_dir BATCH`.
- `tools/refactor/gobj.py` — a layout move is detected (base in the porting-era layout, head in the subsystem
  one) and handled with `--layout MAP` (default the map): every base production unit is paired with the head unit
  at its mapped path (the generated `build:` units with their checked-in files), flags must be equal up to `-I`
  (the include directories change by design; what an include resolves to is proven by the object code), each
  side compiles its own path with `-ffile-prefix-map=<unit>=/UNIT` (so `__FILE__` of a moved file is one token),
  every unit is compared, and the gate fails unless paired pairs == base pairs. Changed non-production C files
  are compiled with fallback flags; a validation registry that differs is accepted only when its text is the old
  text minus the lines of deleted duplicates' symbols.
- `tools/refactor/link_game_data.sh` — places each link at the mapped path.

## 6. What was updated by hand

`game/`: `runtime/Makefile`, `Makefile`, `CMakeLists.txt`, `run_all.sh` (explicit `SUITES`; suite rows
`tests/oracle`, `tests/oracle_<batch>`; chains `tests/oracle:battle`, `audio:tests/oracle_musyx`),
`tests/oracle/test.sh`, `tests/oracle/test/w2ovr.sh`, `tests/oracle_*/Makefile` (lists instead of globs, objects
from the tree root), `tests/oracle_{ui,loop}/test.sh`, `tests/oracle_all.sh`, `battle/test/prod.sh` (the
"pending-merge" table takes the former `wave2/<b>/gen/*.c` through `layout.py glob`), `boot/test.sh`,
`race/test.sh`, `race/rftest/run_rf.sh`, `physics/test.sh`, `physics/test/run_physai.sh`,
`crash/test/run_crash.sh` and `frontend/test_fe10.sh` (their globs over the subsystem directory would now also
match a port or an adapter: frozen / filtered), `physics/test/scan_literals.py` (sec. 9), `render/Makefile`,
`README.md`; under `tests/oracle/` every relative path that reached the tree or repo root (`../..` chains in
`coverage/*/run.sh` and `coverage/*/tools/*`: the directory is one level deeper than `ported/` was; missing this
silently turned 1,400 materialized case lines into SKIPs, caught by comparing the suite's skip count with the
baseline).
Repo tools: `tools/playable/run`, `tools/gate/{pak,no_rom,standalone,standalone_app,standalone_drive,crash_compare,
crash_render,main_thread_oracle,walls_rom}.sh`, `tools/port/{gather_cases,rename,report,regcheck,fninfo,stubs,status,
mutgate}.py`, `tools/port/{w2_evidence,xcheck_w2}.sh`, `tools/coverage/lane_evidence.py`, `tools/render/mutate_live.py`,
`tools/refactor/{tree.sh,gobj.py,gram.py,rtree.py,scan.py,defines.py,gate.sh,link_game_data.sh}`;
`Rush2049-Mac/{Package.swift,scripts/build_gamecore.sh}`, `Rush2049-Win/{build.sh,scripts/build_gamecore.sh}`
(Windows: syntax-checked only). All of them still work on `gamecore/` (porting-era layout) unchanged in behaviour.
`.gitignore`: the `game/ported/...` fixture patterns became `game/tests/oracle/...`.

Not ported to the new layout (they generate or archive the reference, which stays in the porting-era layout until
its own lane): `tools/port/{merge,gen_all,port,discover,capmaps,discrim,empty,hwonly,replaced,newcaps,evidence_ctx,
mutate,mutarchive,mut_hand_x,new_override}.py`, `tools/port/regen.sh`, `tools/port2/`, `tools/coverage/reachmap.py`
(labels only), and the porting-era capture tools under `tests/oracle/coverage/*/tools` and the `mutate_*.py` of
the hand-written suites (they spell `gamecore/...`; mutation stays with the reference, docs/121 sec. 4).
`game/runtime/shims/gen_shims.py` still regenerates `shims/gen` in place (its paths are relative to itself).

## 7. Gates

```
tools/refactor/gate.sh -j 5                    # G-obj (layout move detected) + G-ram
tools/refactor/gobj.py --base-rev d15493d      # G-obj alone: 1769 of 1769 production compile pairs identical
game/run_all.sh -j 5
GC_TREE=game tools/playable/playthru_gate.sh ; GC_TREE=game tools/playable/run --modes ; GC_TREE=game tools/gate/pak.sh
cd Rush2049-Mac && GC_TREE=game ./build.sh
```

Results in sec. 1. What the suites report differently from before the move, all from the deleted duplicates:
the wave-1 oracle is identical (930 ported, 741 V1+, 38,712 differentials pass, 0 case lines skipped); loop's
evidence loses its 1 KFAIL and 29 differentials (the deleted known-wrong draft), musyx's oracle reports 287 / 462
(was 287 / 466: the 4 untested drafts), ui's evidence 37 validated (was 40 + 4 vacuous + 3 untested: the 13
`unvalidated/` drafts); vehicle and world unchanged. The PROJECT line of `report.py` at the end of the wave-1
suite aggregates whatever batch reports the build dir holds at that moment, so it depends on the suite order.

## 8. For the gamecore lane (the reference gets this layout, then `reference-v1` is re-tagged)

Run `tools/refactor/apply_layout.py --tree gamecore`, then carry the hand edits of sec. 6 over (they are the second
commit of this lane, `git show <commit> -- game/` with `game/` -> `gamecore/`; the only differences between the
two trees' scripts are the default build dir names, `game-build` vs `gamecore-build`). What in the evidence
system keys on the old paths and must be updated in the same lane:

- **Case files**: 16,912 `${ROOT}/gamecore/ported/coverage/{1,2,3}/fixtures/...` and
  `${ROOT}/gamecore/wave2/world/test/fixtures/...` paths in the `*.txt` case files of both trees (game's read the
  reference's fixtures, docs/129). Rewrite them through `layout.map_rel` (mechanical), or game's will break when
  gamecore moves.
- **tools/coverage/data**: `shipped_ports.tsv` (281 registration paths `gamecore/ported/...`), `attribution.tsv`
  (57), `lane_evidence.tsv` (11), `levels.tsv` (12 `level_source` paths, 1,529 part names), `shipped.tsv` (6),
  `evidence.tsv` / `thin_evidence.tsv` (part names `wave1`, `wave2/<batch>`: keys, not paths — keep), the
  `unshipped` / `replaced` data. They are generated: re-run `tools/coverage/{shipped,reachmap,lane_evidence}.py`
  once the generators read the new layout.
- **tools/port/data**: `mutation/wave1.json` (741 paths), `mutation/wave2-*.json` (576), `mutation/equivalent_manual.tsv`,
  `hwonly.tsv`, `replaced.tsv`, `regcheck_allow.txt`, `stub_roots.txt`, `cases_direct.txt` (1-7 each); the
  per-batch `mutation.json` in the batch dirs.
- **Generators**: `tools/port/{merge,gen_all,port,discover,capmaps,discrim,empty,hwonly,replaced,newcaps,
  evidence_ctx,mutgate_w2,mutate,mutarchive,mut_hand_x,new_override}.py`, `regen.sh`, `bootcap.sh`, all of
  `tools/port2/*` (they write `ported/gen`, `wave2/<b>/gen`): either point them at the map (`layout.path` /
  `layout.glob`, as done for the tools in sec. 6) or retire them with the reference freeze.
- **Fixed-tree tools** (`GC=gamecore` hard-coded): `tools/audio/*`, `tools/harvest/*`, `tools/standalone/*`,
  `tools/xtrack/*`, `tools/port/bootcap.sh`.
- **Scripts inside gamecore/**: every `test.sh` / Makefile of sec. 6, plus `gamecore/.../coverage/*/tools`,
  the `mutate_*.py`, `physics/tools/gen2hand.py`, `boot/test/gen_cases_boot.py`, `wave2/ui/test/gen_cases_z.py`.
- **.gitignore**: the `gamecore/ported/...` fixture patterns.
- **Docs**: paths in docs/0xx-1xx are history and stay; README.md's tree description.
- The label strings `"gamecore/ported/hand/..."` in `hand_discovered.c` / `hand_adapters.c` and
  `"gamecore/ported/shims/shims.c ..."` in `boot/boot_overlay.c` (dispatch-list labels) are code: leave them in
  phase 1 (G-obj), rename with the rewriter.

## 9. Limits and proposals

- The classification is a reviewed heuristic (sec. 2), not a proof; the map's `why` column makes every decision
  checkable, and a wrong one is a one-line override plus `git mv` (G-obj proves nothing changed). The phase-1
  naming step will review the 176 `nbr` decisions (unnamed stubs) as it names them.
- The literal scans of physics/ai and crash (`physics/test/scan_literals.py`) are rules for hand-written code;
  they now skip the files that joined those directories from `ported/` / `wave2/` (by the map), so they scan the
  same 29 and 4 files as before (a mechanical port, `physics/skid_mark_render.c`, has the LCG constant
  0x41C64E6D the scan would flag).
- Proposal: rename the suite rows `tests/oracle_<batch>` by subsystem when the evidence data is re-keyed (phase 4).
