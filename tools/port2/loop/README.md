# tools/port2/loop — wave-2 batch `loop`

The batch is done; its ports are ordinary files in `game/` and its oracle suite is `game/tests/oracle_loop/`.
The generator and selection tools (`gen.py`, `discover.py`, `pick.py`, `mutate.py`, `status.py`) were removed
(git history has them): game/ has no `gen/` or `overrides/` directories to write.

Still here: `directs.py` + `direct_specs.txt` (direct oracle cases -> `game/tests/oracle_loop/test/cases_direct.txt`),
`argmaps.txt` (IPA parameter maps), `strings.txt`, `try.sh` / `probe.sh` (one-function oracle runs), `rdw.py`
(read words from a fixture), `mdis2.py` (disassembly), `liveins.py` (registers read before written).
Worklist: `tools/port2/batches/loop.txt`.
