# 095 — Batch 13 lane A: the playthrough gate and the 47 post-race-start functions

The batch-13 lane A report. Before this lane, the "game modes, 0 stubs" gate (tools/playable/run --modes,
docs/076 sec. 5) played only from power-on to the start of the race. Any code that runs after that point could
still be unported and nothing would notice. This lane adds a gate that plays past the race start. It also
reports where the ports stand for the 47 functions that real play reaches but that had no C version
(dumps/b13a/the47.txt).

## 1. The playthrough gate

`GC_BUILD_DIR=/tmp/<key> tools/playable/playthru_gate.sh [--resources DIR] [NAME ...]`

- **Runner.** tools/playable/run.c now also reads session scripts: the tools/coverage/emu/m64cov.c language.
  That covers `wait`, `press P HEX [HOLD GAP]`, `hold`, `release`, `waitstate`, `waitw`, `phase` and `quit`;
  `@include` paths resolve against the script's own directory; pad words use the mupen layout. It also
  includes the same closed-loop autopilot (`auto P SIGN [AHEAD]`, docs/066), which reads the same RDRAM words.
  The runner treats a script as a session when its first command starts with a lowercase word or `@`. The old
  `FIELD BUTTONS` scripts run unchanged. Output lines are `PHASE`, `WAIT ... ok|TIMEOUT` and `SESSION ... end`.
  For debugging, `PLAYTHRU_TRACE=1` prints the car position every 600 fields.
- **Scripts** live in tools/playable/scripts/playthru/. That directory is outside the `scripts/*.txt` glob, so
  `--modes` and its recorded start table do not change. Each script is a copy of the emulator session of the
  same name in tools/coverage/sessions, with two changes. First, it boots without a Controller Pak
  (`_to_mainmenu_nopak.inc`), because the runner's PIF has no Controller Pak. Second, the waits for the race
  finish are 24,000 fields: the runner's autopilot laps Track 1 in about 4,800 fields, while the emulator
  finishes all 3 laps in about 6,800. That speed difference is itself a lead for the race lanes.
  - `race_end`: 3 laps to the finish → ENTER YOUR NAME → BEST LAPS → the GAME OVER menu (LAP TIMES) → RACE AGAIN
    → pause → QUIT → ARE YOU SURE → the GAME OVER menu → QUIT → front end.
  - `totals`: RECORDS → TOTALS, walked over every TRACK × STATS combination.
  - `circuit`: circuit select → BEGINNER → race to the finish → circuit results.
  - `ghost`: GHOST RACE to the finish (SAVE GHOST prompt) → race again against the ghost.
  - `stunt`: stunt arena, pause walk, time limit, stunt results.
  - `battle2p`: 2P BATTLE to the end, pause walk, pause → QUIT.
- **Verdict.** The gate prints one row per script. A row FAILs on **any** `STUB` (an unported function was
  reached), on DIED or TIMEOUT, on any scripted `waitstate` timeout (the expected screen never appeared), or if
  the session never reaches its end. Logs go to `$GC_BUILD_DIR/playable/playthru/`. The exit code is 0 only if
  every row passes.
- **Controller Pak manager (0x803990D0):** the runner cannot reach it, because it has no Controller Pak
  emulation (boot_os.c, not owned by this lane). The emulator sessions `pakcreate` and `pakhotplug2` do reach it.

**Result at hand-back: FAIL, 6 of 6 scripts.**

| script | stubs (first) | end state | waits | cause |
|---|---|---|---|---|
| race_end | 0x80104704 (high-score entry, ours), 0x800B438C voice_stop (lane D) | 0x10 front end, session complete | 0 | 2 unported functions |
| totals | 0x80394058 (RECORDS screen, ours) | 0x2000 | 0 | draft port not registered |
| circuit | 0x8039C140 (circuit select, ours) | stuck at 0x4000 | 4 | the stub does not advance the circuit select screen |
| ghost | 0 | DIED in race | – | audio_reverb_update 0x80095FD8 (V3, wave1) faults (address 0x1C) on the record's +0x4C handle, which ghost_race_setup passes exactly as the ROM does (sec. 3) |
| stunt | voice_stop | DIED in 0x800000 | – | 0x80100D5C (wave2/world) faults (address 0x3F) when called from the stunt results drawer 0x80101D84 |
| battle2p | 0 | DIED in race | – | osSendMesg on a bogus queue 0xBFC0456C (boot_os.c k_send), about 1,180 fields into the battle |

With the unvalidated draft ports registered (an experiment only, sec. 3), more of the flow played through.
circuit reached the circuit results, and totals had 0 stubs. ghost still died, at the same place.

## 2. The 47 functions

Evidence levels follow docs/080.

- **Oracle:** fe10 (oracle_fe10, run through dumps/b13a/{ptres,ptpak}/oracle.sh).
- **Mutation:** mutate_fe10.py with `--per 60 --seed 7`.
- **Base states:** real emulator entry captures from dumps/b13a/emucap.py. These are cov10 sessions from
  power-on with pad input only, run in the harvest10 capture core: 13 sessions, 523 captures in total.

### 2.1 Ported and validated: 3 functions, all V3, registered in production

| addr | name | cases (identical/total) | invalid | dumps | branch outcomes raw / feasible | mutation |
|---|---|---|---|---|---|---|
| 0x80100E58 | results_standings_race_draw (`res_race`) | 72/72 | 12 | 17 captures from 4 sessions (race1p, circuit, ghost, pakcreate) | 83/108 = 76.9 % / 83/90 = 92.2 % | 52/60 = 86.7 % |
| 0x80102F30 | results_laptimes_draw (`res_lap`) | 92/92 | 14 | 32 captures from 6 sessions | 94/134 = 70.1 % / 94/107 = 87.9 % | 53/59 = 89.8 % (1 equivalent) |
| 0x800D510C | ghost_race_setup (`pak_ghost`) | 92/92 | 0 | 14 captures from 6 sessions | 14/14 = 100 % | 55/60 = 91.7 % |

**What "feasible" means.** In both drawers, 18 and 27 of the missed branch outcomes are the second half of an
inline f32→u32 conversion: `cvt.w.s`, then `cfc1` and `andi 0x78`, then a retry after subtracting 2^31. On
hardware, an out-of-range `cvt.w.s` raises the non-maskable Unimplemented Operation exception. The ROM
reference faults the same way on these cases: they are the "invalid" lines with an FPE at 0x80101328 and
similar addresses. So those outcomes cannot happen without a crash, and the feasible column excludes them.
The script that classifies them is in this report's commands (sec. 5). Most of the remaining misses are the
compiler's rounding fix-up for signed division by 2 (`bgez` on values that are never negative).

**What the extra cases test.** For 0x80102F30: every state × mode combination (including the jump-table cases
0/1/2/3), player counts and laps (including negative ones), the per-player lap counts, and time edges in every
time cell. For 0x800D510C: modes 0..3; byte +5 of the ghost record set to −1/0/1/0x7F/−0x80, crossed with
player byte +0xEF and the player counts; the record moved to slots 1..3; a record beyond the player count; and
the cleared s16 preset to a non-zero value. Port bugs found: none. Every differential was identical on the
first run.

### 2.2 Draft ports: on disk and compiled, NOT registered (0 oracle cases)

These were written by the previous agent from the disassembly. playthru_adapters.mk compiles them, but they
have no oracle targets, so playthru_adapters.c keeps them out of the dispatch table. One of the drafts had no
body: `fe_cir_draw` 0x803A5948 was only a declaration, which broke the link. Its entry is now under
`#ifdef FE_CIR_DRAW_PORTED`.

- **RECORDS screen** (fe10_ptrec.c): 0x80394058, 0x80393B3C, 0x8039338C, 0x803932E4, 0x803931C0, 0x803930B8,
  0x80393004, 0x80392F28, 0x803923B0, 0x803915E8.
- **RECORDS/TOTALS pages** (fe10_ptpg.c): 0x803AD57C, 0x803AA3D8, 0x803AC330, 0x803ACF5C, 0x803ACD5C,
  0x803ACA94, 0x803AD0D4.
- **Circuit select** (fe10_ptcir.c): 0x8039A448, 0x8039A4D4, 0x8039B00C, 0x8039B560, 0x8039BB80, 0x8039BE48,
  0x8039C140. The body of 0x803A5948 is still missing.
- **Pak manager and misc** (fe10_ptpak.c): 0x803990D0, 0x80398B40, 0x80398BF0, 0x80398C3C, 0x80398E70,
  0x803A7918, 0x803A7180, 0x803A7620, 0x800A2378, 0x8010DCFC, 0x80001E58.

That is 35 functions. They are UNPORTED until they validate.

### 2.3 Not started: 9 functions

0x80104704 (high-score entry, hit in race_end), 0x80104A58 highscore_entry_anim, 0x80101904, 0x80102448
(stunt / battle results), 0x8010BC84 (rumble), 0x803A5948 (circuit draw callback, body missing), and the
libultra copies 0x8000D2A0 bzero_alt, 0x8000D2B0 bcopy and 0x8000F8D0 bcmp. The captures for all of these are
already in dumps/b13a/emu/*/cap.

## 3. Registration policy and the ghost crash

Only oracle-validated entries are in `hand_playthru_register()`. That means `fe10_ptres_entries` and the new
`fe10_ptpak_validated[]` (0x800D510C only).

Registering 0x800D510C turns a stub hit in `ghost` into a crash. The port matches the ROM on 92 real-state
cases. The crash is downstream: when the record's byte +5 < 0 and player byte +0xEF == 0, the ROM calls
audio_reverb_update(0, rec+0x4C). In the runner, that handle leads to address 0x1C. So the audio state of the
runner's ghost record differs from the ROM's. The voice_stop stub 0x800B438C hit earlier in race and stunt
play is a likely cause. This goes to lane D / integration. Unregistering 0x800D510C would hide that bug, not
fix it.

## 4. Files

- Lane-owned: tools/playable/run.c, tools/playable/playthru_gate.sh, tools/playable/scripts/playthru/*,
  gamecore/frontend/fe10_pt{res,rec,pg,cir,pak}.c, gamecore/frontend/test/{fe10_w_pt*,fe10_t_pt*,gen_cases_fe10_pt*},
  gamecore/ported/hand/playthru_adapters.{c,mk}, docs/095.
- Shared (append-only, in delimited blocks): gamecore/frontend/test/fe10_targets.inc and gen_cases_fe10.py.
- Scratch (untracked): dumps/b13a/.

## 5. Re-run

```
GC_BUILD_DIR=/tmp/b13a-ptres bash dumps/b13a/ptres/oracle.sh res_race,res_lap
bash dumps/b13a/ptres/mut.sh res_lap lap_colour,lap_table,rs_lap_draw
bash dumps/b13a/ptres/mut.sh res_race lock,f2u,timefmt,bgbox,cell_colour,rs_race_draw
bash dumps/b13a/ptpak/oracle.sh pak_ghost
bash dumps/b13a/ptpak/mut.sh pak_ghost ghost_race_setup_port
GC_BUILD_DIR=/tmp/b13a-m tools/playable/playthru_gate.sh
```

## 6. Left for later

1. Add oracle targets and cases for the 35 drafts, starting with 0x80394058 (totals) and 0x8039C140 (circuit),
   which each block a gate script. Then validate, register, and run mutation on them.
2. Port 0x80104704 and 0x80104A58 (high-score entry), 0x80101904, 0x80102448, 0x8010BC84, the body of
   0x803A5948, and bcopy/bcmp/bzero.
3. Cross-lane crashes:
   - ghost: the audio handle on the ghost record (lane D, see sec. 3).
   - stunt: 0x80100D5C called from 0x80101D84.
   - battle2p: osSendMesg on a bogus queue 0xBFC0456C.
   - voice_stop 0x800B438C (lane D).
4. Integration: decide whether to add playthru_gate.sh to the batch gates. It is expected to FAIL until items
   1–3 land.
