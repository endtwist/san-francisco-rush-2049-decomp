# San Francisco Rush 2049 — Windows app

The Windows twin of `Rush2049-Mac/`: the same game code (`../game`, compiled in place by its
own Makefiles) and the same bridge (`Rush2049-Mac/Sources/GameCoreBridge/gcb.c`), driven by a
native C host on **SDL2 + OpenGL 3.3** instead of Swift + Metal. What is game code and what is
host is the same as in the Mac app.

- **The game boots from its own code** (game/boot `boot_run` on a host thread: power-on,
  start-up screens, controller-pak notice, title, the game's own menus, SELECT TRACK / car
  select, race load), shown through the HLE renderer. The host grants one VI field per 1/60 s
  of wall time (`gcb_boot_tick`) and feeds the port-1 pad (`gcb_set_pad`). There is no
  host-drawn front end.
- **Developer quick start:** `RUSH_VENUE=<key|index> [RUSH_CAR=n]` runs the same boot; the
  game's own menus are driven by pad presses (`gcb_boot_quickstart`) up to the race load of
  that venue, then the host pads play it. It runs with no controller accessory unless
  `RUSH_PAK` names one.
- **Rendering:** one view, the gfx task the game's scheduler started, interpreted by
  game/render (`gcb_hle_probe` / `gcb_hle_snapshot` / `gcb_hle_build_ex`) and drawn by
  `src/hle*.c`. The game draws its own HUD. The debug labels (renderer, audio path, a boot
  debug line) are off by default: `RUSH_DEBUG_OVERLAY=1` starts with them on, **F3** toggles them.
- **Audio:** the booted game's RSP audio tasks go to the bridge's high-level mixer
  (`gcb_audio_render`), pulled by SDL audio.
- **Optional extras, off by default:** `RUSH_SHOW_EXIT_GAME=1` enables the hidden MAIN MENU
  row EXIT GAME; selecting it quits the app (not original behaviour). `RUSH_ONLINE=1` turns
  MAIN MENU row 5 into ONLINE: the planned online screens, drawn by the game's own menu code,
  with demo data (NEW, no networking yet; references/front-end-screens.md). `RUSH_UNLOCK_ALL=1`
  makes every track, stunt arena, OBSTACLE, battle arena, car, circuit and car part available
  through the game's own ALL CARS / ALL TRACKS / ALL PARTS cheat switches; nothing of it is
  saved on the Controller Pak (NEW; references/unlocks-and-cheats.md).

| Mac (`Rush2049-Mac/Sources`) | Windows (`src/`) |
|---|---|
| `main.swift` (AppKit window, MTKView loop), `Game/Game.swift` `Screenshotter` | `main.c` |
| `Game/Game.swift`, `Game/GameCore.swift`, `Input/PadInput.swift`, `Core/Settings.swift` | `game.c` |
| `Rendering/Renderer.swift` (`HLEView`), `RenderHLE/*` | `hle*.c` |
| `UI/MenuOverlay.swift`, `UI/ROMFont.swift` (labels only) | `overlay.c` |
| `Audio/AudioOutput.swift` (AVAudioEngine) | `audio.c` (SDL audio) |
| `Core/ResourceFolder.swift` | `util.c` |
| `GameCoreBridge/gcb.c` | compiled in place from the Mac tree |

The app reads every asset from the one resources folder, `Rush2049-Mac/Resources`
(or `$RUSH_RESOURCES`, or `<exe dir>/Resources`). Nothing is copied.

## Build

`build.sh` mirrors `Rush2049-Mac/build.sh`: `scripts/build_gamecore.sh` builds the game code
with game/'s own Makefiles (`game/Makefile` -> `libgamecore.a`, `game/runtime/Makefile` ->
`libgamecore_ported.a`) and merges them into `.gamecore-game/libgamecore_app.a`, exactly as
`Rush2049-Mac/scripts/build_gamecore.sh` does; then the bridge (the flags of the Mac
`GameCoreBridge` target) and `src/*.c` are compiled and linked against SDL2, zlib and OpenGL.

### Toolchain (portable, nothing installed system-wide)

Unpack into one folder (`$RUSH_TOOLS`, default `D:/Tools`), or point the variables at them:

| | variable | version verified | source |
|---|---|---|---|
| llvm-mingw (clang, lld, llvm-ar/nm, winpthreads), ucrt | `LLVM_MINGW` | 20261117 (clang 23.1.6); `ucrt-x86_64` on Windows, `ucrt-macos-universal` on a Mac | github.com/mstorsjo/llvm-mingw/releases |
| SDL2 2.x mingw dev package | `SDL2_DIR` | `SDL2-devel-2.32.10-mingw` | github.com/libsdl-org/SDL/releases |
| zlib source (`libz.a` is built into `build-game/zlib` on first use) | `ZLIB_DIR` | 1.4 | github.com/madler/zlib/releases |
| GNU make (`bin/make.exe` on Windows; the system make elsewhere) | `MAKE_DIR` | ezwinports make 4.4 | |

llvm-mingw's clang 23 makes `-Wincompatible-pointer-types` an error by default (Apple clang 21
makes it a warning); `scripts/build_gamecore.sh` keeps it a warning for the game code, so both
compilers build the same sources.

Build from **Git Bash** on Windows, or from a shell on macOS / Linux (cross-compile):

```sh
./build.sh              # game code (its own Makefiles) + app -> build-game/Rush2049.exe (+ SDL2.dll)
./build.sh release      # optimised app build (the game code is always -O2)
./build.sh clean        # rebuild everything
# cross-compile example (macOS):
LLVM_MINGW=/path/llvm-mingw-20261117-ucrt-macos-universal SDL2_DIR=/path/SDL2-2.32.10 \
  ZLIB_DIR=/path/zlib-1.4 GC_BUILD_DIR=/tmp/win-gc JOBS=4 ./build.sh release
```

`GC_BUILD_DIR` holds the game intermediates (default `.gcbuild-game/`); a build dir holds the
objects of one tree only (`tools/refactor/tree.sh`), so use a fresh one for a new tree.
`GC_TREE` selects a scratch copy of game/ as on the Mac. Outputs: `build-<tree>/`,
`.gamecore-<tree>/`, `.gcbuild-<tree>/`: all git-ignored.

## Run

```sh
build-game/Rush2049.exe                                   # the game's own boot and menus
RUSH_SHOW_EXIT_GAME=1 build-game/Rush2049.exe             # + the MAIN MENU's EXIT GAME row (not original)
RUSH_ONLINE=1 build-game/Rush2049.exe                     # + MAIN MENU row ONLINE: the online screens, demo data (NEW)
RUSH_UNLOCK_ALL=1 build-game/Rush2049.exe                 # + everything available, not saved (NEW)
RUSH_VENUE=track2 build-game/Rush2049.exe                 # quick start (track1..6, battle1..8, stunt1..4, obstacle1, or 0..18)
RUSH_VENUE=track1 RUSH_CAR=5 RUSH_AUTOPILOT=1 build-game/Rush2049.exe   # test driver
RUSH_BOOT_SCRIPT=../tools/playable/scripts/race.txt build-game/Rush2049.exe   # boot with a scripted pad
RUSH_VENUE=track1 RUSH_SHOT="300:shot.png" RUSH_SHOT_QUIT=1 build-game/Rush2049.exe   # screenshot + quit
```

Other switches as on the Mac: `RUSH_FIXEDSTEP=1` (one field per display frame; also set by
`RUSH_SHOT` and `RUSH_AUTOPILOT`: each frame is latched at the field's retrace and built before
it is drawn), `RUSH_HLE_INTERP=0`, `RUSH_AI=0`, `RUSH_LAPS=n`, `RUSH_AUTOGAS=1`,
`RUSH_PAK=none|1:mem,2:rumble`, `RUSH_QUIT_AFTER=<s>`, `RUSH_AUDIO=0`, `RUSH_AUDIO_GAIN`,
`RUSH_AUDIO_REC=<file.wav>`, `RUSH_HLE_TRACE=1|interp`, `RUSH_HLE_DUMP=<file.png>`.
The Controller Pak image lives in `%APPDATA%\Rush2049\Rush2049\` (SDL pref path).

## Controls (port 1; host input only — the game decides what each N64 button does)

The keyboard and a game controller together produce every N64 button, so the game's cheat
codes can be entered. All held keys count in the same tick (no key repeat). Same mapping as
`Rush2049-Mac/Sources/Input/PadInput.swift` (SDL scancodes, SDL_GameController):

| N64 button | keyboard | game controller |
|---|---|---|
| analog stick | arrows / WASD (X and Y, full range; X ramps over ~0.15 s) | left stick |
| D-pad | arrows / WASD outside races (with the stick) | D-pad |
| A | X; **in a race also Up / W** (gas) | A, right trigger (gas) |
| B | Escape, Backspace; **in a race also Down / S** (brake) | B, left trigger (brake) |
| START | Return, keypad Enter | Start |
| Z | Space, Z | Y |
| L | Q | L1 (left shoulder) |
| R | E (gear up in a race) | R1 (right shoulder) |
| C-Up / C-Down / C-Left / C-Right | I / K (gear down) / J (reverse) / L | right stick up / down / left / right; X = C-Left |

"In a race" = the game state word 0x801174B4 is 0x200000 (race frame before GO) or 0x400000,
and no in-race panel (pause menu) is up. Host keys in the quick start only: **H** AI on/off,
**P** pause, **F6** draw-time interpolation. **F11** toggles fullscreen (Windows host only).
The Rumble Pak's motor drives the first game controller's rumble.

## Windows-specific host differences

- `game/native/platform.c`: a thread's host stack bounds come from
  `GetCurrentThreadStackLimits` (recorded when the thread starts), as there is no
  `pthread_get_stackaddr_np` on Windows.
- HLE renderer: one GLSL uber combiner (the Mac app also precompiles specialised combiner
  functions, a speed-up only); GLB model substitution (`RHLEModels.swift`) is not ported.
- Not ported: the XCTest suite and the `ShowExitGame` / `Online` / `UnlockAll` user
  defaults (environment variables only).
