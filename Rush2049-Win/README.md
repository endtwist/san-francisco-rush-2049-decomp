# San Francisco Rush 2049 — Windows app (gamecore)

The Windows twin of `Rush2049-Mac/`: the same decompiled game (**gamecore**, compiled in
place from `../gamecore`) driven by a native C front end on **SDL2 + OpenGL 3.3** instead of
Swift + Metal. Behaviour follows the Mac app file by file (`docs/061`); what is ROM logic and
what is a host stand-in is the same as there.

| Mac (`Rush2049-Mac/Sources`) | Windows (`src/`) |
|---|---|
| `main.swift` (AppKit window, MTKView loop, screenshots) | `main.c` |
| `Game/Game.swift`, `Game/GameCore.swift`, `Game/Interp.swift`, `Input/PadInput.swift` | `game.c` |
| `Rendering/SceneAssets.swift` + stand-in path of `Renderer.swift` | `scene.c` |
| `RenderHLE/*` + `HLEView` (game's own frame DL via gamecore/render) | `hle*.c` |
| `UI/MenuOverlay.swift`, `UI/ROMFont.swift` | `overlay.c` |
| `UI/Frontend.swift` | `frontend.c` |
| `Audio/AudioOutput.swift` (CoreAudio) | `audio.c` (SDL audio) |
| `GameCoreBridge/gcb.c`, `RushFrontend/*.c` | compiled in place from the Mac tree |

The app reads every asset from the one resources folder, `Rush2049-Mac/Resources`
(or `$RUSH_RESOURCES`, or `<exe dir>/Resources`). Nothing is copied.

## Toolchain (portable, nothing installed system-wide)

Unpack into one folder (`$RUSH_TOOLS`, default `D:/Tools`), or point the variables at them:

| | variable | source |
|---|---|---|
| llvm-mingw (clang, lld, llvm-ar/nm, winpthreads), ucrt x86_64 | `LLVM_MINGW` | github.com/mstorsjo/llvm-mingw |
| SDL2 2.x mingw dev package | `SDL2_DIR` | github.com/libsdl-org/SDL releases |
| zlib source (`libz.a` is built on first use) | `ZLIB_DIR` | zlib.net |
| GNU make for Windows (`bin/make.exe`) | `MAKE_DIR` | ezwinports make 4.4 |
| Python 3 | on `PATH` | python.org |

Build from **Git Bash**:

```sh
./build.sh              # gamecore (its own Makefiles) + app -> build/Rush2049.exe (+ SDL2.dll)
./build.sh release      # optimised app build
./build.sh clean        # rebuild everything
```

## Run

```sh
build/Rush2049.exe                                   # menus
RUSH_VENUE=track2 build/Rush2049.exe                 # straight into a venue (mesh name or 0..18)
RUSH_VENUE=track1 RUSH_CAR=5 RUSH_AUTOPILOT=1 build/Rush2049.exe   # test driver
RUSH_RENDER=hle build/Rush2049.exe                   # the game's own frame (or G in a race)
RUSH_BOOT=1 build/Rush2049.exe                       # boot through the game's own main loop
RUSH_VENUE=track1 RUSH_SHOT="300:shot.png" RUSH_SHOT_QUIT=1 build/Rush2049.exe   # screenshot + quit
```

Keys as on the Mac (docs/061): arrows / WASD drive (up/W gas, down/S brake, left-right steer),
E / Q gear up / down, X reverse, Z / Space Z, Enter START. In a race: Esc selector, R restart,
H AI on/off, C orbit camera, P pause, G HLE renderer, L HLE live / captured, I interpolation.
F11 toggles fullscreen. An XInput / SDL game controller works like the Mac's GameController
mapping (A / right trigger gas, B / left trigger brake, shoulders gears, stick steer).

## Windows-specific host differences

- **No `fork()`**: `gcb_standalone_start` (every venue and the menus start from the game's own
  boot, docs/075) runs the boot in a child copy of the executable (`--gcb-sa-child`), which hands
  the RDRAM image back through a temp file. Same request, same bytes.
- `gamecore/core`: the RDRAM mirror is `VirtualAlloc`ed; the `RUSH_GUARD_CODE` code guard
  (SIGSEGV + mprotect) is POSIX-only and off on Windows.
- HLE renderer: one GLSL uber combiner (the Mac app also precompiles specialised combiner
  functions, a speed-up only); GLB model substitution (`RHLEModels.swift`) is not ported
  (`Resources/models` is empty).
- Not ported: the `RUSH_SELFTEST=*` numeric self-tests and the XCTest suite (run
  `gamecore/run_all.sh` for gamecore's own tests).
