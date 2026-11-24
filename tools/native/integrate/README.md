# tools/native/integrate -- the drivers of an integration run (round 2)

Work directory `/tmp/native-r4-int/w` (edit the paths at the top of a script to move it). Run from the repository root, in this order:

1. `python3 tools/native/integrate/fnlist.py` -- `fnlist.tsv`: every function (name, ROM address, file) of the files that differ from `native/core`.
2. Reference tree: `git archive main game` plus the four `PP_CALLREC` files of the branch (`game/core/core.c`, `game/runtime/Makefile`, `pp_registry.c`,
   `pp_rt.h`), into `<work>/ref/game`. `tools/native/record_calls --tree <work>/ref/game --out <work>/cases --build <work>/recbuild --fn <addresses> -j 3`.
3. Seeds: `tg.py` (specs with TEMPLATE + `seeds`; several specs of one function, e.g. `r5_controls.py` and `r5_U12_controls.py`, run one after the other and `seed_cases.py --merge` adds each to the same `targeted/<ADDR>.dcc`; `--dconly` for the specs of files with `dc-inline` / `dc-direct`, which need `--dc-tree game`),
   `tg_entries.py` (the `r2u6_*` modules that name an entry per function), the generator modules of `tools/native/targeted` by their own usage
   (`b2_cases.py`, `u3_cases.py`, `frontend1_cases.py` write into `<cases>/targeted`; `b1_cases.py`, `u2_cases.py`, `u5_cases.py` and `b8_cases.py`
   write seeds that the reference records with `DC_PERTURB_EXACT=1 ... --perturb 1`; `r1_B3_synth/synth*.py` with `SYNTH_OUT=<cases>/synth`).
4. `dcdrive.py OUTDIR [--skips FILE] [-j N]` -- one `diffcheck` per function; `dc.py` links by itself (the production library, and the file that defines each
   undefined symbol: tools/native/README.md, "Callees"), no `--extra` per function. `--perturb K --mutate DIR` adds perturbation and a mutation run whose archive goes to `DIR/<addr>/`; `mergemut.py DIR...`
   merges those into `tools/port/data/mutation` (each entry into the file that holds the function). `mkskips.py` builds `skips.tsv` from the
   lanes' skip lists; `tools/native/evidence/r2-integration-skips.tsv` lists the hashes added by the integration.
5. `combine.py` -- `dc_final.json` of the last result per function; `tools/native/converted_status.py dc_final.json` writes `converted.tsv`.

Delete the diffcheck build directory after any change to `types.h` or a header (its key is the source files only).

## Round 3 additions

- `r3_seeds.sh` runs every seed generator of the repository in one go (step 3 above): the TEMPLATE specs and the r2u6 entries (`tg.py`, `tg_entries.py`), the specs that name their function and
  entry, the generators with their own command line, the exact seeds (`b1_cases`, `u2_cases`, `u5_cases`) and the `b8_cases` variants. `W=/tmp/native-r4-int/w tools/native/integrate/r3_seeds.sh`.
- The reference tree is `git archive <merge base with main> game` plus the four `PP_CALLREC` files of the branch. `fnlist.py` after any file moves; record again for the addresses it adds
  (`record_calls --fn ADDR,ADDR`, appended).
- `mkskips.py` takes every `*skips*` file of `targeted/` and `evidence/` (first column the function name, every 16-digit hash of the row): the integration's own list is
  `tools/native/evidence/r3-integration-skips.tsv`. A perturbed variant that the native code faults on is one of three classes (an index outside the native table, a pointer that is no
  address of the stack or of a native object, a word whose half no member holds); `--perturb 8` over the converted functions of round 3 and `--perturb 24` over the edited ones found them.
- `sound_cmd_thread` has no callable thunk: `r3_B2_sound_cmd.py make_trees REF_COPY NATIVE_COPY` registers its loop body in scratch copies of both trees, `seed_cases.py` and
  `diffcheck --perturb 24` run on the copies (3,264 cases on the merged tree, as B2 measured).
- G-ram `--native-head`: `git archive <merge base> game` twice (base, head), the head's `game/native` replaced by the branch's, `tools/refactor/gram.py --native-head --base BASE/game --head HEAD/game`.
- The `frontend` suite's fe10 oracle runs the Controller Pak ports; those that are native read the native state, so five kinds are skipped there (`test_fe10.sh`).
- Reference copies of the Controller Pak ports (`splitref.py REF_COPY`): pak_dirty_next / pak_dirty_mark / pak_note_flush / pak_error_box in files of their own, needed by the perturbation and seed runs of the functions that call them directly (dc-inline): pak_note_flush, pak_note_mark_dirty, pak_port_flush, pak_note_flush_locked, pak_error_box, profile_*_set, profile_ctrl_config_set, profile_progress_erase, profile_load.

## Round 4 additions

- Work directory `/tmp/native-r4-int/w` (the paths at the top of the scripts). `r4_seeds.sh` follows `r3_seeds.sh`: the U1 specs without a TEMPLATE address (`options_screen_draw`, `video_options_names_layout`, `audio_options_slide_draw`, `results_standings_stunt_draw`, with `inject_in.py`);
  `viewport_setup` and `text_printf` need the reference of `splitref2.py` (`--ref-tree <ref3>`), the battle seeds (`r4_u6_battle_*`) the reference library (`make -C <ref>/runtime lib`, `DC_LIB`) and `DC_EXTRA` / `DC_REF_EXTRA` = `game/physics/helpers.c`, `r4_int_race_road_next.py` needs
  `DC_REF_EXTRA` = the reference's `race/race.c` and `DC_CASES`.
- `splitref2.py REF_COPY` (after `splitref.py`): registry entries of their own for the unconverted `viewport_setup`, `text_sprintf`, `text_printf` and `race_road_next`, and the signatures of the seven callees of the battle overlay's `ext_call4` (`battle/prod/bx_ext_pp.c`).
  Without the entry a recorded hand port of a built-in table cannot be a reference (neither for seeds nor for perturbation or mutation).
- `combine.py DIR...` takes the result directories in order (later ones win): a mutation run writes no check json, so `mutation` directories are completed from the case counts of their `MUT` lines.
- The four battle overlay functions link the native tree's production library for the native build (`--lib <GC_BUILD_DIR>/ported/libgamecore_ported.a --extra game/physics/helpers.c`) and the reference library for the reference build: `dcdrive.py` resolves them to duplicate symbols of `race.c`.

## Round 6 additions

- The Test phase checklist (static checks, core_tests.sh, `callee_symbols_check.py`, record, diffcheck, mutation, G-ram, re-triage of the early recheck lists) is in `tools/native/README.md`.
  Run `tools/native/callee_symbols_check.py --json` before step 4 above: it names the recorded functions whose callees the trampolines cannot answer.
