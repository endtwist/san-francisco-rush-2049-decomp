# San Francisco Rush 2049: decompilation and native rebuild

This is a decompilation of San Francisco Rush 2049 (N64, USA version) into C, with native apps
that run it on macOS (Swift and Metal) and Windows (C, SDL2 and OpenGL). Every function is
checked against the original ROM code.

You don't need a ROM to run it. The apps use the decompiled code plus the extracted game data
in `Rush2049-Mac/Resources` (textures, meshes, audio), which is included. The repository contains
no ROMs, disc images, compiled game code, RAM dumps or game screenshots. A ROM is only needed for
development work: the extraction tools and the ROM-vs-C tests. Tests that need emulator RAM dumps
print `SKIP` without them.

## Status

The game runs entirely from its own decompiled code. The Mac app boots from power-on through the
title screen and menus into every mode: single race, practice, ghost, circuit, stunt, obstacle
and battle. It plays every scripted playthrough to the end, including the race finish, high-score
entry, records, circuit, ghost, stunt and 2-player battle, and no unported code is hit along the
way. Graphics come from the game's own display lists, drawn by a high-level Metal renderer.
Audio is the game's MusyX engine, decompiled. Resources are unpacked by the game's own DEFLATE
decoder, ported from the ROM. The Controller Pak and Rumble Pak are emulated, and saves go to disk.

Function counts (from `tools/coverage`; details per batch in `docs/070`):

| | |
|---|---|
| Functions in the game, all code images | 2,132 |
| Dead code: unreferenced in the ROM, or library code unreachable from live code (`docs/083`) | 468 |
| Live functions | 1,664 |
| Done | 1,664 (100%) |
| Not done yet | 0 |

Only code the shipped game actually runs is counted. A check (`tools/gate/shipped.sh`, `docs/126`)
lists every address the apps and the test runner can dispatch to C and fails if a counted function
isn't among them.

"Done" means one of:

- **V3**: matches the ROM, covers at least 80% of its branch outcomes, and catches at least 80% of
  deliberately planted bugs (mutation testing).
- **NOMUT**: meets V3 except that there's nothing in the function to mutate.
- **REPLACED**: runtime-library code (N64 SDK, C runtime) that the app replaces, with a test that
  exercises the replacement.
- **EMPTY** or **NOOUT**: verified empty, or provably no observable output.

The rules for what counts are at the end of `docs/056`. In short: a branch can be left out of
coverage only with a written proof (`tools/port/data/hwonly.tsv`), a surviving mutant counts as
harmless only after review (`tools/port/data/mutation/equivalent_manual.tsv`), and a port the game
doesn't actually run is never counted (`tools/coverage/data/unshipped.tsv`).

All 21 test suites pass, as do the playthrough, mode, no-ROM, app selftest, Controller Pak and
shipped-code checks. Run side by side with the ROM in an emulator, comparing all of RAM every frame, the title
and attract mode match on every frame and a 1-player race matches up to frame 472 (`docs/081`,
`docs/089`). The divergence at frame 473 comes from the race-load heap and is still open, and the
audio thread isn't synced in that comparison.

Optional extras that are not in the original game: the hidden EXIT GAME menu item; ONLINE screens
built with the game's own menu system (`RUSH_ONLINE=1`, demo data only, `docs/103`); and two
unreleased courses found on the arcade Special and Tournament Edition disks (`assets/arcade_cut`,
`docs/092`). The San Francisco one can be driven as a prototype (`docs/093`, `docs/094`).

## What's next

Every live function is done, and this faithful port is frozen as the reference version (git tag
`reference-v1`). A separate
updated version follows, with readable data structures (`docs/121`), support for 16 players and
online play (`docs/101`).

## Layout

| Path | Contents |
|---|---|
| `gamecore/` | The decompiled game, as C working on a mirror of the N64's 8 MB of RAM. One directory per subsystem (`core`, `physics`, `race`, `track`, `objects`, `audio`, `battle`, `modes`, `hud`, `input`, `frontend`, `unlocks`, `debugmenu`, `render`), plus `ported/` (C translated from byte-matched decomp source) and `wave2/` (C from non-matching drafts, checked by behaviour). `run_all.sh` runs every test suite. |
| `game/` | The updated version (`docs/121`): starts as an exact copy of `gamecore/` at tag `reference-v1`, which stays frozen. Every build and gate targets either tree with `GC_TREE=gamecore` (default) or `game`; `tools/refactor/gate.sh` (G-obj identical object code, G-ram identical RAM every frame) gates each refactor step (`docs/129`). |
| `Rush2049-Mac/` | The macOS app (SwiftPM). `Resources/` holds the game data the apps read. |
| `Rush2049-Win/` | The Windows app (C, SDL2, OpenGL 3.3), a port of the Mac app that reads the same resources. It cross-compiles from macOS with llvm-mingw; see `Rush2049-Win/README.md`. |
| `online/` | Lobby and signalling server for the planned online mode (TypeScript for Vercel). Not deployed. |
| `tools/` | Asset extraction, the porting pipelines, the ROM census, audio and renderer tools, Dreamcast and arcade disc readers, and the coverage and test gates. |
| `assets/` | Extracted assets: cars and venues as GLB, mesh JSON and PNG, decoded audio, and cut content (`assets/cut`, the Dreamcast arenas in `assets/dc_cut`, unreleased arcade courses in `assets/arcade_cut`). |
| `docs/` | Design notes and work reports, numbered. Good starting points: `040` (overall plan), `056` (the per-function method and project decisions), `070` (counts) and `061` (app controls and settings). |

## How functions are validated

Each function is tested by running the original ROM code in a MIPS interpreter and the C version
on the same starting state, using real RAM captures from an emulator plus hand-made variations.
All 8 MB of RAM and the return value have to match. Branch coverage and mutation testing (planting
bugs in the C and checking the tests catch them) then decide the evidence level (`docs/056`).

## Building

```sh
gamecore/run_all.sh                 # every test suite (needs clang; RAM dumps optional; -j N runs N at once)
cd Rush2049-Mac && ./build.sh       # the Mac app (macOS 13+, Xcode toolchain)
game/run_all.sh -j 5                # the updated version's suites (tools/refactor/link_game_data.sh links its fixtures once)
cd Rush2049-Mac && GC_TREE=game ./build.sh   # the Mac app on the updated version
cd Rush2049-Win && ./build.sh       # the Windows app (Git Bash, llvm-mingw and SDL2; see Rush2049-Win/README.md)
```

`RUSH_VENUE=track1` (or any other venue) starts straight in a race.

Keyboard: arrows or WASD for the stick and D-pad (gas and brake in a race), X for A, Esc for B,
Return for START, Space for Z, Q and E for L and R, I/J/K/L for the C buttons. A gamepad covers
every N64 button. The full table is in `Rush2049-Mac/README.md`, and the settings are in `docs/061`.

Controller 1 has a Controller Pak: a 32 KB image in the app's data folder
(`~/Library/Application Support/Rush2049` on Mac, `%APPDATA%\Rush2049\Rush2049` on Windows), in
the same format as mupen64plus `.mpk` files. `RUSH_PAK=1:rumble` swaps it for a Rumble Pak (gamepad
rumble or haptics), and `RUSH_PAK=none` removes it (`docs/111`).

## Related projects

- `SFRush2049-decomp`, a separate byte-matching decompilation, supplies much of the matched C that
  `gamecore/ported` is translated from.
- This project is not affiliated with Midway, Atari Games or any rights holder. San Francisco Rush
  2049 is a trademark of its respective owners.
