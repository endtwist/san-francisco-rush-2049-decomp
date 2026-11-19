# tools/native/integrate -- the drivers of an integration run (round 2)

Work directory `/tmp/native-integrate` (edit the paths at the top of a script to move it). Run from the repository root, in this order:

1. `python3 tools/native/integrate/fnlist.py` -- `fnlist.tsv`: every function (name, ROM address, file) of the files that differ from `native/core`.
2. Reference tree: `git archive main game` plus the four `PP_CALLREC` files of the branch (`game/core/core.c`, `game/runtime/Makefile`, `pp_registry.c`,
   `pp_rt.h`), into `<work>/ref/game`. `tools/native/record_calls --tree <work>/ref/game --out <work>/cases --build <work>/recbuild --fn <addresses> -j 3`.
3. Seeds: `tg.py` (specs with TEMPLATE + `seeds`; `--dconly` for the specs of files with `dc-inline` / `dc-direct`, which need `--dc-tree game`),
   `tg_entries.py` (the `r2u6_*` modules that name an entry per function), the generator modules of `tools/native/targeted` by their own usage
   (`b2_cases.py`, `u3_cases.py`, `frontend1_cases.py` write into `<cases>/targeted`; `b1_cases.py`, `u2_cases.py`, `u5_cases.py` and `b8_cases.py`
   write seeds that the reference records with `DC_PERTURB_EXACT=1 ... --perturb 1`; `r1_B3_synth/synth*.py` with `SYNTH_OUT=<cases>/synth`).
4. `dcdrive.py OUTDIR [--skips FILE] [-j N]` -- one `diffcheck` per function; an undefined symbol is resolved to the game file that defines it and
   linked with `--extra`. `--perturb K --mutate DIR` adds perturbation and a mutation run whose archive goes to `DIR/<addr>/`; `mergemut.py DIR...`
   merges those into `tools/port/data/mutation` (each entry into the file that holds the function). `mkskips.py` builds `skips.tsv` from the
   lanes' skip lists; `tools/native/evidence/r2-integration-skips.tsv` lists the hashes added by the integration.
5. `combine.py` -- `dc_final.json` of the last result per function; `tools/native/converted_status.py dc_final.json` writes `converted.tsv`.

Delete the diffcheck build directory after any change to `types.h` or a header (its key is the source files only).
