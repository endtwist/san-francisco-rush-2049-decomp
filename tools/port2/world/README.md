# tools/port2/world — wave-2 batch `world`

The batch is done; its ports are ordinary files in `game/` and its oracle suite is `game/tests/oracle_world/`.
The generator, probe, mutation and status tools (`gen.py`, `probe.py`, `mutate.py`, `status.py`, `audit.py`,
`entries.py`, `data/mutation.json`) were removed (git history has them): game/ has no `gen/` or `overrides/`
directories to write.

Still here: `survey.py` (mipsi survey -> `data/reach.json`, `game/tests/oracle_world/test/{cases,ipa_maps}.txt`),
`fixtures.py`, `wdis.py` (disassembly), `regs_in.py` (entry register parameters), `callers.py` (jal sites),
`try.sh` (one-function oracle run), `emu/` (emulator capture sessions), and the data the survey and the oracle
read: `data/{argmaps,callee_maps}.txt`, `data/{cands,effect,notes,picked,rejected,sources,tourney}.json`.
