# San Francisco Rush 2049

A decompilation of San Francisco Rush 2049 for the Nintendo 64 (USA version) into C, with native apps
that run it on macOS and Windows.

Every function the game runs has been decompiled, 1,664 in all, and each one has been checked against
the original machine code. The apps boot the game from power-on and play all of it: the menus, single
race, practice, ghost races, circuits, stunt, obstacle courses and battle.

The repository holds no game data and none of the original compiled code. You need your own copy of the
San Francisco Rush 2049 (USA) cartridge as a ROM file; one command extracts the game data from it.

## Screenshots

| | |
|---|---|
| ![A race start](screenshots/race-start.png) | ![Racing on a mirrored track](screenshots/race-mirror.png) |
| Race start | Racing on a mirrored track |
| ![The attract mode demo](screenshots/attract.png) | ![Four-player battle](screenshots/battle-4p.png) |
| Attract mode | Four-player battle |
| ![The start menu](screenshots/start-menu.png) | ![A crash on a track driven backward](screenshots/race-backward.png) |
| Start menu | A crash on a track driven backward |

The frames are rendered from the native build's own display lists at the N64's 640×480.

## The code

`game/` is the decompilation of the original game, one directory per part of the game (physics, race,
track, audio, render, frontend and so on). It is ordinary native C: the game's data lives in named C
structures and heap records, and no game code works with raw N64 addresses. It behaves exactly like the
cartridge code; [How it works](#how-it-works) explains how that is checked.

## Building

You need your own San Francisco Rush 2049 (USA) ROM (`.z64`, `.n64` or `.v64`) and Python 3.

1. Clone the repository.
2. Extract the game data from your ROM:

   ```sh
   ./extract.sh path/to/rom.z64
   ```

   Without a path it looks for the ROM in the repository folder, then in `~/Downloads`. It checks that
   the ROM is the USA release and writes the game data to `Rush2049-Mac/Resources`, which both apps read.
   Running it again rewrites the same files.
3. Build.

### macOS

You need macOS 13 or later and the Xcode command line tools.

```sh
cd Rush2049-Mac
./build.sh
```

`build.sh` runs the extraction itself if the data is missing and it finds a ROM. An app started without
the data asks for the ROM and extracts it into `~/Library/Application Support/Rush2049/Resources`.

### Windows

The Windows app is written in C with SDL2 and OpenGL 3.3. It can be cross-compiled from macOS with
llvm-mingw. See [Rush2049-Win/README.md](Rush2049-Win/README.md) for the toolchain and build steps. The
current version builds, but it has not yet been run on Windows.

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
- `RUSH_UNLOCK_ALL=1` unlocks everything: all tracks, stunt arenas, OBSTACLE, battle arenas, cars and car
  parts. It switches on the game's own ALL CARS, ALL TRACKS and ALL PARTS cheats, and none of it is saved
  to the Controller Pak, so turning it off brings back your real progress.

### Remaster pack (optional)

The arcade and Dreamcast editions of the game used the same art at a higher resolution, and the Dreamcast
cars have more detailed bodies. `tools/remaster` builds a pack from **your own disc images** that the Mac and
Windows apps draw in place of the N64 textures, fonts, HUD and car bodies. The pack is view-only: it changes
what is drawn, never what the game does. It is off by default, and the repository stays the faithful port: the
renderer support is a patch you apply yourself. Nothing derived from a ROM or a disc is in this repository, and
the pack must not be shared.

1. **Build the pack** from your Dreamcast discs and/or arcade hard-disk image (after `./extract.sh`):

   ```sh
   tools/remaster/build_pack.sh --dc path/to/dreamcast-discs --arcade path/to/sf2049te.chd
   ```

   `--dc` takes a GD-ROM folder (`.gdi` and its tracks) or a folder of several; per level the newest disc
   that has it is used. `--arcade` takes a MAME CHD (the Tournament Edition matches best) and needs `chdman`.
   Either is enough on its own; the fonts, HUD and car bodies need `--dc`. With `dc-versions/` and
   `sf2049-chd/sf2049te.chd` in the repository folder, no arguments are needed. The script needs Python 3
   with numpy, Pillow, scipy and opencv-python. If your `python3` lacks them, it makes a virtual environment in
   the work folder and installs them there, and nothing else.

   It first makes the N64 side from your extracted game data: the headless runner plays into every venue and
   car, and to every menu, HUD and effect screen. Then it finds each N64 texture in the disc art, through the
   geometry the N64 and Dreamcast levels share and by image, and the menu and HUD art by the N64 texture names.
   Matches are cached, so later runs take minutes; `--venues track1,track3` limits the texture matching to some
   venues. The pack goes to `~/Library/Application Support/Rush2049/Pack`, or to `--out`. Never put it in the
   repository; the script refuses that.
2. **Apply the renderer patch:**

   ```sh
   tools/remaster/apply_patch.sh            # --check: only test it; --revert: take it out again
   ```

   It changes only the app hosts and the renderer (`Rush2049-Mac/Sources`, `Rush2049-Win/src`,
   `Rush2049-Win/build.sh`, `Rush2049-Win/tests`, `tools/render`), never `game/`. It adds the pack loading,
   the car-body replacement and recolouring, font glyphs drawn from their own cells, and a high-quality
   setting. High quality (`RUSH_HQ=1`/`0`, View > High Quality on the Mac, F7 on Windows; on by default when a
   pack is loaded) adds 4× MSAA, 16× anisotropic filtering, real mip chains, alpha-to-coverage cut-outs,
   round wheels, rounded N64 car bodies, per-pixel fog, car paint reflections, a round sky and a widescreen
   race layout (HUD at the screen edges, split-screen views widened; menus stay 4:3). With high quality off,
   the frames are the unpatched renderer's. It also adds a background mode for automated runs
   (`RUSH_BACKGROUND=1`, on with `RUSH_SHOT`): no focus, off-screen, silent.
3. **Build and run:**

   ```sh
   Rush2049-Mac/build.sh
   RUSH_PACK="$HOME/Library/Application Support/Rush2049/Pack" Rush2049-Mac/.build/debug/Rush2049
   ```

   Or set it once with `defaults write Rush2049 Pack <folder>`; `RUSH_PACK=0` turns it off for a run. The
   Windows app reads the same pack with `RUSH_PACK`.

What the pack gives: the textures of the matched venues at the disc art's resolution; the menu screens, HUD
and effects art from the Dreamcast and arcade front ends; the menu and HUD fonts redrawn at up to 8× from the
Dreamcast fonts; the race HUD's digits, frames, progress bars and minimaps redrawn as geometry at 8×; the
Dreamcast bodies of all 13 cars, recoloured to whatever N64 paint the car has; the round wheel and the
rounded-body data for high quality. `references/remaster-car-models.md` explains how the bodies are made and
drawn. Run the tools' tests with `tools/remaster/test.sh`.

The online version of the game (a separate repository) has more that changes `game/` and is not in this patch:
longer view-side draw distances and levels of detail, a texture decode cache, larger display list and scene
pools for 16 cars, and the web build.

## How it works

The game runs as native C. Its data lives in typed structures, and the game's heaps hold typed records
that keep the original's layout and sizes, so the game allocates, frees and fills them exactly as on the
console. Where the original reads past the end of an array, the native code reads the same bytes the
console would, through one mechanism (`ARRAY_AT`). The apps provide the hardware around the game: the
controller ports, the Controller Pak, the timers and threads, and the cartridge reads, which are served
from the extracted data files.

Graphics come from the display lists the game builds for the N64's graphics chip. Instead of emulating
that chip, the apps draw the display lists directly with Metal on macOS and OpenGL on Windows. Sound comes
from the game's own MusyX audio engine, decompiled along with everything else.

[references/native-design.md](references/native-design.md) describes the native state, the heap records, the
platform layer and the checks in detail; [references/code-conventions.md](references/code-conventions.md) has the
naming and N64-portability rules.

### How it is checked

The decompilation was first verified function by function: the original MIPS code ran in an interpreter
and the C version from the same starting state, and all of memory and the return value were compared.
The starting states are memory snapshots captured from the running game, plus variations that push the
code down paths the game rarely takes.

The native version is checked against that verified decompilation:

- **Scripted sessions.** 45 sessions (the menus, races, circuits, stunt, obstacle, battle, Controller Pak
  screens and more) play on both builds, and the watched game state matches field by field, every frame.
- **Whole state.** In 27 sessions the whole game state is compared every frame, word by word.
- **Graphics and sound.** Rendered frames are pixel-identical, and the audio is bit-exact.
- **Boot code.** The boot, scheduler and thread code is compared against the original ROM code, along
  with the decompressors and the C library routines.
- **Per function.** Each function is compared against the decompilation on recorded calls and on
  variations of them, with a written proof for any variation the game can never produce.

The native build follows the console where the earlier decompilation did not: the FPU flushes tiny
(denormal) results to zero, as the N64 does when the game sets that mode, and the PI access queue sits
where the ROM places it. These differences are listed in `tools/native/design_decisions.tsv`.

## Building an N64 ROM

Not possible yet. The C is written to stay portable to the N64: every structure's original layout is recorded
in a layout table, array sizes are the original's, and resource data is converted to host byte order when it is
loaded. On a 64-bit PC the native structs are laid out differently (pointers are 8 bytes), and a few generated
views assume a little-endian host; [references/code-conventions.md](references/code-conventions.md) lists these
exceptions. Beyond that, a working ROM needs three more pieces:

- **The N64 platform layer.** The apps run the game on a host layer: the operating-system functions on PC threads,
  a high-level renderer and an audio mixer. 47 functions from Nintendo's libultra (threads, message queues,
  timers, the video and controller managers) are replaced by host versions rather than ported; they are listed
  in `tools/native/nosrc_accounting.tsv`. An N64 build needs real versions back, either the original library
  code from the cartridge or an open library such as libdragon, behind an adapter.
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
| `Rush2049-Mac/` | The macOS app (Swift, Metal). `./extract.sh` writes the game data both apps read into `Resources/`. |
| `Rush2049-Win/` | The Windows app (C, SDL2, OpenGL). |
| `tools/` | Data extraction (`tools/extract`), the decompilation and test tooling, and the refactoring tools. |
| `assets/` | Empty in a clone. `./extract.sh` writes the audio and the content cut from the final game here; the other exporters need emulator captures or the Dreamcast and arcade disk images ([assets/README.md](assets/README.md)). |
| `references/` | What the game does and how its data is laid out: file and track formats, physics, AI, audio, unlocks, saves, cut content and the arcade and Dreamcast versions. Also how the native C is built and checked, the resource loaders, and the code conventions. |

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
