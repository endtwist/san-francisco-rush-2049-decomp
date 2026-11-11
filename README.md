# San Francisco Rush 2049 — native decompilation & rebuild

A work-in-progress decompilation of **San Francisco Rush 2049 (N64, USA)** into readable,
platform-clean C, plus a native macOS app (Swift + Metal) that runs it. Every decompiled
function is validated against the original ROM code; nothing is invented.

> **No ROM needed to run.** The app runs from the compiled decomp plus `Rush2049-Mac/Resources`
> (extracted game data, textures, meshes, audio), which is included. No ROMs, disc images,
> compiled game code, RAM dumps or game screenshots are in this repository. The ROM is a
> development tool only (extractors, ROM-vs-C tests); tests that need emulator RAM dumps print `SKIP`.


## Status (November 2026)

Measured counts (docs/070, clean run) — see `docs/051`, `docs/056`, `docs/059` for the audited detail.

| | |
|---|---|
| Functions in the game (all code images) | 2,126 |
| Have C that compiles (generated, ported or hand-written) | ~80–85% |
| Match the ROM with good branch coverage (V2+) | 652 of 1,604 ported (~31% of all 2,126 functions incl. hand ports) |
| Owner's bar — V3, no stubs | 421 of 1,604 ported (plus hand-validated overlays) |

Latest batch (Nov 8): physics phases A–G, wheel forces, contact impulse and the full AI driver
(path search + look-ahead) reach V3; the battle HUD overlay is complete (49/49, V3 on the 7.8 KB
weapon HUD); the per-frame sim step is V3; the renderer has per-combiner shaders, a keyed texture
cache with hi-res replacement and per-object model substitution. Race respawn/init/modes and the
gate follow-ups were cut short by a usage limit and resume next session.

Status (Nov 11, batch 11): every game mode runs from power-on through the game's own menus with 0 stubs; title and attract match the ROM frame for frame side by side (RDRAM compared every frame), and a 1P race matches for frames 0..378. Done = V3 + EMPTY (verified `jr ra; nop` with no caller reading v0/f0): 730 of 2,130 functions (578 V3, 152 EMPTY); VACUOUS down to 111. Every menu screen and the race frame's animated objects are ported and V3. All 787 never-entered functions are classified and labelled (docs/083): no cut game modes survive, but a Controller Pak manager (hold START at power-on), a no-Expansion-Pak audio mode and a hidden EXIT GAME menu item do. No ROM, no snapshots, no game code shipped. Known open: side-by-side divergence at frame 379 (loader queue), audio-thread sync (blind spot), Controller Pak path untestable in the oracle (threads).

The Mac app (`Rush2049-Mac/`) drives the decompiled physics, AI, race logic, HUD and input,
with every venue (6 race tracks, 8 battle arenas, 4 stunt arenas, obstacle course) and all
13 cars. It is not yet a self-running game: the main loop, display-list builders and most of
the MusyX audio engine are still being ported. Next milestone: **playable-first** — boot the
game from its own decompiled main loop (`docs/056` §9).

## Layout

| Path | What |
|---|---|
| `gamecore/` | The decompiled game, as C on an 8 MB RDRAM mirror. One directory per subsystem (`core`, `physics`, `race`, `track`, `objects`, `audio`, `battle`, `modes`, `hud`, `input`, `frontend`, `unlocks`, `debugmenu`, `render`), plus `ported/` (byte-matched C mechanically ported, wave 1) and `wave2/` (non-matching drafts and machine-decompiled C, behaviour-gated). `run_all.sh` runs every test suite. |
| `Rush2049-Mac/` | Native macOS app (SwiftPM). `Resources/` is the single resources folder the app reads. |
| `tools/` | Extraction (`content/`, `content_stunt/`), port pipelines (`port/`, `port2/`), ROM census (`census/`), audio tools, renderer tools, Dreamcast/arcade readers, planning inventory. |
| `assets/` | Extracted assets: GLB/mesh JSON/PNG for cars and venues, decoded audio, cut content (`assets/cut`, `assets/dc_cut`). |
| `docs/` | Project memory: `040` master plan, `041`–`069` workstream reports. Start with `040`, `056` (per-function plan + owner decisions) and `051` (status ledger). |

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
```

The app reads game data from `Rush2049-Mac/Resources/`. See `docs/061` for controls and
what is ROM logic vs labelled stand-in.

## Related projects

- The byte-matching decomp `SFRush2049-decomp` (separate repository) supplies much of the
  matched C that `gamecore/ported` translates.
- Not affiliated with Midway, Atari Games, or any rights holder. San Francisco Rush 2049 is a
  trademark of its respective owners.
