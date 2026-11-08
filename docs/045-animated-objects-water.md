# 045 — Animated level objects, UV-scroll water, flipbooks: decompiled and validated

Workstream M3b (doc 040 A.4 items 5 + 10). Code: `gamecore/objects/`
(`anim_path.c`, `objmath.c`, `texanim.c`, `objects.h`), tools:
`tools/objects/`, status table: `gamecore/objects/STATUS.md`.
**`gamecore/objects/test.sh` passes**: 660 frames of object motion and 360
frames of texture animation reproduced **bit-exact** against emulator RDRAM,
single-step and free-running, plus the ROM path curves checked against live
RDRAM. The recordings do not reach every branch. The rest is checked with a
ROM oracle: the original MIPS code runs in an interpreter on synthetic
inputs, and its results are compared bit-exact with the C. A mutation check
confirms the oracle catches the bugs that the recordings miss (§6a, after
the wave-1 review, docs/051). STATUS.md keeps the two kinds of evidence
apart.

## 1. What moves, and where it lives (Track 1)

The 0x68-byte instance table @ 0x80345B60 (doc 017/039) turned out **not** to
be where moving objects live: across 11 race dumps none of its 158 records
change. It is static placement (track sections, cones, coins, gas pumps,
TROLLEY2). The moving objects are a separate runtime system:

| structure | Track 1 address | size | role |
|---|---|---|---|
| PTHD records | 0x803456D0, 28 × 0x24 | name, flags, npts, sfx id, link, PATH*, anim/id | one per animated path (TRAPDOOR2, F1FLAG, F2FLAG, BKWBARIER, TROLLEY×2, GONDOLA2×2, TRAINORG×3, ELEVATOR1×4, GONDOLA1×2, GLASSWALL, TOILET, TRAPDOORT1×2, TRIGGER×6) |
| PATH keys | 0x80344190, 0x1540 B, 80 × 0x44 | pos[3] dir[3] scale[3] quat[4] len time speed flags | the animation curves |
| DynObj | 0x8014DFA0, 21 × 0x70 | mat3 @+0x14, pos @+0x38, AnimRec* @+0x6C … | the drawn object |
| AnimRec | heap chunk 0x80383DE0 (FEDCBA98 hdr), 21 × 0x48 | PTHD*, t, seg, dir flags, speed, prev pos, mat3 | runtime path state |
| ObjTask | 0x80138880, stride 0x18 | DynObj* @+0xC, timer @+0x10, fn = 0x800C0AC0 | the per-object process |

Layouts with `offsetof` asserts: `gamecore/objects/objects.h`. Key insight
for PATH: `time = len / speed` (train: 1288 ft / 117.33 ft/s = 10.98 s;
117.33 ft/s = 80 mph, elevator 29.33 ft/s = 20 mph), dwell keys have len 0.

## 2. Finding the updater (watchpoints)

Recorded per-frame region dumps with a private copy of the headless harness
(`/tmp/m64-objects`, durable copy `tools/objects/emu/`: `m64ctl.c` frame
callback dumps the regions in `regions*.txt` every frame while a flag file
exists; `run_rec.sh`). The TRAINORG AnimRec @ 0x80383ED8 showed `t` rising by
exactly dt (1/30) per frame. Write watchpoints (physical) on its t/speed/
prev-pos fields (`dbg_session.sh`, log `tools/objects/emu/watch_w1_writers.txt`):

- 0x800C0638 / 0x800C0640 — prev pos (in **0x800C04CC**)
- 0x800C0770 — speed (0x800C04CC)
- 0x800C0EE8 — t += dt (in **0x800C0AC0**, the per-object task fn)

($a3 = DynObj 0x8014E710, $ra = 0x800C113C.) The decomp project names these
`camera_track_spline` / `camera_update` — those names are wrong (rom_symbols
names are evidence for boundaries only, B.4.2).

## 3. Decompiled (T1, hand) — all validated unless marked

| fn | addr | what |
|---|---|---|
| anim_object_update | 0x800C0AC0 | run gate (0x801174B4 / 0x801170FC), trigger state machine (PTHD flag 0x40 — **ROM oracle only**), t += dt, segment stepping (forward, reverse, ping-pong 0x1/0x80, loop 0x2, stop key 0x40, stop 0x4000), move, orient, model texture-frame anim (F1FLAG: model table 0x80117530 id 0x16D, 20 frames @ 0.0425 s, tex ids 0x801427C0 → display slot 0x8012E714+disp*0x44), moving collision body (stub), per-row scale interpolation, liveness |
| anim_path_position | 0x800C04CC | d = len·tt/T (const-speed keys, flags & 0x10000008) or v0·tt + tt²(v1−v0)/2T; offset **quantized to 1/32 ft** per axis (trunc); writes prev, pos, speed = \|Δpos\|/dt |
| anim_path_orient | 0x800C00E0 | slerp(tt/T, key.quat, next.quat) → mat3 |
| anim_path_reset | 0x800C085C | teleport to key (GONDOLA1 returns to start at path end) + mat3 copy 0x8008D6B0 + transpose 0x800C0828 |
| quat→mat3 / slerp / acos / sinf | 0x800BFBE8 / 0x800BFD8C / 0x8009C3F8 / 0x80008730 | math leaves; slerp quirk: dot is multiplied by 0.999 (register reuse) before the 0.98 cut |
| tex_anim_update | 0x800BD2C8 | per-track texture animation (§5) |
| tex_dl_scroll / tex_dl_set_image | 0x800BD104 / 0x800BD080 | rewrite G_SETTILESIZE / G_SETTIMG in a texture DL |

Every rodata constant used (acos polynomial 0x80123AC4.., sinf doubles
0x8002D758.., slerp thresholds 0x80123E78.., dt 0x8002EB94 = 0x3D088889,
sfx radii 150²/450²) is embedded as a bit pattern with its address, and
`test_objects` re-reads each from the dump fixture and asserts equality.

## 4. Animation curves come straight from the ROM

Raw-DEFLATE scan of the ROM (`tools/objects/extract_paths.py scan`) finds 7
track containers holding a PTHD section. Each container ends with a section
table (tag, offset, count): IMAG TXLD OBHD PLHD TXHD OBJS PATH PTHD. Track 1 =
ROM **0x43FE80** (0x93114 compressed → 0x123920), loaded at **0x80222200**;
pointers are container offsets relocated by +base on load. Verified:

- Track 1 PATH: identical to RDRAM except bit 0x1000 in key 0's flags of each
  path (21 words; set at load). PTHD: names/npts/sfx identical, link/path
  pointers = ROM offset + 0x80222200. (`check_rom_paths.py`, in test.sh.)
- Track 4 = ROM **0x5D6160** (TROLLEYNT, SPOTLIGHT1/2, ELEVATOR1, …), same
  base, verified against `/tmp/m64ctl/rdram_T4.bin` (32 key-flag words only).
- Other streams 0x4D2FA0, 0x555850, 0x65D410, 0x6E3080, 0x864F40 extracted
  (ROTOR, WINDROTOR, T3TEETER, SHARK, BARGE, MINITRAIN, WINDMILL3, BOULDER,
  PISTON…) — **track identity not verified** (no dumps).

Assets: `gamecore/objects/assets/track1_anim_paths.json`,
`track4_anim_paths.json`, `rom_<off>_anim_paths.json`.

## 5. Water / animated textures — the real mechanism (and a correction)

**Correction to docs 018/039: `DE01xxxx` is not a UV-scroll command.** It is
the standard F3DEX2 `G_DL` with `G_DL_NOPUSH` (branch): w1 is an address a
few commands later in the same stream. Track 1 has 29 of them; each jumps
over a block (462 triangles total) that is referenced nowhere else in the race
RDRAM image. The skipped blocks use the AL_BARRIER* textures (0x802A0B10..
0x802A1050) among others — hypothesis (NOT verified): route barriers that
are enabled by race options. **Consequence for the track workstream:** the
mesh extractor walks streams linearly and therefore includes these 462
triangles that the N64 does not draw in this configuration; it should follow
the DE01 branch.

What actually animates: diffing two dumps 22 s apart, the only changed words
in the whole Track 1 container are (a) the G_SETTILESIZE ULT field of the
BRI_WATER2 texture DL @ 0x802A49D8 (7 mip tiles: 0x39,0x39,0x1C,0x0E,0x07,
0x03,0x01 → halving) and (b) the G_SETTIMG address of AL_BARRIER1's DL @
0x802A0B10. Their state tables were located by xref (`tools/objects/xref.py`):

- **UV scroll / palette**: `0x8011A840[track]` → 0x14-byte entries. Track 1:
  BRI_WATER2 (type 10 = scroll t, step −2, period 0x400, DL 0x802A49A8),
  GREENFLAME2 and ROKTFLAME (type 9 = scroll s; DLs 0x80356930 / 0x8041EB30).
  cur += step·ticks (s16, wrapped by period); tile offset = cur >> 2.
  Types 0–8 are TLUT colour animations (rotate, swap, light chase) — none on
  Track 1, so **unvalidated**.
- **Flipbooks**: `0x8011A31C[track]` → entries (nframes, txhd idx, dir, cur,
  timer, period, frames*); frames = (name*, TXHD*, image). Track 1: the
  AL_BARRIER* lights (0.25 s period) + one 10-frame entry.
- TXHD (0x802B0868, 11 × 0x24) = per-texture headers (size, DL ptr @+0x18,
  flags @+0x1C bit 27 = swap DL pointer instead of patching SETTIMG).
- The "13 water textures rewritten per frame" seen in doc 040's CRC churn is
  consistent with 7 water mip tiles + 2 flame tiles + the barrier flipbook
  DLs (not individually proven).

The `ticks` operand is the word at 0x8002EB98 **at call time** = 2 (exec
breakpoint at 0x800BD814, `tools/objects/emu/exec_w3_ticks.txt`); the
frame-end snapshot of that word holds a running counter, so the caller passes
it explicitly.

## 6. How it was validated

- `fixtures/objseq_r3.bin.gz`: 660 consecutive frames (473..1132), regions
  dt, model table, display slots, tasks, tex-frame table, game mode, objects,
  player pos, PATH, PTHD, AnimRec chunk (+`objstatic_r3.bin`: math rodata,
  model table tail). Single-step: 0 mismatches over advance 27,678 / move
  96,873 / orient 124,551 / texanim 53,379 / other 612,211 words. Free-run
  (frame 0 loaded once, 659 updates): 914,692 words, 0 mismatches. Exercised:
  11 segment steps, ping-pong reversals, the gondola reset, 2,678 sin-weighted
  slerps. Mutation check: changing the 1/32 quantization to 1/16 fails
  "move" + "freerun".
- `fixtures/texseq_t1.bin.gz`: 360 frames; 3,215,520 words single-step and
  free-run, 0 mismatches (1,068 tile-size changes, 45 SETTIMG swaps).
- FPU: built with `-ffp-contract=off` (no FMA); single-precision kept single.
- These recordings do **not** exercise scale interpolation, the 0x169 timer,
  reverse-at-segment-0, the reset ping-pong/key-scale branches, triggers,
  palette types or the reverse flipbook. Those are checked by the ROM oracle
  only (§6a).

## 6a. Correction after review (docs/051): what the recordings did NOT cover

The wave-1 reviewer refuted three claims of this doc. All three were right:

1. **Scale was not validated.** The scale interpolation block
   0x800C141C..0x800C1574 never runs in seq r3 (scale mutations still pass).
   "orient (3x3 incl. scale)" overstated it: the orient comparison saw
   identity scale only.
2. **Several branches inside the "validated" 0x800C0AC0 / 0x800C085C /
   0x800BD2C8 never ran:** the model id 0x169 texture timer, the `done` flag
   in the reverse-at-segment-0 STOPSTART path, anim_path_reset's ping-pong
   direction choice and per-row key-scale multiply (Track 1 key scales are
   1.0), and the flipbook reverse wrap. Mutations in all of them survived.
3. **"38 checks" was padded.** One check compared a value with itself.
   `at_start` was also printed among the stub counts, though it counts calls
   to the decompiled anim_path_reset.

Fixes:

- **ROM oracle** (`gamecore/objects/test_oracle.c`). A full Track 1 race
  RDRAM dump (`fixtures/rdram_r3_full.bin.gz`, the `full_r3_a` dump taken at
  the start of the r3 recording) supplies the original code. It runs in the
  R4300 interpreter `test/mipsi.c` (copied from the battle workstream, plus a
  PC-coverage bitmap). Sound, body and removal callees are hooked to return
  immediately, matching the C stubs. Each case starts both sides from the
  same state, then compares the whole 8 MB plus the ordered stub calls with
  their arguments. Cases:
  - 22 real-state cases (seq r3 frame 0: 21 objects + texanim).
  - 15 targeted cases. Each one asserts the ROM executed the branch PC it is
    about: scale fwd/rev/last-key; tex timer 0x169 / 0x16D / other id;
    frame wrap + NOTEXANIM; reverse-at-seg-0 STOPSTART (key 0 time 0, so a
    missing `done` would keep stepping) and PINGPONG2; anim_path_reset
    plain/ping-pong × seg 1/last with key scale (1.75, 0.5, 3); flipbook
    reverse wrap and step.
  - 6,000 seeded random cases: random PTHD/key flags, times, scales, quats,
    directions, model tex ids, timers, gates, game mode and player distance.
    Trigger links point at real PTHD/AnimRec records. Palette entries of
    types 0–11 use synthetic TLUTs, and flipbooks get random direction,
    cur and the TXHD swap bit.
  Results: 0 mismatches. 184 random cases are skipped and counted: 87 never
  terminate (the ROM loops forever too), and 97 make the ROM convert NaN or
  an out-of-range float to int. On the R4300 that conversion traps, and in
  C the cast is undefined, so neither side has a defined result. Coverage of
  ROM instructions: 0x800C0AC0 712/719, 0x800C085C 152/153, 0x800C04CC
  214/215, 0x800BD2C8 467/471. The missed instructions are
  unreachable duplicated delay slots, plus quat→3x3 unit=0, which no caller
  uses.
- **Mutation check** (`tools/objects/mutants.sh` + `mutants.txt`, run by
  test.sh). There are 17 mutants: the reviewer's (scale `d+a → a`,
  `+0.25`, `fr*1.0001`; 0x169 timer 0.5 / compare off; STOPSTART `done`
  removed; reset forced FWD; reset key scale removed; flipbook wrap → 0)
  plus scale next-index loop check, PINGPONG2 `done`, move-sfx radius,
  two trigger masks, the TXHD swap bit, and palette types 7 and 3. The
  oracle kills all 17. Only one of them (the TXHD bit) is caught by the
  emulator-sequence tests. The targeted cases alone kill all 12 mutants on
  the reviewed branches.
- **Disassembly re-check** of the scale block, the reverse/STOPSTART path,
  the 0x169/0x16D timer, anim_path_reset and the flipbook part against
  `tools/objects/disasm/*`: the C already matched. No C logic changed. The
  interpreter result agrees with that reading.
- **Test hygiene:** the self-compare was replaced by checks of 150², 450²
  and 0.0425 against independent bit patterns. `at_start` was removed from
  the stub counts; the decompiled function's call count is now
  `g_obj_reset_calls`, printed separately. anim_path_reset is exported (ROM
  ABI: seg in $a0, object in $s3) so the oracle can call it directly. Stubs
  now log their arguments (`g_obj_calls`). This also checks the
  collision-body velocity argument against the ROM.

The status wording now follows this: branches that only the oracle covers
are "validated, O only" in STATUS.md. That means the C equals the ROM code
on synthetic inputs. No game-produced state for them has been checked yet.

## 7. Constraints / integration notes

- All functions operate on the core RDRAM mirror by N64 address. To run in
  the app: seed the mirror with the track container (or ROM container
  relocated to 0x80222200) and the DynObj/AnimRec/task state (seq r3 frame 0
  holds a complete, consistent set), then per game frame call
  `anim_object_update(task, 1)` for each 0x800C0AC0 task and
  `tex_anim_update(2)`; read DynObj mat (+0x14) / pos (+0x38) for drawing,
  and the patched tile/SETTIMG words for texture offsets/frames.
- `anim_object_update` returns early for objects whose model has a texture
  animation until its timer fires (ROM behaviour — scale/collision are only
  updated on those frames).
- Excluded from comparison: obj+0x60..0x67 (sfx handle/state, written only by
  stubbed sound helpers).

## 8. Open items

1. **Object spawner not decompiled** — who allocates DynObj/AnimRec/tasks
   from PTHD at race start (write-watch AnimRec+0 during track load from
   `carselect.sav`). Until then seed from RDRAM.
2. Trigger state machine (trap doors / glass wall / toilet, PTHD 0x40) is
   ROM-oracle validated only (synthetic states). Still wanted: a recording
   with the car driving through a TRIGGER volume (TRAPDOOR2 ≈ (2301, 545,
   1790)), to check it on a game-produced state.
3. Stubs: sound helpers (0x800BF1C8/45C/394, 0x800B2D20, 0x800C0294,
   0x800BF838) → audio workstream; moving collision body 0x800AB750 →
   track/collision; removal path.
4. Palette types 0–8 and the reverse flipbook of 0x800BD2C8 are ROM-oracle
   validated only (synthetic TLUTs). Still wanted: a track with TLUT entries
   for a game-produced check (tables for tracks 1–12 at 0x8011A840[1..]).
5. DE01-skipped blocks: find what (if anything) enables them (race options /
   mirror mode / circuit) — affects the mesh extractor.
6. Identify the 5 unverified ROM containers (tracks 2/3/5/6, battle/stunt) by
   dumping RDRAM on each track.
