# tools/modes — stunt / ghost / pak investigation tools (docs/048)

- `mipsemu.py` — small R4300 interpreter (integer, COP1 single, FCSR rounding) that runs ROM
  functions out of a de-swapped RDRAM dump. It was cross-checked against a live emulator capture:
  stunt_award, run on the captured pre-landing state, gives the post-landing state byte-for-byte.
- `gen_stunt_fixtures.py`, `gen_stunt_det_fixtures.py`, `gen_ghost_fixtures.py`, `gen_pak_fixtures.py`:
  differential fixtures (ROM code vs C) written to gamecore/modes/fixtures. Inputs are
  `/tmp/m64-modes/dbg_end_t.bin` (stunt race), `gh10_t.bin` (ghost race) and `rdram_after_create_true.bin`
  (menu, after creating a player note). Those inputs live in /tmp. The fixtures are committed, so
  test.sh runs without them.
- `mdis.py` (disassembler with symbol and pointer annotation), `xref.py` (jal callers), `ptrscan.py`
  (lui/addiu references to an address range), `immscan.py`.
- `emu.py` — controls the PRIVATE headless harness in /tmp/m64-modes (copies of /tmp/m64ctl
  m64play/fakeinput with the paths rewritten; sources are in `harness/`). The pak image goes to
  /tmp/m64-modes/save, not the shared save dir. Supports start, press, hold, shot, dump, save, load and quit.
- `dbg_session.sh` / `dbg_capture.py` — debugger-core sessions (stock ui-console `--debug`). The capture
  script arms EXEC breakpoints and dumps memory with `mem /Nx8w` (this ui-console has no `dumpmem`).
  It uses a pty because ui-console stdout is block-buffered.
- `mpk_parse.py` (libultra PFS image reader), `deswap.py`, `mkgcfx.py` (GCFX fixture writer).
