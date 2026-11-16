# 135 — The car-setup band (docs/134 bug 2): engine_rpm_calc returned 0

A reference bug fix (docs/056, "Reference version frozen": `gamecore/` changes only for a bug found later, with its
own evidence, then carried into `game/`). Approved by the owner on 2026-11-16.

## 1. Result

| | before | after |
|---|---|---|
| car select before a STUNT race, D-pad down over the setup rows | long blue/green band (BAR_FGG1 drawn with the engine's matrix) | the exploded chassis, as on the ROM |
| side by side, `carsel_stunt` (918 frames, 6 presses) | first divergence at frame 597, the frame after the first press (object table, display list) | every frame matches from 366 on (365 is the known D9 class of every stunt session, docs/081) |
| side by side, `carsel_race` (782 frames, normal race, 6 presses) | first divergence at frame 461, after the first press (the same blocks) | **all 783 frames match** |

The normal race had the same wrong object table. Its band was less visible, but the RDRAM was just as wrong.

## 2. Cause

**The first wrong store** is in the car-select stat bars `fe_car_stats` (ROM 0x8039E444,
`gamecore/frontend/fe10_carfns2.c`). On the first frame with a setup row under the cursor there is no header object
yet (0x803B25C8 == -1), so the function creates one:

```
str  = 0x80092E2C (0x803B85CC, 0, language - 1, 1)
part = 0x8008B3A0 (s16 car record + 2)
h    = 0x800AB70C (str, part, 15, -1, 0)      ROM: jal at 0x8039E5FC
*0x803B25C8 = h                               ROM: sw v0 at 0x8039E60C
0x8008AE8C (h, 1, 15)
```

Side by side (`tools/sbs/sbs.sh watch`, write watch on 0x803B25C8, sbs frame 596, VI field 1246, the frame of
the first D-pad press):

```
emu: 803B25C8 FFFFFFFF->0000003C  in ovl1:func_8039E444
run: 803B25C8 FFFFFFFF->00000000  in port 8039E444 fe_car_stats  (C: fe_car_stats + 1776)
```

Frame 596 compared clean at its entry, and 0x803B25C8 is the first word the two sides write differently.
0x8008E26C has just put the new text object in record 60 (0x3C) of the object table 0x8012E700 on both sides.
The ROM stores 60. The port stores 0. From there:
- `0x8008AE8C (h, 1, 15)` sets the flags of record 0 instead of record 60. In the frame-597 diff, record 0 +2 is
  0x0F instead of 0x0E and +0x16 is 0x003D, while record 60 +2 stays 0.
- On the next frames the `else` branch writes the part matrix into "its" record:
  `*(0x8012E708 + 68 h) = part`. Record 0 is the BAR_FGG1 object, so BAR_FGG1 is drawn with the engine part's
  matrix. That is the long quad at the turntable centre (docs/134).

**Why h is 0.** ROM 0x800AB70C (68 bytes) is

```
addiu sp,-0x18 / sll t1,a2,16 / sra t6,t1,16 / sw a2,0x20(sp) / lw t2,0x28(sp) / sll a2,a3,16 / sll t8,t6,8 /
sw ra,0x14(sp) / xori t9,t8,0xF00 / sra t7,a2,16 / move a2,t7 / jal 0x8008E26C / or a3,t9,t2 /
lw ra,0x14(sp) / addiu sp,0x18 / jr ra
```

Nothing touches v0 after the jal, so the function returns 0x8008E26C's v0, the new object's handle. The decomp
names it `engine_rpm_calc` and types it `void`. The generated port (`gen/physics/engine_rpm_calc.c`, registry ret
`'v'`) discarded the value, and production's dispatcher gave the caller a zeroed PPRet. This is the same class as
sign_extend_call 0x8008E398 (docs/127 sec. 5), whose sibling it is: both are thin wrappers around 0x8008E26C.

## 3. Why every per-function test passed

- **engine_rpm_calc's own oracle** (wave 1, NOMUT `report:wave1`, PASS 4/4): the oracle compares a return value
  only when the port declares one. With ret `'v'` it compared memory alone, and that was identical.
- **fe_car_stats' oracle** (`gamecore/frontend/test_fe10.sh`, VALIDATED 45/45): CAND runs every callee as ROM
  code in mipsi (`pp_prefer_ports = 0`). So 0x800AB70C returned the ROM's v0 in the test, and the hand port was
  right. Production runs the callee's C port instead.
- **regcheck** (`tools/port/regcheck.py`, CALLRET: "a value read from a void port") would have caught
  `CI(0x800AB70Cu, ...)` reading a `'v'` port. But it scans only the wave-1 / wave-2 production sources and the
  `pp_call_*(` spelling. The hand-port lanes (frontend fe10, boot, crash, track, race-load ...) were not scanned,
  and they call through their own wrapper macros (`CI`, `CV`).

So the defect sat in the seam between two correct tests. Each test used a different callee for the same call: the
ROM in the caller's test, and a port that never compared its return in the callee's test.

## 4. Fix

`gamecore/ported/overrides/engine_rpm_calc.c` (new). It is the generated body with `return` added, `s32` instead
of `void`, `r.i` set in the thunk, and registry ret `'i'` with origin `'o'`. The header gives the reason and the
ROM listing. The generated build lists are edited as `gen_all.py` writes an override (the sign_extend_call
precedent, docs/127):
- `gen/sources.mk`: the override replaces `gen/physics/engine_rpm_calc.c`;
- `gen/registry.c`: marked `/* override */`;
- `gen/manifest.json`: `override: true`;
- `STATUS.md`.

No caller changes. `fe_car_stats` was already right, and 0x8039E5FC is the only jal to 0x800AB70C in the ROM
(main image and both overlays).

**game/** (docs/133 layout): the same change in `game/physics/engine_rpm_calc.c`, the production file
`runtime/ports.mk` lists for 0x800AB70C. The tree's lists follow:
- `runtime/manifest.tsv`: ret `i`, origin `o`;
- `tests/oracle/{sources.mk,registry.c,manifest.json,STATUS.md}`.

## 5. Tests

**Designed lines that fail before and pass after** (`gamecore/frontend/test/gen_cases_fe10_carfns2.py`, and the
same in `game/`). There are seven `carstats` lines on the car-select fixture:
- rows 1-5;
- row 2 with both production callees;
- row 3 with an existing header object.

Each carries the new oracle option **`port=`**. With it, CAND runs the named callees as their **production** C
ports, using the file the production build links (`gen/sources.mk` in gamecore/, `runtime/ports.mk` in game/),
instead of ROM code. `oracle_fe10.c` keeps a table of the ports a case may name (`g_prod_ports`: engine_rpm_calc,
sign_extend_call), and `test_fe10.sh` links each one's production source.

| | carstats with `port=` |
|---|---|
| before (oracle linked with the generated `void` port) | **FAIL 1/7**. Lines 1-6 differ in 7 bytes, the in-game divergence exactly: `803B25C8 ref 0000003C c 00000000`, record 0 `00040F00` vs `00040E00`, record 60 `00000F00` vs `00000000`, `8012E714` `+0x16 003D`. The 7th line (header already 5: no call) passes. |
| after | **VALIDATED 7/7**. The whole fe10 suite passes; carstats has 52/52 differentials, 54/58 branch outcomes. |

**The override's own evidence** is in `gamecore/ported/test/cases_gate_band.txt` (and
`game/tests/oracle/test/cases_gate_band.txt`). It has 5 direct lines on the car-select and mode-select fixtures, and
their **return value is compared** now that the port declares `'i'`: PASS 5/5 ("ret same"). With ret `'v'` these
lines could not see the bug.

## 6. The test gap, closed for the class

Two checks now cover "a port typed void whose ROM function returns a value its callers use".

1. **`tools/port/voidret.py`** (new) checks against the ROM itself. It reads the ROM's code with
   `tools/census/romimg.py`: the boot segment, the game image, ovl_a and ovl_b. For every jal to every function,
   it walks the caller after the delay slot, following both sides of each branch for up to 256 instructions:
   - a read of v0 before a write or the next call is READ;
   - reaching `jr ra` with v0 untouched is PASS, meaning the caller hands the value on to its own caller.
   A function "returns a value" if one of its call sites READs, or if it is PASSed on inside a function that
   returns a value (fixpoint). Function boundaries come from `tools/plan/inventory/functions.csv` and the jal
   targets. Every dispatch entry with ret `'v'` that returns a value is an error unless reviewed in
   `tools/port/data/voidret_allow.txt`, which has no rows.
   - `lwl`/`lwr` count as writes, because the compiler pairs them.
   - Exit 2 (SKIP) when there is no ROM.
   - It runs in the wave-1 suite (`gamecore/ported/test.sh`, `game/tests/oracle/test.sh`) after regcheck.

   Result on the pre-fix dispatch (`tools/coverage/data/dispatch.tsv`, 1183 void ports): 2244 jal sites read v0
   and 1310 hand it on. 431 functions return a value, and **one of them is a void port: engine_rpm_calc**
   (jal 0x8039E5FC, v0 read at 0x8039E60C). An earlier draft that did not pair `lwl`/`lwr`, and that used only
   jal targets as function starts, flagged 9 MusyX sites and 2 hand-on chains. All of them were false positives,
   and the final rules remove them. **No other function has this gap**: after the fix the check reports 0.
2. **regcheck.py HANDRET** (new kind) applies the return-class check (CALLRET) to the hand-port lanes. These are
   the `HAND_SRCS` of `ported/hand/*_adapters.mk`, with `$(wildcard)` / `$(filter-out)` resolved, plus
   `boot/*.c` and their `#include`s. The check also sees calls through a file's own wrapper macros, i.e. any
   `#define NAME(addr, sig, ...) ... pp_call_X(addr, sig, ...`.
   - Before the fix it reports `HANDRET 0x800AB70C engine_rpm_calc: a i call reads a void return at
     gamecore/frontend/fe10_carfns2.c:459`, its only finding over 1788 hand-lane call sites. After: 0.
   - While doing this, `statement_level` learned that a `case N:` / `default:` label starts a statement. That
     removes the allow-list line `CALLRET 0x80020518 camera_transform.c`, a false positive: a discarded call
     right after `case 4:`. regcheck's STALE rule required removing it.

**Could other functions have the same gap?** The general one, a caller's oracle running callees as ROM code while
production runs their ports, applies to every hand-port oracle (fe10, boot, race, battle ...). Its dangerous form
is an interface the callee's own oracle does not compare, and the void return is the case found here. voidret.py
over the whole ROM says it is the only void-return instance. Argument interfaces (IPA maps, CALLSIG) were already
checked across lanes by regcheck. The fe10 `port=` option is there for any other callee a lane wants to pin to
production.

## 7. Verification

Side by side: `tools/sbs/sessions/carsel_stunt.txt` and `carsel_race.txt` (new). Each runs boot, MAIN MENU, mode,
track, car select, then six D-pad down presses 40 frames apart, and the emulator records the input.

| gate | result |
|---|---|
| sbs `carsel_stunt` (`tools/sbs/sbs.sh run`), before / after | first divergence 597 / **frames 366..918 all match** (365: the known D9 class); `sbs.sh dump` 597, 700, 800, 917: 0 unexpected ranges in the whole RDRAM (object table and the display list built from it) |
| sbs `carsel_race`, before / after | first divergence 461 / **MATCH all 783 frames** |
| write watch 0x803B25C8, frame 596 | before: emu 0x3C, run 0 (fe_car_stats); after: both 0x3C |
| `GC_BUILD_DIR=/tmp/cs135-full sh gamecore/run_all.sh -j 5` | **21 pass, 0 fail, 2 skip** (ai, track), 488 s |
| regcheck (`make -C gamecore/ported regcheck`, in the suite) | 1525 registry entries, 250 hand entries, **0 errors**; regcheck.py 0 errors, 1788 hand-lane sites checked (HANDRET) |
| `tools/port/voidret.py` (in the suite) | 0 void ports return a value (before: 1, engine_rpm_calc) |
| `hwonly.py scan --gcb /tmp/cs135-full` | 845 rows in 133 functions (written 243): hwonly.tsv unchanged |
| `reachmap.py evidence` + `lane_evidence.py` + `replaced.py` | evidence.tsv: engine_rpm_calc 9/9 differentials on 6 dumps (was 4/4), NOMUT as before; lane_evidence / replaced.tsv unchanged |
| `tools/gate/shipped.sh` | **PASS**: 1664 live done functions, 14 findings all REVIEWED; runner and app 1925 addresses each |
| `reachmap.py report` (shipped check on) | **done 1664 / 1664**, exit 0; levels.tsv unchanged |
| `tools/playable/playthru_gate.sh` | **PASS 6/6** |
| `tools/playable/run --modes` | **PASS** |
| `tools/gate/no_rom.sh --strict` | **PASS** (51833 cartridge accesses, 0 ROM opens) |
| `tools/gate/pak.sh` | **PASS** |
| `game/frontend/test_fe10.sh` | PASS fe10, carstats VALIDATED 52/52 |
| `GC_BUILD_DIR=/tmp/cs135-gfull sh game/run_all.sh -j 5` | **21 pass, 0 fail, 2 skip**, 476 s; regcheck 0 errors, voidret 0 |
| `tools/refactor/gate.sh -j 5` (phase 1) | **G-ram PASS**: 22 of 22 sessions identical at every field (140876 fields), the fixed reference against the fixed game/. G-obj: the expected difference only: `physics/engine_rpm_calc.c` (`_pp_thunk_engine_rpm_calc` 116 -> 132 bytes, `_pp_info_engine_rpm_calc` ret byte) and the test oracle `frontend/test/oracle_fe10.c` (`port=`); `tests/oracle/registry.c` unchecked (comment only). Phase 1 therefore reports FAIL on G-obj by design; with `--phase 2` (G-obj reported, not required): **PASS refactor gate** |

## 8. Files

- `gamecore/ported/overrides/engine_rpm_calc.c` (new), `gamecore/ported/gen/{sources.mk,registry.c,manifest.json}`,
  `gamecore/ported/STATUS.md`
- `gamecore/ported/test/cases_gate_band.txt` (new), `gamecore/ported/test.sh` (voidret step)
- `gamecore/frontend/test/oracle_fe10.c` (`port=`), `gamecore/frontend/test_fe10.sh`,
  `gamecore/frontend/test/gen_cases_fe10.py`, `gamecore/frontend/test/gen_cases_fe10_carfns2.py`
- `game/physics/engine_rpm_calc.c`, `game/runtime/manifest.tsv`,
  `game/tests/oracle/{sources.mk,registry.c,manifest.json,STATUS.md,test.sh,test/cases_gate_band.txt}`,
  `game/frontend/test/{oracle_fe10.c,gen_cases_fe10.py,gen_cases_fe10_carfns2.py}`, `game/frontend/test_fe10.sh`
- `tools/port/voidret.py` (new), `tools/port/regcheck.py` (HANDRET, case labels),
  `tools/port/data/regcheck_allow.txt`
- `tools/sbs/sessions/carsel_stunt.txt`, `carsel_race.txt` (new)
- evidence data regenerated: `tools/coverage/data/{dispatch.tsv,evidence.tsv,evidence.meta.json}` (the other
  outputs of the pipeline came out unchanged)
- `tools/port/data/voidret_allow.txt` (new, no rows)
- `docs/134-tester-bugs.md` (bug 2 points here), this file
