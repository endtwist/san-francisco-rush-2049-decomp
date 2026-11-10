# 071 — merge: one production registry, one build dir, one test run

Workstream "merge" (playable-first step 1, docs/056 sec. 9: single registry owner,
resolve conflicting ports, one build dir, full test run with sane timeouts).
Owned paths: `gamecore/ported/` (incl. `hand/`), `tools/port/`, `gamecore/wave2/`,
`tools/port2/`, `gamecore/run_all.sh`, `gamecore/Makefile`. Build dir of this pass:
`GC_BUILD_DIR=/tmp/merge-build6`.

## 0. Result

| | |
|---|---|
| production library | `gamecore/ported` `make lib` -> `libgamecore_ported.a` = ONE merged registry + hand adapters + shims + counting loud stub |
| merged registry | **1381** entries, one per ROM address: wave 1 930, wave2/loop 58, musyx 266, ui 32, vehicle 49, world 46; 0 address collisions, 0 symbol collisions |
| kept out of production | 196 wave-2 ports: 194 without oracle evidence (STATUS.md UNTESTED: musyx 190, loop 4), 1 KFAIL (loop `entity_spawn_init`), 1 holdback (musyx `audio_frame_sync`) |
| hand adapters | 94 entries installed by `pp_hand_install()` (built-ins + race + battle + physai lanes), 49 of them shadow a registry entry; every shadowing hand port agrees with the ROM on the -x cross-check (wave 1 oracle + wave-2 batch cases); 2 demoted (sec. 1) |
| production dispatch | 1426 addresses (hand > merged registry > host shim > loud stub) |
| 0x800B6788 | musyx override had the PPArg order swapped; fixed, PASS 6/6, swapped order FAILs 6/6 |
| battle `test/prod.sh` | **0 stubs, 0 unresolved** in both modes (`--nowave2` = the merged library alone) |
| validation fallback | ROM callees run at the ROM's stack pointer (no 0x100 gap); wave 1 oracle identical to before (34,719 agree, 70 listed, 1,059 invalid); physai FALLBACK_SP case agrees once `wheel_force` declares its ROM frame |
| conflict check | `make regcheck` (in `ported/test.sh`): duplicates, hand-vs-registry signatures, 3,198 call sites, 92 IPA maps; fails on anything new; 86 baseline lines = worklist |
| run_all | one build dir, wave 2 sharded into 5 rows, per-suite timeouts; **all green** (sec. 5) |
| stub inventory | `gamecore/ported/STUBS.md`: 107 statically reachable stubs (+32 shims), 20 hit on 55 real dumps, 2,055 calls |

## 1. The merged registry

`tools/port/merge.py --out DIR` (run by `gamecore/ported/Makefile` for every
production goal; outputs only in the build dir: `merge/registry_prod.c`,
`sources.mk`, `manifest.tsv`, `merge.log`):

- wave 1: `gen/sources.mk` (generated + `overrides/`), unchanged;
- wave 2: every batch's `lib` set, read with a new `make -C gamecore/wave2/<b> list-ports`
  target (same list the batch archives), batch registries dropped;
- kept out: a wave-2 function whose batch STATUS.md verdict is KFAIL/FAIL or
  UNTESTED/UNTESTABLE/NO-SOURCE, or a bare `NAME` line of its `known_failures.txt`
  (docs/056 sec. 9 lets V1+ run for playability; below V1 stays a loud stub, which
  lands it on the worklist), and every `tools/port/data/holdback.txt` name in any
  part (musyx `audio_frame_sync`: the wave-1 holdback reason applies to its musyx port);
- conflicts are errors: the same ROM address from two parts, the same `pp_info_`
  symbol twice. Resolutions go in `tools/port/data/merge_policy.txt`
  (`0xADDR KEEP|DROP part reason`; a stale line is an error too). Today: no
  collision at all — wave 1 and the five batches are disjoint.

Production start-up: `registry_prod.c` defines `pp_registry_init_hook()` =
`pp_hand_install()`; `rt/pp_registry.c` has a weak no-op and calls the hook from
`pp_rt_init()` and from the first `pp_call` (validation builds keep the no-op).
So production always dispatches hand > registry > shim > stub
(`test/test_prod.c` asserts it).

`libgamecore_ported.a` now also carries the hand adapters
(`hand/hand_adapters.c`, every `hand/<key>_adapters.c`, the generated
`hand_discovered.c`) and the hand-port sources they need (`HAND_SRCS`:
race.c, branch.c, replay.c, race_modes.c, respawn.c, physics `pa_*`, ai `ai_*`).
Consumers link it with `core/core.c`, `core/os_shim.c` and the physics shim
deps (`physics/helpers.c`, `pa_flag_reset.c`, `pa_input_smooth.c`,
`pa_pre_sub.c`, `physics_host.c`), exactly as `battle/test/prod.sh` and
`render/Makefile` already do (both build and pass unchanged).

**Hand ports win only where they agree.** `ported/test.sh` now fails on any
`XCHECK ... (DIVERGES)` line, and each wave-2 batch with shadowed functions
(loop, ui, vehicle) runs `tools/port/xcheck_w2.sh`: its evidence objects relinked
with the real hand adapters, `-x` over its cases for every function a hand
entry shadows. Results: wave 1 38 cross-checked hand ports, all agree; wave 2 loop 1/1
(`func_800EB90C` 20/20), ui 2/2 (`stunt_combo_display` 34/34, `countdown` 15/15),
vehicle 8/8 (phase_a 141/141, wheel_pre_pass 141/141, the four AI functions,
car_reset, frame_update). Two hand entries were demoted (left out of the hand
table, the generated port dispatches):

| address | hand port | -x result | generated port |
|---|---|---|---|
| 0x800D1AB0 | race_rank_update (hand_adapters.c built-in) | 72/92 (20 STACKOOB perturbations; n > 8 overruns its host arrays `list[8]`/`dist[8]`, which crashed the oracle once ROM callees ran at the ROM sp) | func_800D1AB0, ROM arrays pinned: 92/92 |
| 0x800C2BE0 | race_stunt_frame (race_adapters.c) | 28/33 (su_r / su_cdown `+pert`, 3–8 B at 0x80152047 / 0x801569BB) | camera_scene_manager 33/33 |

For the race lane: `race/race.c race_rank_update` is memory-unsafe on
out-of-range car counts and still runs inside the hand `race_check_checkpoints`
/ `race_frame_update` C call chains; `race_stunt_frame` likewise.

## 2. 0x800B6788 (text renderer, "audio_doppler_calc")

ROM caller 0x800B6C3C..44: `lw s2,376(sp)` (string), `jal 0x800B6788`,
`andi s0,v0,0xFFFF` (length, delay slot). Every C caller (wave2/ui
`menu_input_process`, wave2/vehicle `world_velocity_integrate`) passes
(string, length) with IPA map `s2,s0`; the musyx override took (length, string)
with map `s0,s2`. Each was self-consistent in its own oracle; merged, the
callers' string and length were swapped. Fixed in musyx:
`overrides/audio_doppler_calc.c` thunk takes `a[0]` = s2 string, `a[1]` = s0
length; `ipa_maps.txt`, `argmaps.txt` and the 26 `args=` of cases.txt /
cases_entry.txt now `s2,s0`. Validation: PASS 6/6 (20 invalid = REF faults, as
before); the old order against the new map FAILs 6/6. The registry check
(sec. 4) now reports any two lanes mapping one address to different register
orders (it flagged exactly this one when reverted).

Battle `test/prod.sh`: the six externals 0x800ADD58 input_deadzone_apply,
0x800AF06C save_write_data, 0x800B3F50, 0x800B42F0, 0x800B71D4, 0x800BE078
resolve to merged ports; 61 externals: hand 3, registry 56, shim 2, unresolved
0; smoke on battle_k1/k2/k3/k7/start: **0 stub calls**, also with `--nowave2`
(the library alone).

## 3. Validation fallback at the ROM's stack pointer

`rt/pp_fallback_rom.c` ran every ROM callee of a C port at `(pp_sp - 0x100)`.
Now (`pp_fallback_sp`):

1. innermost shadow frame declared ROM-exact (new `PP_FRAME_ROM(fp, size)`,
   size = the function's `addiu sp,sp,-size`, outgoing-argument area at its
   bottom): the callee runs at `pp_sp` exactly, as on the N64;
2. a port is running (`pp_call` / new `pp_run_port()` record it and `pp_sp` at
   its entry E): `exact = E - F`, F = the caller's ROM frame read from its first
   `addiu sp` in the mirror; used whenever every C frame ends above the
   callee's home/outgoing area (`exact + out <= pp_sp`);
3. otherwise just below every C frame, `pp_sp - out` (out = 16 + stack-passed
   words): never over a live C local, no arbitrary gap.

Why not "pp_sp whenever the C frame has the ROM's size": race/branch.c keeps a
0x20-byte packed frame inside the 0x800D3430 adapter whose ROM frame is also
0x20; its locals sit where the ROM has the callee's outgoing area (the callee
clobbered them: 27/32). Likewise most physai hand frames are not the ROM's
(contact_impulse 32 vs 120, wheel_pre_pass 392 vs 584): running their callees
at `pp_sp` broke 440 physai lines. Exactness must be declared, hence
`PP_FRAME_ROM`. `PP_FRAME` also maintains `pp_frame_top`/`pp_frame_rom_sp`
(restored by its cleanup and by `pp_run_port`). All oracle drivers in my paths
call ports through `pp_run_port` (`rt/oracle.c`, the five wave-2 copies,
coverage/1 covtool + loopdiff, coverage/3 oracle3).

Results: wave 1 oracle bit-identical totals before/after (34,719 agree, 70
listed disagreements, 1,059 invalid, 0 FAIL); physics, race, battle, render,
objects suites pass unchanged.

**physai `xfail=FALLBACK_SP`** (`cases_physai_pert.txt` line 15939, wheel_force
on rdram_T4 with the poly-list base poked odd): with the old runtime it FAILs
(48 B at 0x8014A5A8); with this runtime and `pa_wheel_force.c` using
`PP_FRAME_ROM(fp, 0x148)` (= its ROM frame, 0x800C6AA0 `addiu sp,sp,-328`) it
agrees, and all 4,108 wheel_force lines still agree. The two edits are in the
physai lane's files (not mine): `gamecore/physics/pa_wheel_force.c`
`PP_FRAME` -> `PP_FRAME_ROM`, and drop ` xfail=FALLBACK_SP` from
`test/gen_pert_physai.py` (regenerate the case file). Until then the line stays
an xfail (non-gating) and agrees only in the private build.

## 4. Conflict / disagreement detection (`make regcheck`, gating in ported/test.sh)

- `test/regcheck.c` (linked like production): hand adapters installed; registry
  strictly increasing (no duplicate address); any hand entry that replaced
  another lane's entry at the same address (`pp_hand_replacements`, new) ->
  error; hand-vs-registry signature/return class -> error; `-selftest` proves
  the duplicate detector fires. Writes the dispatch table (`dispatch.tsv`).
- `tools/port/regcheck.py`: every literal-address `pp_call` in production
  sources (merged sources, hand adapters + the sources they include, race/
  physics/ai hand sources) against the dispatch target: CALLSIG (argument
  signature differs: fewer args = the port reads slots the caller never filled;
  kinds differ = value conversions disagree), CALLRET (a used return of another
  class, e.g. reading a void port's 0 where the ROM leaves v0); IPAMAP (two map
  files give one address different register orders).
- Plus at build time: merge.py address/symbol collisions.

Baseline: 135 disagreeing sites in 86 lines of `tools/port/data/regcheck_allow.txt`
(80 CALLSIG: 54 more-args, 19 kinds differ, 7 fewer args; 6 CALLRET), each an
open worklist item; anything new fails the suite. Notable: **save_slot_valid
0x800AF5E0** is ported `void`, but the ROM tail-calls `func_8008E26C` and returns
its v0 (0x800AF678 `jal`, then `lw ra` / return), and 19 call sites store that
value (menu/music loaders): in production they read 0. Fix = override with
`ret 'i'` returning the callee's value (needs a `gen_all.py` regen to switch the
registry to the override; not done in this pass). Others: `speed_set 0x800C9210`
"ffii" vs callers "iiff"; `camera_target_track 0x800AED64` arg 2 int vs float;
`voice_stop 0x800B438C` called with no args, ported "ii".

## 5. One build dir, run_all.sh

`gamecore/run_all.sh`: every suite in `$GC_BUILD_DIR` (logs in
`$GC_BUILD_DIR/logs/<suite>.log`), `gamecore/wave2` sharded into
`wave2/<batch>` rows (the aggregate `wave2/test.sh` stays for manual use, logs
moved from /tmp to the build dir), per-suite wall-clock timeouts that kill the
whole process group (GNU timeout, else a perl fallback; rc 124 = TIMEOUT row):
ported 2700 s, physics 2400, wave2/musyx 3600, other wave2 1800,
race/objects/render 1800, default 900; `GC_TEST_TIMEOUT_<suite>` overrides
(0 = none); `--only a,b`. Wave-2 batch tests prefer the archived dumps
(`dumps/m64ctl`, `dumps/m64-w2-<b>/cap`) over /tmp.

Cold run (`rm -rf /tmp/merge-build6; GC_BUILD_DIR=/tmp/merge-build6 sh gamecore/run_all.sh`):

```
suite          state detail
-----          ----- ------
ai             SKIP  no test.sh
audio          PASS  4s  PASS: 406 checks passed, 0 failed
battle         PASS  13s  PASS EMPTY_functions              10 x `jr ra; nop` == void f(void){}
core           PASS  0s  PASS core: 69 checks
debugmenu      PASS  1s  PASS: debugmenu 178 passed, 0 failed
frontend       PASS  15s  SKIP draw_text(228,56) colour 0x16
hud            PASS  0s  PASS gamecore/hud: 730 checks
input          PASS  1s  PASS gamecore/input: 12584 checks
modes          PASS  0s  PASS: pak note layout vs emulator-written .mpk + RAM (0 checks failed)
objects        PASS  67s  PASS oracle: 38 checks
physics        PASS  351s  PASS scan_literals: 28 files in gamecore/physics + gamecore/ai, 0 findings
ported         PASS  130s  PASS ported oracle (VACUOUS functions are reported, never counted as validated)
race           PASS  168s  PASS race oracle: 7 checks
render         PASS  23s  PASS replay 16:9: host force_all at the ROM call site 0x8009EBC0 -> the decompiled driver emits 217 object calls (4:3: 197, == frame)
track          PASS  1s  PASS
unlocks        PASS  18s  PASS unlocks_replay
wave2/loop     PASS  127s  PASS wave2/loop xcheck: shadowed functions func_800EB90C
wave2/musyx    PASS  82s  PASS wave2-musyx oracle: 266/457 functions pass, 0 known failures, 191 untested
wave2/ui       PASS  62s  PASS wave2/ui: 32 validated functions identical to the ROM on every captured context
wave2/vehicle  PASS  54s  PASS wave2/vehicle xcheck: shadowed functions camera_victory,func_800CF06C,func_800E398C,func_800E4300,func_800E451C,func_800E4B58,func_800E543C,render_viewport_init
wave2/world    PASS  16s  PASS wave2/world: functions: 46 ported | 46 PASS (0 XPASS) | 0 FAIL | 0 KFAIL (known) | 0 UNTESTED | coverage 46/46 = 100.0%
total: 20 pass, 0 fail, 1 skip   (build: /tmp/merge-build6, logs: /tmp/merge-build6/logs)
```

Wall clock about 19 min in one process chain (the earlier "wave2 > 15 min" was the
unsharded aggregate under a single 900 s cap on a contended machine; musyx alone is
82 s here, 1-2 min warm). Every row is far below its timeout.

## 6. Production stub inventory -> `gamecore/ported/STUBS.md`

`sh gamecore/ported/stubs.sh` (tools/port/stubs.py + `test/stubscan.c`, the
production library, no ROM code): static = every literal-address `pp_call`
target in production sources with no dispatch entry, classified by the library
(107 stubs, 32 shims); dynamic = 55 real RDRAM dumps x 2 frames x the roots of
`tools/port/data/stub_roots.txt` (game_loop 0x800FD464, then its 12 per-frame
callees in its jal order, run unconditionally — game_loop's own conditions are
not modelled until it is ported), fault guard + 2 s watchdog per root (0 faults,
0 timeouts). The stub sink (`rt/pp_fallback_stub.c`) now counts calls per
address (`pp_stub_stats`). Top of the worklist: game_loop itself (the spine,
entered from the game thread 0x800024FC), camera_update 0x800C0AC0 (1,276
calls), osViSetSpecialFeatures 0x80007D20 (libultra, a shim candidate),
physics_float_calc 0x8009EBC0, entity_spawn_init 0x8008EA10 (loop KFAIL, kept
out), camera_position_update 0x800AEB54, entity_render_setup 0x8008C884,
lap_complete 0x8010761C, overlay functions 0x8038xxxx–0x803Axxxx, trk_edge_near
0x800AD4C8 (the app has a gcb.c adapter; gamecore does not).

## 7. For the app lane (Rush2049-Mac, not my paths)

`scripts/build_gamecore.sh` must change: `libgamecore_ported.a` now contains the
wave-2 ports and the hand adapters, so extracting it together with the wave-2
archives and compiling the adapters again trips the script's duplicate-symbol
guard (the old app archive stays in place). New composition: `libgamecore.a`
(drop the objects the ported archive redefines — same rule the script already
applies to adapter units: race.c, branch.c, replay.c, race_modes.c, respawn.c,
`physics/pa_*`, `ai/ai_*`) + `libgamecore_ported.a`; no wave-2 archives, no
renamed wave-2 tables. `gcb.c`: `pp_rt_init()` already installs the hand
adapters; drop `add_w2(...)` and `gcb_w2_known_fail` (the merge excludes the
same KFAIL rows, plus UNTESTED ones); keep its own app adapters via
`pp_hand_add_list` (the duplicate detector will report any address they share
with a lane; its `trk_edge_near 0x800AD4C8` has no gamecore port at all — a
stub in STUBS.md — and `car_pre_phase 0x800E32CC` shadows a registry entry). `car_update 0x800E56F8` is `pp_lookup(0x800E56F8)`.

## 8. Files

- new: `tools/port/{merge.py,regcheck.py,stubs.py,xcheck_w2.sh}`,
  `tools/port/data/{regcheck_allow.txt,stub_roots.txt}`,
  `gamecore/ported/test/{regcheck.c,stubscan.c}`, `gamecore/ported/stubs.sh`,
  `gamecore/ported/STUBS.md`, this doc.
- changed: `gamecore/ported/Makefile` (merged lib, regcheck, stubscan),
  `rt/pp_rt.h` (PP_FRAME_ROM, frame tracking, pp_run_port, init hook, stub
  stats), `rt/pp_registry.c`, `rt/pp_fallback_rom.c`, `rt/pp_fallback_stub.c`,
  `rt/oracle.c`, `hand/hand_adapters.c` (replacement log, rank_update demoted),
  `hand/race_adapters.c` (stunt_frame demoted), `test/test_prod.c`, `test.sh`,
  `README.md`, coverage/1 + 3 drivers; `gamecore/wave2/*/Makefile` (`list-ports`),
  `wave2/*/rt` oracle copies (`pp_run_port`), `wave2/{loop,ui,vehicle,world}/test.sh`
  (archived dumps, xcheck), `wave2/test.sh`, `wave2/musyx` (0x800B6788);
  `gamecore/run_all.sh`.

## 9. Open

- physai: adopt `PP_FRAME_ROM` in `pa_wheel_force.c` and drop the
  FALLBACK_SP tag (sec. 3); other frame-exact hand ports may opt in the same way.
- race: `race_rank_update` / `race_stunt_frame` diverge from the ROM (sec. 1).
- the 86 regcheck baseline lines (sec. 4), first save_slot_valid.
- wave-1 KFAIL functions (IPA-STUB `jr ra; nop` bodies whose ports compute
  something; VARARGS printf family) are still in production as before.
- `car_setup_confirm 0x800D1CE0` holdback: `test/test_prod.c` (now mine) still
  probes it as "unported"; release by switching the probe and regenerating gen/.
- game_loop 0x800FD464 (UNTESTABLE in mipsi: osRecvMesg) is the first stub of
  the playable spine.
