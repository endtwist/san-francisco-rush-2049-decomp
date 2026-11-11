# 077 — race load to V3, real-menu first-frame validation, race-frame stubs (lane "load10", batch 10)

Owner decisions: docs/056 sec. 9 (total decomp, V3 everywhere, model the ROM, standalone: no ROM,
no snapshots, no ROM-derived data in gamecore). Predecessors: docs/074 (resources), docs/075
(snapshot-free start). Build dir `GC_BUILD_DIR=/tmp/load10-build`; emulator copy `/tmp/m64-load10`;
captures archived in `dumps/load10/`.

## 1. Result

| item | state |
|---|---|
| six race-load hand ports (0x800A5BB8, 0x800BB9B0, 0x800F6AB8, 0x8009508C, 0x8008AD48, 0x80096130) | ROM-vs-C oracle `gamecore/race/test/oracle_load.c`: all VALIDATED, branch coverage and mutation in sec. 2 |
| port bug found by the oracle | 0x800BB9B0 wrote s16 **0x80159D90** = -1; the ROM writes **0x80149D90** (`lui 0x8015; sh -0x6270`). Fixed; the first-race-frame s16 0x80159D90 now equals the emulator in every run (it was -1 vs 0 in all 31) |
| first-race-frame key structures | gate `tools/gate/first_frame_keys.sh` (in `gamecore/race/test.sh`): 31 runs, 12 gated structures, compared with the emulator; known deviations listed with owners (sec. 3); the two batch-9 audit mutations now fail it (sec. 3.2) |
| validation circularity | emulator first race frames re-captured through the real menus with controller input only (sec. 4; no writes into game memory); `venue_diff.py` attributes per range (sec. 4.2); `KEY_STRUCTURES.txt` has a generator |
| exception-vector preamble | synthesised by the host (`boot_os.c t_os_initialize`); `exc_preamble_8000C980.bin` no longer shipped, its `.gitignore` line removed (sec. 5) |
| race-frame stubs | first 10 s of all 19 venues listed (sec. 6); 0x800AEB54 hand-ported; 0x800C0AC0, 0x8008C884, 0x8008EA10, 0x800DFBA0 remain (sec. 6) |

## 2. Race-load ports to V3 (`gamecore/race/race_load.c`)

### 2.1 Oracle (`gamecore/race/test/oracle_load.c`)

The `oracle_hand.c` method (docs/064) on one memory: REF = the ROM function in mipsi, CAND = the C
port with every callee as ROM code (`pp_prefer_ports = 0`), all 8 MB compared + the return value,
ROM branch outcomes of the function's own range. Additions:

* states are gzip emulator dumps of the real menus (sec. 4): car select, the first poll of state
  0x40000, every 10th poll of the load (state 0x80000: the venue record 0x80143A10 in every stage
  of progress), the first race frame; 31 runs, load dumps for v00 v03 v04 v06 v09 v14 v16 v18 c05;
* libultra's osRecvMesg / osSendMesg run as ROM code (mipsi models mfc0 / mtc0; a case that would
  block on an empty queue faults -> INVALID, not counted). The queues 0x80035440 (gfx lock) and
  0x80152770 (heap lock) hold their message in the car / grid dumps; the load dumps where the
  loader thread holds the heap lock are not used for the functions that take it, or the case pokes
  the lock free (designed: "no other thread holds it");
* `spin=N`: the gfx-task count s16 0x8002EB70 is nonzero at entry and drops to 0 at its N-th
  read (REF: mipsi read observer) / at the first host spin-hook call (CAND: `race_load_spin_hook`,
  as the threaded boot's `boot_os_spin`); both sides end in the same memory, the ROM's busy-wait
  loop runs (both outcomes). A wait that does not end after the drop is a CAND fault;
* `stub=ADDR:V0[:REGS]`: a callee not under test returns V0 on both sides AND logs its address and
  argument registers (default a0..a3; an IPA callee's registers, e.g. `s1.s0.s3`) into RDRAM, so
  argument mutations still differ. Used for: the osRecvMesg == -1 branch, resource requests
  0x80097798 that would DMA from the cartridge, 0x800BB140 (its resource loads), the saved-ghost
  binder 0x800CBF2C;
* return-value evidence for the two comparator thunks: VALIDATED by a varying return when the
  function and (transitively) its callees store nothing outside the stack (strcmp 0x8008AD04);
* `-i gamecore/ported/test/ipa_maps.txt` (heap free 0x80095FD8 takes a1, a2).

Case files (generated, committed): `test/cases_load_real.txt` (each port at its real arguments on
the real states: 0x800FB81C (idx, 1, 0) for the venue loader, the real first one-time set-up on the
load dump just before it, every loaded slot for the release ...), `test/cases_load_pert.txt`
(designed perturbations, each line commented) by `test/gen_cases_load.py`.

### 2.2 Evidence (final tree)

Final case set: `cases_load_real.txt` 1 494 lines + `cases_load_pert.txt` 1 073 lines
(`dumps/load10/oracle_load_final.txt`; INVALID = REF faults in mipsi: a real cartridge DMA or a
blocking queue, 133 lines, each with a stubbed or lock-free twin).

| port | ROM | differentials identical | ROM wrote bytes in | branch outcomes | mutation (killed / counted) | level |
|---|---|---|---|---|---|---|
| race_load_slots_reset | 0x800A5BB8 | 123/123 | 123 | 16/16 100 % | 70/71 98.6 % (5 reviewed-eq) | V3 |
| race_load_venue | 0x800BB9B0 | 810/810 (128 invalid) | 650, return varies | 78/82 95.1 % | 330/335 98.5 % (2 eq, 11 reviewed-eq; final set, sec. 11.6) | V3 |
| race_load_ghosts | 0x800F6AB8 | 160/160 (5 invalid) | 97 | 37/44 84.1 % | 377/384 98.2 % (3 reviewed-eq; final set) | V3 |
| race_load_cmp_name | 0x8009508C | 15/15 | 0; return varies, pure thunk | no branches | 1/1 (1 reviewed-eq) | V3 |
| race_load_cmp_name4 | 0x8008AD48 | 20/20 | 0; return varies, pure thunk | no branches | 5/5 (1 reviewed-eq) | V3 |
| race_load_slot_release | 0x80096130 | 1210/1210 | 1086 | 6/6 100 % | 38/39 97.4 % (6 reviewed-eq; final set) | V3 |
| race_frame_human_visibility (load_frame.c) | 0x800AEB54 | 96/96 | 70 | 15/16 93.8 % | 74/86 86.0 % (1 reviewed-eq) | V3 |
| race_frame_edge_near (load_frame.c) | 0x800AD4C8 | 549/549 | 549, return varies | 6/6 100 % | 59/60 98.3 % | V3 |

Mutation of venue / ghosts / cmp / slot_release ran on the case set before the last additions
(a subset of the final one; `dumps/load10/mutation/*.txt`); slots_reset and visibility on the final
set. The comparators have one / five counted mutants (a one-statement thunk): their real check is
the return value over 15 / 20 real name pairs plus designed equal / less / greater strings.

Unexecuted branch outcomes (`branches_unexecuted_load.txt`; reasons not analysed per site unless
stated): venue 0x800BBB84, 0x800BBE00, 0x800BBE54, 0x800BC178 (never taken); ghosts 0x800F6B38,
0x800F6C9C, 0x800F6F38 (never taken), 0x800F6BC4, 0x800F6F68 (never fall-through), 0x800F6F9C
(not executed); visibility 0x800AEC3C (humans < 2 inside the loop; the loop is entered only with
humans >= 2, so this needs a callee that changes the human count).

Mutation (`test/mutate_load.py`: the operators / site rules of `mutate_hand.py`; lines marked
`/* frame */` (the shadow frame size, the unread spill of 0x800BB9B0's async argument) get no
mutants; REVIEWED-EQUIVALENT = an argument-count mutant of a `pp_call` (count = signature length
-> +1: one undefined extra word in an argument register the ROM callee never reads), listed, not
counted): see the table. Survivors are listed in `dumps/load10/mutation/<port>.txt` (e.g.
slots_reset `s + 0xC -> s + 0xD`: no slot's data pointer has its low three bytes zero).

### 2.3 Other findings

* s8 0x80156994 is the Expansion Pak flag (docs/054; 1 in every capture), not "attract" as the
  batch-9 comments said; comments corrected (attract is s8 0x80114650).
* The venue loader's ROM arguments: 0x800FB81C (idx, async 1, quiet 0) every load frame;
  0x800FB808 and 0x800BC1E8 (idx, 0, 1) after clearing record +0.
* Slot word +0x10 is never written by the loader: a slot keeps its previous occupant's value
  (sec. 3, known deviation `slots+0x10`).

## 3. First-race-frame key structures (gate)

`tools/gate/key_structures.py` (generator of `KEY_STRUCTURES.txt`; `--check`) and
`tools/gate/first_frame_keys.sh` (31 standalone starts through the app library, then the check;
SKIP without the development captures). Gated structures (address lists in the script): mode +
venue bytes, humans, car slots, player records, table 0x80110E78, the race-load globals
(0x801613B8, 0x8015B254, 0x80140618, 0x801406B8, 0x80140BDC, 0x80149D90, 0x80110680), the 64
resource slots (+0..+0xF), slot word +0x10, the three slot directories, the venue record, the venue
pointers, the ghost tables. Reported only: the per-frame list counters (0x80156990 / 0x80156CE0 /
0x801613AC / 0x80156BAC / 0x801613B4: zeroed by the reset, counted up by the frame's own lists)
and the car records. Known deviations (`tools/gate/key_structures_known.txt`, each with its reason;
any change of a count fails):

* `slots+0x10` in every run (4-12 bytes): the ROM's slots 21 / 23 (/ 25) keep the word of their
  car-select occupant (resources 0x58 / 0x5B ..., the car-select screen's model loads, overlay
  0x803A1EAC: unported; the standalone car select is race_menu.c scaffolding). Front-end lane.
* v18 OBSTACLE 1: the ROM's menus reach it only through SELECT MODE item 5 (game mode 5; needs the
  OBSTACLE unlock, the capture used the ALL TRACKS cheat); the standalone start uses SINGLE RACE
  (mode 0) with venue 18, a combination the ROM never produces: mode, humans, car slots, AI car
  resources differ. **Real start bug, open** (needs the unlock path through the ported front end).

### 3.1 Result

`PASS key structures: 31 runs, 12 gated structures each, 0 mismatches` (gate 1, race suite, final
tree incl. the 0x800AEB54 port; table `dumps/load10/diff/KEY_STRUCTURES.txt`). Every gated
structure is byte-identical to the emulator in every run except the two listed deviations; the
race-load globals (incl. 0x801613B8, 0x80149D90) and the slot directories (incl. 0x80138670) are 0
in all 30 non-obstacle runs. Reported only: frame counts 0-4 bytes, car records 0-168 bytes (v18:
4 744, the mode-0 AI cars).

### 3.2 The batch-9 audit mutations

Both mutations that passed every batch-9 test now fail (`dumps/load10/gates/audit{1,2}.txt`,
`first_frame_keys.sh --runs v00,v06,v14,c05`): 0x801613B8 = 2.0 -> `KEYFAIL load_globals: 2
differing bytes` in all 4 runs; no memset of 0x80138670 -> `KEYFAIL slot_dirs: 36 differing bytes`
in all 4 runs. Both are also killed by the oracle (mutation runs above).

## 4. Real-menu captures and the first-frame comparison

### 4.1 Captures (`tools/gate/emu/capture_load10.py`, `m64sf.c` ops `btn`, `everydump`)

From power-on, controller input only. Locked venues (TRACK5/6, DM5-8, STUNT2-4, OBSTACLE) and cars
(6-12) are unlocked by the game's own CHEATS menu: the main-menu code (record 21), CHEATS screen,
ALL CARS (item 14) / ALL TRACKS (item 15) codes read from the code records of a main-menu dump,
D-right = ON, B, D-up x5; the players screen's `unl_recompute` applies them. Measured menu facts:
the car-select cursor starts on car 2; the screen's car order is 2 3 0 1 4 5 (fresh profile) and
2 3 0 1 7 4 5 6 8 .. 12 (ALL CARS); battle player 2 stays on car 2 (the standalone gate requests
`--cars 0,2`). Every capture checks that the SELECT TRACK screen itself left the venue in s8
0x8014978C and the car in the car slot (`dumps/load10/emu/capture_runs.txt`: 31/31). The screen
also writes s8 0x801427A0 = venue and, in mode 0 only, u8 0x8013A074 — the bytes race_menu.c writes
(no longer circular: the ROM wrote them in these captures). `x00` = Track 1 / car 0 with both
cheats: the measured effect of the CHEATS-screen visit (rule CHEAT_PATH).

### 4.2 `venue_diff.py` (per-range attribution)

Batch 9's HEAP_FREE_FILL test was `seg.count(fill) * 4 >= len(seg) - 8`, true for every segment of
<= 8 bytes, and the window classes labelled every range inside a window. Now: BY-CONSTRUCTION
windows only for memory never comparable as a whole (code sections, z-buffer, framebuffers, RDP
FIFO, RSP stack / yield, gfx pools, static per-frame DLs, host inflate windows, low vectors); per-
range rules checked on the bytes (HEAP_FREE_FILL: every word of the range is 0x7FFF0BAD on one
side; MENU_OBJECT_FLAGS: byte +0x20 of a 0x44 record, only bit 0x80 differs; CHEAT_STATE; 
CHEAT_PATH); state windows (audio, OS threads / queues) give WINDOW?:NAME = not verified; the rest
is UNEXPLAINED. Open = UNEXPLAINED + WINDOW?.

### 4.3 What is truly unexplained

Report `tools/gate/first_frame_report.sh` over the gate's 31 dumps (`dumps/load10/diff/`:
SUMMARY.txt, OPEN.txt = every open range, NAME.txt = every range with its class). Per run:

| | runs without cheats (14) | runs with the CHEATS visit (17) |
|---|---|---|
| open bytes (UNEXPLAINED + WINDOW?) | 88 216 - 120 451 | 167 497 - 380 731 (v18) |
| UNEXPLAINED | 2 748 - 25 291 | 71 182 - 283 896 |
| WINDOW?:AUDIO_BUFFERS | 76 657 - 86 661 | 85 969 - 86 772 |
| WINDOW?:OS_THREADS_QUEUES | 5 873 - 6 096 | 5 802 - 6 124 |
| WINDOW?:AUDIO_ENGINE / AUDIO_HEAP_STATE | 1 547 - 2 040 / 657 - 855 | 1 562 - 2 203 / 2 004 - 2 359 |
| attributed per range: HEAP_FREE_FILL / MENU_OBJECT_FLAGS | 0 - 191 648 / 0 - 88 | 0 - 191 648 / 0 - 104 |
| attributed: CHEAT_PATH / CHEAT_STATE | - | 67 618 - 130 904 / 10 - 29 |

Truly unexplained, Track 1 (v00): 3.8 KB UNEXPLAINED in 357 ranges, spread over globals (largest
pages 0x80160000 1.1 KB, 0x80384000 0.8 KB (overlay data), 0x80132000 / 0x80131000 1.1 KB: 0x44-byte
records the emulator fills with pointers 0x8013FExx / 0x802B09D0 / 0x8037Fxxx and the standalone
start leaves zero, 0x80142000, 0x80139000, 0x80149000), plus the four state windows (~85 KB, mostly
audio sample buffers). Probable sources, NOT verified per range: the first race frame's stubs
(sec. 6), the unported car-select / SELECT TRACK screen code (docs/075 sec. 6), time (the standalone
start reaches the first race frame ~400 fields earlier). The cheat runs carry 70-280 KB more
UNEXPLAINED (heap 0x801D1000..0x801F0000 mostly) that the measured x00 mask does not cover; v18 adds
the mode-0-vs-mode-5 difference (sec. 3).

## 5. Exception-vector preamble

`osInitialize` copies `__osExceptionPreamble` (0x8000C980, 16 bytes) to 0x80000000/80/100/180.
`boot_os.c t_os_initialize` now writes the four words itself, encoded from the handler address
0x8000C990 (lui k0 / addiu k0 / jr k0 / nop = 3C1A8001 275AC990 03400008 00000000, identical to
the former file). `tools/standalone/extract.py` and `MANIFEST.txt` mark 0x8000C980..0x8000C990 as
`text` (not shipped); the file is deleted; `Rush2049-Mac/.gitignore` has no data exclusion left.
`tools/standalone/scan_code_reads.py`: 0 code reads. No game code bytes are in Resources.

## 6. Race-frame stubs

`tools/gate/standalone_drive.sh --venue V --ticks 600` (10 s, gas held) with stub logging, all 19
venues (`dumps/load10/stubs/drive600_stubs.txt`). Race-frame stubs reached:

| stub | size | venues (first 10 s) | state |
|---|---|---|---|
| 0x800AEB54 (func_800AEB54, battle line-of-sight matrix) | 452 B | tracks 0-5 (called every frame; returns after the clear unless mode 6) | **ported** (`load_frame.c`), V3 (sec. 2.2) |
| 0x800C0AC0 camera_update | 2 876 B | tracks 0-5, OBSTACLE | open: hand port (719 insns, 11 callees) |
| 0x8008C884 entity_render_setup | 2 048 B | battle 6-13 | open |
| 0x8008EA10 entity_spawn_init (car particle spawner) | 5 544 B | all 19 | ported by the crash10 lane (crash_effect.c) |
| 0x800DFBA0 | 1 192 B | all 19 | open: IPA (s0 = car; passes f12 / f28 to 0x800DFB08), sound starts 0x80092360 |

(The other stubs in that file are the front-end screens of the start path, docs/075 sec. 6.)
The first race frame's own stubs are those of docs/075 (0x800C0AC0 tracks / obstacle, 0x8008C884
battle, 0x8008EA10 STUNT 3). They are the probable source of a part of the open first-frame
differences (sec. 4.3: e.g. the 0x44-byte entity records 0x80131400.. that the emulator holds and
the standalone start leaves zero). Not reached by a fault: 0 faults in all 19 drives.

## 7. Gates

Final tree, all run in this pass; outputs `dumps/load10/gates/gate{1..4}.txt`.

| gate | command | result |
|---|---|---|
| 1 | `cd gamecore && GC_BUILD_DIR=/tmp/load10-gate sh run_all.sh` | 21 pass, **1 fail**, 1 skip (ai: no test.sh). race PASS (incl. oracle_load, 7 ports VALIDATED, `PASS key structures: 31 runs ... 0 mismatches`), ported PASS (regcheck with load10_adapters). **boot FAIL**: link error `_fe10_overlay_entries` undefined, referenced from `boot_frontend.c` — the fe10 lane's work in progress (`boot/boot_frontend.c` modified and `frontend/fe10_track.c` untracked in the working tree, `boot/test.sh` does not link it); not caused by this lane, rerun after fe10 lands |
| 2 | `GC_BUILD_DIR=/tmp/load10-gate2 tools/playable/run --resources Rush2049-Mac/Resources --modes` | no regression vs the start values of this pass (`modes_table_start.txt`): title 439 frames / 0 own stubs, every mode's frames before the first own stub equal (attract 296, race / stunt / battle / obstacle 203, menu_video 243, menu_audio / options 892); race / stunt / battle / obstacle now end in state 0x100 (car select, was 0x80) with 11 stubs (was 5) and attract 3 stubs (was 4) — the tree of other lanes changed in parallel |
| 3 | `GC_BUILD_DIR=/tmp/load10-gate-app sh tools/gate/app_selftest.sh` | ALL PASS (swift test 12/12, physics, walls, interp, framesync, hleinterp, audio, main_thread_oracle, blend mid x3) |
| 4 | `GC_BUILD_DIR=/tmp/load10-gate-app tools/gate/no_rom.sh --strict` | PASS: every app self-test PASSES with no ROM and no snapshots; 41 578 cartridge accesses all by named files, 0 ROM-image opens/reads, 0 misses, 0 code-guard stops |

Additional: `tools/standalone/scan_code_reads.py` 0 code reads (with the preamble now marked code).

## 10. Remaining (owners)

* Race-frame stubs 0x800C0AC0, 0x800DFBA0, 0x8008C884 (sec. 6, 11.3): hand ports + V3 (next pass);
  0x800AD4C8 ported (11.3); 0x8008EA10 done by crash10.
* Pre-GO airborne horizontal acceleration (crash10 audit: ~2.2 vs ROM ~1.08 ft/s^2): not investigated in this pass.
* Battle pickup count 0 on the boot path (sec. 11.2): diff the boot path's race-load state.
* OBSTACLE 1 start through game mode 5 (sec. 3, known deviation v18): app / front-end.
* Slot word +0x10 and MENU_OBJECT_FLAGS: the car-select / SELECT TRACK overlay code (front-end lane).
* Open first-frame differences (sec. 4.3) after the stubs are ported; widen the CHEAT_PATH reference
  (more cheat-path reference runs) for the cheat runs.
* Registry: the comparators 0x8009508C / 0x8008AD48 are still typed 'v' (docs/075 sec. 6; tools/port owner).

## 8. Files

gamecore: `race/race_load.c` (0x80149D90 fix, comments), `race/load_frame.c` (new: 0x800AEB54),
`race/test/{oracle_load.c, gen_cases_load.py, cases_load_real.txt, cases_load_pert.txt,
mutate_load.py}`, `race/test.sh` (load oracle + key gate appended), `ported/hand/load10_adapters.{c,mk}`,
`boot/boot_os.c` (preamble). Tools: `tools/gate/{key_structures.py, key_structures_known.txt,
first_frame_keys.sh, first_frame_report.sh, venue_diff.py, venue_diff_classes.txt,
standalone_app.c (--cars), standalone_drive.sh (PP_STUB_QUIET overridable)}`,
`tools/gate/emu/{capture_load10.py, m64sf.c, build.sh}`, `tools/standalone/extract.py`.
Resources: `MANIFEST.txt` (preamble row), `code/boot/exc_preamble_8000C980.bin` removed.
Data (development, not published): `dumps/load10/{emu, diff, mutation, stubs, gates}`.

## 9. Commands

```
M64SF=/tmp/m64-load10 bash tools/gate/emu/build.sh
python3 tools/gate/emu/capture_load10.py v04 --venue 4 [--car C] [--loaddumps 10]
python3 gamecore/race/test/gen_cases_load.py gamecore/race/test
GC_BUILD_DIR=/tmp/load10-build sh gamecore/race/test.sh          # incl. oracle_load + first_frame_keys
GC_BUILD_DIR=/tmp/load10-build RACE_MUTATION=1 sh gamecore/race/test.sh
GC_BUILD_DIR=/tmp/load10-build tools/gate/first_frame_keys.sh [--runs v00,v06]
tools/gate/first_frame_report.sh /tmp/load10-build/keys            # dumps/load10/diff/*
```

## 11. Follow-ups after the coordinator's audit (same batch)

### 11.1 Code inside a shipped data file: func_8002C5E0

`boot_data_1_8002AF80.bin` held `func_8002C5E0` (7 instructions, 0x8002C5E0..0x8002C5FB: the
D-cache line walk, `cache 0xD`; jal-ed from 6 sites; production runs its C port
`gamecore/wave2/musyx/overrides/func_8002C5E0.c`). The section is now split
(`tools/standalone/extract.py` BOOT table, `MANIFEST.txt`): `boot_data_1_8002AF80.bin` (0x1660),
**text** 0x8002C5E0..0x8002C5FC (not shipped), `boot_data_1b_8002C5FC.bin` (0x17F4); bytes
otherwise unchanged, sha1 in the manifest. Nothing reads those words as data
(`scan_code_reads.py`: 0).

New check `tools/standalone/check_shipped_code.py` (called by `tools/gate/no_rom.sh` step 0): every
shipped data / ipl3 file of a code image is checked against the function inventory's code ranges
(`tools/plan/inventory/functions.csv`, `tools/port/data/fninfo.tsv`, every registered port entry /
override `func_XXXXXXXX.c` below the overlay window; overlay functions per image), not against
file names. Negative control: the HEAD manifest fails with exactly the two cases
(`exc_preamble_8000C980.bin`, `boot_data_1_8002AF80.bin` / 0x8002C5E0); this tree passes (8 files,
2 131 functions, 0 overlaps).

### 11.2 Battle hang at GO (boot path, `tools/playable/run` battle script)

Reproduced: field 960 (state 0x400000), thread in `pickup_respawn` (battle_main.c) from
0x80390F60. RDRAM at the hang (lldb): s8 0x80399AE0 (pickup count) = **0**, array pointer
0x804882E0 (allocated for 0 entries); the respawn search `for (;;)` can then never find a slot (the
ROM loop is the same: with count 0 it spins too). Whether it hangs depends on the respawn timer
(a 1 000-field run ended without hanging; the earlier 1 400-field run hung).

Cause, measured, NOT the stubbed 0x8008C884 / 0x8008EA10:
* emulator (`dumps/load10/emu/v06_load_02/03`): the count is 0 before the venue loader's one-time
  set-up and 8 right after it;
* ROM in mipsi on `v06_load_02` (`ORACLE_LOAD_WATCH=ADDR` in oracle_load, `race_load_venue (6, 1,
  0)`, 0x800BB140 stubbed): the set-up calls the pickup handler 0x8010D3C0 (which bumps the count
  0x80391490) from site 0x800ABAD4 in 0x800AB7D8 (registry "engine_torque_calc", the object-node
  pass) called from 0x800B2DF8 at 0x800B3328, right before `pickup_setup` 0x8039133C
  (0x800B3350). 0x8008EA10 and 0x8008C884 are not called at all on that path;
* the app's standalone start (race_menu.c car select) reaches count 8 = emulator at the first
  race frame (key gate, v06..v13);
* the boot path (fe10's car-select ports, playable runner): `pp_engine_torque_calc` runs (51 calls
  to the first race frame) and `b_8039133C_pickup_setup` runs, but `b_8010D3C0_pickup` /
  `b_80391490_counter_inc` are never reached (lldb breakpoints) -> count 0.
So the divergence is in the state the boot path's car select / race load leaves for the object
nodes (node flags / metadata that gate the callback in 0x800AB7D8), not a missing race-frame port.
Next step (open, with the fe10 lane): diff the boot path's RDRAM at the race-load set-up against
the emulator's `v06_load_02` / the standalone start.

### 11.3 Race-frame stubs (item 3)

Reach on the power-on path (playable battle run): 0x800AD4C8 (all race modes, first race frame;
also attract's first own stub), 0x8008C884, 0x800C0AC0, 0x800DFBA0.

* **0x800AD4C8 ported** (`load_frame.c race_frame_edge_near`, registered "iiif" 'i' in
  load10_adapters.c; the ROM takes the squared tolerance in f18, the oracle sets f18 for REF):
  549 + 1 designed cases (t < 0 / mid / > 1 and the t == 0 boundary with the table words
  0x801141B0 / B8 poisoned, out aliasing e or p, zero-length edge, five tolerances incl. the
  callers' 0x80123F70 / 74 / 78), VALIDATED (ROM writes in every case, return varies), branches 6/6,
  mutation 59/60 98.3 % (survivor `1 < t -> 1 <= t`: at t == 1 both branches compute the same
  values). V3.
* Open, in reach order: 0x800C0AC0 (2 876 B), 0x800DFBA0 (1 192 B, IPA s0 / f12 / f28), 0x8008C884
  (2 048 B).
0x8008EA10 (car particle spawner) is ported by the crash10 lane (`gamecore/crash/crash_effect.c`,
`hand/crash10_adapters.c`) and dropped from this list.

### 11.4 Key gate hardening

* `key_structures.py --check`: a known deviation is now the exact SET of differing byte addresses
  (`RUN STRUCTURE SPEC`, `--write-known` seeds it); a byte more, less or elsewhere fails.
* Car records gated: cars 0..5 (`car_records_0_5`, identical in every run but v18) and cars 6 / 7
  (`car_records_6_7`, the two records a 6-car field leaves unused: listed addresses, source not
  attributed).
* A requested run without its capture or its standalone dump FAILS (`MISSING`), no silent skip.
* v18 (OBSTACLE through mode 0) stays a listed deviation (address sets), still a real open bug.
* `venue_diff.py`: HEAP_FREE_FILL is two-sided (`HEAP_FREE_FILL:emu` / `:ours`, fill on exactly one
  side).
* `dumps/load10/emu/capture_runs.txt` recomputed from the archived dumps with the final check:
  32/32 OK (the first pass printed rc=3 for the non-race modes: its check read u8 0x8013A075).

### 11.5 Perturbations for the survivors

Added: the set-up with the Expansion Pak flag 0 / 1 and the battle scorch state 0x80399A70..
poisoned; 0x80153F20 rewritten over poison; the state word with bit 0 set; the human ghost headers,
name records and the bound ghost header (+0x50) poisoned; the heap-lock queue with room for two
messages (slot release). Mutation on the final set: slot_release 38/39 (97.4 %), ghosts 377/384
(98.2 %), venue: see 11.6.

### 11.6 Final mutation numbers (final case set: real 1 494, perturbations 1 120)

| port | killed / counted |
|---|---|
| 0x800A5BB8 slots_reset | 70/71 98.6 % |
| 0x800BB9B0 venue | 330/335 98.5 % (survivors: the WHDR relocation stride 0x14, the bsearch element size 0x14, the s16 index read at sp+0xAA / AB, the quiet word read at sp+0xB0 / B1) |
| 0x800F6AB8 ghosts | 377/384 98.2 % |
| 0x80096130 slot_release | 38/39 97.4 % |
| 0x8009508C / 0x8008AD48 | 1/1, 5/5 |
| 0x800AEB54 visibility | 74/86 86.0 % |

Gates after the follow-ups: sec. 12.

## 12. Gates after the follow-ups (final tree; `dumps/load10/gates/gate{1..4}_final.txt`)

Every long run with a wall-clock limit (run_all GC_TEST_TIMEOUT=1800, PLAYABLE_TIMEOUT=900 + perl
alarm, first_frame_keys FIRST_FRAME_TIMEOUT per run, the load oracle 1800 s), heavy jobs through
`tools/harvest/slot.sh`.

| gate | result |
|---|---|
| 1 `cd gamecore && GC_BUILD_DIR=/tmp/load10-gate sh run_all.sh` | **22 pass, 0 fail, 1 skip** (ai: no test.sh); race: load oracle 8 ports VALIDATED + `PASS key structures: 31 runs (0 missing), 14 gated structures each, 0 mismatches`; boot PASS now (the fe10 link error is gone) |
| 2 `tools/playable/run --resources Rush2049-Mac/Resources --modes` | no regression in the gate's metrics (title 439 / 0 own stubs; frames before the first own stub unchanged in every mode); attract's first own stub is now 0x800C0AC0 (was 0x800AD4C8, ported), 1 stub (was 3); race / stunt / obstacle reach 0x400000; **battle ends in TIMEOUT at 0x400000**: the pickup-count hang of sec. 11.2 (open) |
| 3 `GC_BUILD_DIR=/tmp/load10-gate-app sh tools/gate/app_selftest.sh` | ALL PASS |
| 4 `tools/gate/no_rom.sh --strict` | PASS: resources folder incl. the new content-based no-code check (8 data files vs 2 131 functions, 0 overlaps), boot gate no regression, app self-tests, access logs |
