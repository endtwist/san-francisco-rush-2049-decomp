# San Francisco Rush 2049 — Windows app (gamecore)

The Windows twin of `Rush2049-Mac/`: the same decompiled game (**gamecore**, compiled in
place from `../gamecore`) driven by a native C host on **SDL2 + OpenGL 3.3** instead of
Swift + Metal. It tracks the **batch 12** Mac app (/084, the 
owner decisions): what is ROM logic and what is host is the same as there.

- **Default: the game boots from its own decompiled spine** (game/boot `boot_run` on a
  host thread: power-on, start-up screens, controller-pak notice, title, the game's own
  menus, SELECT TRACK / car select, race load), shown through the live renderer. There is
  no host-drawn front end. The app sets `RUSH_BOOT=1` itself before `gcb_init` (the
  validated boot configuration) unless `RUSH_VENUE` or `RUSH_SELFTEST` is set; an explicit
  `RUSH_BOOT` is left alone.
- **Developer quick start:** `RUSH_VENUE=<key|index> [RUSH_CAR=n]` goes straight into a race
  started by the game's own code (`gcb_standalone_start`, references/rom-and-resources.md) and stepped by `gcb_step`.
- **Rendering:** one view, the game's own display lists (live frame build) through
  game/render + `src/hle*.c`, with draw-time interpolation. The game draws its own HUD.
  The debug labels (renderer, audio path, a debug line) are off by default: `RUSH_DEBUG_OVERLAY=1`
  starts with them on, **F3** toggles them.
- **Optional extra, NOT original behaviour, off by default:** `RUSH_SHOW_EXIT_GAME=1`
  enables the hidden MAIN MENU row EXIT GAME on the boot path; selecting it quits the app.
  `RUSH_ONLINE=1` turns MAIN MENU row 5 into ONLINE: the planned online screens, drawn by the
  game's own menu code, with demo data (NEW, no networking yet; references/front-end-screens.md).
  `RUSH_UNLOCK_ALL=1` makes everything available (every track, stunt arena, OBSTACLE, battle arena,
  car, circuit and car part) through the game's own ALL CARS / ALL TRACKS / ALL PARTS cheat switches;
  nothing of it is saved on the Controller Pak (NEW; references/unlocks-and-cheats.md).

| Mac (`Rush2049-Mac/Sources`) | Windows (`src/`) |
|---|---|
| `main.swift` (AppKit window, MTKView loop, screenshots) | `main.c` |
| `Game/Game.swift`, `Game/GameCore.swift`, `Input/PadInput.swift`, `Core/Settings.swift` | `game.c` |
| `Rendering/Renderer.swift`, `RenderHLE/*` (game's own frame DL via game/render) | `hle*.c` |
| `UI/MenuOverlay.swift`, `UI/ROMFont.swift` (labels only) | `overlay.c` |
| `Audio/AudioOutput.swift` (CoreAudio) | `audio.c` (SDL audio) |
| `GameCoreBridge/gcb.c` | compiled in place from the Mac tree |

The app reads every asset from the one resources folder, `Rush2049-Mac/Resources`
(or `$RUSH_RESOURCES`, or `<exe dir>/Resources`). Nothing is copied.

## Toolchain (portable, nothing installed system-wide)

Unpack into one folder (`$RUSH_TOOLS`, default `D:/Tools`), or point the variables at them.
Versions the batch-12 build was verified with (cross-compiled from macOS):

| | variable | version verified | source |
|---|---|---|---|
| llvm-mingw (clang, lld, llvm-ar/nm, winpthreads), ucrt | `LLVM_MINGW` | 20261020 (clang 23.1.4); `ucrt-x86_64` on Windows, `ucrt-macos-universal` on a Mac | github.com/mstorsjo/llvm-mingw/releases |
| SDL2 2.x mingw dev package | `SDL2_DIR` | `SDL2-devel-2.32.10-mingw` | github.com/libsdl-org/SDL/releases |
| zlib source (`libz.a` is built with llvm-mingw on first use) | `ZLIB_DIR` | 1.3.2 | github.com/madler/zlib/releases |
| GNU make (`bin/make.exe` on Windows; the system make elsewhere) | `MAKE_DIR` | ezwinports make 4.4 | |
| Python 3 | on `PATH` | | python.org |

Build from **Git Bash** on Windows, or from a shell on macOS / Linux (cross-compile):

```sh
./build.sh              # gamecore (its own Makefiles) + app -> build/Rush2049.exe (+ SDL2.dll)
./build.sh release      # optimised app build
./build.sh clean        # rebuild everything
# cross-compile example (macOS):
LLVM_MINGW=/path/llvm-mingw-20261020-ucrt-macos-universal SDL2_DIR=/path/SDL2-2.32.10 \
  ZLIB_DIR=/path/zlib-1.3.2 GC_BUILD_DIR=/tmp/win-gc ./build.sh
```

Outputs: `build/`, `.gamecore/`, `.gcbuild/` (gamecore intermediates unless `GC_BUILD_DIR`
is set), `.tools/`: all git-ignored.

## Run

```sh
build/Rush2049.exe                                   # the game's own boot and menus
RUSH_SHOW_EXIT_GAME=1 build/Rush2049.exe             # + the MAIN MENU's EXIT GAME row (not original)
RUSH_ONLINE=1 build/Rush2049.exe                     # + MAIN MENU row ONLINE: the online screens, demo data (NEW)
RUSH_UNLOCK_ALL=1 build/Rush2049.exe                 # + every track, arena, car and car part available, not saved (NEW)
RUSH_VENUE=track2 build/Rush2049.exe                 # quick start (track1..6, battle1..8, stunt1..4, obstacle1, or 0..18)
RUSH_VENUE=track1 RUSH_CAR=5 RUSH_AUTOPILOT=1 build/Rush2049.exe   # test driver
RUSH_BOOT_SCRIPT=../tools/playable/scripts/race.txt build/Rush2049.exe   # boot with a scripted pad
RUSH_VENUE=track1 RUSH_SHOT="300:shot.png" RUSH_SHOT_QUIT=1 build/Rush2049.exe   # screenshot + quit
```

Other switches as on the Mac: `RUSH_FIXEDSTEP=1`, `RUSH_HLE_INTERP=0`, `RUSH_AI=0`, `RUSH_LAPS=n`,
`RUSH_AUTOGAS=1`, `RUSH_HANDPHYS=1`, `RUSH_QUIT_AFTER=<s>`.

## Controls (port 1; host input only — the game decides what each N64 button does)

The keyboard and a game controller together produce every N64 button, so the game's cheat
codes can be entered. All held keys count in the same tick (no key
repeat). Same mapping as `Rush2049-Mac/Sources/Input/PadInput.swift` (SDL scancodes,
SDL_GameController):

| N64 button | keyboard | game controller |
|---|---|---|
| analog stick | arrows / WASD (X and Y, full range; X ramps over ~0.15 s) | left stick |
| D-pad | arrows / WASD (with the stick) | D-pad |
| A | X; **in a race also Up / W** (gas) | A, right trigger (gas) |
| B | Escape, Backspace; **in a race also Down / S** (brake) | B, left trigger (brake) |
| START | Return, keypad Enter | Start |
| Z | Space, Z | Y |
| L | Q | L1 (left shoulder) |
| R | E (gear up in a race) | R1 (right shoulder) |
| C-Up / C-Down / C-Left / C-Right | I / K (gear down) / J (reverse) / L | right stick up / down / left / right; X = C-Left |

"In a race" = the game state word 0x801174B4 is 0x200000 (race frame before GO) or 0x400000.
Host keys in a quick-start race only: **R** restart, **H** AI on/off, **P** pause, **F5** live /
captured frame, **F6** draw-time interpolation. **F11** toggles fullscreen (Windows host only).

## Windows-specific host differences

- **No `fork()`**: `gcb_standalone_start` (the quick start; every venue start is the game's
  own boot, references/rom-and-resources.md) runs the boot in a child copy of the executable (`--gcb-sa-child`),
  which hands the info and the RDRAM image back through a temp file. Same request, same
  bytes; a failed child write is reported (exit 3), as the fork child's pipe write.
- `game/core`: the RDRAM mirror is `VirtualAlloc`ed; the `RUSH_GUARD_CODE` code guard
  (SIGSEGV + mprotect) is POSIX-only and off on Windows (no guarded spans pass from the
  start child).
- HLE renderer: one GLSL uber combiner (the Mac app also precompiles specialised combiner
  functions, a speed-up only); GLB model substitution (`RHLEModels.swift`) is not ported.
- Not ported: the `RUSH_SELFTEST=*` numeric self-tests, the XCTest suite, the
  `ShowExitGame` user default (env only), and the dev-only `RUSH_XTRACK` prototype.
