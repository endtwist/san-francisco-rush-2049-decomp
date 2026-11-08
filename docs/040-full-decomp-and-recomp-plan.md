# 040 — Full decompilation plan + recomp plan (agent handoff)

**Goal**: decompile every feature and function of San Francisco Rush 2049 (USA),
then rebuild it as a native app. This doc is the master plan. Part B is
written to be handed to a separate agent with no prior context.

Source of truth for everything below: the ROM at
`/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64`
(0xC00000 bytes, big-endian, CRC-verified) and live RDRAM dumps taken from
mupen64plus while the game runs.

---

## PART A — FULL DECOMPILATION PLAN

### A.1 Scope (measured, not estimated)

From `SFRush2049-decomp/data/rom_symbols.json` (function map with exact
sizes, parsed from the community recomp's symbol table, 2024-11):

| section | vram | code KB | functions | role |
|---|---|---|---|---|
| boot | 0x80000400 | 158.5 | 681 | libultra (os*), libc, boot thread, scheduler, RSP task mgmt, F3DEX2 dispatch |
| main | 0x80086A50 | 548.8 | 1,229 | THE GAME: physics, AI, track, race logic, audio, FX, draw drivers |
| ovl1 | 0x8038A400 | 149.4 | 193 | front-end module (menus, screens, input) — loaded only during menus |
| ovl2 | 0x8038A400 | 37.8 | 49 | battle HUD module |
| **total** | | **894.5** | **2,153** | 228,983 instructions |

- **boot (681 fns)**: ~500 are stock libultra/libc (`osCreateThread`,
  `__sinf`, `memcpy`, ...). Recomp as a host shim, no decomp needed. The
  interesting few: boot thread, scheduler callbacks (`sched_on_retrace`,
  `sched_start_task`), `inflate_rom` (the game's own DEFLATE — already
  reimplemented for track extraction), F3DEX2 ucode dispatch.
- **Game code = 1,471 functions / ~736 KB.** That is the decompilation
  workload. Only ~30 are decompiled today (list in A.3).

### A.2 Ground rules (do not deviate)

1. **Validation or it didn't happen.** Every decompiled function is validated
   against ground truth: RDRAM dumps (mupen64plus headless harness),
   instruction traces, or numeric comparison. The project has never shipped an
   unvalidated decomp and that rule made everything else work.
2. **ROM data is the asset source.** No invented meshes, textures, routes,
   physics constants, strings, or timings. Extraction tools live in
   `/tmp/m64ctl/` (durable copies in `SFRush2049-decomp/tools/`).
3. **All RAM dumps are word-swapped** (mupen64plus quirk) — de-swap by
   reversing each 4-byte word before use.
4. **Structs are byte-exact ROM offsets** with `offsetof` static asserts
   (arm64 host: MIPS pointers go at 8-aligned slots). Proven pattern in
   `car_physics.h`.
5. Memory watchpoints = PHYSICAL addresses; EXEC breakpoints = VIRTUAL.
6. When static analysis is ambiguous, observe the running game (that's how
   the start line, AI routes, car frame, and TLUT layouts were cracked).

### A.3 What is already decompiled & validated (the core is done)

All in `SFRush2049-decomp/src/`, compiled natively (arm64 gcc) and run:

| function | addr | validation |
|---|---|---|
| car integrator | 0x800D0424 | numeric vs RDRAM dumps |
| car engine model | 0x800E2AC4 | constants f428=3.410, f42C=11.253, idle RPM |
| physics pipeline phases A-G | 0x800E114C..0x800E2A64 | compiled + drives visible car |
| pre-phase | 0x800E32CC | compiled |
| AI driver (throttle law) | 0x800E4B58 + 0x800E398C | integrator match gasFlag 0.455 |
| mode-select draw | 0x803A6B50 | renders in app |
| menu input handler | 0x80399D10 | RDRAM state replay |
| UI frame driver | 0x800A04C4 | screen-object walk |
| main-menu draw | 0x803ADDA8 | pixel compare vs emulator |
| AI helper 0x800E398C | 0x800E398C | atan2 steering |

Plus complete data-format knowledge: track OBJS/instances, texture DL format
(v2 rules incl. dxt swizzle), car structs (0x808 bytes, 36 verified field
offsets), AI routes, ROM font (I4 atlases + metrics), menu def/string tables,
TLUT conventions, F3DEX2 VTX/TRI encoding.

### A.4 Feature → function map (what remains, by subsystem)

Entry points known from our analysis + the recomp's 192 named symbols:

**1. Race logic (lap counting, positions, results)** — 0x800D4D84,
0x800E05F0, driver-tail calls from the per-car pipeline. Car+0x7E0 mode
field. UNSCRATCHED — highest gameplay value after menus.

**2. Front-end screens (menu completion)** — ovl1 def table @ 0x8019D8BC,
draw fns mapped in doc 039: mode-select port next, then track/car select
(draw from car-name table 0x8011FA70), pause, results, options.

**3. Audio — biggest untouched subsystem.** Anchors:
`audio_thread_main` @ 0x8008AA40, `music_thread_main` @ 0x800992AC
(⚠ CONFLICT: our analysis calls 0x800992AC `track_render` — verify first!).
ROM-side: sequence + sample bank formats unextracted. Likely Midway custom
(Atari/Midway heritage), possibly the same engine as San Francisco Rush 1 /
Hydro Thunder family. Plan: watchpoint AI DAC registers → mixer → sample
fetch → identify bank format → decode to PCM for the recomp.

**4. track_render** (instance streaming/culling/LOD) 0x800992AC (verify) +
`track_render_process` 0x800A377C + `track_geometry_process` 0x8009C8F0 +
interpreter 0x80096734. Needed for draw distance, pop-in, LOD exactness.

**5. Animated level objects (elevators, trains)** — OBJS instance table
(0x68-byte records @ 0x80345B60 on T1) holds per-instance transforms; the
updater is in the object update path near track_geometry_process. Method:
watchpoint a moving instance's position field in the emulator → decompile the
writer. DE01 DL command = UV-scroll (animated textures) already identified.

**6. Track collision** 0x8009DC50 (road-bounds surface codes) + slope
physics via track_geometry_process — replaces our ground-path stand-in.

**7. Battle mode weapons** — recomp names: WPR_* / WFX_* (mines, missiles,
rockets, shields, battle coins, HEALTHBAR), ovl2 = 49 battle HUD fns.

**8. Stunt system** — trick detection/scoring (strings SPLIT/TRIPLE BONUS at
262+).

**9. Ghost race / save system** — controller-pak (osPfs* already named) +
ghost data format.

**10. FX/particles, weather, bay water** — water = animated TMEM writes
(seen in texture CRC churn: 13 water textures rewritten per frame).

**11. HUD/minimap draw** — race HUD numbers, map polylines (minimap nxt
chain already decoded as the street network).

**12. Input/controller mapping** — 0x801174BC/0x801174B4 button words;
full mapping of sticks/analog in the input thread.

**13. Remaining 13 cars + Tracks 2, 3, 5, 6** — extraction recipe proven
(T1 + T4 done); ~30 min each once automated.

### A.5 Method: how to decompile 1,471 functions without dying

Three tiers:

- **T1 (byte-faithful hand decomp)** — gameplay-critical functions: physics,
  AI, race logic, collision, animation updaters. Method used so far:
  disassemble (mipsdis.py), hand-write C, compile natively, validate vs
  RDRAM ground truth. Rate: ~2-6 functions/session. Budget: physics/AI/race
  core ≈ 150-250 functions.
- **T2 (batch decompile + compile + behavioral test)** — draw code, menu
  logic, HUD, FX. Use mips_to_c (or Ghidra headless pyghidra) for bulk
  bodies, hand-fix FPU semantics (MIPS `mul.s` rounding, `truncate.w.d`
  toward zero, NaN quirks), compile, test by screenshot/state diff vs
  emulator. Budget: ~600-800 functions.
- **T3 (transpile-verify)** — leaf/utility/OS glue: accept batch output
  after a compile + smoke test only. Budget: remainder.

**Sequencing** (each phase ends with a playable increment):
1. Menus complete (ovl1 ports, doc 039 roadmap) → full menu flow
2. Race logic (A.4.1) → real races with lap/position/results
3. Track render + collision + animated objects → exact world behavior
4. Audio end-to-end → real music/sfx
5. Battle + stunt + ghosts → all modes
6. Remaining polish (FX, HUD, water)

### A.6 Tooling inventory (all working today)

- `harness/m64ctl/` — headless mupen64plus control: `cmd` CLI, input
  injection via `buttons.txt`, state saves, FrameCallback RDRAM streaming,
  frontends (m64ctl / m64ctl-vis / m64play), all ground-truth RDRAM dumps,
  save states, and every analysis script. (Migrated from /tmp 2024-11-07.)
- `harness/m64core-dbg/` — modified mupen64plus source with DEBUGGER=1 build
  (ui-console debugger: exec + memory bps, register dumps).
- `SFRush2049-decomp/tools/` — mipsdis.py (MIPS III disassembler),
  rdp_menu.py (mini-RDP 2D renderer), decode_textures_v2.py, extraction
  scripts, build_glb_any.py.
- Ground-truth dumps in `harness/m64ctl/`: `rdram_race2_true.bin`
  (race-resident), `rdram_carselect_ds.bin` (menu-resident),
  `cars/car_00..13.bin`, `menu_dl_main_ds.bin`, `gamecode.bin`,
  `road_file.bin`, save states. (The per-frame win_*.bin dumps and Rice
  texture dumps were lost pre-migration — regenerable via the harness.)
  See harness/README.md.
- Mac app `Rush2049-Mac/` — Swift/Metal renderer for extracted meshes +
  compiled decomp physics + AI cars + menus; proven integration harness.

---

## PART B — RECOMP PLAN (hand this to the recomp agent)

### B.0 Mission

Build **San Francisco Rush 2049 as a native macOS application** where all
game logic comes from decompiled ROM code and all assets come from ROM
extraction. No emulation, no invented content. The project name is
rush-2149-rebuild. Current state: a playable vertical slice (Track 1/4
meshes + textures in Metal, ROM car driven by compiled decomp physics, 7 AI
opponents on ROM racing lines, main menu drawn by decompiled ROM code over
the real display-list background).

### B.1 Target architecture

**Native C recomp (recommended, already proven), not MIPS→host translation.**

```
┌────────────────────────────────────────────────┐
│ Rush2049-Mac (Swift, AppKit + Metal)           │  shell: window, input,
│  Renderer.swift  — 3D: MTLBuffers from meshes  │  timing, compositing
│  ROMFont.swift   — 2D: I4 atlas glyphs         │
│  MenuOverlay     — DL background + fe text      │
├────────────────────────────────────────────────┤
│ gamecore (C, arm64) — ALL decompiled functions  │  SFRush2049-decomp/src
│  physics/  race/  ai/  track/  menu/  audio/     │  compiled with the
│  byte-exact structs; runs on virtual clock      │  existing pattern:
├────────────────────────────────────────────────┤  RushFrontend target
│ platform shim — RDRAM mirror (8 MB), libultra   │
│  os* replacements, VI/VI-retrace events, PI DMA │
│  (assets "DMA" from extracted files, not ROM)   │
├────────────────────────────────────────────────┤
│ assets (extracted, versioned in repo)            │
│  meshes (JSON), textures (PNG), routes, fonts,  │
│  grids, menus, GLB exports, audio (to extract)  │
└────────────────────────────────────────────────┘
```

Why this over N64Recomp-style binary translation: (1) the code must be
*readable and moddable* — it is the user's own game; (2) we already compile
decompiled physics natively and it drives the car correctly; (3) assets are
already in modern formats; (4) validation is per-function, which the binary
approach can't do.

**Key proven patterns to reuse:**
- Byte-exact struct layout via offsetof asserts (car_physics.h).
- The RDRAM-mirror approach for module state (fe_menu.c runs the ROM's menu
  logic against real RDRAM slices; scale up to the full 8 MB mirror).
- 60 Hz fixed-step simulation (`dt = 1/30` at 60 fps = the game's own
  double-speed feel — validate exact tick rate from `car+0x634`).

### B.2 Workstreams & milestones

**M0 — Foundation (repo + harness)**
- Restructure: `gamecore/` C library target (SwiftPM C target or CMake +
  XCFramework), unit-test harness that runs decomp functions against RDRAM
  dump fixtures (the validation infrastructure IS the test suite).
- CI script: build + run all existing validation harnesses.
- Accept: `swift test` or `ctest` green with the 10 existing validated
  functions as fixtures.

**M1 — Full menu flow** (needs decomp of ovl1 screens per doc 039)
- Port remaining screens (mode/track/car select, pause, results, options).
- All screen state from the ROM's own globals (selection @ 0x803B469C etc).
- Accept: navigate boot → mode → track → car → race start entirely with ROM
  logic; every screen pixel-compared against emulator captures.

**M2 — Real race logic**
- Lap counting, checkpoint validation, position ranking, timer, results
  (0x800D4D84, 0x800E05F0 + car+0x7E0 mode field).
- Accept: 3-lap race vs 7 AI cars with correct placement, documented in
  screenshots vs emulator.

**M3 — Exact world**
- track_render (culling/LOD/streaming), track collision (0x8009DC50)
  incl. road bounds + surface codes, slope physics via suspension travel,
  animated objects (elevator/train updaters), water.
- Accept: player cannot leave road except where the N64 allows; elevators
  and trains move on ROM animation curves; draw distance matches.

**M4 — Audio end-to-end** (biggest unknown; start investigation early)
- Extract sequence + sample banks from ROM (format TBD — start from
  audio_thread_main 0x8008AA40 / music_thread_main 0x800992AC, and resolve
  the 0x800992AC naming conflict vs track_render first).
- Decode to PCM, build a CoreAudio mixer honoring the ROM's mix law (or
  decomp the game mixer if feasible).
- Accept: menu music + engine + sfx from real data, correct per-state.

**M5 — All modes**: battle (ovl2 + WPR_/WFX_ weapons), stunt, obstacle,
ghost, circuit, practice. Accept: each mode playable with ROM rules.

**M6 — Content completion**: 14 cars (dumps exist for all), 6 race tracks
+ 8 battle tracks (recipe proven on T1/T4). Accept: every car selectable
and correct; every track selectable and renders clean.

### B.3 Asset inventory (already extracted — use, don't re-extract)

Under `/Users/joshuagross/Source/rush-2149-rebuild/`:
- `Rush2049-Mac/Sources/Resources/` — track1_mesh.json (18.7k tris),
  track4_mesh.json (19.8k), car_mesh.json, texture dirs + manifest.json,
  menu_bg.png (real DL render), flythrough_path.json, ground_path.json,
  ai_routes_track1.json (4 routes, 2,595 nodes), decomp_trajectory.json.
- `assets/png/` — all textures as PNG (296 T1, 272 T4, 21 car) + renders.
- `assets/models/rocket_zx.glb` — validated car model (glTF 2.0).
- `SFRush2049-decomp/data/` — ai_routes, rom_symbols.json (2,153 fns),
  rocketzx_carselect_mesh.json (4,613 tris, 19 parts).
- Formats documented in docs/016-039 (read them; each format was cracked by
  validation, not guesswork — the docs record the constraints).

### B.4 Rules of engagement for the recomp agent

1. Never invent game behavior — if a function isn't decompiled yet, either
   decompile it (follow docs for method) or stub it LOUDLY (the project
   labels stand-ins, never hides them).
2. Every decomp claim must cite a validation artifact (RDRAM diff, trace,
   screenshot vs emulator, numeric match). rom_symbols.json is evidence for
   boundaries/names, NOT ground truth for semantics.
3. MIPS FPU semantics matter: truncation toward zero, no FTZ, `mul.s`
   single-precision rounding. If a value diverges, check FPU first.
4. Word-swap all RDRAM dumps before comparing (mupen64plus quirk).
5. The Mac app is the deliverable — Swift shell + C gamecore; keep the C
   layer platform-clean (it should build on Linux for CI).
6. Docs 001-040 are the project memory. Read 016-039 before touching
   extraction; read 028/032/033 for the physics/AI integration pattern.

### B.5 Known open risks

- **Audio format unknown** (M4) — could be simple or gnarly; timebox the
  first investigation, fall back to emulator-assisted WAV capture for
  reference but ship only decoded ROM data.
- **music_thread_main/track_render address conflict** — resolve with an exec
  breakpoint before M3/M4 work on either.
- **F3DEX2 vertex pipeline edge cases** — the mesh extractor handles the
  known quirks (bank truncation, VTX replacement semantics); new tracks may
  surface new commands — the extractor fails loudly, extend it then.
- **Front-end module state machine** — screens are driven by module state in
  RDRAM (0x803B46xx); the full state graph comes from decomp, not reverse
  engineering by eye.

### B.6 Definition of done (the user's bar)

- Every menu screen renders from ROM data and ROM logic.
- Every mode playable with ROM rules and physics.
- All 6 race tracks + 8 battle tracks, all 14 cars.
- Music and sfx from ROM data.
- Zero hand-drawn/hand-tuned gameplay constants.
- Side-by-side screenshots vs emulator are indistinguishable at a glance.
