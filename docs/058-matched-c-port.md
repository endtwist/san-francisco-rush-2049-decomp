# 058 — matched-C port pipeline: 917 generated functions, registry, oracle

Workstream "port". Code: `tools/port/` (generator + tooling), `gamecore/ported/`
(generated C, runtime, registry, overrides, oracle, test). Status per function
and per subsystem: `gamecore/ported/STATUS.md` (generated). Productionized from
the prototype in `tools/plan/port_proto/` (left untouched).

## Verdict / current numbers

| | count | note |
|---|---|---|
| byte-matched game-image functions (decomp `blob_matched.lock.json`) | 929 | 271,624 B |
| transformed + compile (generated into `gen/<subsystem>/`) | **917** | 267,368 B (98.4 %) |
| not transformable (listed in STATUS.md with the reason) | 12 | link-map strings, static locals, struct-by-value, `strcpy` symbol, 4 group files the lock points at wrongly |
| registered in the `pp_call` dispatch table | 917 | 0 overrides yet |
| reached by >= 1 real call context (repo fixtures + /tmp/m64ctl) | 390 | 48 distinct 8 MB RDRAM dumps (21 in-repo fixtures) |
| oracle **PASS** (every differential byte-identical to the ROM) | **375** | 11,772 differentials |
| oracle FAIL, listed in `known_failures.txt` with reason (KFAIL) | 14 | 431 differentials; 0 unexpected FAILs |
| UNTESTED (no context reaches it, or the ROM itself faulted on every captured state) | 528 | the next coverage frontier |
| hand-port cross-check (generated vs hand port vs ROM, same inputs) | 10 of 13 race ports compared | **10/10 agree on every input** (471 differentials) |
| production smoke test (no mipsi linked) | 933/933 checks | native dispatch; unported callee = loud stub |

With `/tmp/m64ctl` absent (fixtures only): 371 PASS, 12 KFAIL, 534 UNTESTED,
2,652 case lines skipped, exit 0. `test.sh` takes about 2 min (oracle) + 10 s
(build) on this machine; `regen.sh` about 70 s.

Compared with the prototype (311/319 tested functions pass, 8 FAIL): the
production run has more contexts (48 dumps instead of 16; word-swapped
/tmp/m64ctl dumps are now de-swapped before the survey, which the prototype's
survey did not do) and therefore more tested functions (389 vs 319) and new
failures on new inputs (frontend dumps: `render_display_list`, `menu_save_options`;
`fr_1800`: `camera_follow_target` 2/64, `func_800E92C8`). Differentials whose
ROM reference itself faulted (state the real game never reaches from that
capture, or a mipsi limit) are now INVALID instead of FAIL (112; all of
`particle_system`'s).

**Teeth are uneven.** `tools/port/mutate.py` on three passing functions killed
1/6 (`func_800B9F60`), 2/6 (`world_gravity_apply`), 3/6 (`math_utility`)
mutants; survivors sit on paths the captured contexts never execute (off-road
branch of the road graph, symmetric matrix data). PASS means "identical to the
ROM on every captured real input", not "every path proven" — the same caveat
the prototype's `mutation_results.json` showed. Raising this is coverage work
(more dumps/contexts, `test/cases_direct.txt`), not generator work.

## 1. Pipeline (one command)

```
tools/port/regen.sh            functable -> generate all -> STATUS.md
tools/port/regen.sh --discover ... + context discovery (test/cases.txt)
tools/port/regen.sh --test     ... + gamecore/ported/test.sh, STATUS.md refreshed with oracle verdicts
```

| step | tool | reads (read-only) | writes |
|---|---|---|---|
| function table | `tools/port/functable.py` | decomp `asm/us/blob/*.s`, `blob_matched.lock.json`; `tools/plan/inventory/functions.csv` (subsystem); race_t1 fixture (word check) | `tools/port/data/functable.json` (1216 fns, 929 matched, 0 word diffs) |
| generate | `tools/port/gen_all.py` -> `port.py` | decomp sources (clang `-target mips` AST), symbol files, functable, `overrides/` | `gamecore/ported/gen/**` (see 2) |
| discover contexts | `tools/port/discover.py` -> `rt/survey.c` | every full 8 MB dump: `gamecore/*/fixtures/*.bin[.gz]`, `/tmp/m64ctl/*.bin`, `$PP_EXTRA_DUMPS` | `test/cases.txt`, `test/ipa_maps.txt`, `test/contexts.json` |
| status | `tools/port/status.py` | manifest, contexts, last `report.tsv`, known_failures | `gamecore/ported/STATUS.md` |
| test | `gamecore/ported/test.sh` | all of the above | `$GC_BUILD_DIR/ported/{report.tsv,oracle.log}` |
| teeth | `tools/port/mutate.py NAME...` | built oracle objects | `$GC_BUILD_DIR/ported/mutation.json` |
| hand fix | `tools/port/new_override.py NAME "reason"` | generated file | `overrides/NAME.c` |

Build outputs (objects, libraries, logs, survey tsv) go to
`$GC_BUILD_DIR/ported` (default `$TMPDIR/gamecore-build/ported`), never into
the tree. The generated C *is* checked in (so gamecore builds without the
decomp checkout or Python), but it is a build output: never hand-edited, and
regen rewrites a file only when its content changes.

## 2. Generated files

`gen/<subsystem>/<name>.c` — one per function, subsystem from
`functions.csv` (`unknown` for the 330 the inventory could not classify; that
group is the one to split by call graph first). Header:

```
/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B9F60
 *   ROM addr : 0x800B9F60   size: 172 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/... (byte-matched; lock ...)
 *   generator: port.py 1.0 (<sha of port.py>)
 * Hand fixes go in gamecore/ported/overrides/func_800B9F60.c (see docs/058). */
```

Each file defines `pp_<name>` (host C signature: pointers are `u32` N64
addresses), `pp_thunk_<name>` (PPArg-array entry) and `PPPortInfo
pp_info_<name>` (`name, addr, o32 sig, ret class, ret bits, thunk, origin`).
Same-file callees from the decomp TU are embedded as `static` copies (the
prototype's validated behaviour), except callees that have an override (then
an extern direct call). Also generated: `registry.c`, `sources.mk`,
`manifest.json` (per-function transform/compile/override/static-copy record +
generated-body hash), `groups.txt`.

## 3. Execution model and the registry

Model (unchanged from the prototype, now on core's mirror): N64 pointers are
`u32` addresses; every non-register access is a typed big-endian
`pp_ld_*/pp_st_*` on `gc_rdram` (gamecore/core, `core.h` reused, not forked);
mem-resident locals live in a shadow stack frame (`PP_FRAME`) in a 256 KB
scratch area mapped at physical 8 MB (outside `gc_rdram`, never compared);
MIPS-defined semantics for float->int (`cvt.w` Invalid -> 0x7FFFFFFF), div/rem,
unsigned conversion; `-fwrapv -ffp-contract=off`.

Calls outside the file: `pp_call_<ret>(addr, sig, label, n, PPArg...)` ->
`rt/pp_registry.c`:

1. hand-port adapter, if installed (`pp_hand_install()`) — hand ports are primary;
2. else the registry entry (override if present, else generated; binary search
   over `gen/registry.c`, sorted by address);
3. else `pp_unported_call()`, which is the only thing that differs per build:
   - **validation** (`rt/pp_fallback_rom.c`, linked only into the oracle): the
     ROM code in mipsi, o32 args (+ IPA register maps for -O3 group internals);
   - **production** (`rt/pp_fallback_stub.c`, in `libgamecore_ported.a`): a
     LOUD stub — `STUB: ... pp_call unported callee <label> 0x<addr> (returns 0)`
     once per address through `gc_stub_note` (the `GC_STUB` sink), zero
     return, counted; `PP_STRICT=1` makes it fatal. Never ROM code: `test.sh`
     fails if `libgamecore_ported.a` references any `mipsi_` symbol.

`pp_prefer_ports` = 1 in production; the oracle sets 0 while running the
function under test, so every callee runs as ROM code and a diff is
attributable to that one function (isolation). `-n` re-runs each case natively
(ported callees as C): 373/389 tested functions agree natively. The 16 that
don't: 12 of the 14 known failures plus 4 callers of failing ports
(`entity_name_copy`, `sound_bank_load`, `func_800B24EC`, `camera_shake_start`).
`car_damage_visual` and `menu_save_options` FAIL isolated but PASS natively —
their failing ROM callee runs as C there, which supports the IPA-CALLEE
diagnosis below. Informational; never gates.

## 4. Override mechanism

`gamecore/ported/overrides/<name>.c` replaces the generated body of `<name>`
(details and contract: `overrides/README.md`):

- the generated file is still written (reference), but `sources.mk` builds the
  override instead and `registry.c` points at its `pp_info_<name>` (origin `'o'`);
- generated callers that would embed a static copy of `<name>` call the
  override's extern `pp_<name>` instead (`port.py extern_direct`);
- the override header records `generated-hash:`; when the generated body
  changes, `gen_all.py` warns **STALE** and STATUS.md flags it;
- validation is the same oracle; fixing a known failure turns it into XPASS
  until its `known_failures.txt` line is deleted.

`tools/port/new_override.py NAME "reason"` forks the generated file with the
right header and origin. Verified end to end with a temporary override of
`math_utility` (registry entry marked override, `steering_sensitivity`'s
static copy became an extern call, oracle 16/16 PASS with origin `o`), then
removed. Prefer a `port.py` fix for patterns and `tools/port/data/argmaps.txt`
for argument-capture (IPA) problems; overrides are for one-offs.

## 5. Hand ports stay primary; cross-check

Where gamecore already has a hand-written validated port, it remains the
primary implementation. `hand/hand_adapters.c` gives hand ports that run on
the mirror a PPArg entry with the generated function's addr/sig, registered
via `pp_hand_install()` (dispatch prefers them), and points their hook tables
(`race_hooks`) at `pp_call`, so a hook runs exactly what the generated
callee would. `oracle -x` (always on in test.sh) runs the hand port on every
oracle input of that address and compares it with REF (and thus with the
generated port):

| hand port (gamecore/race) | addr | generated name | agree |
|---|---|---|---|
| race_check_checkpoints | 0x800F8EC8 | func_800F8EC8 | 10/10 |
| race_rank_update | 0x800D1AB0 | func_800D1AB0 | 16/16 |
| race_distance_update | 0x800ECC18 | world_gravity_apply | 16/16 |
| race_road_length | 0x800BA00C | audio_channel_alloc | 52/52 |
| race_road_next | 0x800B9F60 | func_800B9F60 | 122/122 |
| race_car_tracked | 0x800CF604 | func_800CF604 | 77/77 |
| race_vec_normalize | 0x80098A54 | func_80098A54 | 82/82 |
| race_car_snapshot | 0x800D4D84 | func_800D4D84 | 16/16 |
| race_record_init | 0x800EC270 | func_800EC270 | 64/64 |
| race_vec_mag | 0x8008B3C8 | func_8008B3C8 | 16/16 |
| race_passed_checkpoint, race_lap_time_record, race_split_time | 0x800D24C8, 0x800D2054, 0x800D2458 | — | no real context captured yet |

(The inventory names `audio_channel_alloc`/`world_gravity_apply` are the
decomp's guesses; docs/043 identified them as race road length / distance.)
Not marshalled yet (pending, need per-function adapters because their APIs
take host structs/pointers or harness state): physics (CarPhysics*), track
collision, objects, modes (stunt/pak/ghost), input, debugmenu, frontend
`fe_*`, hud, battle. 83 matched functions have some gamecore hand state
(functions.csv `gamecore_state`); adding an adapter is the recipe at the top of
`hand_adapters.c`.

## 6. test.sh (picked up by run_all.sh; no edit to gamecore/Makefile or run_all.sh)

`gamecore/run_all.sh` runs every `gamecore/*/test.sh`, so `ported/test.sh` is
picked up as the `ported` row with no edit. `gamecore/Makefile` globs
`gamecore/*/*.c` one level deep; `ported/` has no top-level `.c`, so
libgamecore.a is unchanged (verified: `make -C gamecore list` lists nothing
from ported/) and the generated code is built by `gamecore/ported/Makefile`
into `libgamecore_ported.a`. Linking it into the game is an integration
decision left open (link it after libgamecore.a; it needs only core).

test.sh: build production lib -> refuse if it references mipsi -> production
smoke test (`test/test_prod.c`) -> build oracle -> run every line of
`test/cases.txt` (`${ROOT}`/`${M64CTL}` expanded; a line whose dump is missing
is skipped and counted; with no `/tmp/m64ctl` it prints a `SKIP:` note and
continues on fixtures) -> per-function verdicts:

- PASS: >= 1 differential, all byte-identical (8 MB RDRAM + return value, neither side faulted)
- FAIL: any differential differs -> **exit 1 unless listed in `known_failures.txt`** (then KFAIL)
- XPASS: listed but passes on all its contexts (delete the line); not raised when contexts were skipped
- UNTESTED: no case, dump missing, parent never reached it, or REF faulted every time (INVALID)

plus coverage (tested/ported), `XCHECK` lines (hand vs generated), and
`$GC_BUILD_DIR/ported/report.tsv` (one row per function). `PP_NATIVE=1` adds
native-mode runs; `PP_ORACLE_ARGS=-v` prints every differential.

Context discovery (prototype's survey, extended): each of the 1216 game
functions is run with zero args in mipsi on every distinct full dump; a parent
that reaches target T is a capture context (real args + real memory at each
entry). Per function: up to 2 parents per dump, up to 8 fixture cases and 8
emulator-dump cases (fixture contexts first, so the always-available part of
the test is as broad as possible), 8 hits per case. 5,273 case lines; 384
functions have a fixture context.

## 7. Known failures (14) — classes

From `known_failures.txt` (each line has the function-specific evidence):

- **IPA-ARGS** (5: entity_transform_calc, audio_helper, func_800C36A0, draw_number,
  func_800E7B44): function in an -O3 group TU whose ROM callers pass
  arguments in non-o32 registers, so the captured args are not the C
  parameters. Fix: per-caller argmaps in `tools/port/data/argmaps.txt`
  (the format supports one map per function; audio_helper shows two callers
  need different maps — the oracle needs per-parent maps).
- **IPA-CALLEE** (4: car_damage_visual, camera_trigger_check, entity_update,
  menu_save_options): the port calls an -O3 group-internal ROM callee that reads
  registers a C caller cannot set (faults in CAND only). Fix: port the callee
  (then it runs as C) or an override. car_damage_visual and menu_save_options
  pass in native mode, where the callee is already the C port.
- **UNDIAGNOSED** (5: render_display_list, car_collision_update,
  camera_follow_target, credits_scroll, func_800E92C8).

The "probable" diagnoses are from symptoms, not confirmed.

## 8. Groups for the next phase (subsystem -> ported functions)

From `gen/groups.txt` (subsystem = functions.csv guess):

| subsystem | functions | bytes | oracle PASS | KFAIL | UNTESTED |
|---|---|---|---|---|---|
| unknown | 330 | 59,384 | 117 | 2 | 211 |
| audio | 108 | 20,640 | 41 | 2 | 65 |
| physics | 81 | 26,816 | 48 | 2 | 31 |
| frontend | 66 | 14,252 | 15 | 1 | 50 |
| game_loop | 45 | 7,196 | 13 | 1 | 31 |
| objects | 41 | 25,524 | 17 | 0 | 24 |
| race | 34 | 13,572 | 19 | 0 | 15 |
| render | 32 | 20,656 | 15 | 2 | 15 |
| camera | 30 | 13,936 | 19 | 2 | 9 |
| track | 30 | 16,340 | 18 | 1 | 11 |
| modes | 27 | 12,728 | 13 | 0 | 14 |
| ai | 19 | 5,152 | 3 | 0 | 16 |
| input | 17 | 4,188 | 11 | 0 | 6 |
| memory_res | 15 | 3,152 | 4 | 0 | 11 |
| inflate | 10 | 5,716 | 3 | 0 | 7 |
| effects | 9 | 2,000 | 7 | 0 | 2 |
| math | 7 | 2,584 | 3 | 0 | 4 |
| hud | 5 | 4,920 | 3 | 0 | 2 |
| multiplayer | 5 | 7,128 | 3 | 0 | 2 |
| battle | 4 | 884 | 2 | 0 | 2 |
| boot_sched | 2 | 600 | 1 | 1 | 0 |
| **total** | **917** | **267,368** | **375** | **14** | **528** |

Suggested work items: (a) coverage — contexts for the 528 UNTESTED (new
emulator dumps of frontend/attract/battle states, direct cases); (b) the 14
known failures (argmaps per parent, port IPA callees); (c) split `unknown` by
call graph; (d) hand-port adapters for the other subsystems so every hand
port is cross-checked; (e) the 12 untransformable functions (needs a link map
for strings/static locals, struct-by-value support).

## 9. Not done / open

- The prototype agent may still update `tools/plan/port_proto/` (REPORT.md);
  nothing here depends on it after the copy.
- Mutation testing is a tool, not part of test.sh (it relinks the oracle per
  mutant); run it on functions you rely on.
- Static same-file callee copies mean a generated caller does not dispatch to
  a hand port of a same-file callee (only to overrides). Deliberate: it keeps
  the prototype's validated semantics; revisit when hand ports are adapted.
- The production library is not yet called by the game; `libgamecore.a` is
  unchanged.
