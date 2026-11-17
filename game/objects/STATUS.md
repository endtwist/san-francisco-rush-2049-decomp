# game/objects — STATUS

Animated level objects (elevators, trains, gondolas, trolleys, flags, trap
doors), texture animation (bay-water UV scroll, flames, flipbooks), and the
ROM animation curves. Findings: `docs/045-animated-objects-water.md`.
Run: `game/objects/test.sh` (exit 0 = all validations pass; ~80 s, of
which ~60 s is the mutation check; `OBJECTS_SKIP_MUTANTS=1` skips it).

## Two kinds of evidence (kept separate on purpose)

- **E — emulator sequence.** The C reproduces consecutive emulator RDRAM
  frames bit-exact (single-step and free-run). This shows the C matches the
  game on states the game actually reached in the recording.
- **O — ROM oracle.** `test_oracle.c` runs the original MIPS code (from a
  full Track 1 race RDRAM dump, `fixtures/rdram_r3_full.bin.gz`) in the
  `test/mipsi.c` interpreter (copied from the battle workstream; adds PC
  coverage) and the C from the same start state, and compares all 8 MB of
  RDRAM plus the ordered list of stubbed calls with their arguments. Start
  states: real (seq r3 frame 0), 15 targeted cases that each assert the ROM
  executed the branch PC they are about, and 6,000 seeded random cases.
  This shows the C computes exactly what the ROM code computes on those
  inputs. It does **not** show that the game ever produces those inputs.
  Branches that only O covers are marked "O only" below.
- **Mutation check** (`tools/objects/mutants.sh`, list in `mutants.txt`,
  run by test.sh): 17 one-statement breaks of branches E never reaches
  (including every mutant the wave-1 review reported as surviving). All 17
  are killed by the oracle. 16 of 17 survive the E tests, which is why O
  exists. The 12 mutants on the reviewed branches are killed by the targeted
  cases alone (`MUTANT_FUZZ=0`). The trigger, sfx-radius and palette
  mutants need the random cases.

Removed (docs/141): `anim_object_update` 0x800C0AC0, `anim_path_position` 0x800C04CC, `anim_path_orient`
0x800C00E0 and the trigger state machine, with `test_objects.c` (the frame replay) and the update cases of the oracle: production runs the front-end
lane's port of those addresses (`frontend/fe10_attract.c`). The tables below describe the lane before the removal; the rows for the removed
functions are history.

Oracle ROM instruction coverage (all cases, after the removal): anim_path_reset 152/153, tex_anim_update 467/471. The missed instructions are unreachable
duplicated delay slots, except quat→3x3 unit=0 (74/105: no caller passes
unit=0).

Oracle skips: 184 of 6,000 random cases are not compared. 87 of them never
terminate (zero-time key loops, and the ROM loops forever there too). 97 make
the ROM convert NaN or an out-of-range float to an integer (0/0 when a
zero-time key is moved through). On the R4300 that raises an Unimplemented
Operation exception, and in C the cast is undefined, so there is no defined
result to compare. All skips are counted, and the test fails above 20%.

## Fixtures

- **seq r3** `objseq_r3.bin.gz`: 660 consecutive emulator frames (Track 1,
  `race_state.st`), 12 RDRAM regions per frame. `test_objects` runs a
  single-step pass and a free-run pass (914,692 words free-run, 0
  mismatches).
- **seq t1** `texseq_t1.bin.gz`: 360 consecutive frames of texture-animation
  state. `test_texanim` runs single-step and free-run passes (3,215,520 words
  each, 0 mismatches).
- **full r3** `rdram_r3_full.bin.gz`: a full 8 MB RDRAM dump taken at the
  start of the r3 recording (`full_r3_a`, word-swapped). It supplies the ROM
  code for the oracle.
- **ROM**: `check_rom_paths.py` checks that PATH/PTHD inflated from ROM
  0x43FE80 equal the live RDRAM sections (only the documented runtime bits
  differ).

## Functions

| function | addr | tier | E (emulator) | O (ROM oracle) | state |
|---|---|---|---|---|---|
| anim_object_update: run gate, t += dt, forward/loop/ping-pong segment stepping, move/orient dispatch, F1FLAG tex timer (id 0x16D), collision-body velocity, liveness | 0x800C0AC0 | T1 | seq r3 (advance/move/orient/texanim/other) + free-run | yes | **validated (E+O)** |
| ↳ scale interpolation (rows × lerp(key scale)), incl. REV tt and last-key wrap | 0x800C141C–0x800C1574 | T1 | **never runs in seq r3** (review: scale mutations all survived) | targeted: fwd / rev / last key, + random cases | **validated, O only** |
| ↳ model tex timer id 0x169 (= 0.25 s), other ids (not re-armed), frame wrap, NOTEXANIM (0x8000) | 0x800C121C–0x800C12DC | T1 | only id 0x16D | targeted, + random cases | **validated, O only** |
| ↳ reverse at segment 0: STOPSTART 0x4000 (reset + done), PINGPONG2 0x80 (stop + done) | 0x800C0F28–0x800C0F9C | T1 | not reached | targeted (key 0 time 0 makes `done` observable) | **validated, O only** |
| ↳ trigger state machine (PTHD flag 0x40: trap doors, glass wall, toilet) | 0x800C0B60–0x800C0EB4 | T1 | none: no trigger fires in seq r3 | random cases (synthetic flag/link states) | **validated, O only**; no game-produced trigger state checked yet |
| ↳ stub decisions (sfx start/update/stop/event, move/orient sfx radius, body args, removal) | — | T1 | call counts only | call order + args compared to the ROM | **validated, O** (the callees themselves are stubs) |
| anim_path_position | 0x800C04CC | T1 | seq r3 "move" (pos, prev, speed) | yes, incl. flag 0x20 sfx branch | **validated (E+O)** |
| anim_path_orient | 0x800C00E0 | T1 | seq r3 "orient" (3x3 rotation; Track 1 scale is identity) | yes, incl. sfx branch | **validated (E+O)** |
| anim_path_reset (teleport to key) | 0x800C085C | T1 | seq r3 538→539, 571→572: plain FWD, key scale 1.0 only | targeted: ping-pong REV choice, key scale ≠ 1, PTHD 0xC0/0x5000 bits | **validated (E for the plain path, O for the rest)** |
| mat3 copy / transpose | 0x8008D6B0 / 0x800C0828 | T1 | via reset | via reset | **validated** |
| quat → 3x3 | 0x800BFBE8 | T1 | seq r3 (unit=1) | unit=1 | **validated** unit=1; unit=0 UNVALIDATED (no caller) |
| quat slerp | 0x800BFD8C | T1 | endpoint 4 / sin-weighted 2,678 / lerp 2,846 calls | random quats | **validated** |
| asin/acos core, sinf | 0x8009C3F8 / 0x80008730 | T1 | via slerp | via slerp | **validated** on the reached inputs (acos mode; asin mode not called) |
| tex_anim_update: UV scroll types 9/10, forward flipbook | 0x800BD2C8 | T1 | seq t1 single-step + free-run | yes | **validated (E+O)** |
| ↳ palette types 0–8 (rotate, swap, light chase) | 0x800BD3A0–0x800BD76C | T1 | none (Track 1 has no palette entries) | random cases on synthetic TLUTs | **validated, O only** |
| ↳ flipbook reverse direction + wrap (cur 0 → n−1), TXHD bit 27 pointer swap | 0x800BD978–0x800BD9DC | T1 | not reached | targeted wrap/step, + random cases | **validated, O only** |
| tex_dl_scroll / tex_dl_set_image | 0x800BD104 / 0x800BD080 | T1 | seq t1 | yes (82% / 94% instr.) | **validated** (lrs/lrt args are always −1 from the caller) |

Stubs (`GC_STUB`) are logged in order with their arguments in
`g_obj_calls`, and counted in `g_obj_stubs`. The only fields they would
write are obj+0x60..0x67 (sfx handle/state), which the E comparison
excludes. `g_obj_reset_calls` counts calls to the decompiled
anim_path_reset; it is not a stub.

| stub | addr | why |
|---|---|---|
| object loop-sfx start / update / stop | 0x800BF1C8 / 0x800BF45C / 0x800BF394 | audio workstream (writes obj+0x60/0x64) |
| path-end sfx event | 0x800B2D20 | audio |
| positional move sfx / orient sfx | 0x800C0294 / 0x800BF838 | audio (0x800BF838 may write AnimRec+0x24) |
| moving collision body | 0x800AB750 | track/collision workstream. The oracle checks the call arguments (incl. velocity) against the ROM |
| object removal | 0x80090088 / 0x800AFA84 / 0x8009079C | object pool not decompiled. Logged as one call (0x8009079C). The ROM's conditional 0x80090088 (skipped when PTHD 0x8000 is set) is not modelled |

Assets (`assets/`):

| file | source | validation |
|---|---|---|
| track1_anim_paths.json | ROM 0x43FE80 (raw deflate), 28 paths / 80 keys | == RDRAM except key-flag 0x1000; checked in test.sh |
| track4_anim_paths.json | ROM 0x5D6160, 34 paths / 140 keys | == /tmp/m64ctl/rdram_T4.bin except key-flag 0x1000 (one-off check, `extract_paths.py --verify`) |
| rom_{4D2FA0,555850,65D410,6E3080,864F40}_anim_paths.json | ROM | extracted only. Track identity and load base are NOT verified (no RDRAM dumps) |

Inputs the caller must supply: `0x8002EB98` must be 2 when calling
`tex_anim_update`. That value was observed at 0x800BD814 with an exec
breakpoint; the frame-end snapshot holds a counter. The spawner that creates
the objects, AnimRecs and tasks is NOT decompiled. Seed those from an RDRAM
slice (seq r3 frame 0).

Open: no game-produced state yet checks the trigger section, palette types
or the reverse flipbook. That needs a recording that drives through a TRIGGER
volume, and a track with TLUT entries.
