# San Francisco Rush 2049 — native decompilation & rebuild

A work-in-progress decompilation of **San Francisco Rush 2049 (N64, USA)** into readable,
platform-clean C, plus native apps that run it: macOS (Swift + Metal) and Windows (C, SDL2 + OpenGL). Every decompiled
function is validated against the original ROM code; nothing is invented.

> **No ROM needed to run.** The app runs from the compiled decomp plus `Rush2049-Mac/Resources`
> (extracted game data, textures, meshes, audio), which is included. No ROMs, disc images,
> compiled game code, RAM dumps or game screenshots are in this repository. The ROM is a
> development tool only (extractors, ROM-vs-C tests); tests that need emulator RAM dumps print `SKIP`.


## Status (November 15, 2026 — final pass)

**The game runs from its own decompiled code.** The Mac app boots from power-on through the
game's own title, menus and race load into racing in every mode (single race, practice, ghost,
circuit, stunt, obstacle, battle) with 0 stubs, plays every scripted playthrough to its end
(race finish, high-score entry, RECORDS/TOTALS, circuit, ghost, stunt, 2-player battle), and draws
the game's own display lists through a high-level Metal renderer. Audio is the decompiled MusyX
engine; resources are unpacked by the game's own DEFLATE decoder, ported from the ROM (`docs/119`). A Controller Pak (and Rumble Pak) is emulated and saved to disk.

Measured counts (`tools/coverage`, `docs/070`), from a full evidence rebuild:

| | |
|---|---|
| Functions in the game (all code images) | 2,132 |
| Dead: unreferenced in the ROM, or library code with no path from live code (counted separately, `docs/083`) | 468 |
| Live functions | 1,664 |
| **Done** (only code production runs: shipped-port check, `docs/126`, `docs/127`) | **1,663 (99.9 %)** |
| — V3: matches the ROM, ≥ 80 % branch outcomes, ≥ 80 % planted bugs caught | 1,390 |
| — NOMUT: meets V3 except nothing in it can be mutated (incl. the shims) | 120 |
| — REPLACED: runtime-library code (N64 SDK, C runtime, DEFLATE) the app replaces, with a gate running the replacement | 139 |
| — EMPTY (verified empty) and NOOUT (provably no observable output) | 7 + 7 |
| Live, not done yet | 1 (track_render_process, V1, `docs/125`) |

Gates on the current tree: all 21 oracle suites pass; `run --modes` PASS; playthrough gate 6/6
PASS; app selftest, no-ROM, key structures, the Controller Pak gate and the shipped-port check
(`tools/gate/shipped.sh`: the done count credits only code the runner and the apps actually dispatch) PASS. Side by side with
the ROM (emulator and native port in lockstep, all of RAM compared every frame, `docs/081`,
`docs/089`): title and attract match every frame; a 1-player race matches frames 0–472.

Owner rules for what counts are in `docs/056` (end of file): outcomes excluded from coverage only
with a proof on every row (`tools/port/data/hwonly.tsv`), reviewed no-effect mutants
(`tools/port/data/mutation/equivalent_manual.tsv`), and ports production does not run are never
credited (`tools/coverage/data/unshipped.tsv`; checked on every count: `reachmap.py report` applies
`tools/gate/shipped.sh`'s findings by default and fails on any, `docs/127`).

**Extras (opt-in, not original game behaviour):** the hidden EXIT GAME menu item; ONLINE screens
built on the game's own menu system (`docs/103`, demo data, no networking yet; `RUSH_ONLINE=1`);
two never-before-documented courses ripped from the arcade Special/Tournament Edition disks
(`docs/092`, `assets/arcade_cut`), the San Francisco one drivable as a dev prototype
(`docs/093`, `docs/094`).

**Next:** the last live function (track_render_process, `docs/125` sec. 6);
then the faithful port is frozen as the reference version, and the refactor, 16-player data and
online play (`docs/101`) go into a separate updated version.

**Known open:** side-by-side divergence at frame 473 (race-load heap); the audio thread is not
lockstep-synced.

## Layout

| Path | What |
|---|---|
| `gamecore/` | The decompiled game, as C on an 8 MB RDRAM mirror. One directory per subsystem (`core`, `physics`, `race`, `track`, `objects`, `audio`, `battle`, `modes`, `hud`, `input`, `frontend`, `unlocks`, `debugmenu`, `render`), plus `ported/` (byte-matched C mechanically ported, wave 1) and `wave2/` (non-matching drafts and machine-decompiled C, behaviour-gated). `run_all.sh` runs every test suite. |
| `Rush2049-Mac/` | Native macOS app (SwiftPM). `Resources/` is the single resources folder the app reads. |
| `Rush2049-Win/` | Native Windows app (C, SDL2 + OpenGL 3.3), a port of the Mac app; reads the same `Rush2049-Mac/Resources`. Matches the batch 12 Mac app (boots into the game's own menus; `RUSH_VENUE` quick start; same keys); cross-compiles from macOS with llvm-mingw (compile- and link-verified; see `Rush2049-Win/README.md`). |
| `tools/` | Extraction (`content/`, `content_stunt/`), port pipelines (`port/`, `port2/`), ROM census (`census/`), audio tools, renderer tools, Dreamcast/arcade readers, planning inventory. |
| `assets/` | Extracted assets: GLB/mesh JSON/PNG for cars and venues, decoded audio, cut content (`assets/cut`, `assets/dc_cut` Dreamcast arenas DM9/DM10, `assets/arcade_cut` unseen arcade courses). |
| `docs/` | Project memory: `040` master plan, `041`–`115` workstream reports. Start with `040`, `056` (per-function plan + owner decisions), `070` (counts per batch) and `061` (app: controls, switches). |

## How validation works

Each decompiled function is checked by a **ROM-vs-C differential oracle**: a MIPS
interpreter runs the original ROM code and the C runs the same input state (real emulator
RAM dumps plus designed perturbations); all 8 MB of RAM and the return value must match.
Coverage of the ROM's branches and mutation testing (planting bugs in the C and confirming
the oracle catches them) decide the evidence level (V0–V4, `docs/056`).

## Building

```sh
gamecore/run_all.sh                 # all subsystem tests (needs clang; dumps optional)
cd Rush2049-Mac && ./build.sh       # the Mac app (macOS 13+, Xcode toolchain)
cd Rush2049-Win && ./build.sh       # the Windows app (Git Bash, llvm-mingw + SDL2; Rush2049-Win/README.md)
```

The app reads game data from `Rush2049-Mac/Resources/` and boots the game. `RUSH_VENUE=track1`
(or any venue) starts straight in a race. Keyboard: arrows/WASD = stick and D-pad (gas/brake in a
race), X = A, Esc = B, Return = START, Space = Z, Q/E = L/R, I/J/K/L = C buttons; a gamepad maps
every N64 button too. Full table in `Rush2049-Mac/README.md`; switches in `docs/061`.
Controller 1 has a Controller Pak (a 32 KB image in the app's data folder, `~/Library/Application
Support/Rush2049` / `%APPDATA%\Rush2049\Rush2049`); `RUSH_PAK=1:rumble` gives it a Rumble Pak instead
(gamepad rumble / haptics), `RUSH_PAK=none` none (`docs/111`).

## Related projects

- The byte-matching decomp `SFRush2049-decomp` (separate repository) supplies much of the
  matched C that `gamecore/ported` translates.
- Not affiliated with Midway, Atari Games, or any rights holder. San Francisco Rush 2049 is a
  trademark of its respective owners.
