# 123 — cleanup lane C2: front-end state machines and three world functions to V3

Cleanup round, lane C2. Scope: 8 live functions that the final pass (docs/116 sec. 6) left below V3:
attract_or_transition, playgame_state_change, mode_select_handler, control_settings, debug_collision (wave2/ui) and
func_800DA2C0, func_80105480, func_80100B8C (wave2/world).

Result: **all 8 reach V3**. Two port bugs found and fixed (sec. 2). No new HWONLY rows. 10 reviewed equivalent
survivors added to `tools/port/data/mutation/equivalent_manual.tsv`, 2 of which count in the `--per 8` archive
(sec. 4). Live done (`reachmap.py report`) went from **1632 to 1640 of 1664**.

## 1. Method

All new lines are designed lines on real captures (emulator entry captures under `${W2CAP}` and
`dumps/harvest10`). Each line makes one or a few documented edits (`patch=`), and every edit is applied identically to
the ROM run in mipsi and to the port. A line is kept only when the ROM ran cleanly (no INVALID) and the port agreed
(PASS). No new emulator captures were needed: the branch arms were reachable by flipping state words, pad and button
words, counters, timers, screen size, and the player count and flags.

- `os=1` (the libultra stub set) is used where a callee blocks on a message queue: debug_collision's teardown,
  mode_select_handler's sound call, and the playgame_state_change arms.
- `stub=ADDR/N:V` replaces a ROM callee that is not under test with a logging stub on both sides, so its arguments
  are still compared. It is used for callees the oracle cannot finish:
  - the cartridge resource loader 0x80097798 / 0x8009638C and its user 0x800B3D18 (func_80100B8C);
  - hud_setup 0x800C8B8C, which waits for the audio thread;
  - game_mode_handler 0x800C9AE0, which drains a VI queue;
  - object_create and the other resource-loader internals (playgame_state_change).
- In one func_80105480 line, the callee func_80104704 is replaced on both sides by a 9-instruction routine written
  over its ROM code. The routine sets the player count 0x8014A108 to 0xFFFF and counts its own calls at
  0x80700000. This shows that the loop re-reads the count as a signed halfword after each call.
- Case files:
  - `gamecore/wave2/ui/test/cases_gate_harvest_c2.txt` (attract_or_transition, debug_collision);
  - `cases_gate_harvest_c2psc.txt` (playgame_state_change);
  - `cases_gate_harvest_c2msh.txt` (mode_select_handler);
  - `cases_gate_harvest_c2cs.txt` (control_settings);
  - `gamecore/wave2/world/test/cases_gate_harvest_c2.txt` (the 3 world functions).

  167 lines in all, header comments included. Each case line has a `# C2:` comment that says what the edit does.
- Mutation:
  - Measured with `tools/port/mutgate_w2.py ui|world --per 8 --names ...` on `/tmp/cC2-build`; the archive in
    `tools/port/data/mutation/wave2-{ui,world}.json` holds these `--per 8` runs.
  - As a robustness check, a `--per 30` sample was also run (sec. 4). Its survivors were attacked with more lines. The
    archive was then restored to `--per 8`.

Harness fixes made on the way (`gamecore/wave2/ui/test/ipa_maps_ui.txt`; oracle-only, production is unaffected):
- `80097164 fp`: the resource loader takes its slot in fp. The loop and vehicle parts already had this line. Without
  it, every resource-loading arm of playgame_state_change FAILed because the two sides loaded into different slots.
- `800DED78 a0,a1,a2,f18`: mode_select_handler passes func_800DED78 its float threshold in f18. The caller sets
  `mov.s f18, f22` at 0x800DEFB8 / 0x800DEFF4. Without this line, the port's call of that ROM callee received a stale
  f18 (a false FAIL of 20 bytes at 0x801408B0 on player-1 lines).

## 2. Port bugs found and fixed

1. **func_80100B8C 0x80100B8C** (wave2/world, `gamecore/wave2/world/overrides/func_80100B8C.c`, new).
   - The generated port called dispatch_handler(1) after the if/else, so it ran on both arms.
   - In the ROM only the flag != 1 arm makes that call (0x80100CDC `jal 0x800B74A0; addiu a0, zero, 1`). The
     flag == 1 arm ends with `b 0x80100CE4` at 0x80100C74, which jumps past it.
   - This arm is why docs/116 found the open outcome "faulting in mipsi on every dump". The flag == 1 arm calls
     slot_state_setup(13), which loads resources 0x33 / 0x23 from the cartridge; a blocking PI receive then ends in
     `eret` at 0x8000D294. The oracle had no missing patch: the callee needs a DMA that the oracle does not serve.
   - With the loader 0x80097798 / 0x8009638C and its user 0x800B3D18 stubbed (the stubs log their arguments), the ROM
     runs cleanly. The designed lines (flag 0x801613E8 = 1, two captures) FAILed by 8 bytes at 0x8012E6D0 before the
     fix and PASS after.
2. **playgame_state_change 0x800CA3B4** (wave2/ui, `overrides/playgame_state_change.c` with its `gen/` copy, as for
   credits_screen in docs/116).
   - In the state-4 arm, the per-player ghost loop read the list head 0x8014A160 for every player.
   - The ROM walks the 0x4C-byte player records:
     - 0x800CA6A0 sets `s0 = 0x8014A118`;
     - 0x800CA6AC loads `lw v0, 0x48(s0)` (= 0x8014A160 + 0x4C * i);
     - 0x800CA6E4 advances `s0 += 0x4C`.
   - The designed line (state 4, count 2, only player 0's head set, func_800A3424 as a logging stub) FAILed by one
     call-log entry before the fix and PASSes after. A later line with only player 1's head set kills the `+` -> `-`
     mutant of the index.

## 3. Per function, before -> after

Before = main 62d4558 (`evidence.tsv` / `levels.tsv`); after = this branch's snapshot. Branch % is of 2 x branches, with
HWONLY outcomes excluded. Kill is killed / counted mutants of the `--per 8` archive, after equivalents. The `--per 30`
column is the robustness sample described in sec. 4.

| function | addr | part | before | branches / kill before | after | branches / kill after | --per 30 after hardening |
|---|---|---|---|---|---|---|---|
| playgame_state_change | 0x800CA3B4 | wave2/ui | V1 | 31% of 58 / 3/6 | V3 | 100% of 58 / 6/6 (1 equiv.) | 19/19 (3 equiv.) |
| control_settings | 0x800DD4AC | wave2/ui | V1 | 33% of 24 / 6/6 | V3 | 100% of 24 / 6/6 | 24/24 |
| mode_select_handler | 0x800DEF68 | wave2/ui | V1 | 66% of 48 / 2/7 | V3 | 100% of 48 / 7/7 (1 equiv.) | 23/23 (6 equiv.) |
| attract_or_transition | 0x800EDDC0 | wave2/ui | V1 | 70% of 22 / 3/4 | V3 | 100% of 22 / 3/3 | 20/20 |
| debug_collision | 0x800FD024 | wave2/ui | V1 | 29% of 14 / - | V3 | 100% of 14 / 6/6 | 9/9 |
| func_800DA2C0 | 0x800DA2C0 | wave2/world | V2 | 90% of 38 (6 HW) / 6/8 | V3 | 91% of 38 (6 HW) / 8/8 | 27/28 (1 equiv.) |
| func_80105480 | 0x80105480 | wave2/world | V2 | 88% of 19 (6 HW) / 6/8 | V3 | 94% of 19 (6 HW) / 8/8 | 27/30 |
| func_80100B8C | 0x80100B8C | wave2/world | V1 | 50% of 1 / 4/4 | V3 | 100% of 1 / 6/6 | 6/6 |

What reached the open arms, per function:
- **attract_or_transition** is the per-frame display-list prologue; the attract or transition role in its name is a
  misnomer. The lines cover:
  - the mode words 0x8015F738 = 1 / 2 and 0x80161380 = 1 / 3;
  - a negative screen width and height (0x8002AFC0 / C4) in layouts 0, 1 (battle split) and 2 (3-player race),
    which take the nine signed-division fix-ups of the w/2, h/2 and 3w/4 terms;
  - a stale display-list word, so the misplaced w1 store of the `+` -> `-` mutant shows.
- **debug_collision** (the demo / attract-exit handler). The lines cover:
  - the init-arm counter wraps at 6 and 5, and a counter of 0x7FFF -> 0x8000, which is negative as the `lh` the ROM
    reads;
  - the exit request with and without a sound handle;
  - the button and deadline exits, where the deadline is 0x8002EB9C - 0x8002EB64 < 1;
  - the tick rate 0x8002AFB4 = 1000.0, so the 30.0 passed to viScheduleTick shows in the deadline.

  The exit lines use captures where 0x80114154 is already 1, because the teardown in debug_stats(0) needs the state
  that a real entry built.
- **control_settings**. The lines cover:
  - every row state 1..16 of the stunt3 capture's row record 0x80153FD8;
  - state 1 with a negative size (the division fix-ups);
  - the arg-4 callback 0x80031AD0 set to viDeadlinePassed, returning 0 and 1;
  - state 10 with button combinations on the pad word 0x8015694C;
  - row 1 through `regs=a0:1`.
- **mode_select_handler** is the car impact rumble and collision sound handler; the record is in s1. The lines
  cover:
  - every impact point and force band, and the body-hit vector signs and scales;
  - the rumble states and the hold timeout;
  - collision kinds 1 to 4, plus the bit-21 mute;
  - kind 2 with player index -1, which kills the s16 -> u16 of the sound call's player argument: high_scores_display
    stores that argument as a word at +0x38;
  - the same set again for player index 1.
- **playgame_state_change**. Fifty lines over the state word 0x801174B8. Each line sets 0x801174C0 = 1, so
  display_enable(1) has nothing to load. Object lists and ghost lists are built in free RDRAM at 0x80700000. The
  lines also cover:
  - player count 0x8000 in the 4, 0x20 and 0x100 arms;
  - fade-colour bytes >= 0x80;
  - the tick rate 1000.0.
- **func_800DA2C0** (the BUTTON / BUTTON_SELECT row list). The lines cover:
  - selected row 5, whose angle 0 < pi makes it turn. The word 64 bytes below the row (0x801163D4, which no code here
    reads) is set to 100.0, so a wrong row address in the turn test shows;
  - frame time 0 with row 3 at angle 1.5709, just above pi/2;
  - row 3 at y = 100.005, just inside the alpha fade band.
- **func_80105480** (the name-entry / high-score screen). The lines cover:
  - state 3 with flag[1] set, a count of 2, a count of 0x8000, and the count-rewriting callee routine from sec. 1;
  - state 2 with an empty name;
  - state 5 for tracks 1 and 2.
- **func_80100B8C**: the flag == 1 arm, with the loader stubs described in sec. 2.

## 4. Equivalent survivors and exclusions

**No HWONLY rows were added.** None was needed, because every open outcome in scope was reached. func_800DA2C0 and
func_80105480 keep the 6 written rows they already had from docs/116, and the scope's lines covered none of those
outcomes.

**Reviewed equivalents** (`equivalent_manual.tsv`, one row each, with the reason in the row):

| function | mutant | why nothing observable changes |
|---|---|---|
| playgame_state_change | `<` -> `<=` line 477 (in the `--per 8` archive) | It makes one extra call, player_state_set(4, 0). The ROM callee 0x800C9158 stores only for a0 == -1 or a0 < 4 (0x800C915C, 0x800C9178 `slti`, `beqz` -> `jr ra`). |
| mode_select_handler | `pp_ld_s16` -> `pp_ld_u16` line 64 (in the archive) | The load is assigned straight to an s16 (temp_s6) and has no other use. |
| playgame_state_change | `<` -> `<=` line 508 (`--per 30`) | Same callee no-op as line 477. |
| playgame_state_change | u8 -> s8 line 602 (`--per 30`) | func_800A7480 uses only the low 8 bits of those arguments (`sb`, `lbu 0x13(sp)`, `andi` masks). Its word spills and 0x80124FC8 are rewritten by the identical call on line 603, which always follows. |
| mode_select_handler | `<` -> `<=` lines 106 and 176; `>` -> `>=` line 180 (`--per 30`) | At the boundary value, the start value or clamp and the else-arm assign the same float. NaN makes both compares false either way. |
| mode_select_handler | s16 -> u16 line 264 (`--per 30`) | The load is inside an explicit (s16) cast. |
| mode_select_handler | `<` -> `<=` line 324 (`--per 30`) | When the bytes are equal, the store writes the value the byte already holds. |
| func_800DA2C0 | `<` -> `<=` line 112 (`--per 30`) | The clamp `if (!(speed < 540)) speed = 540` gives 540 at 540 and for NaN in both versions. |

Not claimed as equivalent: these `--per 30` survivors still survive and are listed here only:
- func_80105480: `+` -> `-` at lines 86, 98 and 109, which turn the stack-buffer offsets fp + 0x188 / 0x88 / 0x7C
  into fp - N;
- func_800DA2C0: line 134, which changes the output-buffer pointer fp + 40 passed to func_800B24EC in the same way.

These mutants only move a scratch buffer or a dead stack store below the frame. The oracle does not compare that
memory, but I did not prove it unobservable, so they are not claimed. None of them is in the `--per 8` sample.

## 5. Gates and counts

All gates ran on this branch (main had not moved since 62d4558), with `GC_BUILD_DIR=/tmp/cC2-build`:
- `gamecore/run_all.sh --only wave2/ui,wave2/world`: 2/2 PASS (ui: 36 validated functions; world: 46 PASS,
  0 FAIL).
- `make -C gamecore/ported regcheck`: 0 errors. `dispatch.tsv` was copied; func_80100B8C now has origin `o`.
- `tools/playable/playthru_gate.sh`: 6/6 PASS (battle2p, circuit, ghost, race_end, stunt, totals; 0 stubs).
- `tools/playable/run --modes`: PASS.
- `tools/gate/no_rom.sh --strict`: PASS (app self-tests framesync, hleinterp and audio pass; 51833 cartridge
  accesses, all served by named resource files; 0 ROM-image reads). This gate was required because two production
  ports changed.

`tools/port/hwonly.py scan --gcb /tmp/cC2-build` was run, but its output was **not** kept. On a build dir that holds
only the ui and world parts, the scan drops every mechanical row of the parts that are absent (484 rows). This lane
adds no HWONLY row, so `hwonly.tsv` is left unchanged. Anyone running the scan should use a full build dir.

Snapshot commands:
- `python3 tools/coverage/reachmap.py evidence --build-dir /tmp/cC2-build --parts wave2/ui,wave2/world`, then
  `lane_evidence.py`, `replaced.py` and `reachmap.py report`.
- Result: live 1664, done **1640** (V3 1369 [99 HWONLY excluded], EMPTY 7, NOMUT 133, NOOUT 7, REPLACED 124);
  VACUOUS 2.
- The build-dir `mutation_gate.json` files were moved aside before the snapshot, so that `report.py` reads the
  archives.
- `levels.tsv` changes only in the 8 rows of this scope; no function dropped out of done.

## 6. Left open

Nothing in scope is left open. The only items for an owner call are optional:
- The 8 `--per 30` equivalents above are recorded but are not needed for the `--per 8` bar.
- `reachmap.py report` still lists attract_or_transition, mode_select_handler, control_settings and func_800DA2C0
  as "thin V3", meaning fewer than 5% of their mutable sites were sampled at `--per 8`. That list is report-only, and
  the `--per 30` column in sec. 3 is the stronger measure.
