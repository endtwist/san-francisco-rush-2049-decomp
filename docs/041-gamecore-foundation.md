# 041 — gamecore foundation (M0): platform shim, physics fixtures, build, 0x800992AC verdict

## VERDICT FIRST: 0x800992AC is a THREAD ENTRY, not `track_render`

**Answer for the track and audio workstreams:** 0x800992AC is the entry point of
a resident OS thread (id 10, priority 10), blocked on its own 128-entry message
queue at 0x801427A8. It is **not** called by the render path and is **not**
`track_render`. The recomp's name `music_thread_main` stands (sound/music command
thread), with one caveat recorded below: the same thread also owns a generic ROM
resource loader (PI DMA → inflate → F3DEX2 display-list relocation).

Track agent: your entry points are `track_geometry_process` 0x8009C8F0 (called
from 0x8009DD88) and `track_render_process` 0x800A377C (called from 0x800C813C);
neither is reachable from 0x800992AC. Audio agent: 0x800992AC is yours.

### Evidence (static call graph + live RDRAM, reproducible)

Scripts: `/tmp/m64-core/xref.py`, `/tmp/m64-core/cg2.py`, `/tmp/m64-core/mdis.py`
(capstone over the de-swapped race dump `rdram_race2_true.bin`; function names
from `SFRush2049-decomp/data/rom_symbols.json`, call graph = every `jal` in
boot+main, with jal targets added as function starts).

1. **No `jal` to 0x800992AC exists anywhere in boot+main.** The only reference
   is a `lui a2,0x800A / addiu a2,a2,-0x6D54` pair at 0x800C8CA0/0x800C8CAC,
   inside `func_800C8B8C`, feeding `osCreateThread` (0x80006F30) with
   `t=0x80034F00, id=10, entry=0x800992AC, arg=0, sp=0x800339F0, pri=10`,
   followed by `osStartThread(0x80034F00)`.
2. **Live RDRAM confirms the thread** (`gamecore/core/test_core.c` checks this
   when the dumps exist): OSThread @0x80034F00 has `priority=10, id=10,
   state=8 (OS_STATE_WAITING), queue=0x801427A8`, saved pc 0x800072D8 (inside
   `osRecvMesg` 0x80007270). Same in both `rdram_race2_true.bin` and
   `rdram_carselect_ds.bin`. Queue 0x801427A8: `msgCount=128,
   msg=0x80142B70`, `first` = 82 (race) / 5 (car select) — it has consumed
   messages in both states.
3. **Thread body** (0x800992AC): `osCreateMesgQueue(0x801427A8, 0x80142B70,
   128)`; `osScAddClient(0x8002E8E8, &client, 0x801427A8)` (scheduler client:
   receives retrace messages); loop `osRecvMesg(0x801427A8, &m, BLOCK)`: if
   `*(s16*)m == 1` (scheduler retrace msg) → per-frame job `func_80098FB8`;
   else take mutex queue 0x80142728 and dispatch on `*(u8*)(m+2)` through a
   12-entry jump table.
4. **Sound-system ancestry.** `func_800C8B8C` calls `func_800A5D34` right
   before creating the thread. `func_800A5D34 → func_80010840 → func_800143C0
   → func_80010C68`, which is the AI (audio DAC) driver init:
   `osSetEventMesg(OS_EVENT_AI=6, …)`, `osAiSetFrequency`, then creates the
   DAC thread at 0x80010A40 (pri 0x7A), the sole caller of
   `osAiSetNextBuffer`. The 0x800992AC thread reaches 99 functions in the same
   boot-tail library region (0x80011A3C–0x80024988). One command handler,
   `func_80095528`, scales by 127.0f (0x42FE0000, MIDI full scale) before
   calling library fn 0x80020494.
5. **Not a render function.** Reachable set from 0x800992AC (201 fns) contains
   none of 0x8009C8F0, 0x800A377C, `draw_tex_rect` 0x80087110, collision
   0x8009DC50.

### Caveat — the "interpreter 0x80096734" in doc 040 A.4.4 is a DL relocator

0x80096734 (reached via `music_thread_main → 0x800979A0 → 0x80097798 →
0x80097164 → 0x80096CA8 → 0x80096734`, and also from init `0x800A5D34`)
walks F3DEX2 commands with a 10-deep `G_DL` stack and rebases segment
addresses for opcodes 0x01 VTX, 0xDA MTX, 0xDC MOVEMEM, 0xDD, 0xDE DL, 0xE1,
0xFD SETTIMG (keeps the 0x0F000000 segment nibble, adds a base, writes
`0xDE01` branch commands). `0x80097164` does `osPiStartDma` + `inflate_rom`
(via 0x800026C0) + cache invalidation first. So this thread also services
"load resource from ROM" requests whose payload can be a display list. This
is a *loader*, not a renderer — it belongs to whoever owns asset loading;
it does not change the verdict. Open item: decode the 12 opcodes (jump table
at the `sll t7,2` in the 0x80099390 block) to label which are sound commands
and which are load requests.

---

## 1. What M0 delivers

```
gamecore/
  core/core.h, core.c, os_shim.c   platform shim (API below), test_core.c, test.sh, STATUS.md
  physics/                         copied + corrected decomp, fixtures/*.gcfx, test_physics.c,
                                   test.sh, tools/make_fixtures.c, harness/harness_main.c, STATUS.md
  run_all.sh                       runs every */test.sh -> pass/fail/skip table, rc!=0 on any FAIL
  Makefile                         libgamecore.a from */*.c (no test_*.c, no main()) + `make symbols`
  CMakeLists.txt                   same library + every */test.sh as a ctest
```

Commands:

```sh
gamecore/run_all.sh            # table; logs in $TMPDIR/gamecore-build/logs; -v dumps failing logs
gamecore/run_all.sh --lib      # also builds libgamecore.a
make -C gamecore               # -> $TMPDIR/gamecore-build/lib/libgamecore.a
make -C gamecore symbols       # duplicate global symbols across subsystems (integration hazard)
cmake -S gamecore -B /tmp/gc && cmake --build /tmp/gc && ctest --test-dir /tmp/gc
```

Build outputs never go into the repo tree (it is shared by parallel
workstreams and is not a git repo). All builds use `-ffp-contract=off`:
the R4300 FPU has no fused multiply-add, and contraction changes
single-precision rounding — the bit-exact physics replays fail without it.

At hand-off (all 10 workstreams still writing): `run_all.sh` → core PASS,
physics PASS, plus whatever the other subsystems' state is; `make` built a
22-object libgamecore.a with no duplicate global symbols.

## 2. core API (gamecore/core/core.h)

- **Types**: `u8..s64, f32, f64, Vec3f`; `GC_ASSERT_OFFSET(type, field, off)`,
  `GC_ASSERT_SIZE`.
- **RDRAM mirror**: `gc_rdram` (8 MB, big-endian = exact N64 bytes);
  `gc_r8/16/32/64`, `gc_rs*`, `gc_rf32/64`, `gc_w*`, `gc_read/gc_write`,
  `gc_read_words/gc_read_f32s`, `gc_ptr(addr,len)`. Addresses may be KSEG0,
  KSEG1 or physical; out-of-range is fatal.
- **Dumps**: `gc_deswap_words`, `gc_dump_detect`, `gc_rdram_load_dump`
  (auto byte order), `gc_rdram_load_file`, `gc_dump_read_slice`,
  `gc_rdram_save_slice`. Paths: `GC_DUMP_RACE_PATH`, `GC_DUMP_CARSELECT_PATH`,
  `GC_ROM_DEFAULT_PATH`.
- **Fixtures (GCFX)**: `gc_fixture_save/gc_fixture_load` — small committed
  RDRAM excerpts, so tests don't depend on /tmp.
- **ROM**: `gc_rom_load` (`$GC_ROM` or default path), `gc_rom_r8/16/32/rf32`.
- **libultra shims** (host structs, single-threaded, deterministic):
  `osCreateMesgQueue/osSendMesg/osJamMesg/osRecvMesg` (BLOCK on an empty
  queue returns -1 with a one-time warning), `osSetEventMesg`,
  `gc_post_event`, `osViSetEvent` + `gc_vi_retrace()` (host calls it at 60 Hz),
  `osGetCount/osGetTime` (781,250 ticks per field = 46.875 MHz / 60),
  `osPiStartDma` + `gc_pi_map_file(romOff,size,path,fileOff)` (extracted
  files first, ROM image fallback for dev), `osInvalDCache` etc. (no-ops),
  `osVirtualToPhysical/osPhysicalToVirtual`.
- **Loud stubs**: `GC_STUB("why")` prints `STUB: file:line why` once.
- **Test helpers**: `GC_CHECK`, `GC_CHECK_F32`, `GC_CHECK_U32`,
  `gc_test_summary("suite")` (prints the `PASS`/`FAIL` line run_all.sh parses).

## 3. Findings

### 3.1 Dump byte order is NOT uniform (affects every agent)

A.2 rule 3 ("all RAM dumps are word-swapped") is false for many files in
/tmp/m64ctl. Already big-endian (de-swapped): `rdram_race2_true, rdram_true_race,
rdram_true_now, rdram_new_true, rdram_carselect, rdram_carselect_ds, rdram_menu,
rdram_T4, menu_dl_main_ds`. Raw word-swapped: `ai_live, a1, a2, b1-3, c1,
fr_600..fr_1800, full_a, full_b, menu_dl_main, menu_dl_p1, rdram_carselect_live,
rdram_new, rdram_now, rdram_race, rdram_race2, rdram_race3, s_after, s_before,
test_d`. (Also: `fr_900.bin` and `fr_1200.bin` hold identical car state.)
Reliable test: RDRAM phys 0x400 holds the boot entry
word = ROM[0x1000] = `0x3C088003` (verified: RDRAM 0x80000400..+0x2000 is
byte-identical to ROM 0x1000..+0x2000 after correct de-swap — test_core).
`gc_rdram_load_dump()` auto-detects; de-swapping an already-de-swapped dump
silently scrambles everything.

### 3.2 The upstream "validated" physics C had real errors

The A.3 table's validations were arithmetic on dump values, not runs of the
C. Re-transcribing against the ROM disassembly and running the C against
RDRAM found (all fixed in gamecore/physics, all left untouched upstream and
in `Rush2049-Mac/Sources/RushPhysics`, which still carry them):

| function | upstream error | evidence |
|---|---|---|
| car_engine_update 0x800E2AC4 | f0 = engD² (+0x424) instead of f42C² (+0x42C) | disasm 0x800E2AD0/AD8 |
| 〃 | wheel speed = engB(+0x418)·engD(+0x424) instead of +0x41C·+0x42C | disasm 0x800E2B90/B94 |
| 〃 | engBig = thr·f6 instead of thr·f42C | disasm 0x800E2C5C; RDRAM refutes upstream on 58 cars |
| car_pre_phase 0x800E32CC | wheel avg written to +0x418, should be +0x41C; missing single-axle branches and +0x4FC/+0x558 tail | ROM oracle: C == ROM byte-identical, 2,442 cases, all 4 axle branches executed (sec. 4.1) |
| car_steer_torque 0x800E2C70 | table row = 14 floats; ROM stride is 24 bytes (6 floats) | disasm `sll/subu/sll` = ×24; ROM oracle over driveType 0..4 x gear 0..5 |
| car_integrate 0x800D0424 | 0x800A61B0 is velLocal = Mᵀ·velWorld (upstream: M·velLocal) | identity bit-exact on 66 cars; upstream refuted on 66 |
| 〃 | timer correction = M·(0,max,0) (upstream: M·posDelta) | disasm 0x800D06B0..; residual ∥ M col1 on all cars; ROM oracle |
| 〃 | timer clamp loop runs 4 passes (timers[0..3] = +0x5DC..+0x5E8); upstream AND the first gamecore version looped 16 | disasm 0x800D0658..0x800D068C (`v0 += 4` while `v0 < 0x10`); ROM oracle variant 1; real-frame replay now applies to 66/66 cars (was 49) |
| 〃 | contact set 1 rows from type+0x70 (upstream: car+0x34) | identity bit-exact on 66 cars |
| rotators 0x80090E9C/F44, 0x8009EA68 | no ±1e-4 dead-zone; host sinf/cosf instead of libultra __sinf/__cosf | ROM oracle bit-exact with the new __sinf/__cosf ports (0x80008730/0x800088F0) |
| vec3_inv_len 0x8008B424 | eps 1e-9, ROM 1e-4 (0x80123888) | RDRAM |
| ai_throttle_control 0x800E5074 | gasFlag = IntA (ROM: clamp(IntB)); halving applied when under speed (ROM: over); desired-speed shaping + 0x28 gate missing | ROM oracle: C == ROM byte-identical, 715 cases, all 11 branches executed |
| 〃 | (first gamecore version) velWorld.y >= 0: desired = min(desired, table) — the ROM does max(): 0x801161E4 {75,90,135,180} is a speed FLOOR | disasm 0x800E50D4..E4 (`c.lt.s f18,f0; bc1fl; mov.s f18,f0`); found by the ROM oracle, missed by both the original transcription and the docs/051 reviewer's disasm check |
| globals | g_minRPM 104.72 (ROM 104.719666), 0x801243B4 100.0 (ROM 0.1), 0x801243B8 0.05 (ROM 0.025) | RDRAM |
| car_physics.h | 8-byte host pointers at +0x0/+0x8 shifted type2 (ROM +0x4) and overwrote ROM bytes +0x8..0xB (driveType +0x9, flag +0xA) | ROM layout from RDRAM; now byte-exact with 45 offset asserts + sizeof 0x808 |

### 3.3 Field semantics learned on the way

- **+0x3F4 is the GEAR** (0 = neutral, 1-4, 5 = reverse), not steering:
  0x80110EC0 is a gear-ratio table, rows of 6 floats per transmission type
  (+0x9): `{0, 3.1, 1.78, 1.29, 1.0, -3.1}` (row 2: 1.30/1.02, row 4:
  1.25/0.98). f428 = ratio × type2+0xC (1.1, final drive) and f42C = f428 ×
  type+0xA4 (3.3). "steerA == 0 → free-rev" is "in neutral". The struct
  keeps the upstream field name `steerA` so other code compiles; rename at
  integration.
- **dt (+0x634) is per car and variable**: player slot 0 is 1/60 in most
  dumps (1/30 in fr_600), AI cars 0.0322–0.0343. Doc 022's "dt = 1/30
  constant" does not hold; how the per-car dt is produced is open.
- The integrator's "timers" at +0x5DC are FOUR floats (suspA[0..3]); the
  clamp loop at 0x800D0658 runs 4 passes. The earlier claim (16 timers, with
  17/66 replays "n/a" because another writer rewrites +0x5DC after the
  integrator) was wrong: those 17 skips came from the 16-pass loop in the C
  and the test (refuted in docs/051; with 4 passes every fixture car's post
  state is explained by the integrator, 0 n/a).

### 3.4 docs/051 "core" refutations — resolution (wave-1 fix pass)

| refuted claim | outcome |
|---|---|
| car_integrate "validated", 17/66 replays n/a blamed on +0x5DC aliasing | **C fixed** (clamp loop 16 → 4 passes, per disasm 0x800D0658..0x800D068C); real-frame replay 66/66 (0 n/a); ROM oracle byte-identical on 594 cases incl. clamp/correction variants; 16-pass mutant fails both tests. Aliasing explanation withdrawn (3.3). |
| car_rotate_euler + rotators "validated to tolerance" (circular inv_rot check) | Circular M/velWorld replay **removed**. Rotator C re-checked against disasm (operand order matches). __sinf/__cosf **ported** and the rotators now validated **bit-exact against the ROM code** (oracle), rotate and dead-zone paths of every axis executed; host-sinf, order, dead-zone and rounding mutants all fail. |
| ai_throttle_control "output law validated" (C never ran) | Dump identity **removed**; C now run against the ROM block 0x800E5074..0x800E52C4 on 715 cases, all 11 branches. The oracle found a **real bug** the reviewer's disasm check also missed: vy >= 0 applies max(desired, 0x801161E4[d]) (a floor), the C had min(). **C fixed.** |
| car_pre_phase tail "validated" (dump identity only) | Dump identity **removed**; car_pre_phase (whole function, all four axle branches, pre_sub on/off, driveType 0..4 × gear 0..5) is byte-identical to the ROM on 2,442 cases. |

## 4. How the physics fixtures validate (and what they can't)

Two independent sources of ground truth:

**A. Real frames (test_physics.c).** A dump is a post-frame state.

1. **Post-state identities (bit-exact)**, only where they run C on the
   dump: `car_vel_remap` (velLocal == Mᵀ·velWorld), `mat3_mul_vec3`
   (contactsWorld1/2), `car_steer_torque` (f428/f42C), engine identities.
2. **Replays**: recover the pre-state from fields the function doesn't
   overwrite and run the C (free-rev engine: pre engSpeed is stored to
   +0x424; drive path: invert the accept-branch update; integrator: pos_pre
   = prevPos, clamped timer re-seeded among timers[0..3]). The integrator
   replay compares prevPos/pos/timers/contacts only; it needs an M_pre that
   one dump cannot give, so it rebuilds one by inverse rotation and does NOT
   compare M or velWorld (that comparison was circular — refuted in
   docs/051 — and was removed).
3. **Teeth**: upstream formulas are evaluated on the same data and must be
   refuted (engBig 58 cars, remap 66 cars).

Removed: `+0x4FC/+0x558 == engB·2` and `gasFlag == IntB[ai]` — true on the
data, but dump-vs-dump identities that executed no C (docs/051).

**B. ROM differential oracle (physics/test/oracle.c).** See 4.1.

### 4.1 ROM differential oracle

`physics/test/mipsi.c` (the battle workstream's R4300 interpreter, copied,
plus RDRAM write-range tracking) executes the ORIGINAL machine code from
`fixtures/code_race2.bin.gz` (RDRAM 0x80000000..0x80140000 of
rdram_race2_true: boot+main code and rodata). Memory = that image + one
`.gcfx` fixture. For every real car of all 11 fixtures and every variant
(a documented synthetic edit that drives a branch real frames never take):

- REF = ROM function in mipsi; CAND = decompiled C on the same state.
  Callees that are still C stubs (0x800E2F00, 0x800E31D4, 0x800CF290) run as
  ROM code on both sides via the `gc_physics_rom_callee` seam (NULL in
  production).
- PASS iff the window 0x80140000..0x80160000 (6 cars, AI states,
  IntA/IntB, mode word 0x8014A110, reinit byte 0x801427A1, difficulty
  0x801543C8) is byte-identical, and the ROM wrote nothing outside it.
- Branch coverage is measured on the ROM with PC hooks; every listed
  branch must execute (car_integrate: euler, renormalize, flag-reset call,
  clamp, correction, rotate/skip per axis; pre_phase: pre_sub taken/skipped,
  4 axle branches; AI: 11 branches; __sinf/__cosf: small, reduced, odd
  quadrant).

| function | cases | result |
|---|---|---|
| car_integrate 0x800D0424 (+ rotate_euler, rotators, __sinf/__cosf, mat3, inv_len, remap) | 594 (9 variants × 66 cars) | byte-identical |
| car_pre_phase 0x800E32CC (+ steer_torque, engine_update) | 2,442 (37 variants × 66) | byte-identical; driveType 0..4 × gear 0..5 |
| AI throttle block 0x800E5074..0x800E52C4 (entry a2 = car, s6 = AI state; stop at 0x800E52C4) | 715 (13 variants × 55 AI cars) | byte-identical |
| __sinf 0x80008730 / __cosf 0x800088F0 vs gc_rom_sinf/gc_rom_cosf | 75,023 inputs | bit-exact (host sinf/cosf differ on 11,665) |

**Mutation check** (seeded bugs, each in a scratch copy; oracle must fail):
23 mutants, 22 killed — timer loop 16 (191+ fails), host sinf/cosf in the
rotators, rotation order, rotZ dead-zone removed, rotX rounding, renormalize
skipped, euler not integrated, inv_len eps 1e-9 (killed only after adding the
degenerate-column variant 8), sinf/cosf rounding offsets, a 2^-36 change of
P1, AI floor→cap (the old bug), AI halving on under-speed (upstream), IntA
threshold, gasFlag = IntA (upstream, 574 fails), gate ignoring +0x4E4,
pre_phase branch swaps / wrong field / upstream wheel-avg / threshold, gear
row stride 14 (upstream). Survivor: a 1-ulp change of the double P2, which
changes no float output in 75k samples (below float resolution). Also: the
16-pass timer loop makes test_physics fail (185 checks).

Limits: mipsi uses host IEEE single/double, so this is "the ROM's
instruction sequence under IEEE"; R4300 flush-to-zero of denormals is not
modelled (no checked path produces denormals). The AI block's inputs come
from the rest of ai_drive (0x800E4B58), which is not decompiled; the
error/integration law is validated as a function of its inputs, not as a
whole-frame replay. Phases A–G are still unvalidated.

Fixture set: 11 dumps × 6 car slots (`rdram_race2_true, rdram_T4, ai_live,
fr_600/900/1200/1500/1800, full_a, rdram_new_true, rdram_menu`), ~20 KB
each, regenerate with `physics/tools/make_fixtures out.gcfx dump.bin`; plus
`code_race2.bin.gz` (463 KB).

## 5. Constraints for the other workstreams

- Use `gc_rdram_load_dump()` (auto byte order), never hand-swap.
- Structs that mirror ROM memory: byte-exact, N64 pointers as `u32`, resolved
  through a registry or the mirror (pattern: `car_type_ptr()`); assert every
  offset you rely on.
- Compile with `-ffp-contract=off`; transcribe float expressions in ROM
  operand order when you want bit-exact matches.
- Test drivers must be named `test_*.c` (or contain `int main`) so the
  library build excludes them; `test.sh` must print a final `PASS ...` /
  `FAIL ...` / `SKIP: ...` line for run_all.sh.
- Don't define libultra names (`osRecvMesg` etc.) in your subsystem — they are
  in core; `make symbols` lists duplicates.

## 6. Open items (where I stopped)

1. **Consecutive-frame capture** (emulator, `/tmp/m64-core/`): a per-frame
   dump of 0x8013C000..0x80160000 for ~60 frames would give whole-frame
   replays (AI inputs from ai_drive, drive-path engSpeed) and let phases
   A-G be validated. Less urgent now: the integrator, pre_phase, AI block
   and rotators are validated against the ROM code itself (sec. 4.1); the
   same oracle can take phases A-G once their callees are decompiled. The harness (`/tmp/m64ctl/m64ctl.c` FrameCallback)
   already supports windows every 30 frames; change the modulus. Not run in
   this session.
2. ~~libultra __sinf/__cosf~~ DONE: `gc_rom_sinf/gc_rom_cosf` (helpers.c),
   bit-exact vs the ROM on 75k inputs; the rotators use them and are
   bit-exact (sec. 4.1). Upstream `src/libm/math.c` is still unvalidated.
3. **0x800992AC's 12 opcodes**: label sound commands vs resource-load
   requests (jump table in the 0x80099390 block). Audio workstream.
4. Phase G cartype source (`gPlayerCarState1[car]+0x359`), car_flag_reset
   0x800CF290, wheel machinery 0x800C6404/0x800C6AA0/0x800BCEE4, input
   smoothing 0x800E2F00, pre-sub 0x800E31D4 — still stubs.
5. Linux gcc build is written for but **not run** (no Linux toolchain here).
6. Integration: replace `Rush2049-Mac/Sources/RushPhysics` with gamecore
   physics (it still has every upstream error in 3.2).
