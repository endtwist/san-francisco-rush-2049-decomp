# San Francisco Rush 2049

A decompilation of San Francisco Rush 2049 for the Nintendo 64 (USA version) into C, with native apps
that run it on macOS and Windows.

Every function the game runs has been decompiled, 1,664 in all, and each one has been checked against
the original machine code. The apps boot the game from power-on and play all of it: the menus, single
race, practice, ghost races, circuits, stunt, obstacle courses and battle.

The repository includes the game data extracted from the cartridge (textures, models, audio and the
game's data files), so you don't need a ROM to build or play. It does not include the ROM itself or any
of the original compiled code.

## The code

`game/` is the decompilation of the original game: C that behaves exactly like the cartridge code, one
directory per part of the game (physics, race, track, audio, render, frontend and so on). It is being
rewritten for readability, with named data structures instead of raw memory addresses, without changing
what the game does.

## Building

### macOS

You need macOS 13 or later and the Xcode command line tools.

```sh
cd Rush2049-Mac
./build.sh
```

### Windows

The Windows app is written in C with SDL2 and OpenGL 3.3. It can be cross-compiled from macOS with
llvm-mingw. See [Rush2049-Win/README.md](Rush2049-Win/README.md) for the toolchain and build steps.

## Playing

The game starts at the power-on screens, just like the cartridge. To skip straight into a race, set
`RUSH_VENUE` to a track name, for example `RUSH_VENUE=track1`.

| N64 control | Keyboard |
|---|---|
| Stick and D-pad | Arrow keys or WASD (gas and brake in a race) |
| A | X |
| B | Esc |
| Start | Return |
| Z | Space |
| L and R | Q and E |
| C buttons | I, J, K, L |

Gamepads work too, with every N64 button mapped. The full list is in
[Rush2049-Mac/README.md](Rush2049-Mac/README.md).

### Saves

Controller 1 has a Controller Pak, so records, ghosts and settings are saved like on the real console.
The pak is a 32 KB file in the app's data folder:

- macOS: `~/Library/Application Support/Rush2049/controller_pak_1.mpk`
- Windows: `%APPDATA%\Rush2049\Rush2049\controller_pak_1.mpk`

It uses the same format as mupen64plus `.mpk` files, so saves can be copied to and from that emulator.
`RUSH_PAK=1:rumble` swaps it for a Rumble Pak, and `RUSH_PAK=none` removes it.

### Extras

These are off by default because they aren't part of the original game:

- `RUSH_SHOW_EXIT_GAME=1` shows a hidden EXIT GAME item in the main menu.
- `RUSH_ONLINE=1` adds an ONLINE item to the main menu. The screens work, but there is no networking yet.
- `RUSH_UNLOCK_ALL=1` unlocks everything: all tracks, stunt arenas, OBSTACLE, battle arenas, cars and car
  parts. It switches on the game's own ALL CARS, ALL TRACKS and ALL PARTS cheats, and none of it is saved
  to the Controller Pak, so turning it off brings back your real progress.

## How it works

The decompiled C runs on a copy of the N64's 8 MB of memory, laid out exactly as on the console, so the
game's data stays where the original code expects it. The apps provide the hardware around it: the
controller ports, the Controller Pak, the timers and threads, and the cartridge reads, which are served
from the extracted data files.

Graphics come from the display lists the game builds for the N64's graphics chip. Instead of emulating
that chip, the apps draw the display lists directly with Metal on macOS and OpenGL on Windows. Sound comes
from the game's own MusyX audio engine, decompiled along with everything else.

Each function was verified by running the original MIPS code in an interpreter and the C version from
the same starting state, then comparing all of memory and the return value. The starting states are
memory snapshots captured from the running game, plus variations that push the code down paths the game
rarely takes. Coverage and mutation testing (planting bugs in the C and confirming the comparison catches
them) were used to make sure each function was tested thoroughly.

## Building an N64 ROM

Not possible yet. The C is kept compatible with the N64 (struct layouts match the original, there are no
byte-order assumptions, and pointers are 32-bit on the N64), but a working ROM needs three more pieces:

- **The N64 platform layer.** The apps run the game on a host layer: the operating-system functions on PC threads,
  a high-level renderer and an audio mixer. About 140 functions from Nintendo's libultra and the C runtime are
  replaced by host versions rather than ported. An N64 build needs real versions back, either the original
  library code from the cartridge or an open library such as libdragon, behind an adapter.
- **The RSP microcode.** The N64's graphics and audio co-processor runs Nintendo's graphics microcode and the
  MusyX audio microcode. These are binary code from the original cartridge, not part of this repository; a build
  would take them from your own ROM.
- **A ROM build pipeline:** linking, the ROM header and boot code, and packing the game data into the cartridge
  image.

A ROM built this way would play the same game, but it would not be byte-identical to the original: it would be
compiled with a modern compiler instead of the original one, so its machine code and exact timing differ.

## Repository layout

| Path | Contents |
|---|---|
| `game/` | The decompilation, one directory per part of the game (physics, race, track, audio, render, frontend and so on), with its tests under `game/tests/`. |
| `Rush2049-Mac/` | The macOS app (Swift, Metal). `Resources/` holds the game data both apps read. |
| `Rush2049-Win/` | The Windows app (C, SDL2, OpenGL). |
| `online/` | The lobby server for online play (TypeScript), not yet in use. |
| `tools/` | Data extraction, the decompilation and test tooling, and the refactoring tools. |
| `assets/` | Extracted models, textures and audio, including content cut from the final game and two unreleased courses from the arcade disks. |
| `references/` | What the game does and how its data is laid out: file and track formats, physics, AI, audio, unlocks, saves, cut content and the arcade and Dreamcast versions. |
| `plans/` | Current plans for the remaining work. |

## Running the tests

```sh
game/run_all.sh -j 5
```

This runs every test suite, five at a time. Some tests compare against memory snapshots captured from an
emulator. Those snapshots aren't in the repository, so without them those tests are skipped.

## Credits and legal

Much of the matched C in `game/` was translated from SFRush2049-decomp, a separate
byte-matching decompilation of the game.

This project is not affiliated with Midway, Atari Games or any other rights holder. San Francisco Rush
2049 is a trademark of its respective owners.
