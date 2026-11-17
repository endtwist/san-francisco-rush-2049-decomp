# tools/port — port transform and the evidence tools (docs/058, docs/059, docs/070, docs/071)

Everything here works on `game/`. `GC_TREE` (default `game`) can name a scratch copy of it; `GC_BUILD_DIR` is the
build dir of a `game/run_all.sh` run. Old porting-era paths (`ported/`, `wave2/<batch>/`) are mapped to the
subsystem layout by `tools/refactor/layout_map.tsv` (`tools/refactor/layout.py`); the part names `wave1` and
`wave2/<batch>` are evidence keys, not paths.

Removed (docs/138; git history has them): `gen_all.py`, `regen.sh`, `merge.py`, `new_override.py`. The generated
sources are ordinary files of `game/<subsystem>/`, and the production registry and its source list are checked-in
files (`game/runtime/{ports.mk,registry_prod.c,manifest.tsv}`).

| file | role |
|---|---|
| `port.py` | the transform (IDO C89 -> host C on the RDRAM mirror), for one function at a time; `functable.py` makes its function table (`data/functable.json`); `names.py` / `rename.py` the reviewed names |
| `discover.py`, `capmaps.py`, `discrim.py`, `evidence_ctx.py`, `newcaps.py` | oracle context discovery and the discriminating / evidence case files (`game/tests/oracle/test/`) |
| `gather_cases.py` | merges every gating case source, counts skipped lines, shards |
| `report.py` | the project-wide evidence table, levels V1-V3, EMPTY / NOMUT / NOOUT |
| `mutgate.py`, `mutgate_w2.py`, `mutarchive.py`, `mutate.py`, `mut_hand_x.py` | executed-line mutation; the durable archive is `data/mutation/<part>.json` (entries stamped with the port source's sha256) |
| `hwonly.py`, `empty.py`, `replaced.py`, `voidret.py` | HWONLY rows (`data/hwonly.tsv`), EMPTY class, REPLACED rows (`data/replaced.tsv`), void-return check |
| `regcheck.py` | call-site signatures and IPA map conflicts against the dispatch target (`data/regcheck_allow.txt` = open baseline) |
| `fninfo.py`, `stubs.py`, `status.py`, `mdis.py`, `bootcap.sh` | function extents, stub inventory, STATUS.md writer, small analysis helpers |
| `w2_evidence.sh`, `xcheck_w2.sh` | batch oracle evidence and the hand-vs-ROM cross-check (called by the `game/tests/oracle_<batch>/test.sh` scripts) |

Read-only inputs: `SFRush2049-decomp/`, `tools/plan/inventory/functions.csv`. Scratch: `$PP_SCRATCH`
(default `$TMPDIR/game-build/port`).
