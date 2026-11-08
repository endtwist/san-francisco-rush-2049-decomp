# 042 — Front-end screens: ROM state machine, validated ports, boot→race navigation

Workstream M1 (plan doc 040, B.2). Code: `gamecore/frontend/` (STATUS.md has the
per-function table). Tools: `tools/frontend/`. Test: `gamecore/frontend/test.sh`.

## Result in one paragraph

The front end's real control structure was found: a **bitmask game-state machine in
core gamecode** that calls one ovl1 handler per state each frame. With it, the app-facing
API (`fe_frontend.h`) drives SELECT MODE → SELECT TRACK → car select → race load with ROM
logic only. The states on **rendered** frames are 0x40 → 0x80 → 0x100 → 0x80000, which is
exactly the emulator trace. The ROM code also passes through 0x40000, but only on a frame
it does not render (see "Rendered frames" below), so the emulator cannot sample it. Each
screen's draw callback outputs the ROM strings at ROM positions.
- **9 functions** are hand-ported (T1) and validated.
- **T3 (1:1 mechanical) translations** are validated only on the paths their scenarios
  execute; STATUS.md gives the per-function instruction coverage (for example 0x800FBF88
  93%, 0x80396FA0 60%, 0x80395E8C 4%).
- **179 differential scenarios** compare each port with the ROM's own machine code running
  on real emulator RDRAM dumps. Many of them poke synthetic inputs/flags into the dump:
  the ROM code is the oracle there, but callees are modelled.
- **4 multi-frame flows are checked against the emulator trace** (states on rendered
  frames): mode→track→car→race load, main menu→players→mode, players→mode (from the
  players dump), and the app-API navigation demo.
- **Pixel checks** compare text placement with emulator screenshots: SELECT MODE 5/5 and
  MAIN MENU 8/8 strings start at the emulator's glyph columns (±2 px at 640×480).

## What was found

### The game-state machine (core, main segment)

| word | meaning (validated) |
|---|---|
| 0x801174B4 | current game state, one bit set |
| 0x801174B8 | next game state; `set_next_game_state` 0x800B5570 is `sw a0, 0x801174B8` |
| 0x801174BC | state-entry latch: a handler that sees latch == current sets it to 1. A different value means it was entered from another state (handlers bounce or branch on it). The title stores 0x10 here so that state 4 forwards to the main menu. |
| 0x8015694C | controller **edge** word, all players: A/START = bits 0-1 (`&3`), B = 4, UP = 0x400, DOWN = 0x800 |
| 0x8014A118 + i·0x4C | player i struct; +4 = that player's edge word (car select reads it, not 0x8015694C) |
| 0x8014A108 | s16 player count / progression row |
| 0x8014A110 | selected game mode, written by SELECT MODE on A (0 SINGLE RACE .. 6) |

- **Frame function 0x800FD464** runs the state change 0x800CA3B4 (next→current plus
  enter actions). When `state & 0x7C03FFFE`, it then calls the dispatcher 0x800FD238. Then
  `state & 0x3FC0000` → 0x800FBF88 (race loading), then the UI frame driver 0x800A04C4.
- Before a state change it spins on the s16 at 0x8002EB70 (RSP tasks in flight). The app
  writes 0 there each frame because there is no RSP.
- **Dispatcher 0x800FD238** (T1, 100% covered):

| bit | handler | screen |
|---|---|---|
| 0x2 | 0x8039A2A0 | |
| 0x40000000 | 0x8038A400 | module entry |
| 0x4 | 0x8038F454 | post-title → main menu |
| 0x8 | 0x800FD024 | attract/title |
| 0x10 | 0x80097694/0x800965BC then 0x80390418 | MAIN MENU |
| 0x2000 | 0x80394058 | |
| 0x20 | 0x8039842C | players "PLAYER 1" |
| 0x40 | 0x80399D10 | SELECT MODE |
| 0x4000 | 0x8039C140 | circuit select |
| 0x80 | 0x8038E5DC | SELECT TRACK |
| 0x100 | 0x803A1EAC | car select |
| 0x200 / 0x400 / 0x800 / 0x1000 | 0x800DB1E0 / 0x800D91A0 / 0x800D7634 / 0x800B8C14 | core states |
| 0x04000000 | 0x803990D0 | |
| 0x08000000 | 0x8039C910 | |

- **Emulator ground truth** (`fixtures/nav_trace.log`, frame-scripted run):
  - 0x1 → 0x2 → 0x4 → 0x8 (title, frame 242)
  - START @900 → 0x10
  - A @1200 → 0x20
  - A @1500 → 0x40
  - A @1800 → 0x80
  - A @2100 → 0x100
  - A @2400 → 0x80000 (frame 2411) → 0x200000 → 0x400000 (race)

### Screens: handler + draw callback (UI element list 0x80140BF0, count 0x801613AC)

| state | handler | draw callback (element arg) | dump fixture |
|---|---|---|---|
| 0x10 MAIN MENU | 0x80390418 | 0x803AE1C0 (0x80146290) → 0x803ADDA8 | mainmenu |
| 0x20 PLAYER 1 | 0x8039842C | 0x803A9EEC (0x801463D0) → 0x803A7B58.. | players |
| 0x40 SELECT MODE | 0x80399D10 | 0x803A6B50 (0x801463D0) | mode |
| 0x80 SELECT TRACK | 0x8038E5DC | 0x803AECE4 (0x80146690) | track |
| 0x100 car select | 0x803A1EAC | 0x803A4340 (stats) + 0x803A44FC (rows) | car |

- SELECT MODE on A uses the jump table 0x803B9560: mode = selection, next = 0x80, except
  CIRCUIT (3), which goes to 0x4000. B → 0x20.
- SELECT TRACK on A → 0x100, B → 0x40 (or 0x4000 if mode == 3).
- Car select on A marks player i ready (0x803BA028[i]). When every player is ready and the
  0x803BA030 counter is ≥ 10 → 0x40000.

### Corrections to earlier docs and ports (027/035/037)

- 0x801174BC/0x801174B4 are **not button words**; they are the state latch and the current
  state. UP/DOWN come from 0x8015694C bits 0x400/0x800, and B is bit 4.
  `Rush2049-Mac/Sources/RushFrontend/fe_menu.c` encodes the wrong semantics and is
  superseded by `fe_mode_select.c`; the original was left unedited.
- The UI context is at **0x8017A4E0** (doc 027 said 0x8018A4E0). `ctx+4 → +0xA0` is the
  screen title *string* (it is not a font handle), and `+0x9C` is the main-menu title.
- 0x800B4360 is **sprintf** (→ vsprintf 0x80002CD0), and 0x80004990 is libc sprintf. They
  are not quad draws: the main menu's "1 2 3 4" are `sprintf("%d")` digits drawn centered.
- 0x800B7360 is set_text_rgba. Main-menu unselected items use RGBA E0E0E0FF (not colour 1).
- title_pos_calc 0x800A6244 takes 5 args (stack arg = s16[2] out) and clamps against the
  f32 at 0x80123BD4/D8.
- ROM static functions do not preserve callee-saved registers: 0x80399394 clobbers $s0,
  and 0x803993EC/0x803ADDA8 rely on their callers saving $s0-$s7/$f20-$f30.

## How it was validated

1. **Oracle interpreter** (`test/mipsi.c`, about 400 lines of R4300 o32: integer, FPU with
   FR=0, delay slots, likely branches). It executes the ROM's own code from the dump.
2. **Differential harness** (`test/fe_diff.c`):
   - The same dump is loaded twice. One copy runs the ROM code and the other runs the port.
   - Every call outside the scenario's exec set is intercepted on both sides and logged
     with the argument registers the callee consumes. The signatures come from hand-checked
     entries in `fe_ext.c`, or else from `test/autosig.inc`, a heuristic scan; sprintf is
     format-aware.
   - Both sides get the same model answers.
   - PASS requires identical call logs **and** identical 8 MB RDRAM. The virtual-stack
     extension at 0x80800000 is excluded, and out-of-map accesses fail the scenario.
   - Instruction coverage is reported for every function under test.
3. **Mutation checks** (done by hand, code restored afterwards):
   - Earlier: a wrong wrap value (6→5) in 0x80399D10, a −0x2D→−0x2C offset in the mode
     draw, a swapped colour in the main draw, and a swapped float addition order in mtx3
     each turn scenarios FAIL. The float case needed the dedicated `ui_mtx3_rounding`
     probe (1e8 − 1e8 + 1).
   - After the doc-051 review: the A-bit mask in 0x80396FA0 (`fe_t3_gen.c` 0x803971E8,
     1→2) fails `t3_players_a*` and `flow_players_a`; the game-mode constant at 0x800FC404
     (4→5) fails four `race_*` scenarios; forcing 0x800FD464's "rendered" flag to 0 fails
     every flow ("frame return values differ"); making `fe_frontend_frame()` always report
     "rendered" fails the nav demo (0x40000 becomes visible); a copy of `nav_trace.log`
     with 0x100 renamed fails the nav demo; reverting `t3_players_a` to the old
     CTL-only poke fails it with "input takes NO new path".
4. **Multi-frame flows** through 0x800FD464 (0x800CA3B4 + dispatcher + handlers) with
   injected A/UP/DOWN/B edges. ROM and port state sequences and frame return values are
   identical. Flows with `.emu` also require the states on rendered frames to equal the
   emulator trace: `flow_mode_track_car_race` (0x40 0x80 0x100 0x80000),
   `flow_main_players_mode` (0x10 0x20 0x40), `flow_players_a` (0x20 0x40). The other flows
   (`flow_mode_down_a_back`, `flow_title_press`) have no emulator capture of their input
   sequence and are ROM-vs-port only.
5. **Input scenarios must take a new path**: a scenario with `.unlike = "<idle>"` fails
   if the ROM code's result (call log, the bytes it wrote, step count) equals the idle
   scenario's. The players and car handlers read the per-player controller block
   0x8014A118 (+4 edge, +0xC held, stride 0x4C), not 0x8015694C; the old `t3_players_a` /
   `t3_car_a` poked only 0x8015694C and also ran the players handler without its
   sub-state functions, so they were identical to idle. Both are fixed and guarded.
6. **App-API demo** (`test/fe_nav_demo.c`, no oracle):
   - The expected state sequence is read from `fixtures/nav_trace.log` (0x40 … 0x80000),
     not hardcoded; the demo compares the states on frames where `fe_frontend_frame()`
     returns 1 and lists states seen only on unrendered frames (0x40000) separately.
   - DOWN, DOWN, A must give mode 2 (GHOST RACE) and state 0x80. This path is NOT in the
     emulator trace; it only checks the app against the ROM code the harness validates.
   - Each screen's draw must contain the ROM strings. The track screen now shows "LAPS 3",
     as on the emulator.
7. **Pixel check** (`tools/frontend/text_pixel_check.py`):
   - For every draw_text(x, y) (320×240 UI space), the silver glyph pixels in the emulator
     capture must begin at column 2x (±2 px) in the 2y band.
   - Enforced: SELECT MODE 5/5 and MAIN MENU 8/8, for both the T1 draw and the T3 screen
     wrapper.
   - Informational only (the detector trips on light pill borders and skips gold-on-yellow
     highlights): players 5/6, track and car not conclusive.

**Emulator captures:** `tools/frontend/m64fe.c` + `m64feinput.c` is a frame-scripted
mupen64plus driver (copied from /tmp/m64ctl and rewritten to use /tmp/m64-frontend).
Inputs are applied on exact frames, and it records RDRAM dumps, READ_SCREEN shots and a
per-VI trace of the state words.

### Rendered frames (why 4 and 0x40000 never appear in the emulator trace)

From the ROM disassembly:
- The main thread is `while (1) 0x800FD464();` (0x80002514/0x8000251C).
- 0x800FD464 runs the state change 0x800CA3B4, the dispatcher (states & 0x7C03FFFE) or
  0x800FBF88 (states & 0x03FC0000), and then renders (0x800FBC30, 0x800F733C, 0x800B0868,
  0x800B811C, 0x800A04C4) and returns 1 **only if state == next** afterwards (0x800FD694).
  If a handler requested a new state it returns 0 without rendering, and the loop calls it
  again at once, with no VI in between.
- 0x40000's handler (0x800FBF88) always sets next = 0x80000, so 0x40000 never reaches a
  rendered frame. The m64fe trace samples once per VI, so it cannot see it.
- State 4 is entered inside 0x800D5A04 (next = 4, 0x800CA3B4, then the state-4 handler
  0x8038F454 called directly), i.e. within one call; the trace goes 8 → 0x10.

This replaces the earlier unverified guess (0x800CA3B4 called twice per frame). The harness
now records 0x800FD464's return value in every flow (`*` = unrendered in the output).

### Corrections after the doc-051 review

| refuted claim | resolution |
|---|---|
| 0x800FBF88 "validated" at 6% | 36 `race_*` scenarios call it directly with synthetic state/mode/flag pokes on the car dump: 93% of its instructions now run in ROM and T3 with identical results. It is race code; only its 0x40000 entry is emulator-checked (via the flow). The rest is ROM-vs-T3 equivalence under modelled callees (0x800FB2C8, 0x800015BC, 0x800E7DD0, 0x800CF604, …). |
| 0x80396FA0 "validated" at 14% | 43 players scenarios run the handler with all sub-state functions and per-player inputs (A / 2 / B edges, L/R/U/D held) at cursor rows 0,1,3,4,5,11,12,13, ready flag on/off, sub-states 1..6: 60% (handler 70%). `flow_players_a` reproduces the emulator's 0x20 → 0x40 on A. The remaining 40% (car-list walk for rows 3..10 with table entries set, multi-player loops) is unvalidated. |
| "multi-frame runs match the emulator trace" | They did not (players stayed in 0x20; 0x40000 was counted). Now: states on rendered frames are compared with the trace in the harness (`.emu`) and in the nav demo, which reads `nav_trace.log` instead of hardcoding 0x40000. The players flow reaches 0x40 because 0x800CCEFC is answered by a partial model (its early `return 1` when `*(*a0 + 0x2C) != 0`, true in both dumps), not by a fixed value. |
| `t3_players_a` / `t3_car_a` identical to idle | They poked the wrong input word and (players) ran without the sub-states. Fixed; `.unlike` makes the harness fail any input scenario identical to its idle run. |

## Constraints / design

- **RDRAM mirror** (`fe_ram.h`): byte-assembled big-endian accessors on absolute KSEG0
  addresses, plus a 64 KB virtual stack at 0x80800000. Ports allocate the ROM's exact
  frame sizes there, so stack-pointer arguments match bit for bit. The interface is narrow
  so the core workstream's full mirror can replace it.
- **Calls**: ports call other ROM functions via `fe_invoke(addr, regs)`. The order of
  preference is T1 native → T3 translation → `fe_ext` platform service / loud STUB. The app
  runs only an **allowlist** (functions with non-zero validated coverage).
- **T3 code** shares one register file across nested T3 calls; this is required by the
  IDO register clobbering above. It is generated (`fe_t3_gen.c`, about 47k lines). It is a
  stepping stone, not the readable deliverable, and every T3 entry should get a T1 rewrite.
- **FPU**: build with `-ffp-contract=off`. Ports keep the ROM's operation order, and
  trunc.w.s truncates toward zero.
- The ovl1 code is identical in all module-resident dumps (md5 548bbfaf…). It equals
  /tmp/m64ctl/ovl1.bin, which is ovl1 from 0x8038A400.

## Open items (exact stopping points)

1. **Players screen in the app**: the harness reproduces 0x20 → 0x40 (emulator-checked),
   but the app still stubs 0x800CCEFC (returns 0), 0x803949CC, 0x80394DD8 and 0x803968C0
   are not on the allowlist, and sub-state 4 (0x80395E8C, 4% covered) and 0x80396EE8 (0%)
   are unvalidated. Next: port 0x800CCEFC (car-object load) or give the app the same
   partial model, then extend the allowlist.
2. **Title → main menu**:
   - 8 → 4 is validated, and so is state 4 → 0x10 with the title's latch.
   - A single flow from the title dump is impossible because ovl1 is not resident until the
     module loader (0x800A0FA0/0x800A1288, PI DMA of ovl1) runs. The loader is not ported.
3. **Transient states 4 and 0x40000**: explained from the ROM (see "Rendered frames").
   Remaining gap: the emulator trace only covers A presses; no capture exists for B/DOWN
   paths or for the race states after 0x80000 (0x200000, 0x400000), so `race_*` and
   `flow_mode_down_a_back` are ROM-vs-T3 only.
4. **Screen setup/teardown is stubbed in the app** (0x8038DFEC track, 0x803A0FD8/0x8039EF08
   car, 0x803998C0 mode, 0x8038FFD8 main). As a result:
   - After a transition the element list (0x80140BF0) is not rebuilt, so draws still show
     the dump's screen.
   - Car stat labels sit at (10,39) because the y position comes from 0x800B24EC.
   0x803998C0 and 0x803993EC are already validated T3 (80%) but are kept off the allowlist
   until the 3D-object services they call exist.
5. **Not started:** pause (def+0x70), results (def+0x6C, 0x8039B988/0x803A5948), options
   (def+0x58), records and circuit select (0x8039C140). Their draw functions are mapped in
   doc 039 and translated (T3, unvalidated).
6. **Text rendering to pixels**:
   - draw_text 0x800B71D4 → 0x800B6BEC → 0x800B6788 → 0x80087A08 (the 10 KB DL builder)
     is not ported, so the app receives FeUiCmd text commands, not RDP texrects.
   - A true DL-level pixel compare needs that chain plus the mini-RDP (doc 038).
   - The current pixel check verifies glyph start columns only.
7. **T1 rewrites still pending** for the two big handlers: 0x8038E5DC (926 instructions,
   22% covered) and 0x803A1EAC (1776 instructions, 35% covered). This also needs scenarios
   covering their option-editing paths (track/laps/backward, transmission/handling/colour).
8. **Sound** (0x800B5F4C/F88/FC4 → 0x80092360) and progression unlocks (0x800F7644) are
   stubs in the app.

## Integration notes (for Rush2049-Mac, done after this workstream)

- Add `gamecore/frontend/fe_*.c` to a C target, compiled with `-ffp-contract=off`.
- Load an RDRAM fixture with `fe_frontend_init_from_dump` (boot not decompiled).
- Each frame, call `fe_frontend_set_input(edges)` and then `fe_frontend_frame()`. It
  returns 1 when the ROM rendered the frame; on 0 call it again before presenting (this is
  what the ROM main loop does).
- Render with `fe_frontend_draw()` → `FeUiCmd {x, y, font, color/rgba, fade, text}`, using
  the existing ROMFont.swift (N64 320×240 UI space, glyph top-left).
- The keyboard maps to edge bits: A/Enter = 1, B/Esc = 4, Up = 0x400, Down = 0x800.
