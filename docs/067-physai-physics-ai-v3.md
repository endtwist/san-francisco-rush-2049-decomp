# 067 — physai: car physics pipeline + AI driver to V3

Workstream "physai". Ground rules: doc 040, doc 056 §9 (owner decisions: total
decompilation, model the ROM, no ROM-derived data compiled into gamecore),
doc 059 (gate, evidence levels V1–V3), doc 064 (oracle_hand pattern).

Owned code: `gamecore/physics/` (the hand ports `pa_*.c`, the legacy
host-struct ports `car_*.c`/`helpers.c`/`ai_driver.c`, tests), `gamecore/ai/`
(the AI driver and its path search), `gamecore/ported/hand/physai_adapters.c`
(+ `.mk`), `dumps/physai/`. Test: `gamecore/physics/test.sh`.

## 1. Result

Every function of the task is a hand port on the RDRAM mirror (N64 addresses
in, callees through `pp_call`), validated ROM-vs-C by
`gamecore/physics/test/oracle_physai.c` over real emulator states and
designed perturbations of them, with ROM branch-outcome coverage and a
mutation check: all 19 at V3 (≥ 80 % ROM branch outcomes, ≥ 2 dumps,
≥ 80 % mutants killed), numbers in §6.

| function | addr | bytes | port |
|---|---|---|---|
| phase A (wheels / suspension) | 0x800CF06C | 548 | `physics/pa_phase_a.c` |
| phase B (tire forces, drag) | 0x800E23A4 | 1688 | `physics/pa_phase_b.c` |
| phase C (force sum) | 0x800E1C30 | 848 | `physics/pa_phase_c.c` |
| phase D (yaw assist) | 0x800E1AA0 | 400 | `physics/pa_phase_d.c` |
| phase E (torque sum) | 0x800E15A0 | 1280 | `physics/pa_phase_e.c` |
| phase F (accelerations) | 0x800E1540 | 96 | `physics/pa_phase_f.c` |
| phase G (velocity update, caps, damping) | 0x800E114C | 948 | `physics/pa_phase_g.c` |
| wheel pre-pass (wall / tube contacts) | 0x800C6404 | 1468 | `physics/pa_wheel_pre_pass.c` |
| wheel force (road contact per wheel) | 0x800C6AA0 | 1564 | `physics/pa_wheel_force.c` |
| contact frame / impulse | 0x800BCEE4 | 412 | `physics/pa_contact_impulse.c` |
| engine torque ("car_input_smooth") | 0x800E2F00 | 428 | `physics/pa_input_smooth.c` |
| auto gearbox ("car_pre_sub") | 0x800E31D4 | 248 | `physics/pa_pre_sub.c` |
| matrix renormalise ("car_flag_reset") | 0x800CF290 | 228 | `physics/pa_flag_reset.c` |
| \|v\| ("ground_speed") | 0x8008B3C8 | 44 | `physics/pa_ground_speed.c` |
| car-vs-car contact (phase A tail) | 0x800CED3C | 816 | `physics/pa_phase_a_tail.c` |
| AI driver (whole function, incl. throttle block 0x800E5074) | 0x800E4B58 | 2268 | `ai/ai_drive.c` |
| AI steering target / look-ahead + traffic | 0x800E398C | 2396 | `ai/ai_steer_target.c` |
| AI maxpath search | 0x800E451C | 1588 | `ai/ai_path_search.c` |
| AI nearest path point | 0x800E4300 | 540 | `ai/ai_path_nearest.c` |

The look-ahead loop of the AI (step along the selected path until 80 ft past
the car) is in the driver 0x800E4B58 (`ai_drive.c`), the 4-path search with
its round robin in 0x800E451C, the window search in 0x800E4300.

## 2. Method (oracle_physai)

`test/oracle_physai.c` = the `race/test/oracle_hand.c` method on one memory
(`gc_rdram == mipsi_mem`):

- state: an 8 MB RDRAM dump from `dumps/physai/` (51 archived captures:
  tracks 1–6 on two video plugins, all 13 cars, battle 1–8, stunt 1–4,
  obstacle, attract);
- every target is reached at a **real call**: `cap=PARENT[:K]` runs the ROM
  parent (pipeline 0x800E2A64, phase A, phase B, pre-phase 0x800E32CC,
  integrator 0x800D0424, phase G, car update 0x800E56F8 with the slot in s4)
  in mipsi and stops at the K-th entry of the target, keeping its registers
  and the caller frame;
- REF = the ROM function in mipsi, CAND = the C port with every callee as
  ROM code (`pp_prefer_ports = 0`); compared: all 8 MB, the caller frames
  from sp+16 to the stack top, the return value. VALIDATED needs ROM-written
  bytes in some differential (or a varying return of a store/call-free leaf);
- ROM branch-outcome coverage of each target's range over the REF runs.

Case files: `test/cases_physai_real.txt` (`gen_cases_physai.py`: every
target × every dump × every car/slot at its real call) and
`test/cases_physai_pert.txt` (`gen_pert_physai.py`: designed perturbations,
each line commented with the branch it is for). Perturbation operators added
to the oracle in this pass: `rep=` (synthetic tables: a 64-point maxpath at
0x807F8000, a page that is zero in every dump), `bits=` (AND/OR over a table:
surface type / tube / smooth / bank bits of every T1 collision poly — 4383
polys, doc 044), besides `poke=/pokef=` (before the parent runs) and
`ppoke=/ppokef=` (at the target's entry). Values that depend on the state
(car position and basis, path records, tuning floats for exact boundaries)
are read from the dump by the generator.

Designed groups: surface codes 1/2/8 and the airborne paths of phases B–D;
gear-lock and record flags; game mode 6; rest damping and the speed cap of
phase G (incl. exact boundaries 300 / thresholds read from .rodata); the
round robin, path switch, no-selection and speed-match scores of the path
search; previous/next point, |across| > 80 / > 100, slow points and
zero-length segments of the driver; difficulty 0–3, the 0x28 gates and the
integrator clamps of the throttle law; point types 0–5, respawning cars and
traffic ahead/behind in the steering target; water / respawn / tube / smooth
/ bank surfaces, splash in modes 4/6, the sound flag in the wheel force;
car-vs-car overlap, exact radius distance and the array end in the phase A
tail; the renormalise path of the integrator (reinit byte + flags 0x3FF).

Mutation: `test/mutate_physai.py` (doc 064 method): ≤ 16 mutants per
function spread over distinct body lines, equivalent = identical object
code, killed = any FAIL. Mutants on lines that only shape the hand port's
own stack frame (`PP_FRAME` size, `fp+N` local offsets, spills into the
caller's home slots sp+0..15) are reported as FRAME and not counted: the
gate compares RDRAM and the caller frames from sp+16 (doc 059 §3), so they
are observationally equivalent by construction.

## 3. ROM behaviour found and modelled in this pass

- **0x800E4300 has no frame**: it spills its IPA arguments t2/t5/a1/t0 into
  the caller's sp+4/+8/+0xC/+0x10 before narrowing them. The word at sp+0x10
  is in the compared caller frame; the port now writes all four (was 183
  real-state differentials short of VALIDATED: UNTESTED before).
- **0x800E451C frame** is 0xE8 with s16 pos[3] at sp+0x60 and the segment
  vector at sp+0x38; the port's frame now has that shape, so the callee's
  spill above does not land on its locals.
- **0x800C6AA0 frame**: the face list is at sp+0xB4 with room for 36 entries
  (n is a u8), directly below p, d, slot, best idx (sh sp+0x118), idx, the
  loop counter (sw sp+0x120) and basis'; car/pos/code/out are spilled to the
  caller's home slots and basis/wheel read from the caller's argument words.
  The ROM re-reads all of them from memory after the list is filled, so a
  long list overwrites them and the ROM continues with the overwritten
  values. The port mirrors the layout and the re-reads (found by the
  ported/ oracle's hand-port cross-check: two poly-list perturbations
  diverged; both agree now, 121/121). Phase A got the ROM frame (0xC0, road
  point at sp+0xA8, argument words at sp+0x10/+0x14) to match.
- Earlier passes (kept): the throttle law's speed floor is a max (not min),
  the steering target's respawn test reads the last other car the traffic
  loop looked at, the car count is a signed byte, `!(lim < d2)` passes NaN,
  [0x80152768] is a halfword.

Infeasible branch outcomes (no state reaches them; listed by
`branches_unexecuted.txt`): the u8 → float conversions (`lbu; bgez`) in
0x800E4B58 (0x800E4D08, 0x800E4D30), 0x800E398C (0x800E3B24, 0x800E3B98)
and 0x800E451C (0x800E4888) — the compiler's unsigned fix-up for values that
are never negative; `atan2 > pi` in 0x800E4B58 (0x800E5328).

## 4. No ROM-derived data in gamecore/physics and gamecore/ai

A value the ROM keeps in .rodata/.data is read from the RDRAM mirror at the
ROM's address where the ROM reads it (`RO_F32`/`gc_rf32`): the gear-ratio
table 0x80110EC0, the per-difficulty speed factors 0x801161D4 and floors
0x801161E4, the engine constants 0x801243D8/DC/C0/E0..EC, the AI controller
gains 0x80124468.., the epsilons 0x80123888 / 0x801239D0.. / 0x80124464, the
renormalise factors 0x80124118, the drag tables 0x8011416C.., the identity
basis 0x8011418C, the libultra sin/cos coefficients 0x8002D750... Literals
left in the code are instruction immediates (lui/mtc1 floats, strides,
bounds, offsets, addresses).

`test/scan_literals.py` (run by `test.sh`) enforces it over every .c/.h of
the two directories: a single-precision literal must have zero low 16 bits
(the only floats a `lui` can build; a double literal zero low 48 bits), no
initializer list of ≥ 3 numbers that are not all N64 addresses, no packed
integer constants. It self-tests on the old upstream gear table
`{0, 3.1, 1.78, 1.29, 1.0, -3.1}` and the 1e-4 epsilon. Result: 28 files, 0
findings.

## 5. Validation-runtime caveat (for the gatefix owner)

`gamecore/ported/rt/pp_fallback_rom.c` runs a ROM callee of a C port at
`(pp_sp - 0x100) & ~7`, not at the ROM's own sp. A callee that reads
uninitialised stack therefore sees different garbage than in the real ROM.
0x800C3AD0 does so on garbage polys: with the poly-list base moved to an odd
address (a ported/ coverage perturbation) the physai oracle's REF and CAND
diverge; with the fallback at sp exactly they agree (checked with a private
build). The case is kept as `xfail=FALLBACK_SP` in `cases_physai_pert.txt`
(not evidence). Suggested fix (not in my paths): run the callee at pp_sp and
reserve its 16-byte home area in the caller frames, as the ROM does.

## 6. Numbers

Final run of this pass (`GC_BUILD_DIR=/tmp/physai-build sh gamecore/physics/test.sh`,
exit 0; mutation `test/mutate_physai.py` over the same case files):

| target | addr | differentials identical (invalid = parent did not reach it) | ROM wrote bytes in | branch outcomes | mutants killed | level |
|---|---|---|---|---|---|---|
| phase_a | 0x800CF06C | 467/467 | 460 | 16/16 100 % | 10/10 (2 eq, 4 frame) | V3 |
| phase_b | 0x800E23A4 | 1475/1475 | 1474 | 41/46 89.1 % | 14/14 (2 eq) | V3 |
| phase_c | 0x800E1C30 | 1055/1055 | 1054 | 14/14 100 % | 15/15 (1 frame) | V3 |
| phase_d | 0x800E1AA0 | 1475/1475 | 1027 | 20/20 100 % | 15/15 (1 eq) | V3 |
| phase_e | 0x800E15A0 | 1139/1139 | 1020 | 22/22 100 % | 12/13 92.3 % (3 eq) | V3 |
| phase_f | 0x800E1540 | 299/299 | 298 | no branches | 16/16 | V3 |
| phase_g | 0x800E114C | 1643/1643 | 1643 | 36/36 100 % | 15/15 (1 eq) | V3 |
| wheel_pre_pass | 0x800C6404 | 707/707 | 634 | 59/62 95.2 % | 10/12 83.3 % (3 eq, 1 frame) | V3 |
| wheel_force | 0x800C6AA0 | 4108/4108 (+1 xfail §5) | 4108 | 66/70 94.3 % | 12/12 (1 eq, 3 frame) | V3 |
| contact_impulse | 0x800BCEE4 | 1224/1224 | 1216 | no branches | 10/11 90.9 % (4 eq, 1 frame) | V3 |
| input_smooth | 0x800E2F00 | 1146/1146 | 711 | 16/16 100 % | 14/16 87.5 % | V3 |
| pre_sub | 0x800E31D4 | 978/978 | 441 | 12/12 100 % | 15/15 (1 eq) | V3 |
| flag_reset | 0x800CF290 | 168/168 | 168 | no branches | 14/14 (2 eq) | V3 |
| ground_speed | 0x8008B3C8 | 341/341 | leaf, return varies | no branches | 9/9 (1 eq) | V3 |
| phase_a_tail | 0x800CED3C | 1139/1139 | 253 | 29/30 96.7 % | 11/11 (4 eq, 1 frame) | V3 |
| ai_drive | 0x800E4B58 | 1331/1331 | 1290 | 58/64 90.6 % | 15/15 (1 eq) | V3 |
| ai_steer_target | 0x800E398C | 1128/1128 | 1128 | 61/74 82.4 % | 12/13 92.3 % (2 eq, 1 frame) | V3 |
| ai_path_search | 0x800E451C | 996/996 | 921 | 40/42 95.2 % | 14/14 (2 frame) | V3 |
| ai_path_nearest | 0x800E4300 | 528/528 | leaf, return varies (396 frame words) | 20/22 90.9 % | 10/10 (3 eq, 3 frame) | V3 |

Total mutants 243/253 killed (96.0 %) before the three reviewed
phase_a_tail equivalents; every target >= 80 %. Equivalent = identical
object code, or listed with its reason in `test/equivalent_mutants.txt`
(clamp comparisons at their own bound, a flag only tested against zero, a
4th loop element landing on a frame local that is overwritten before any
read). Surviving non-equivalent mutants: phase_e `r[3] -> r[4]` (host array
size), wheel_pre_pass inline floor (`!=`/`-`: no state reaches a negative
wheel coordinate inside the collision grid), contact_impulse and
ai_steer_target loop bounds writing one frame word, input_smooth `gear < 0 ->
<= 0` (gear 0 never reaches the torque curve with a different rpm scale) and
the pp_call argument count.

Not reached outcomes (union of both case files), besides the infeasible ones
of §3: phase_b 0x800E2748/54/60/2998/29F4 (all four wheel codes 8 together
with the gear-lock and [0x80142DB0] combinations), wheel_pre_pass 3 and
wheel_force 4 (empty cell lists / grid misses), ai_steer_target 13 (traffic
loop corner cases: an other car exactly on the prev target, k below
[0x80124420] with |t.x| small), ai_path_search 0x800E4824 (a path segment
shorter than 0.01 ft at the selected point), phase_a_tail 0x800CEE34.

Legacy suites in the same `test.sh`: `test_physics` 3,359 checks,
`test/oracle.c` 15,042 checks (unchanged), `scan_literals` 0 findings.

## 7. Registration

`gamecore/ported/hand/physai_adapters.c` exports `hand_physai_register()`
(18 entries, origin 'h' — 19 with 0x800C5644, sec. 10 — signatures of the generated twins where they
exist). The four AI functions are IPA in the ROM; their only callers are the
driver and the path search, which pass them as plain arguments in the ROM's
order (as the wave2/vehicle generated callers also do). 0x8008B3C8 is not
registered (already `race_vec_mag` in `hand_adapters.c`).
`physai_adapters.mk` adds the sources, except `pa_flag_reset.c`,
`pa_input_smooth.c`, `pa_pre_sub.c`, which the ported Makefile already links
through `SHIM_DEPS`. Cross-check in the ported oracle (`-x`): 12 functions
with a generated twin, 12 agree on every input (604 differentials).

## 8. The other "ai" functions of the inventory

The functions `tools/plan/inventory` classifies as ai and that are VACUOUS in
the ported report are not AI code: 0x800A11E4 "PrevMaxPath",
0x800A1244 "InitMaxPath" and 0x800A133C "sync_maxpath_to_checkpoint" are an
overlay loader (DMA, inflate 0x800962D4, bzero, loaded flag) and its two
callers with fixed overlay addresses; 0x800A2670 / 0x800A2678 are empty
functions (`jr ra`). They belong to the overlay / generated lanes. Every
function of the AI driver's call tree is validated here (§1) or by the
generated ports (0x800B9338 next point, 0x800DC080 previous point,
0x800BEE2C catch-up scale, 0x800BDD90, 0x800B74A0).

## 9. Archived states

`dumps/physai/` holds hard links to the 51 captures the cases use, under
their original relative paths, and `MANIFEST.sha256`; `run_physai.sh`
uses them by default and fails if the manifest does not match. No new
emulator capture was needed.

## 10. 0x800C5644 — car body vs collision face (walls)

Symptom: cars drove through walls in every venue. Cause: the wall pre-pass
0x800C6404 calls 0x800C5644(car, face, &hit) for every nearby face; it was
unported (production loud stub, returns 0), so the contact record was never
filled and the contact routine 0x800C36A0 never ran. The decomp and
`ported/STUBS.md` called it "camera_play_script"; it is not camera code.

Port: `physics/pa_face_contact.c` (`phys_face_contact`), from the ROM
disassembly (880 words). The four body corners (car+0x274 by the s8 order
0x801174C4) and the same corners pushed along the car's up axis (scale -3
for face types 5/6, else -4.5/-0.5 against [0x80123F8C]) go into face space
(vertex 0 decoded at 1/32, basis 0x800AD650, 0x800A61B0); each of the 8 box
edges (s8 table 0x801174CC) that crosses the face plane is clipped against
the face outline (decoded lazily, x/z of each vertex); trigger types 4
(water: 0x803914B4 in modes 4/6, car+0x640), 7 (respawn 0x800C54F0) and 3
(respawn + sound 0x80092360, then return) are gated by the slot record
+0x358/+0x359 and car+0x6C4 == -1; other faces keep the deepest edge whose
corner moves into the face. The result goes into the contact record, or, if
the record already holds a face, 0x800C36A0 (IPA s1 car, s2 record) applies
the shallower/other one and the function recurses (through pp_call). ROM
details kept: the frame is ROM-exact (PP_FRAME_ROM 608, locals at the ROM's
offsets, values the ROM keeps in memory re-read from there); the moving
corner index k (0..7) indexes the 4-entry corner table as the ROM does;
pv[1] is read even for n < 2 (stale stack, as in the ROM); type 3 returns
at its first clipped edge even when the trigger is not armed. Not mirrored:
the ROM's spills of car/face/record into the caller's home slots (entry
sp+0..8; never read by anyone else; the C pre-pass keeps its record at its
own sp, so writing them in production would corrupt it) — FRAME, sec. 2.

States: no archived capture reaches the writing path (899 real calls, all
write nothing). 17 wall-contact states were saved with the app harness
(`physics/tools/wall_dumps.c`: headless gcb, 0x800C5644 run as ROM code, full throttle; stunt1 steered +50
after tick 200), before a tick in which 0x800C36A0 applied a contact:
`dumps/physai/walls/` (battle1 x4, battle4 x4, obstacle1 x4, stunt1 x1,
track2 x4; MANIFEST updated, README). Cases: `gen_cases_physai.py` K = 1..40
under phase A on every car of the wall states, K = 1..3 on every older
state; `gen_pert_physai.py` 17 seeds (writing captures) x {types 3/4/7 x
armed / +0x359 / +0x358 / car+0x6C4, type 4 x modes 6/4/0, type 3 x kind 6
/ sound byte, vertex count 0/1/2/5/6/9/13, record pre-filled with a
shallower / deeper face (recursion both ways)}. New oracle operators
`apoke=N+O:S:H` / `abits=N+O:S:AND:OR` edit memory at argument N + O after
the capture (the face's type / count, the car's 0x6C4, the record).

| target | addr | differentials identical | ROM wrote bytes in | branch outcomes | mutants killed | level |
|---|---|---|---|---|---|---|
| face_contact | 0x800C5644 | 2049/2049 (3392 NOHIT) | 315 | 105/106 99.1 % | 13/13 (2 eq, 1 reviewed eq) | V3 |

The one outcome not reached is infeasible: 0x800C5E10 (p0.y == p1.y right
after p0.y * p1.y < 0). Reviewed equivalent: corner loop `< 4 -> <= 4` (a
5th pass writes d and pts[4], both overwritten before any read).

End to end (`/tmp/walls/h.c` against a libgamecore_app.a built from this
tree, 900 ticks, full throttle, player car): every logged position (45 per
run) is identical to the run with 0x800C5644 as ROM code; before the port
the cars left the venue (y = -199.5).

| venue | before (stub) t=880 | port t=880 | ROM 0x800C5644 t=880 | 0x800C36A0 calls port / ROM* |
|---|---|---|---|---|
| battle1 | (-264.1, -199.5, 2469.2) | (-520.37, -13.73, 231.39) v 2.0 | same | 2629 / 2565 |
| battle4 | (-1496.8, -199.5, -638.4) | (365.98, -10.80, -445.70) | same | 1442 / 1427 |
| obstacle1 | (-774.2, -199.5, 545.8) | (5252.15, 160.65, -3731.08) | same | 948 / 866 |
| stunt1 (+50 after 200) | (840.0, 0.5, -974.9) | (750.53, 0.52, -387.26) | same | 9 / 9 |
| track2 | (312.1, -199.5, -2799.2) | (1706.22, 150.52, -2699.61) v 1.7 | same | 565 / 564 |

\* the harness counts calls dispatched through pp_call; the ROM function's
own calls to 0x800C36A0 before recursing stay inside mipsi, so the port
counts exactly one more per recursion (same difference in 0x800C5644
calls). `ported/STUBS.md` was regenerated (`ported/stubs.sh`): 0x800C5644
is no longer a stub. Open: 0x803914B4 (water hit, modes 4/6) is a battle
overlay function; outside battle it is whatever overlay is loaded, as in
the ROM.
