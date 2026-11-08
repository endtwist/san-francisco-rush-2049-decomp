# 061 — gamecore in the Mac app (play-testable build)

> **Update 2026-11-08 (app lane, pass 3) — read sec. P3 first**, then sec. 0
> (pass 2). Where they conflict, P3 wins; sections 1–7 are the pass-1 record.

## P3. Pass 3: what changed, what is ROM logic, what is a stand-in

### P3.1 Sim step + race frame (task item 1)

`gcb_step` (Sources/GameCoreBridge/gcb.c) per 1/60 s tick:

| order | call | source | status |
|---|---|---|---|
| 1 | pad read 0x800E73D8, pad process 0x800E7134, process inputs 0x800C997C | gamecore/input | ROM; call site HOST (controller thread not ported) |
| 2 | `race_sim_step` 0x800E6AF8 | gamecore/race, V3 (docs/064) | ROM |
| 3 | **every 2nd tick:** `race_frame_update` 0x800FA9B4 → 0x800EC0DC → 0x800E847C, per-player update 0x800EB90C (race lane hand port, registered), mode branches, `race_check_checkpoints` 0x800F8EC8, re-placed-car handling, 0x800BD2C8 / 0x800CF69C / 0x800F0100 | gamecore/race/race_frame.c, oracle **VALIDATED 1632/1632**, branch outcomes 46/48 (run here: `oracle_hand` on `cases_race_frame_*.txt`) | ROM function; **call site HOST**: its ROM caller is the race state handler 0x800FBF88 on the game thread (not ported), which runs once per rendered frame = 2 ticks in every capture |
| 4 | GO: state 0x200000 → 0x400000 when the race clock ≥ 0 | — | **BRIDGE rule**. In the ROM: 0x800FBF88 at 0x800FC230 requests 0x801174B8 = 0x400000, the state switch 0x800CA3B4 applies it; neither ported |

Gone since pass 2: the bridge call site of 0x800E847C + `race_check_checkpoints`
(now reached through `race_frame_update`, as in the ROM). Bridge rules 1–5 of
sec. 6 stay deleted.

Dispatch (`gcb_init`) now builds the runtime's own hand table:
`pp_hand_install()` (ported/hand built-ins: gamecore/race hand ports, race
hooks → pp_call) + **every discovered lane** `ported/hand/<key>_adapters.c`
(today `race`, `battle`), then the wave-2 tables **only where no hand port
exists** (docs/058) and **never a row whose wave-2 gate says KFAIL/FAIL**, then
this file's adapters. `scripts/build_gamecore.sh` compiles the adapter lanes
(the production `libgamecore_ported.a` leaves them out), generates
`pp_hand_discovered_register()` by the same glob as ported/Makefile, drops a
libgamecore object when an adapter unit `#include`s the same source (sim_step,
race_frame, player_update, race_init, stunt_frame today; partial overlap =
error) and checks duplicate symbols **before** replacing the app archive.

Fixes found on the way (all in owned files):

- **Driving restored** (sec. 0.6 regression): 0x800AC9BC is now registered to
  gamecore/track `trk_grid_descend` (hand port, PAIR, track/STATUS.md), the
  same pattern as `trk_edge_near`. Owner of the missing registration remains
  ported/ (it is still a loud stub in ported's own production table).
- **wave-2 KFAIL port excluded**: `entity_spawn_init` 0x8008EA10 (wave2/loop
  STATUS: KFAIL 0/29, wrong signature) was registered by wave2/loop and
  faulted on every call from 0x800B0180 inside race_frame_update. It is now a
  loud stub (`gcb_w2_known_fail[]`, generated from the wave-2 STATUS rows).
  Needs a hand port (owner wave2/loop).

### P3.2 Audio (item 2)

Unchanged from sec. 0.2 and still exactly right: mixer bridge linked
(`gcb_audio_*` → gamecore/audio), `AudioOutput` started from `main.swift`,
producer hook 0x8000DF80 → `gc_audio_submit_task`. **Music and sfx are only as
complete as the MusyX engine port** (docs/063 sec. 6: 182 PASS / 96 UNTESTED,
181 static engine functions not decompiled) — today no ported code submits an
audio task, the output is silence, and the HUD says so. The engine-sound and
voice-op STUBs of sec. 3 remain.

### P3.3 HLE renderer (item 3)

Toggle G / `RUSH_RENDER=hle`, path as sec. 0.3, with two changes:

- **Source = the captured frame**, not the live mirror, until ported code
  submits a gfx task (source 1 = the 0x8000DF80 hook, live mirror). Reason,
  measured: with race_frame_update running, ported per-frame code rewrites
  buffers that the stale captured command stream points at; after 10 ticks on
  T2 the interpreter ran 2,000,000-command LOADBLOCK loops (~100 s per probe).
  That mix is no frame the ROM built; the start image as loaded is.
  `gcb_load_snapshot*` keeps a copy; the VI-displayed task is found once per load.
- **Host view**: the drawable aspect goes to `rdl_set_host_view` and the build
  uses `rdl_host_clip_x_scale()` (docs/065 sec. 7, widescreen x clip).

With the current RenderHLE + gamecore/render the frame is **fully textured**
(the flat-texture / translucent-rect problem of sec. 0.3 is gone on the
renderer side): T1 391 draws / 2,551 tris / 969 textures (339 from
`Resources/textures`), T2 211 draws / 1,087 tris. Build time 0.01–0.02 s per
frame (was 3–8 s). Still **frozen**: the DL builders are not ported.
No RenderHLE API change needed.

### P3.4 Legacy paths (item 4)

- `Renderer.loadTrackMesh` & co. were removed in pass 2. Pass 3 also takes the
  **invented pre-gamecore Swift code out of the build**: `Sources/Physics/*`
  (approximation physics), `Core/Cars.swift` (made-up torque curves / car
  defs), `Core/Tracks.swift` (generated tracks), `Core/Types.swift`,
  `Core/TrackData.swift` → `Legacy/Sources/` (not compiled). The chase camera
  reads the player pose from the mirror (`Renderer.CarPose`); the self-test
  lost its OLD-SWIFT column (OLD-DECOMP stays).
- Key edges: `input.update()` cleared key-down edges before `game.update()`
  read them; order fixed.
- One-lap test: `testOneLapFinishAIOn` (AI **on**, test driver) passes again.

### P3.5 One resources folder (item 5)

As sec. 0.5, plus: the car names are no longer compiled into Swift
(`romCarNames`/`romMainMenu`/`romTrackList` deleted). `romCarNames` is read at
run time from the start image `Resources/start/snap_t1_car00.gz` through the
ROM's pointer table 0x80110D70 (`gcb_snapshot_read`, live mirror untouched),
one entry per Track 1 car start state present. Remaining host text: the debug
venue list labels in `GameCore.swift` (`TRACK 1`…, labelled DEBUG SELECTOR).

### P3.6 Evidence

| check | result |
|---|---|
| `swift test` | **10/10 pass** (8 s): venues load, T1 car XOR, drive west on T1, **one lap AI on** (finished, lap 1), steering, hand == wave-1 physics, clock + HUD, sim-step ticks, audio linked + silent, HLE captured frame (draws >100, VI task, RDLF >100 KB, unchanged after 10 ticks, not rebuilt) |
| `RUSH_SELFTEST=physics` | exit 0: ROM car 429.7 ft in 5 s on the road, hand == wave-1 on all 300 frames |
| 1,200 ticks each, C harness on the app lib: T1, T2, T3, T4, battle 3, stunt 2, obstacle 1 | race_frame_update: 0 faults; car-update guard: 1 fault (car 5, as in pass 1) on T1/T2/T3/battle 3/obstacle 1, 0 on T4/stunt 2 |
| loud stubs reached per run | 0x800DFBA0, 0x800AEB54 (camera_position_update, VACUOUS), 0x800C5644 (camera_play_script, VACUOUS), 0x8008EA10 (KFAIL, excluded), engine-sound + voice STUBs, 0x800A43FC (pad_read), 0x80094EC8 (minimap) |

| | |
|---|---|
| ![T1](061-p3-simstep-track1.png) T1, car 5 (name read from the ROM table), test driver, AI on, stand-in scene | ![HLE T1](061-p3-hle-track1.png) G on T1: the captured game frame via RenderHLE, textured |
| ![HLE T2](061-p3-hle-track2.png) G on T2 | ![cars](061-p3-menu-cars.png) debug car selector, names from the start image |

### P3.7 ROM logic vs stand-in (pass 3)

| piece | state |
|---|---|
| per-tick sim (race_sim_step) | **ROM**, V3 |
| per-frame race update (race_frame_update → per-player update, checkpoints, laps, places, re-place handling) | **ROM** functions (race lane levels); call site HOST (every 2nd tick) |
| car physics, AI, input mapping, quadtree collision lookup (trk_grid_descend) | ROM functions at their own levels |
| GO flip | **BRIDGE rule** |
| pad read call site, tick scheduling from wall time, 2-tick game-frame cadence | HOST |
| fault guard, AI-off switch (H / RUSH_AI=0), test driver | HOST dev tools |
| audio | mixer + output real; producer hook idle; **silent** (MusyX engine not native) |
| renderer default | STAND-IN (extracted meshes + host chase camera) |
| renderer G | real HLE path on the **captured** frame (DL builders not ported) |
| start states | STAND-IN snapshots (boot / race init not driven) |
| car names | ROM text read from the start image at run time |
| menus title/main/mode | decompiled front end; car/track select = debug selector |

### P3.8 For other lanes (documentation only; nothing was asked)

- **ported/ (port/gatefix):** register 0x800AC9BC (gamecore/track
  `trk_grid_descend` is a validated hand port); consider shipping the hand
  adapter lanes in a production object so apps need not compile them.
- **wave2/loop:** stop registering KFAIL rows (0x8008EA10).
- **race lane:** port 0x800FBF88 (state handler, GO request) + 0x800CA3B4 so
  the GO bridge rule and the HOST call site of race_frame_update can go.
- **RenderHLE:** no change needed.

## 0. Pass 2: what changed, what is ROM logic, what is a stand-in

### 0.1 Sim step (task item 1)

`gcb_step` (Sources/GameCoreBridge/gcb.c) per tick:

| order | call | source | status |
|---|---|---|---|
| 1 | `in_pad_read` 0x800E73D8, `in_pad_process` 0x800E7134, `in_process_inputs` 0x800C997C | gamecore/input hand ports | ROM; their call site (controller thread) = HOST |
| 2 | `race_sim_step` 0x800E6AF8: clock, speeds, car controls 0x800E681C, local-player timebase / auto clutch 0x800E5C9C / reset request / car update 0x800E56F8, AI round-robin (2–3 AI cars per tick), `players_race_update` when the AI cursor wraps, 0x800DEC8C | gamecore/race, **V3** (docs/064) | ROM |
| 3 | 0x800E847C, `race_check_checkpoints` 0x800F8EC8 | wave-2 / gamecore/race | ROM functions, **BRIDGE call site** (real caller 0x800EB90C not ported; docs/064 sec. 4) |
| 4 | GO: state 0x200000 → 0x400000 when the race clock ≥ 0 | — | **BRIDGE rule** (countdown/state code not ported; docs/064 sec. 4) |

Deleted (docs/064 sec. 4, obsolete): rule 1 (host car order / every car every
frame), rule 2 (+0x718 seeded to 1/60), rule 3 (host frame counter +0x710 and
its GO side effect), rule 4 (+0x714 = clock after the step), rule 5 (host auto
clutch), and the host `race_clock_tick` call.

Hand-table entries added in gcb.c: 0x800E6AF8 → `race_sim_step`; 0x800E681C →
`in_car_controls` (validated hand port primary over the wave-1 port, docs/058
rule); 0x800E56F8 → wrapper around the wave-2 port = **fault guard** (dev
safety net; restores car + record on a fault) + the **AI-off dev switch**
(H / `RUSH_AI=0`: updates of non-human cars are skipped; the ROM has no such
switch; default on, so with AI on every call reaches the port unchanged).

Timing: `Game.update` runs as many ticks as wall time asks for (60 Hz,
`CACurrentMediaTime` accumulator, cap 0.25 s); `RUSH_FIXEDSTEP=1`,
`RUSH_SHOT` or `RUSH_AUTOPILOT` give 1 tick per frame (reproducible runs).

### 0.2 Audio (item 2)

`gamecore/audio/audio_out.h` is linked through gcb (`gcb_audio_init/render/
set_gain/submit_task`); `AudioOutput.swift` calls those directly (no dlsym) and
`main.swift` starts it (`RUSH_AUDIO=0` off, `RUSH_AUDIO_GAIN`). Producer: a
hand-table hook at 0x8000DF80 (symbol file `osSpTaskLoad_full`) sends type-2
OSTasks to `gc_audio_submit_task` (data_ptr +0x30, data_size +0x34) and
records type-1 tasks for the renderer — class h (platform equivalent of the
RSP), unvalidated, **idle**: no ported function reaches it, because the audio
thread 0x8008AA40 → 0x80013DEC, the scheduler and the DL builders are not
ported. **Music and sfx are only as complete as the MusyX engine port** (docs/063
sec. 6: 182 PASS / 96 UNTESTED, 181 static functions not decompiled). Today the
output is silence; the HUD says so (`AUDIO: MIXER LINKED, SILENT UNTIL THE
MUSYX ENGINE PORT RUNS`, debug line `AUDIO 48K TASKS 0`). The engine-sound and
voice-op STUB adapters of sec. 3 remain (they fault on snapshot voice handles).

### 0.3 HLE renderer phase-2 hookup (item 3)

Toggle: **G** in a race, or `RUSH_RENDER=hle`. Path:

```
gcb_hle_probe (main thread, every 30 frames): pick task -> rdl_run_frame, no texture decode -> FNV hash
   task = last type-1 task seen at the 0x8000DF80 hook, else the VI-displayed task in RDRAM
          (rdl_find_gfx_tasks; the one whose last colour image == VI framebuffer word 0x80030A44, docs/065 4.1)
new hash -> gcb_hle_snapshot (8 MB copy) -> background queue: gcb_hle_build (rdl_run_frame with texture
          decode + docs/062 keys, rdl_pack_frame "RDLF" blob) -> RHLEFrame(packed:)
every frame: RHLERenderer(device, .bgra8Unorm, .depth32Float, resources: Resources/).encode(frame,
          into: the MTKView's render pass, width/height = drawable; config.aspect = drawable aspect)
```

The texture decode takes 3–8 s per frame on the race snapshots (measured in
gcb, -O2 library), hence the probe/build split. **The image is frozen**: the
game's display-list builders are not ported, so on a snapshot the DL in RDRAM
is the frame the ROM built at capture time (probe hash unchanged after ticks:
`testHLEFrameFromMirror`). Labelled on screen. Geometry, cars and HUD rects of
the game frame appear (389 draws / 2,557 tris on T1, 209 / 1,083 on T2), but in
the RenderHLE build present at the time of writing the textures come out flat
and a large translucent rect covers the lower screen — both in `encode` and in
RenderHLE's own offscreen `render` of the same packed frame
(`dumps/app/hle_offscreen_t1.png`, `RUSH_HLE_DUMP=out.png`), so it is on the
renderer side, not the feed; RenderHLE was being rewritten during this pass.

### 0.4 Legacy path removed, one-lap test with AI on (item 4)

`Renderer.loadTrackData/loadTrackMesh/loadCarMesh/loadFlyPath/loadGroundPath`,
the box car, ground grid and fly-through camera are gone (docs/062 keys broke
the TEX-pointer lookup; nothing in the gamecore app used them).
`TrackMeshData`, `Game/AICar.swift` and the legacy-only files moved to
`Rush2049-Mac/Legacy/` (not read). Menus now draw over a clear frame.
`testOneLapFinish` (AI frozen) is replaced by `testOneLapFinishAIOn`.

### 0.5 One resources folder (item 5)

`Rush2049-Mac/Resources/` (README there): `textures/<KEY>.png` (1,323 keyed
PNGs, converted from the per-venue `.rgba` by `scripts/migrate_resources.py`),
`meshes/` (stand-in scene meshes + texture tables), `start/` (start-state
snapshots), `frontend/`, `ui/`, `dev/`, empty `models/` and `data/`. Located by
`Sources/Core/ResourceFolder.swift` (`$RUSH_RESOURCES`, next to the executable,
app bundle, dev tree). Package.swift has no `resources:` any more (only
Rush2049.metal is processed). No ROM step anywhere. `make_snapshots.sh` writes
`Resources/start`.

### 0.6 Upstream regression found (blocks driving; not this lane)

With the wave-1 library regenerated at 13:14–13:26 (port.py 1.4), **every car
falls through the ground**: `ported/gen/track/handbrake_apply.c` (0x800ACA9C,
quadtree lookup) now `pp_call`s 0x800AC9BC, which is not registered → loud stub
returns 0 → no collision polygons. Found by bisecting the old (09:59) vs new
wave-1 objects: replacing only `handbrake_apply.o` with the old object restores
driving. Same failure with the pass-1 gcb.c, so it is not the sim-step wiring.
Owner: ported/ (port/gatefix lane) — register 0x800AC9BC.

### 0.7 Evidence

| check | real library (as built) | diagnostic library (same, old `handbrake_apply.o`) |
|---|---|---|
| `swift test` 10 XCTests | 3 FAIL (drive on T1, one lap, steering: all from sec. 0.6), 7 pass | **10/10 pass** |
| one lap T1, car 5, test driver, **AI on** | car falls | finished, lap 1, place 6th of 6, 73.71 s, 1 guarded fault |
| `RUSH_SELFTEST=physics` | car not on road (falls) | — |
| sim step ticks (`testSimStepDrivesTicks`) | pass: 30 gcb_step = ticks +30, clock = ticks × tick_len, player +0x710 = ticks, AI +0x710 within 3 | pass |
| audio (`testAudioBridgeLinkedAndSilent`) | pass: linked, 0 tasks, silence | pass |
| HLE feed (`testHLEFrameFromMirror`) | pass: >100 draws, VI-displayed task, packed blob, hash stable | pass |

Screenshots (taken with the diagnostic library, so the cars stay on the road):

| | |
|---|---|
| ![sim step T1](061-simstep-track1.png) T1 under `race_sim_step`, AI on, test driver, stand-in scene | ![HLE T1](061-hle-track1.png) G: the game's own frame DL (frozen) via RenderHLE |
| ![HLE T2](061-hle-track2.png) G on Track 2 | ![menu](061-menu-resources.png) menus from `Resources/ui` + `frontend` |

### 0.8 ROM logic vs stand-in (pass 2)

| piece | state |
|---|---|
| per-tick sim (clock, speeds, controls, timebase, clutch, reset request, car update, AI schedule, players_race_update) | **ROM** (race_sim_step V3 + its callees' own levels) |
| car physics, AI drivers, input mapping, checkpoints/laps/places/finish | ROM functions (levels per their STATUS rows); checkpoint + 0x800E847C call site = BRIDGE |
| GO flip | BRIDGE rule |
| pad read call site, tick scheduling from wall time | HOST |
| fault guard, AI-off switch, test driver | HOST dev tools |
| audio | mixer + output real; producer hook idle; **silent** (MusyX engine not native) |
| renderer default | STAND-IN (extracted meshes + host chase camera) |
| renderer G | game DL via HLE (real path), **frozen** (DL builders not ported); textures flat in current RenderHLE |
| HUD (stand-in scene) | ROM speedo/clock/minimap bodies as before; LAP/POS layout stand-in |
| start states | STAND-IN snapshots (boot / race init not ported) |
| front-end strings/car names compiled into Swift (`romCarNames`, `romMainMenu`) | ROM-derived text in app source — to move to `Resources/frontend` |

### 0.9 API notes for other lanes (nothing was asked of them)

- **RenderHLE:** the app uses `RHLEFrame(packed:)` + `RHLERenderer(device:colorFormat:depthFormat:resources:)` + `encode(_:into:width:height:)` exactly as documented in RHLERenderer.swift. Useful additions: a letterbox option (4:3 inside a wider target without widening 3D) and an async/fast texture decode in gamecore/render (3–8 s per frame today).
- **shims lane:** real `osSpTaskStart`/`osViSwapBuffer` shims should call `gcb`'s endpoints (`gcb_audio_submit_task`; the gfx task record) — or move the 0x8000DF80 hook into the shim table.
- **port/gatefix:** sec. 0.6.

**Outcome.** `Rush2049-Mac` now runs the game on **gamecore**: the decompiled ROM
code running on gamecore's 8 MB RDRAM mirror. Every frame the app hands port-0
pad bytes to the ROM input chain, runs the ROM per-car update (physics + AI) for
every car, runs the ROM race logic, and draws what the mirror says. The old
Swift approximation physics and the pre-fix `RushPhysics` C target are gone from
the play path (RushPhysics deleted; the Swift physics is kept only as the "old"
column of the numeric check). Races start from in-race RDRAM images captured
from the real ROM. All 6 tracks, 8 battle arenas, 4 stunt arenas, OBSTACLE 1
and all 13 cars load and drive. A full race (start grid → GO → 6 checkpoints →
lap → finish place/time) completes under ROM race logic. Audio is not ported.

Evidence levels (docs/056): the integration itself is **V2** (runs, numeric
checks + XCTests on the app's own state); every ROM function it calls carries the
level from its own STATUS row (hand ports, wave-1 and wave-2 oracle PASS). The
host rules listed in sec. 6 are V1 (inferred from dumps), stated as such.

![race HUD, Track 1, AI on](061-race-hud-track1.png)

## 1. How to run

```
cd Rush2049-Mac
./build.sh                       # gamecore lib + swift build (GC_BUILD_DIR, default /tmp/app061-build)
swift run                        # menus
RUSH_VENUE=track2 swift run      # straight into a venue (mesh name or index 0..18)
RUSH_VENUE=track1 RUSH_CAR=5 swift run
swift test                       # 7 XCTests on gamecore-in-the-app
RUSH_SELFTEST=physics .build/debug/Rush2049   # numeric check (sec. 4), exit 0 = pass
```

Environment switches (all optional): `RUSH_AI=0` (freeze AI cars),
`RUSH_LAPS=n` (writes the game's own laps-to-win option 0x80152734),
`RUSH_HANDPHYS=1` (gamecore/physics hand ports for pre_phase+integrate, sec. 4),
`RUSH_CAMDIST=ft` (chase distance), `RUSH_ORBIT=1`, `RUSH_AUTOGAS=1`,
`RUSH_AUTOPILOT=1` (**test driver**: host steering toward the ROM road graph,
used only for unattended runs/screenshots — the car is still ROM physics),
`RUSH_SHOT="frame:/path.png,..." RUSH_SHOT_QUIT=1` (in-app screenshots: Metal
drawable + overlay composited; how every image here was made),
`GCB_NOGUARD=1` (let a ported-code fault abort with a stack, sec. 6).

Menu flow: title (Enter) → MAIN MENU (decompiled draw, RushFrontend) → START
GAME modes (decompiled input handler 0x80399D10) → **SELECT CAR** (13 ROM cars)
→ **SELECT TRACK** (19 venues) → race. The two SELECT screens are a **debug
selector**, not the ROM ovl1 screens (labelled on screen). Esc = back.

## 2. Controls

| action | keyboard | game controller (GameController.framework) | N64 pad bit the host sets |
|---|---|---|---|
| gas | Up / W | A or right trigger | A 0x8000 |
| brake | Down / S | B or left trigger | B 0x4000 |
| steer | Left/Right, A/D (ramped 0→full in ~0.15 s) | left stick | stick X ±80 |
| gear up / down | E / Q | right / left shoulder | R 0x0010 / C-down 0x0004 |
| reverse | X | X | C-left 0x0002 |
| Z / START | Z or Space / Enter | Y / Menu | 0x2000 / 0x1000 |
| restart venue · AI on/off · camera orbit · pause · selector | R · H · C · P · Esc | — | host |

The host produces only what `osContGetReadData` would deliver; the ROM decides
the rest: remap table 0x8011FAD4, `pad_read` 0x800E73D8, `pad_process`
0x800E7134, `process_inputs` 0x800C997C, `car_controls` 0x800E681C →
`car_pedals`/`car_steer` (gamecore/input, validated 547/547 frames). The
gas/brake/gear masks are the player's config in the snapshot (PlayerRec +0x18..).

## 3. Integration pattern

```
gamecore/ (compiled in place, never copied)
  Makefile               -> libgamecore.a          hand ports: core, physics, race, hud, input, track, ...
  ported/Makefile        -> libgamecore_ported.a   wave 1: 928 matched fns + pp runtime + LOUD stub fallback
  wave2/{vehicle,world,loop,ui}/Makefile           wave-2 oracle-PASS ports (49+46+56+32)
Rush2049-Mac/scripts/build_gamecore.sh             merges them -> Rush2049-Mac/.gamecore/libgamecore_app.a
                                                   (drops wave-2 runtime copies, recompiles each wave-2
                                                    registry renamed; refuses duplicate global symbols)
Rush2049-Mac/Sources/GameCoreBridge/ (SwiftPM C target, gcb.h/gcb.c)
                                                   includes ../gamecore headers by path, links the lib
                                                   (Package.swift unsafeFlags -I/-L from #filePath)
Swift: Game/GameCore.swift (session), Game/Game.swift (frame), Rendering/SceneAssets.swift,
       Input/PadInput.swift, UI/MenuOverlay.swift (HUD), Game/SelfTest.swift
```

Dispatch: wave-1 table is the runtime's `pp_registry`; `gcb_init` puts wave-2
tables + host adapters in the runtime's hand table (searched first); 1,128
entries total. Unported callees are loud stubs (`STUB: ... pp_call unported
callee`), never ROM code. Adapters in gcb.c:

| address | adapter | why |
|---|---|---|
| 0x80008730 / 0x800088F0 | `gc_rom_sinf/cosf` (gamecore/physics) | libultra; ROM-oracle bit-exact, 75,023 inputs |
| 0x800E32CC / 0x800D0424 | `car_pre_phase` / `car_integrate` hand ports when `GCB_STEP_HANDPHYS`, else the wave-1 port | docs/041 "replace RushPhysics with gamecore/physics"; marshalled via physics_host.c; 0x800E2F00/0x800E31D4 forwarded through the physics seam to wave-1 |
| 0x800AD4C8 | `trk_edge_near` (gamecore/track, PAIR) | wave-2 point-over-poly calls it; without it wheels miss edge polys |
| 0x800B9338 | wave-1 port + watchdog (fault past 20,000 calls/update) | AI look-ahead loop spins forever on unseen route states |
| 0x800E0050, 0x80091E5C/F34/CA4 | **STUB (audio)** | engine sound + sound-voice table ops; voice handles in a snapshot refer to a sound system that is not running and fault on 0x2 |

Snapshots (`scripts/make_snapshots.sh`, 31 MB gz): de-swapped with gamecore's
loader + boot-word check. Track 1 = `car_00..12_race` (docs/050 start grid,
pre-GO; car 1..12 stored as XOR vs car 0); Tracks 2/3/5/6 and Battles 1–8 =
docs/050 in-race dumps (t≈13 s); Track 4 = `/tmp/m64ctl/rdram_T4` (t=11.4 s);
Stunt 1–4, Obstacle 1 = docs/053 dumps (t≈0.5 s). Car choice therefore applies
on Track 1 only; other venues run the car captured there (shown in the debug
line; ROCKET ZX in all of them).

Assets: venue `<name>_mesh.json` + `<name>_textures.json` and `car_NN_*`
(docs/050/053) via `SceneAssets.swift`; per-texture wrap from the manifest's
cms/cmt (0 wrap, 1 mirror, 2 clamp). The corrected T1/T4 sets staged in
`assets/tracks/track{1,4}` were installed into Resources (T4 had no textures
before). Car poses come from the mirror: body axis k in world = row k of the
3×3 at car+0x2EC (checked on T2/T3 dumps), ROM (x, y-up, z) → app (x, z, y).

## 4. Numeric checks (step 1 acceptance)

`RUSH_SELFTEST=physics` — Track 1 start grid, car 0, full gas, 300 frames:

| t (s) | OLD-SWIFT dist (ft) | OLD-DECOMP dist (ft) | ROM speed (ft/s) | ROM dist (ft) | hand == wave-1 |
|---|---|---|---|---|---|
| 1.0 | 0.0 | 8.5 | 39.7 | 18.5 | yes |
| 2.0 | 0.0 | 31.1 | 79.4 | 79.5 | yes |
| 3.0 | 0.0 | 66.3 | 107.9 | 173.3 | yes |
| 4.0 | 0.0 | 112.5 | 128.5 | 291.9 | yes |
| 5.0 | 0.0 | 168.5 | 146.9 | 429.6 | yes |

- OLD-DECOMP = `decomp_trajectory.json`, the pre-fix RushPhysics harness path the
  old app replayed (docs/028). The ROM run covers 2.5× the distance in 5 s: the
  pre-fix chain had the docs/041 3.2 engine/pre-phase errors and stubbed
  wheel/contact passes; the ROM run has none of those stubs (sec. 3).
- OLD-SWIFT = the old `Physics.swift` from the same pose: it does not move off
  the line here (its old ground clamp came from the renderer's T1 ground path,
  not reproduced). Kept as a column, not fixed: it is not the game.
- **gamecore/physics hand ports vs wave-1 ports:** byte-identical position and
  speed on all 300 frames (and in `testHandPhysicsMatchesPortedPhysics`, T3,
  steering). gamecore/physics fixtures: `gamecore/physics/test.sh` PASS
  (3,359 fixture checks + 15,042 ROM-oracle checks).
- Speed sanity: the T1 lap below takes 77.1 s for 12,847 ft (avg 167 ft/s,
  114 MPH; ROM speedo showed 186 MPH on the main straight).

XCTests (`swift test`, 7 pass): all 19 snapshots load with the right track ids;
T1 XOR variants give car body 1..12; player drives west along the T1 straight,
stays on the road, frame counter == clock×60; steering via the ROM input chain
turns the car; hand == wave-1 physics; clock +1.000 s per 60 steps, HUD text
and 64×64 minimap produced; **one-lap finish** (car 5, test driver): finished=1,
lap=1, place 1st, finish time 77.11 s.

## 5. What is ROM logic vs stand-in

| piece | source | state |
|---|---|---|
| car physics (pre-phase, phases A–G, integrator, engine, wheels, track collision) | wave-1/2 ports under 0x800E56F8 → 0x800E3724; hand pre_phase/integrate optional | ROM |
| AI drivers (think, throttle, route look-ahead) | wave-2 0x800E4B58 etc. | ROM, **experimental** (see 7) |
| input mapping | gamecore/input hand ports | ROM; keyboard→pad and stick ramp = host |
| race clock, checkpoints, laps, splits, finish place, ranks | gamecore/race `race_clock_tick`, `race_check_checkpoints` (+0x800D24C8, 0x800D1CE0, 0x800D1AB0), wave-1 `players_race_update` 0x800D5050, wave-2 records 0x800E847C | ROM |
| auto clutch | wave-1 0x800E5C9C | ROM (call site = host, sec. 6) |
| HUD speedo digits + MPH, race clock | gamecore/hud 0x800EF8F4 / 0x8010761C through a recording text sink, drawn with the ROM font | ROM positions/strings; font for ids 1/4 (LCD digit font not extracted) and colours = host |
| minimap | gamecore/hud 0x80109468 on the game's own MAP element, side-effect free | ROM raster; car dots = host |
| LAP / POS block, results screen | values from ROM records (place, finish time, laps); layout host | stand-in layout |
| countdown (3-2-1), respawn, camera, sky, props, particles, audio, battle weapons HUD, stunt scoring HUD | — | **not wired / not ported** |
| car/track select screens | debug selector | stand-in |

## 6. Host rules (the unported sim step 0x800E6AF8) — V1, from dumps

The ROM's sim step (thread 0x800E7808 → 0x800E6AF8) is not ported. gcb_step
does its job with these rules, each from RDRAM evidence:

1. Order: input chain → for each car (player first) `0x800E56F8(slot)` →
   `players_race_update` → `0x800E847C` → `race_clock_tick` → `race_check_checkpoints`.
2. `in_modeltime` (+0x718) seeded to 1/60 before 0x800E56F8, which scales it by
   the car's time factor (+0x400·+0x7F0·(1+k·+0x624)). Without it AI dt grew
   ×1.024/frame and AI cars blew up.
3. Frame counter +0x710 (`MODELDAT.frame`; car_integrate reads `& 1023`, the
   ported 3430/3724 hold the car while < 0): −1 before GO, then +1/frame;
   equals clock×60 in 4 in-race dumps. GO = race clock ≥ 0, which also flips
   game state 0x801174B4 0x200000 → 0x400000 (pre-GO vs in-race dumps).
4. `lasttime` +0x714 = race clock after each car step (equals clock in dumps;
   `battle_mode_setup` dead-reckons +0x794 — the position race logic reads —
   from it; without it checkpoints never fired and the car was ~2× slower).
5. Auto clutch 0x800E5C9C called for human cars before their update.
6. Fault guard: a ported function that dereferences a bad N64 pointer
   longjmps out; the car's 0x808-byte struct + 0x3B8 record are restored (car
   skips that frame), counted, shown in the debug line, first 20 logged.

## 7. Known issues

- **AI** drives the racing line from the grid and through the first turns, but
  some AI cars eventually tumble/leave the road, and car slot 5 hits a fault
  about once per session (guarded). Unported pieces in their path:
  respawn/reset (no car is ever respawned), 0x800DFBA0 (wave-2 VACUOUS),
  camera_play_script (VACUOUS), the countdown/sim step. H toggles AI.
- **No respawn**: a car that leaves the course (e.g. into the bay on T1/T4,
  y≈−199 floor) stays there. R restarts the venue. The test driver keeps the
  car on the road for car 5 on T1; cars 2/9 leave it near cp 4.
- Non-T1 venues start mid-session (t≈13 s; stunt/obstacle t≈0.5 s, already
  past GO) — no grid start; their car is fixed (ROCKET ZX).
- No countdown display; GO is immediate on T1 (clock −0.1 s in the dumps).
- Battle/stunt rules (weapons, stunt scoring, obstacle timing) are not driven;
  you can drive the arenas with ROM physics only.
- HUD: digits drawn in the ROM menu font over an unlit "8"; the LCD-style HUD
  font is not extracted. Clock is ROM position (241,142 in 320×240).
- Audio is not ported (labelled on screen); engine sound/voice functions are
  stubbed (sec. 3).
- The chase camera can sit inside walls in narrow arenas (Obstacle 1: use
  `RUSH_CAMDIST=9`). Sky and shared props (docs/050 open items) are absent.
- The old Swift physics/AI files remain in `Sources/Physics`, `Game/AICar.swift`
  (unused except the self-test column).

## Screenshots

| | |
|---|---|
| ![T1 race HUD](061-race-hud-track1.png) T1, AI on, ROM speedo/clock/minimap | ![T1 finish line](061-finish-line-track1.png) T1 crossing the line (1 lap, car 5) |
| ![results](061-finish-results.png) ROM finish: 1st, 1:17.1 | ![T2](061-track2.png) Track 2 |
| ![T4](061-track4.png) Track 4 | ![T6](061-track6.png) Track 6 |
| ![Battle 3](061-battle3.png) Battle 3 | ![Stunt 2](061-stunt2.png) Stunt 2 |
| ![Obstacle 1](061-obstacle1.png) Obstacle 1 | |
