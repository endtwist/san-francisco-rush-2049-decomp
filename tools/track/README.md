# tools/track — track workstream tooling

| file | what |
|---|---|
| `trkdis.py START END` | capstone MIPS disassembly of main-segment code from the race-resident RAM image `/tmp/m64ctl/rdram_race2_true.bin` (verified byte-identical to the inflated main module, base 0x80086A4C). Annotates lui pairs, rodata floats and jal names from `rom_symbols.json`. |
| `probe.py [dump]` | quick look at the collision tables (grid root, poly list, polys, vertex/index tables, road segments) and car0's per-wheel fields. |
| `lodproto.py dump` | Python prototype of the per-node LOD vs frame-display-list check (superseded by `tools/track/mirror/test_render.c`, kept as the derivation record). |
| `poly_coverage.c` | counts point-over-poly outcomes (inside / on-edge / rejected) over burst dumps; build: `cc -std=c11 -ffp-contract=off -I tools/track/mirror tools/track/poly_coverage.c tools/track/mirror/track_collision.c tools/track/mirror/track_mem.c -lm`. |
| `m64/` | private copy of the m64ctl headless harness with paths moved to `/tmp/m64-track` plus a **burst** trigger: write `"N prefix"` to `/tmp/m64-track/burst` and the frame callback dumps full RDRAM for N consecutive frames (`prefix_00.bin` ...). `run_burst.sh <state> <outdir>` loads a race savestate, holds gas, captures 4 bursts of 6 frames. Build: `cc -O2 -I/opt/homebrew/include -o m64trk m64trk.c` and `cc -O2 -dynamiclib -I/opt/homebrew/include -o m64fakeinput.dylib m64fakeinput.c` inside `/tmp/m64-track` (config copied from `/tmp/m64cfg2` with save/screenshot paths moved). |

## Page fixture format (`tools/track/mirror/fixtures/*.pages`)

`"TRKPAGE1"`, u32be count, then count × { u32be vaddr (4 KB aligned), 4096
bytes big-endian RDRAM }. Untouched pages load as zero. Fixtures are cut by
the test programs themselves (`test_collision cut`, `test_render dump .. cut`)
with page-touch tracking on, so they contain exactly the RDRAM the validated
code reads. `render_*.pages.start` holds the frame display-list start address.

## Reproduce the validation from scratch

```
cd /tmp/m64-track && ./run_burst.sh /tmp/m64-track/player_race.st /tmp/m64-track/b1
tools/track/mirror/test.sh        # re-runs every pair + render check if the bursts exist
```
