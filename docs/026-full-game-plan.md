# 026 — Full Game Build Plan (Menus · Modes · Race Logic · Vehicles)

**REVISED per user directive: decompile the game itself.** The native Mac app is
the platform/renderer; all game logic comes from 1:1 decompiled ROM code
(physics already done; front-end started — see doc 027). No re-implementations.

User directive: the rebuild must be the FULL game. Four gaps to close:

| # | Gap | Approach (all real-data) | Status |
|---|---|---|---|
| 1 | **Menus** | Real menu content already decoded (14 cars, 6 tracks, modes, options). Build native menu system: title → mode select → track select → car select → options. Text rendering via ROM bitmap font (extract from RDRAM font sheets) or Core Text v1. | ☐ |
| 2 | **Game modes** | SINGLE RACE (opponents, laps, results), PRACTICE (solo, timer), GHOST RACE (record/playback best lap — trajectory recording already proven), CIRCUIT (chained races + points), STUNT (score system), BATTLE (arena tracks 7–14). | ☐ |
| 3 | **Race logic + opponents** | Countdown 3-2-1-GO; grid start; lap/checkpoint tracking via ROM route (track 1 route J→H→G→F→D→K already decoded from AI cars); position ranking; lap timing; results screen. Opponents: waypoint AI on ROM route (decomp of real AI logic later). | ☐ |
| 4 | **Vehicles + customization** | Extract all 14 ROM car models (13 dumped at car-select; car_05 dump needs re-run); per-car stat tables (TOP SPEED/ACCELERATION/CONTROL/STRENGTH bars from RAM); transmission (AUTO/MANUAL), handling options; decompiled physics port for authentic feel. | ☐ 13/14 dumped |

## Decomp status (the real build path)
- **DONE (validated 1:1)**: car_integrate.c, car_engine.c, car_pipeline.c, car_prephase.c + car_physics.h
- **DONE (started)**: front-end module mapped (0x8038A3E0, 195 KB, 522 code ptrs in data tables), menu_draw_mode_select.c decompiled from watchpoint ground truth
- **NEXT**: module dispatcher → screen state machine; input handler (selection writes @0x803B469C); race-setup config; then race-logic/opponents module (same method: watchpoints on state vars)

## Vehicle extraction plan (this doc)
1. Drive emulator to CAR SELECT (TRACK 1, SINGLE RACE).
2. Cycle all 14 cars; dump RDRAM per car (car_00..car_13.bin).
3. Diff consecutive dumps → locate the preview model slot + stat values.
4. Extract each car's F3DEX2 mesh (extract_car.py recipe: body = merge of 2 clusters; wheels = 0x8041FEE8 shared; shadow shared).
5. Emit car_NN_mesh.json + per-car stats (Swift CarDef from real values).

## Race logic design (next)
- Route = master-grid segment chain per track (track 1: J→H→G→F→D→K).
- Progress = nearest-route-node projection; lap = crossing start node with
  monotonic progress reset; checkpoints at segment junctions.
- Opponents: speed profile along route (from real AI trajectories recorded in
  the 1778-dump dataset), lateral offset per grid slot.
- Results: lap times, best lap, position.

## Menu design (next)
- States: boot → title → main menu (mode) → track select → car select → race → results.
- Real names only (from ROM strings, doc 025 census).
- Options: LAPS (1/2/3/5/8), BACKWARD, CAR COLLISIONS, CAR MINES, transmission, handling.
