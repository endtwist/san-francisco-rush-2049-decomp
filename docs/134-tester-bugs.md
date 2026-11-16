# 134 — Tester bugs: pause Up = Enter, car-setup band and debug label, stunt tracks

Three bugs reported by a tester on the Windows build. There is no Windows machine here, so every bug was
reproduced on macOS, in the headless runner (`tools/playable/run`) and the Mac renderer tools. The Mac
and Windows apps share `gcb.c` and the game code. The Windows changes were only syntax-checked with the
host clang against the SDL2 headers. They were not built with llvm-mingw (not installed here) and not run.

## Bug 1: in a paused race, Up acts like Enter

**Cause.** The keyboard mapping sends A (gas) with Up/W and B (brake) with Down/S while the game state
word 0x801174B4 is a racing state (0x200000 / 0x400000): `game_is_racing()` in `Rush2049-Win/src/game.c`
and `gameIsRacing()` in `Rush2049-Mac/Sources/Game/Game.swift`. The state word stays 0x400000 while the
pause menu is up, so Up pressed A, and A selects the highlighted pause item (CONTINUE).

**The game's own pause indicator** is the in-race panel kind, s32 0x801170FC:
- `func_800B4FB0(kind)` stores it (`gamecore/wave2/loop/overrides/func_800B4FB0.c`). 1 is the pause
  panel; the pause sub-screens and other panels use other values.
- `game_loop` stops the race when it is nonzero. In race states (0x600000) it runs only the object,
  effect and pad updates and returns before `countdown` and the race step
  (`gamecore/wave2/ui/unvalidated/game_loop.c`). `entity_physics_update` also returns at once.
- Measured in the runner: it reads 0 while driving, 1 from the frame START opens the pause menu, and 0
  again after CONTINUE or START. Meanwhile 0x801174B4 stays 0x400000.

**Fix (host only).**
- New bridge call `gcb_race_panel()`, which reads 0x801170FC (`gcb.c`, `gcb.h`).
- `game_is_racing()` / `gameIsRacing()` now also require `gcb_race_panel() == 0`.
- So a paused race maps like a menu: no gas/brake A/B from the arrows, D-pad on, stick on. This also
  undoes the earlier "stick only in races" rule while paused, so the pause menu gets the D-pad again.
- The gamepad mapping is unchanged; it never tied A/B to the stick.

**Verification** (runner, scratch scripts that emulate the host mapping, all four PASS):

| mode | run |
|---|---|
| 1P race | TRACK 1 |
| 1P stunt | game_mode 4 |
| 2P battle | BATTLE 1 |
| 4P stunt | the coverage stunt4p boot, `--pak-env`, autopilot x4 |

Each run:
1. Drives (panel 0).
2. Presses START: panel 1 and state still 0x400000.
3. Presses the **old** Up mapping (A + stick up, `50000080`): the menu closes (panel back to 0). This is
   the bug.
4. Pauses again and presses the **new** Up mapping (D-up + stick up, `50000008`) twice: still paused.
5. Resumes with START.
6. Pauses and walks to QUIT with the **stick only** (7 x stick down `B0000000`), then A, stick left to
   YES, A. Every mode reaches the GAME OVER menu (0x800000).

So the pause menu navigates with the stick alone, and with the new mapping Up no longer selects. Driving
is unchanged: outside the pause the mapping is the same as before. Gates: see the end.

## Bug 2: diagonal blue-green band on the car setup screen, and the debug label

### The band: STOPPED, the cause is in the decompiled game code (needs the owner)

**Fixed (docs/135, owner-approved reference fix, 2026-11-16).** The first wrong store is the header object handle
0x803B25C8 in 0x8039E444: the port of its callee 0x800AB70C (`engine_rpm_calc`, typed void) returned 0 where the
ROM returns 0x8008E26C's v0 (object 60). Fixed with an override (ret 'i') in gamecore/ and game/; the car setup
rows now match the ROM side by side in stunt and normal races. The investigation below is kept as it was.

**Reproduced** in the shared path. The runner was driven to car select before a STUNT race, then
D-pad down over the setup rows. The RDRAM was dumped at each step, then rendered with
`rdl_dump --pack` and `rhle_render` (the Mac RenderHLE sources). The band appears from the first row
change (TRANSMISSION) on and sweeps around as the turntable turns. It is not Windows-only: the owner also
sees it on the Mac.

**The draw.** Bisecting with `rhle_render --upto` gives draw 9, object **BAR_FGG1**. It is the
16x16 RGBA16 texture `BBF79B925A9B4C1D`, whose top rows are opaque blue/green stripes. It uses render
mode `C8113278` (texture edge: CVG_X_ALPHA | ALPHA_CVG_SEL). Its quad is about 1200 units long and 190
wide. It is placed at the turntable centre (mv_t 0, 41.6, 648), with one end at w ~ 85 near the camera.
No vertex is behind the near plane, and the blend, combiner and texture are handled as the RDP would.
On the hardware this quad would also draw as an opaque blue/green band. The renderer draws what the
display list asks for.

**Ground truth.** The same input was run in the emulator, using the cov10 mupen copy built from
`harness/m64core-dbg` (`tools/coverage/emu/build.sh`, pak boot), with screenshot and RDRAM at each step.
The runner was then booted the same way (`--pak-env`) and dumped at the same frames (emulator frame +
265 fields).

| | port (runner, gamecore) | ROM (emulator) |
|---|---|---|
| car select, before the press (port field 988 / emu frame 723) | object tables and car model records 0x80139320 identical | |
| after the first down press (1030 / 765) | objects AB_BUTTON, ARROW, **BAR_FGG1**, ENGINE01G1 ...; calls: BAR_FGG1, ENGINE01G1 | objects ... ENGINE01G1, **FRAME02G1, SHOCK01G1, TIRE01G1, TRANS01G1** ...; calls: ENGINE01G1, FRAME02G1, SHOCK01G1 x4, TIRE01G1 x4, TRANS01G1 (the exploded chassis view) |
| ENGINE row (1114 / 849) | BAR_FGG1 + ENGINE01G1: the band (rhle render) | the chassis parts, no band (glide64 screenshot) |

The two machines load the same model data at the same addresses: ENGINE01G1 entry 0x8028DF50 and
TURNTABLEBASEG1 0x8028E528 in both. Before the press their RDRAM agrees on the object records and the
car records. The ROM's car select then draws the parts view. The port draws BAR_FGG1 with the engine
transform instead. The first RDRAM divergence after the press is in the object records at 0x8012E700
(68 bytes each):
- ROM: record 0 keeps `00 04 0e 00 / data 0x803B9E40 / +0x16 FFFF`, and the new object goes to record
  61 (0x3D: `0f`, data 0x8015F770, link `10 04 00 3D`).
- Port: the new object goes to record 0 (`0f`, data 0x8015F770, +0x16 = 0x003D), and record 61 stays
  free.

So the port's car-select code allocates or links the new part objects differently from the ROM, and the
parts view is replaced by BAR_FGG1 drawn with a part's matrix. The code involved is the car-select
per-frame code and its object creation: `gamecore/frontend/fe10_carfns2.c` (0x8039EF08, `fe_car_stats`
0x8039E444, `fe_car_model` 0x80390DCC) and the object allocator it calls. That is the decompiled game
(`gamecore/`, frozen as reference-v1), so it was **not fixed** here. The next step, with the owner's
approval, is to find the first wrong store between those two frames. One way is to run the runner and
the emulator side by side over this input (tools/sbs, docs/081), or to diff the object allocator's
inputs at the press. Renderer-side workarounds such as hiding BAR_FGG1 would only hide the symptom, so
none was made.

### The debug label: off by default (fixed)

The renderer label ("HLE: task ..., N draws, N tris, N tex (N from resources), N builds (N ms) - ...")
had been drawn at the bottom of every frame by both apps. So had the audio-path line and the boot debug
line (`MenuOverlay.swift`, `Rush2049-Win/src/overlay.c`). All three are a developer aid and are now off
by default:
- `RUSH_DEBUG_OVERLAY=1` starts with them on.
- **F3** toggles them (Mac `Input.swift`, Windows `main.c`).
- When they are off, the Mac overlay view is hidden and the Windows `overlay_draw` returns at once.

## Bug 3: "Can't change stunt tracks"

**This is the original game's behaviour (a), not an input problem or our bug.**

The SELECT TRACK screen (state 0x80) reads its left/right from the game's repeat word 0x80149784
(0x1000 / 0x2000; `gamecore/frontend/fe10_track.c`). Both the D-pad and the stick produce those. The
venue (s8 0x8014978C) only moves over unlocked tracks.

Runner check: STUNT mode, track select, venue 14 = STUNT 1.

| | D-pad right | stick right | D-pad left | stick left |
|---|---|---|---|---|
| fresh (no profile progress) | stays 14 | stays 14 | stays 14 | stays 14 |
| tracks 14..17 unlocked (poke of the unlock array 0x80150DE6 = 01 01 01 01) | 14 -> 15 | -> 16 | -> 15 | -> 14 |

D-pad and stick together (what the keyboard sends outside races) also step once. So keyboard, gamepad
D-pad and stick all work. On a fresh Controller Pak or without one, only STUNT 1 is open.

What unlocks the stunt arenas (`unl_recompute` 0x800F2A28, docs/054 sec. 3.1, checked against the ROM):

| arena | total stunt points needed |
|---|---|
| STUNT 2 | >= 100,000 |
| STUNT 3 | >= 250,000 |
| STUNT 4 | >= 500,000 |
| OBSTACLE | >= 1,000,000 |

- **Total stunt points** is the sum of the 4 per-arena s32 totals in the player profile (+0x518 + 0x40k).
- **ALL TRACKS cheat.** First get the CHEATS menu: on the MAIN MENU hold L + R + C-Up + C-Right and
  press Z. Then, with ALL TRACKS highlighted, enter: hold L+R+C-Up+C-Right press Z, hold L+R+C-Down+C-Left
  Z, hold L+R+C-Up+C-Left Z, hold L+R+C-Down+C-Right Z. Set it ON. On the keyboard: L = Q, R = E,
  C buttons = I/K/J/L, Z = Space. The cheat applies at the next unlock recompute (the results flow).
- **Developer backdoor:** a pak profile named `000F1CC5 EJK`.

## Gates

The pause fix is in the apps' host mapping, which the runner does not use, so its proof is the runner
sessions in bug 1.

| gate | result |
|---|---|
| `tools/playable/playthru_gate.sh` | PASS (race_end, totals, circuit, ghost, stunt, battle2p) |
| `tools/playable/run --modes` | verdict PASS |
| `tools/gate/pak.sh` | PASS |
| Mac app build (`Rush2049-Mac/build.sh`, own GC_BUILD_DIR) | OK |
| Windows `game.c`, `overlay.c`, `main.c` | syntax-checked only, with host clang and the SDL2 headers. `main.c`'s one error, the undeclared `gcb_sa_child_main`, is already in HEAD: its declaration is Windows-only. Not built with llvm-mingw, not run. |
