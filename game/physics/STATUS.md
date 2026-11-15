# physics — STATUS (docs/041, docs/067)

The mirror hand ports of this directory and gamecore/ai (docs/067) are the
validated implementation of the physics pipeline and the AI driver; the
host-struct ports below remain for the legacy fixture tests. No ROM-derived
literal tables/constants: `test/scan_literals.py`.

Copied from `SFRush2049-decomp/src` (identical to `Rush2049-Mac/Sources/RushPhysics`)
then CORRECTED against the ROM disassembly where fixtures showed upstream
errors. Validation: `physics/test.sh` → `test_physics.c` over 11 RDRAM
fixtures (`fixtures/*.gcfx`, 6 cars each), 3,359 checks, then the ROM
differential oracle `test/oracle.c`, 15,042 checks.

| function | addr | tier | validation | state |
|---|---|---|---|---|
| car_engine_update | 0x800E2AC4 | T1 | real-frame replay bit-exact: free-rev 8 cars, drive path 6 cars; identities on all 66; ROM oracle: C == ROM byte-identical on 2,442 pre_phase cases (it is called from there) | **validated** (4 upstream errors fixed) |
| car_steer_torque (gear-ratio lookup) | 0x800E2C70 | T1 | f428/f42C bit-exact on 66 real cars; ROM oracle over gear 0..5 x driveType 0..4 | **validated** (6-float row stride now exercised for driveType 1..4) |
| car_pre_phase | 0x800E32CC | T1 | ROM oracle: C == ROM byte-identical, 2,442 cases; every axle branch (even split, rear=0, front=0, proportional) and pre_sub taken/skipped executed in the ROM | **validated** (callees 0x800E2F00/0x800E31D4 still ROM-only: C stubs) |
| car_integrate | 0x800D0424 | T1 | ROM oracle: C == ROM byte-identical, 594 cases (timer clamp + correction, euler mode 4, renormalize incl. eps floor, flag-reset call, dead-zones, large angles); real-frame replay of pos/timers/contacts on all 66 cars (0 n/a) | **validated** (timer loop fixed 16 -> 4 passes; 3 upstream errors fixed) |
| mat3_mul_vec3 | 0x8009E820 | T1 | ROM oracle (inside car_integrate) | **validated** |
| car_vel_remap (Mᵀ·v) | 0x800A61B0 | T1 | ROM oracle; velLocal identity bit-exact on 66 real cars | **validated** |
| vec3_inv_len | 0x8008B424 | T1 | ROM oracle incl. a degenerate column hitting the 1e-4 floor | **validated** |
| car_rotate_euler + Y/X/Z rotators | 0x800D03DC, 0x80090E9C, 0x80090F44, 0x8009EA68 | T1 | ROM oracle bit-exact (inside car_integrate), rotate and dead-zone-skip paths of all three axes executed | **validated** (now use the __sinf/__cosf ports) |
| __sinf / __cosf (libultra) | 0x80008730, 0x800088F0 | T1 | ROM oracle: 75,023 inputs bit-exact (all bit-pattern classes, rotator range, pi/2 multiples +-1ulp, NaN/inf, 2^28 edge); host sinf/cosf differ on 11,665 | **validated** (gc_rom_sinf/gc_rom_cosf in helpers.c) |
| ai_throttle_control | 0x800E5074..0x800E52C4 | T1 | ROM oracle: C == ROM byte-identical (car + IntA/IntB), 715 cases; all 11 ROM branches executed | **validated** (desired-speed FLOOR bug fixed: was min(), ROM is max()); per-frame inputs of the surrounding ai_drive not decompiled |
| phases A-G, wheel pre-pass/force, contact impulse, input smooth, pre-sub, flag reset, ground speed, phase A tail; AI driver 0x800E4B58, steering target 0x800E398C, path search 0x800E451C, nearest point 0x800E4300 | see docs/067 | V3 | mirror hand ports `pa_*.c`, `../ai/ai_*.c`: ROM-vs-C oracle `test/oracle_physai.c` on real states (`cases_physai_real.txt`) + designed perturbations (`cases_physai_pert.txt`), ROM branch coverage >= 80 % each, mutation kill >= 80 % each (`test/mutate_physai.py`) | **validated** (docs/067 sec. 6) |
| physics_host.c | host glue | — | Car load from RDRAM checked against doc-024 values | done |

How the oracle works (`test/oracle.c`, `test/mipsi.c` copied from
battle/test): memory = `fixtures/code_race2.bin.gz` (ROM-resident code +
rodata) + one `.gcfx` fixture; each case applies a documented synthetic edit
to a real car, runs the ROM function in the interpreter (REF) and the C
(CAND) on the same state, and requires the 0x80140000..0x80160000 window to
be byte-identical and the ROM to have written nothing outside it. Branch
coverage is counted with PC hooks on the ROM. Mutation check (docs/041 4.1):
22 of 23 seeded bugs are caught; the survivor is a 1-ulp change of a double
polynomial constant that changes no float result in 75k samples.

Caveat: mipsi uses host IEEE arithmetic, so "bit-exact vs ROM" means "vs the
ROM's instruction sequence under IEEE single/double"; R4300 differences
(flush-to-zero denormals, FS bit) are not modelled. None of the checked
paths produce denormals.

Removed in this pass (refuted by the docs/051 reviewer): the dump-vs-dump
identities that ran no C (+0x4FC/+0x558 == engB*2, gasFlag == IntB) and the
circular rotator/velWorld replay (M_pre built by the test's own inverse
rotation).

Refutation ("teeth") counters printed by test_physics: the upstream formulas
are contradicted by the same RDRAM — engBig=thr·f6 (58 cars),
velWorld=M·velLocal post-rotation (66). The oracle's teeth are the mutation
runs above (e.g. the upstream gasFlag=IntA fails 574 oracle checks).
