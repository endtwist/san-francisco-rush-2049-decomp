# 138 — one code tree: gamecore/ removed

Owner decision 2026-11-16: `game/` is the only code tree of the decompilation. `gamecore/` (the porting-era reference)
is gone; there is no reference tag. `game/` is the original game made readable, behaviour identical (docs/121 sec. 11).
Docs 0xx-137 keep their old paths as history; sec. 3 is the key.

## 1. What moved

| what | now |
|---|---|
| default tree of every tool, suite, gate and app | `game/` (`GC_TREE` still names a scratch copy of it, `tools/refactor/tree.sh`) |
| old paths in scripts, data, case files | `game/` paths: `tools/refactor/repoint.py` rewrote them through `layout_map.tsv` (about 16,900 fixture paths in the case files, the mutation archives, `tools/coverage/data`, `tools/port/data`, Makefiles, the app builds) |
| untracked fixtures (ROM-derived, gitignored) | real files at their `game/` paths (sec. 4) |
| refactor gates | `tools/refactor/{gate.sh,gram.py,gobj.py}` compare `game/` in the working tree with `game/` at a git revision: default the merge base with `main`, `--base-rev REV` overrides; the base is exported with `git archive` into a scratch directory |
| default build dirs | `<tool dir>-game` (`/tmp/boot-build6-game`, `.gamecore-game/` in the apps); the library names (`libgamecore.a`, `libgamecore_ported.a`, `libgamecore_app.a`, `GameCoreBridge`, `build_gamecore.sh`) are unchanged |
| code labels | the registration labels of the hand lists (`boot_adapters.c`, `hand_discovered.c`, ...) and the shipped table text name `game/` paths; the only object-code difference is `__TEXT,__cstring` in six production units |

Removed (git history has them): `tools/port/{merge.py,gen_all.py,regen.sh,new_override.py}`; the port2 batch generators
and the tools that import them (`gen.py` of loop, ui, vehicle, world, musyx; `choose.py`, `fork.py`, `assemble.py`,
`entries.py`; loop `discover/pick/status/mutate`, musyx `discover/status`, world `probe/audit/mutate/status`, ui `iter.sh`;
`tools/port2/world/data/mutation.json`), because `game/` has no `gen/` or `overrides/` directories to write and
the production registry and its source list are checked-in files (`game/runtime/{ports.mk,registry_prod.c,manifest.tsv}`);
`tools/refactor/{apply_layout.py,make_layout_map.py}`, which worked on a porting-era tree. `rtree.py` knows only `game/`.

Evidence data fixes: the hand-adapter lane lookup of `reachmap.py` (`lane_of`) matches a registry file by its own name
(in `game/` the adapters sit in their subsystem directories, which the directory rules of the lane table would claim);
`engine_rpm_calc` was re-measured on the production file (0 mutation sites, NOMUT as before; the earlier credit was stamped
on the deleted generated copy); the two `wave2-ui.json` entries for deleted drafts (`mode_select_input`, `func_800DFBA0`) are
removed (no class changes).

## 2. Results

Baseline = main at 4c286914, run the same way. `game/run_all.sh -j 5`: 21 pass, 0 fail, 2 skip (ai: no test.sh; track:
legacy dumps absent), every suite log equal to the baseline apart from absolute paths and stack addresses (so no new skipped
or missing case). regcheck 1525 registry entries, 250 hand entries, 0 errors; `voidret.py` 0. `hwonly.py scan` 845 rows in
133 functions, identical keys. Evidence pipeline: done 1664 / 1664 (V3 1391 with 109 HWONLY, NOMUT 120, NOOUT 7, EMPTY 7,
REPLACED 139), the class of all 2132 rows in `levels.tsv` unchanged, `evidence.tsv` 19 rows fewer (the drafts docs/133
deleted). `shipped.sh` PASS, the same 14 reviewed findings. Playthrough 6/6, `run --modes`, `no_rom.sh --strict`
(51,833 accesses, 0 ROM opens), `pak.sh` PASS; sbs first divergence frame 473; Mac build 1,681 objects and
`app_selftest.sh` ALL PASS; Windows scripts syntax-checked. Refactor gate: G-ram 22 of 22 sessions, 140,876 fields identical;
G-obj differences only in `__cstring` (the labels).

## 3. The key for old docs

Every old path maps to its new one in `tools/refactor/layout_map.tsv` (columns old, new, action, kept, subsystem, why;
tree-relative, `gamecore/` and `game/` alike). Rules of thumb: `gamecore/<subsystem>/x.c` = `game/<subsystem>/x.c`;
`gamecore/ported/rt/*` and `ported/Makefile` = `game/runtime/*`; `ported/hand/<lane>_adapters.c` = `game/<subsystem>/<lane>_adapters.c`;
`ported/test*`, `ported/coverage`, `ported/known_failures.txt` = `game/tests/oracle/...`; `wave2/<batch>/{test,STATUS.md,Makefile}` =
`game/tests/oracle_<batch>/...`; every ported function (`ported/gen/<g>/f.c`, `overrides/f.c`, `wave2/<b>/gen/f.c`) = `game/<subsystem>/f.c`
(docs/133 sec. 2: the rule behind the subsystem); deleted duplicates are `delete` rows with the copy that stayed. Ask the map:

```
python3 tools/refactor/layout.py path game ported/gen/audio/dma_wait_complete.c    # new path (empty: deleted)
echo 'see gamecore/wave2/ui/test.sh' | python3 tools/refactor/repoint.py --stdin   # rewrite a text
```

## 4. Fixture data

The fixtures are gitignored, so a checkout has none. They live once, in the main checkout, at their `game/` paths.
Re-home (main checkout, once, after the merge): `python3 tools/refactor/rehome_data.py --move` moves every data file from
`gamecore/**/fixtures/...` (old paths mapped) to its `game/` path, replaces the links of the previous layout with the files and
removes the emptied `gamecore/` directories. A worktree then runs `tools/refactor/link_game_data.sh` (links `game/` fixtures,
`dumps`, `harness`, `SFRush2049-decomp`, the ROM files and `tools/render/pairs` from the main checkout; a dangling link is
replaced). Both are idempotent.

## 5. What stays

Comments in `game/**/*.[ch]` that name old paths (about 2,240 lines): the next step fixes them under the identical-object-code
gate. The words `gamecore` in library and product names, in `gamecore:` log prefixes and in the inventory's `gamecore_state` column.
`tools/refactor/{layout_map.tsv,layout.py,repoint.py,rehome_data.py}` and the history in `docs/`.
