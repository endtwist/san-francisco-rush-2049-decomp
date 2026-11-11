# 073 — integration: the cross-lane breaks of batch 6b

Workstream "integrate". Owned paths: `gamecore/ported/` (incl. `test/`, `rt/`, `shims/`,
`gen/`, `overrides/`; `hand/` only for registration fixes), `tools/port/`, `gamecore/core/`,
this doc; plus the two single call sites the task names (`gamecore/race/race_state.c`
`ping()`, the stub reset in `gamecore/render/rdl_live.c`). Build dir
`GC_BUILD_DIR=/tmp/integrate-build6`. No emulator capture was needed: every state used is
archived (`dumps/m64ctl`, `dumps/render/live`, `dumps/musyx/rec/menuwav`, fixtures).

## 0. Result

```
rm -rf /tmp/integrate-build6; GC_BUILD_DIR=/tmp/integrate-build6 sh gamecore/run_all.sh
total: 21 pass, 0 fail, 1 skip   (ai: no test.sh)
```

| suite | state | detail |
|---|---|---|
| ported | PASS 143 s | production smoke 1459/1459; regcheck 0 errors; w2ovr 1/1; oracle 930 wave-1 fns, 0 FAIL, 34,729 agree (+10 new live lines), 70 listed, 1,059 invalid; hand-port -x cross-check **42/42 functions agree** |
| race | PASS 224 s | race_state 0x800FBF88 758/758 with the restored `ping()` |
| physics | PASS 396 s | unchanged |
| battle / boot / render / objects / audio / core / … | PASS | battle `test/prod.sh` (not in run_all): 0 stub calls on all 5 battle dumps |
| wave2/loop, musyx, ui, vehicle, world | PASS | unchanged |
| shims (`gamecore/ported/shims/test.sh`, not in run_all) | PASS | 35 PASS, 0 FAIL, 6 hardware-only; smoke 220/220 |

Unified count from the default scripts only (no mutation run in this build dir; sec. 9):

```
GC_BUILD_DIR=/tmp/integrate-build6 python3 tools/port/report.py
PROJECT: 1602 ported functions | 632 VALIDATED (V2+) | V1 only 451, V2 220, V3 412 | 344 VACUOUS | 0 FAIL | 13 KFAIL | 162 UNTESTED
```

| part | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| wave1 | 930 | 482 | 195 | 155 | 327 | 236 | 0 | 12 | 5 |
| wave2/musyx | 464 | 106 | 122 | 35 | 71 | 95 | 0 | 0 | 141 |
| wave2/loop | 63 | 26 | 31 | 20 | 6 | 1 | 0 | 1 | 4 |
| wave2/ui | 50 | 4 | 28 | 3 | 1 | 6 | 0 | 0 | 12 |
| wave2/vehicle | 49 | 5 | 41 | 2 | 3 | 3 | 0 | 0 | 0 |
| wave2/world | 46 | 9 | 34 | 5 | 4 | 3 | 0 | 0 | 0 |
| **total** | 1602 | 632 | 451 | 220 | 412 | 344 | 0 | 13 | 162 |

docs/070 (count lane) had wave-2 V3 = 0 and docs/059 had loop 6 / ui 1 / vehicle 3 / world 4;
the table above reproduces 059's wave-2 V3 and 070's wave-1 V3 from the default scripts. The
docs/070 table should be refreshed by its owner from this command.

## 1. regcheck: stale race lines, overlay-aware dispatch (0x803914B4)

- Deleted the 7 stale race-lane lines (old 88–94 of `tools/port/data/regcheck_allow.txt`), and
  the 20 lines that became stale through secs. 1, 4 and 5 (5 × `0x800C813C`, 12 × `0x800B4360` +
  2 × `0x800BE9E8` vararg callers, 1 × `0x803925D0` overlay call). Allow-list: 59 lines (88 sites), all
  open worklist items.
- **0x803914B4 from `pa_face_contact.c:209`.** ROM 0x800C603C..60BC (face type 4 trigger, modes
  4/6): a0 = (s8)slot, a1 = (s8)slot, a2 = (s8)-1 and **a3 = (s8)slot** (the compiler's temp)
  at `jal 0x803914B4`. That address is in the overlay region: two code images live at
  0x8038A400..0x803BB380 — image A (front end, `*(0x8002B020)`) and image B (battle/stunt HUD,
  `*(0x8002B024)`). The game's loader `PrevMaxPath` 0x800A11E4 inflates one of them and sets
  its flag (s8 0x8011ED00 "Start" = A, s8 0x8011ED04 "Extra" = B; the unloader clears it);
  checked on every archived dump: B-code (`jr ra` at 0x8038A400) ⇔ flag 0x8011ED04 set.
  Whatever image is resident runs. Modelled in `rt/`:
  - `pp_ovl_resident()` reads the game's two flags (0 none, 1 A, 2 B);
    `pp_ovl_dispatch(image, fn, args)` runs `fn` only when `image` is resident, else hands the
    call — with the caller's argument count — to `pp_unported_call` (validation: the resident
    ROM bytes run in mipsi; production: a loud stub labelled with the resident image).
  - Registration fix (`hand/battle_adapters.c`, macro `HI`): every overlay-range battle entry
    dispatches through `pp_ovl_dispatch(2, ...)`; main-image battle entries run directly. This
    composes with the boot lane's `boot_overlay.c` wrapper (it calls the entry's `fn`).
  - `tools/port/regcheck.py`: a call to an overlay address that passes MORE arguments than the
    port reads, with the port's signature as prefix, is the ROM's full register state and is not
    an error (`OVLARGS`, 2 sites: the face-contact call, `skid_mark_render` → 0x803925D0).
    Fewer arguments / other kinds still fail.
  - Effect seen in STUBS.md: 0x8038A400 on `s_before.bin` (front end resident) is now reported as
    "overlay: image A (front end) resident, no image-A port" instead of running the battle
    `ovl2_empty_8038A400`.

## 2. test_prod.c: 0x800D1CE0

`test/test_prod.c` now asserts 0x800D1CE0 dispatches to the race lane's `race_finish_place`
hand port (origin `h`). The "unported callee" probe is `0x8008D6B4` (math_utility + 4: inside a
ported function, never a function entry, so no future port can resolve it). New checks: stub
counts cumulative vs per-frame (sec. 7) and PPArg zero-fill / `pp_cur_nargs` (sec. 5).
`tools/port/data/holdback.txt` `car_setup_confirm`: reason rewritten (the generated port stays
out until a `gen/` regen; the hand port is the production entry).

## 3. argmaps 800C1B60 / 800C2004, race_stunt_frame back in the dispatch

`tools/port/data/argmaps.txt` += `func_800C1B60 args=t1,a0,a1`, `func_800C2004 args=s1`;
`tools/port/discover.py --remap` regenerated `test/ipa_maps.txt` (2 rows, before the trailing
comment) and the `args=` of 16 `func_800C2004` capture lines of `test/cases.txt` (same maps
`capture_maps.txt` already applied). `&hr_stunt_frame` is back in `race_hand_table`
(`hand/race_adapters.c`). **-x cross-check: `camera_scene_manager 0x800C2BE0 hand port vs
ROM/generated: 33/33 agree`.**

## 4. 0x800C813C: signature "ii" (race audit finding)

ROM: 0x800C813C saves registers and `jal 0x800A377C` at 0x800C816C without touching a0/a1;
0x800A377C homes both (0x800A37B0 `sw a0,0x1B0(sp)`, 0x800A37B4 `sw a1,0x1B4(sp)`) and reads a1
at 0x800A3A44 (rumble-pak state 10 path, after `osPfsInitPak` / `osMotorStart`). race_state's
three call sites set a1 = 1 in the delay slot (0x800FC020, 0x800FC0DC, 0x800FC2A4) with a0 = 0.

- `gamecore/race/race_state.c` `ping()`: restored to `pp_call_v(0x800C813C, "ii", ..., 0, 1)`.
- The production port was the defect: wave-2 loop `gen/func_800C813C.c` (draft_c, not
  byte-matched) has signature `""` and calls 0x800A377C(0, 0) whatever its caller passed (all six
  production callers pass two args: 6 allow-list lines, incl. race_state's). Fixed as a **wave-2 integration
  override** `gamecore/ported/overrides/wave2/loop/func_800C813C.c` (signature "ii",
  pass-through; header = ROM evidence). `tools/port/merge.py` compiles a file of
  `overrides/wave2/<batch>/` instead of the batch's file of the same name (same symbols, no
  collision; an override that replaces nothing is an error; logged as `w2override`).
- Validation `gamecore/ported/test/w2ovr.sh` (called by `ported/test.sh`): the loop batch's
  objects relinked with the override, shared driver `rt/oracle.c`; the batch's 20 real capture
  lines + 40 designed lines of `test/cases_w2ovr.txt` (24 captures at the real entry with a0/a1 =
  every caller pattern (0,1)/(1,0)/(1,1)/(0,0) on 6 dumps; 16 bounded differentials that stop
  both sides at the 0x800A377C call and compare its (a0, a1)). Result: **override PASS 60/60,
  VALIDATED; the batch's own port FAILs 12 of the designed lines** (every pattern with a nonzero
  argument: the lines catch the defect). Whole-function captures alone do not discriminate: on no
  archived state does the a1 branch of 0x800A377C execute (it needs a rumble pak answering state
  10; the ROM yields in `osPfsInitPak` under mipsi).
- race oracle: race_state 0x800FBF88 758/758 identical with the "ii" call.
- For the wave-2 loop lane: take the fix into the batch port, then delete the override.

## 5. Varargs: PP_MAXARGS, oracle passing, 0x800B4360 / 0x800BE9E8

- `rt/pp_rt.h` `PP_MAXARGS 32`. `pp_call_v/i/f/d/l` collect up to 32 PPArgs and zero-fill the
  rest (`'i'`, 0); `pp_call()` copies a shorter caller array into a padded buffer; more than 32
  arguments is fatal. text_printf with 14 format slots reads 17 PPArgs (`rdl_hud.c` va_layout):
  in bounds now. `pp_cur_nargs` = the caller's count (pp_call's n), visible to vararg ports and
  to the overlay dispatch.
- `rt/oracle.c`: `args_from_cpu` fills every PPArg past the registry signature with the o32 words
  the ROM caller placed (a(len)..a3, then the caller's outgoing area sp+16..; RDRAM or the
  oracle's own stack in the scratch area — the first attempt read only RDRAM and gave 0 for every
  stacked vararg, since captured parents run on the oracle stack at 0x8083Fxxx); direct lines
  place every argument they give (`g_nargs`), not only the signature's; capture/direct arrays are
  `PP_MAXARGS` wide and zero-initialised.
- Registration (`hand/render_adapters.c`): the vararg ports `sprintf_wrapper 0x800B4360` and
  `text_printf 0x800BE9E8` (rdl_hud.c) join the render table; `pp_hand_add` of an entry already
  installed is a no-op (the app / tools still call `rdl_hud_vararg_ports()`).
  `tools/port/data/varargs.txt` lists both; regcheck accepts extra arguments to them (`VARARGS`,
  31 sites) and those 14 allow-list lines went away.
- -x cross-check vs the ROM: **`fcvt_wrapper 0x800B4360` 18/18, `music_tempo_adjust 0x800BE9E8`
  11/11 agree** (strings "LAP 1/1", "LAP 1/3", "Built 07-17-00 02:26:18" on the dl_* / cov2
  states). They shadow the generated KFAIL VARARGS ports in production.
- For the render lane: the header of `gamecore/render/rdl_hud.c` ("NOT in that table … args_from_cpu
  leaves the rest uninitialised") and its "never exceeds what pp_call_* collects (16)" are now
  outdated.

## 6. PI DMA shim: cartridge addresses 0xB0xxxxxx

ROM: the PI manager's DMA routine 0x8000DDA0 writes `PI_CART_ADDR = (handle base 0xB0000000 |
devAddr) & 0x1FFFFFFF` (0x8000DF08..DF24); the cartridge domain starts at physical 0x10000000, so
the ROM offset is `devAddr & 0x0FFFFFFF` for both spellings (a ROM offset, or the KSEG1 address
MusyX's `func_8010FD60` builds). `shims/shims.c` `pp_shim_osPiStartDma` now reads ROM offset
`devAddr & 0x0FFFFFFF`; the OSIoMesg keeps the caller's devAddr (`mb+0xC`), as the ROM's does.
(`core/os_shim.c` `osPiStartDma` already masked.)

Validation:
- `shims/test_shims_prod.c`: DMA from 0xB0B00010 = the bytes mapped at ROM 0x00B00010, message
  keeps 0xB0B00010; `core/test_core.c`: the same for the host-native `osPiStartDma`.
- Emulator: `tools/audio/native` built with this library and WITHOUT its KSEG1 workaround
  (`gc_pi_map_file(0xB0000000, …)` removed, scratch copy in the build dir), from
  `dumps/musyx/rec/menuwav/rdram_f02400.bin.gz`: the shim served the KSEG1 streams (first one
  `dev=B00B11A8 rom=000B11A8 n=512` — the one docs/063 sec. 5 reported fatal — then 0xB00B10A8,
  0xB00B13A8); 2400 frames: sfd.bin / native22.wav / native48.wav / calls.tsv byte-identical to
  the workaround run; 4500 frames: `compare_sfd.py` against the emulator's recorded tasks
  **8614/8614 aligned blocks identical**.
- For the audio lane: the workaround in `tools/audio/native/native.c` can go. For the boot lane:
  `gamecore/boot/boot_os.c` `t_pi_start_dma` passes `dev` unmasked to `boot_res_pi_read` (same
  defect under `boot_run`); it should read `dev & 0x0FFFFFFF` and keep `dev` in the message.

## 7. Stub accounting: cumulative totals + a per-frame view

- `rt/pp_fallback_stub.c`: per-address counts are cumulative for the process and never reset.
  New `pp_stub_frame_mark()` / `pp_stub_frame_stats()` = the per-frame window;
  `pp_stub_stats_reset()` stays for old callers and only starts a new window.
- `core/core.h` `GC_STUB` counts every execution (it printed once and counted nothing):
  `GcStubSite` per site, `gc_stub_sites()`, `gc_stub_total()`, `gc_stub_frame_mark()`,
  `gc_stub_frame_total()`; first execution still prints `STUB: file:line why`.
- `gamecore/render/rdl_live.c` (the named reset): `pp_stub_stats_reset()` → `pp_stub_frame_mark()`
  and its per-frame report reads `pp_stub_frame_stats()`. Nothing in a frame loop can reset the
  totals any more.
- `test/stubscan.c` also reports the GC_STUB sites the runs executed; `STUBS.md` regenerated
  (`sh gamecore/ported/stubs.sh`): 144 static unported callees (110 stubs, 34 shims), 19 stub
  addresses hit on 57 dumps (2,001 calls), GC_STUB sites hit by those roots: none.
- Other users of the old reset semantics (not my paths): `tools/render/rdl_frame_oracle.c`,
  `tools/audio/native/native.c` call `pp_stub_stats_reset()` + `pp_stub_stats()`; they now get
  process totals — switch to `pp_stub_frame_stats()` for per-run views.

## 8. The stray `F32F0000 0007C07C` at 0x803417E0 (Track 2, tick 4)

Root cause: **not a port.py transform and not an oracle gap — the input.** On the archived state
(`dumps/render/live/t2_live_tick4.bin.gz`) `D_8002EB98` = 11664 = `D_8002EB64` (the VI tick
counter). In the ROM `D_8002EB98` is the field delta: `viUpdateTime` 0x800013F4 stores
`counter - last` (clamped to 5) at the start of every frame, called from the frame sync
0x800C9AE0 (`game_mode_handler`, the first callee of `game_loop` 0x800FD464); the gfx-task sender
0x800EDACC stores the raw counter there at the end of the frame (0x800EDCBC..CCC, `lw t6,
0x27C(0x8002E8E8)`; every emulator dump shows `EB98 ≈ EB64`, e.g. race_t1 45107 / 45108). The
app's frame driver (`gcb_step`) calls `race_frame_update` without the frame sync, so
`race_setup_1`'s texture-scroll record at 0x8011A3E0 (action 9, data 0x803417B0, last 512, step
-16) advances by −16 × 11664 in s16, one wrap of `last` does not bring it back into range, and
`camera_smooth_follow` (the G_SETTILESIZE patcher, 0x800BD104) shifts `first >> 2 ≥ 0x1000` left
by 12 — the ROM's own `sll t9,t1,12` / `or` (0x800BD1F8..0x800BD204) carries into the opcode byte:
F2 → F3.

Evidence (gating, `test/cases_gate_live.txt`): on that state with the original word restored,
ROM vs port, both functions: app input (EB98 = 11664) — `camera_smooth_follow` 4/4 captures
(call 3 changes 3 bytes incl. the opcode byte, on both sides) and `race_setup_1` direct identical;
ROM input (EB98 = 2, record in range) — 4/4 and 1/1 identical, no carry. The generated ports are
faithful (instruction-level read of 0x800BD104..2C4 agrees with the transform: masks 0xFF000FFF /
0xFFFFF000, the width/x halving loop, the s16 wrap in race_setup_1).

Fix (app lane, not my paths): run the ROM's frame sync 0x800C9AE0 — at least `viUpdateTime`
0x800013F4 — before `race_frame_update` in `gcb_step`; it disappears entirely once the app boots
from the boot lane's spine (`game_loop` calls it). The renderer's TMEM bound (docs/065 sec. 16.4)
stays correct regardless.

## 9. One V3 count from the default scripts

The mutation passes (`mutgate.py` 30–60 min, `mutgate_w2.py`) wrote only into a build dir and are
not in `run_all.sh`, so a fresh build dir had V3 = 0 (docs/070 wave 2) or whatever the last
manual run left (docs/059).

- `tools/port/mutarchive.py`: archives each lane's mutation results in the repo,
  `tools/port/data/mutation/<part>.json` (wave1, wave2-loop, -musyx, -ui, -vehicle, -world), every
  function stamped with its port source and that source's sha256. `mutgate.py` / `mutgate_w2.py`
  call it at the end of every run. Backfilled (`--backfill`: only sources not modified since the
  JSON was written; 0 skipped) from the gatefix runs (`/tmp/gatefix-build`, wave 1 677 + loop 56 +
  ui 32 + vehicle 46 + world 43) and the audio lane's musyx run (`/tmp/audio-build6`, 228).
- `tools/port/report.py`: per part, a fresh build-dir `mutation_gate.json` wins, else the archive;
  an archived entry counts only while its source still has the archived sha (regenerated / edited
  ports lose V3 until measured again; the report prints entries and stale counts per part).

## 10. Other changes

- `gamecore/ported/test.sh`: runs `test/w2ovr.sh`; the "hand-port cross-check" summary awk read
  the wrong fields (printed nothing) — fixed (42 compared, 42 agree).
- `gamecore/ported/shims/gen/*.c`: `shims/test.sh`'s regenerate step rewrote the 17 files; the only
  change is the generator stamp (`port.py 1.1` → `1.4`), code identical; the check now passes.
- `pp_registry.c` / `merge.py` / `regcheck.py` headers document the above.

## 11. Open (other lanes)

| lane | item |
|---|---|
| app | `gcb_step`: call the frame sync 0x800C9AE0 / `viUpdateTime` before `race_frame_update` (sec. 8); `rdl_hud_vararg_ports()` install is now redundant (harmless) |
| boot | `boot_os.c t_pi_start_dma`: `dev & 0x0FFFFFFF` (sec. 6); `boot_overlay.c` may rely on the self-guarding battle entries |
| wave2/loop | adopt the `func_800C813C` "ii" fix, then delete `overrides/wave2/loop/func_800C813C.c` (sec. 4) |
| render | `rdl_hud.c` header outdated (sec. 5); `tools/render/rdl_frame_oracle.c` per-run stub view → `pp_stub_frame_stats` (sec. 7) |
| audio | drop the KSEG1 workaround in `tools/audio/native/native.c` (sec. 6) |
| count | refresh docs/070 from `report.py` (sec. 0) |
| port | `car_setup_confirm` release needs a `gen/` regen (holdback.txt) |

## 12. Files

- new: `gamecore/ported/overrides/wave2/loop/func_800C813C.c`, `gamecore/ported/test/{w2ovr.sh,
  cases_w2ovr.txt, cases_gate_live.txt}`, `tools/port/mutarchive.py`,
  `tools/port/data/{varargs.txt, mutation/*.json}`, this doc.
- changed: `gamecore/ported/rt/{pp_rt.h, pp_registry.c, pp_fallback_stub.c, oracle.c}`,
  `gamecore/ported/hand/{battle_adapters.c, render_adapters.c, race_adapters.c, hand_adapters.c}`
  (registration fixes), `gamecore/ported/shims/{shims.c, test_shims_prod.c, gen/*.c (stamp)}`,
  `gamecore/ported/test/{test_prod.c, stubscan.c, cases.txt, ipa_maps.txt}`,
  `gamecore/ported/{test.sh, STUBS.md}`, `gamecore/core/{core.h, core.c, test_core.c}`,
  `tools/port/{regcheck.py, merge.py, report.py, stubs.py, mutgate.py, mutgate_w2.py}`,
  `tools/port/data/{regcheck_allow.txt, argmaps.txt, holdback.txt}`; single lines:
  `gamecore/race/race_state.c` `ping()`, `gamecore/render/rdl_live.c` stub reset + its read.

## 13. fixport: the heap-free bug, the call-signature audit, oracle time limit, rename fixpoint

Workstream "fixport" (2026-11-10). Build dir `GC_BUILD_DIR=/tmp/fixport-build6`. No new
emulator capture: every state used is archived (repo fixtures, `dumps/m64ctl`, the batch
capture archives).

### 13.1 The bug: 0x800CA3B4 playgame_state_change frees the overlay with a broken copy

The wave-2 ui port of `playgame_state_change` (attempt from `codex_heap_parent_a15/group.c`)
carried its own static copy of the heap free 0x80095FD8 (registry name `audio_reverb_update`)
with ONE parameter, and that copy called the block lookup 0x80095EF4 with one argument (the
heap). The ROM:

```
0x800C8FE4  lui a1,0x8039 ; addiu a1,a1,-0x5C00   a1 = 0x8038A400 (resident overlay block)
0x800C8FEC  jal 0x80095FD8 ; (delay) move a2,zero  a2 = tag 0
0x80095FE0  jal 0x80095F8C ; (delay) move a0,a1   heap containing the address
0x80095FEC  jal 0x80095EF4 ; (delay) move a0,v0   lookup(heap, a1 = address, a2 = tag)
```

(same at 0x800C90A0..0x800C90AC, the display_enable(0) path). With address = tag = 0 the
lookup returned NULL and the copy stored through NULL+0xC: `tools/playable` attract died at
field 601 (state 8, `display_enable(0)`: image A freed before image B loads), and every race /
battle load (`display_enable(1)` with image B resident) would have died the same way.

Fix: `gamecore/wave2/ui/overrides/playgame_state_change.c` (+ `gen/` copy): the copy is gone;
both display_enable paths call the dispatch exactly as the ROM does,
`pp_call_v(0x80095FD8, "ii", .., 0x8038A400, 0)` -> the validated wave-1 port
`audio_reverb_update(address, tag)` (IPA map a1,a2). Everything else is the candidate unchanged.

Validation (`gamecore/wave2/ui/test/cases_designed.txt`, shared driver, run by `ui/test.sh`):
18 direct lines that drive the state change into the free — states 1/2/4 on 5 image-B dumps
(battle_k1, race_t1, rdram_T4, rdram_menu, rdram_true_race) and state 8 on 3 image-A dumps
(menu_dl_main_ds, rdram_carselect, rdram_carselect_ds); pokes: the requested state
0x801174B8, 0x8002EB70 = 0 (the s16 tire_compound_set 0x800A5BB8 spins on until another
thread clears it); `os=1` (osRecvMesg / osJamMesg return at once); `stopat=0x800A0FDC:1`
(NextMaxPath, PrevMaxPath's first call after the free: RDRAM compared there). **Fixed port
18/18 identical to the ROM (0.6–2.4 MB written per line); the previous port FAILs 18/18.**
Evidence report: playgame_state_change PASS 70/70 VALIDATED. (rdram_true_now.bin is not used:
the ROM itself faults in the lookup on it.)

Boot gate (`tools/playable/run --modes`), before -> after:

| mode | frames before first own stub | final state | note |
|---|---|---|---|
| attract | 291 -> 292 | 0x8 **(DIED at field 601)** -> 0x8, runs all 1800 fields (891 frames) | next own stub: field 602 0x800F6AB8 props_render, 0x800BB9B0 |
| title | 439 -> 439, 0 own stubs | 0x40000000 | unchanged |
| race / stunt / obstacle / battle | 203 -> 203 | 0x80 (1>2>40000000>4>10>20>40>80) | unchanged, first stub 0x80394DD8 at 422 |
| menu_audio / options / video, title_menu | unchanged | | |

### 13.2 regcheck catches the class

Why `make regcheck` did not catch it: the CALLSIG line for the 1-argument lookup call was in
the baseline allow-list (`CALLSIG 0x80095EF4 playgame_state_change.c`), and inlined copies
were not checked at all. `tools/port/regcheck.py` now:

- **CALLSIG with FEWER arguments than the target reads is never allow-listable** (the port
  reads slots the ROM caller filled and the C caller did not); `--baseline` refuses to write
  such lines. The same check covers calls to UNREGISTERED addresses against the canonical
  signature of their inlined copies.
- **INLSIG**: every port.py-style function definition (`/* NAME @ 0xADDR: ... */ RET pp_X(..)`)
  in the production sources is compared with the routine's canonical signature (dispatch
  signature; for unregistered addresses the strict majority of all copies). 1,800 copies.
- informational NOTE lines for the same fewer-arguments class in wave-2 files outside
  production (shadowed candidates, `unvalidated/`): 168 files scanned, 1 note (the shadowed
  vehicle candidate of 13.3).
- `regcheck.py --selftest` (run by `make regcheck`): the heap-free shape with allow-list lines
  for both disagreements must still be reported.

The audit (every production source + every wave-2 gen/overrides/unvalidated file) found the
fewer-arguments class 5 more times, all in production wave-2 ports, all hidden by baseline
lines; all fixed against the ROM, each with designed lines that fail the previous port:

| caller (batch) | call | ROM evidence | fix | designed lines (prev. port) |
|---|---|---|---|---|
| func_800F87A0 (loop) | audio_distance_atten 0x800B5F4C "" vs "i" | a0 = *(s32*)0x80149784 loaded at 0x800F8ABC/C0, untouched to both jals | pass `buttons` | 6: button 0x400 plays 0x28 not 0x27 (3 FAIL; 0x800 agrees either way) |
| countdown (ui) | speed_set 0x800C9210 "" vs "ffii" (IPA f20,f22,s1,s2) x2 | f22 = 3.0 at 0x800FC274 (only write), f20 = 0 at 0x800FC78C/C8, s1 = 1, s2 = 0 in the delay slots | speed_set(0, 3.0, 1, 0) | 12 (both sites; modes 0/1/3 and mode 2 + VI deadline): 12 FAIL |
| countdown (ui) | func_800D6160 "" vs "i" (IPA t0) | delay slot 0x800FC220 `move t0, zero` | pass 0 | 3, not discriminating (an unfilled t0 is 0 too) |
| track_render_process = pak_manager (ui) | no_catchup 0x800A2D0C "" vs "ii" | a1 = lw 0x128(sp) at 0x800A4338/40; a0 not read | (0, sp128) | none: the controller-pak path needs a pak answering; no archived or designed state reaches it (ROM-grounded by disassembly only) |
| entity_physics_update (vehicle) | overlay 0x8038A408 battle_scorch_place "i" vs "ii" | a1 = lh 8(a3) at 0x80090A90 (node->state) | pass (s16)node->state | 15: car 1 gated off (+0x5EC = 100.0) -> 3 FAIL |

Countdown is shadowed in production by the race lane's hand port (race_state_update); the
ui xcheck ran it on the new designed lines: agrees. Files: `gamecore/wave2/ui/overrides/
{playgame_state_change,countdown}.c`, `track_render_process.c` (second fix), `gen/` copies;
`gamecore/wave2/loop/overrides/func_800F87A0.c` (choice.txt `override`, gen file removed);
`gamecore/wave2/vehicle/overrides/entity_physics_update.c` (assemble.py); designed lines in
`gamecore/wave2/{ui,loop,vehicle}/test/cases_designed.txt` (ui and vehicle test.sh now pass them
to the evidence step; ui gets `test/os_stubs.txt`).

The INLSIG findings that are not this class are allow-listed with the reason (17 copies that
take a parameter where the ROM routine is `jr ra; nop` and the registry port takes none: the
decomp helper of that name is a body the ROM inlined into the caller; PrevMaxPath's copy in
playgame_state_change elides the two constant `k:0` slots of the IPA map, same values as the
ROM sets at 0x800C9020..54). Six stale CALLSIG lines removed.

Mutation re-measured for the 5 changed ports (`mutgate_w2.py --names`, archived):
playgame_state_change 3/6, countdown 5/8 (was 2/8), track_render_process 2/5 (was 1/8),
func_800F87A0 8/8, entity_physics_update 4/6 (was 4/7).

### 13.3 Per-case time limit in every oracle

`gamecore/ported/rt/mipsi.c`: a C-side watchdog shared by every oracle that links the rt
interpreter (rt/oracle.c and the wave-2 batch copies, w2_evidence/xcheck/w2ovr, boot's
oracle_boot.c and lzss_check, race oracle_hand, physai, the mutation passes): SIGPROF every
250 ms of CPU; the count resets whenever no C side is armed (`pp_fault_jmp` NULL), the jmp_buf
changes, or a driver-level (REF) mipsi_call starts; after `PP_CASE_SECONDS` (default 60, 0 =
off) of one armed C run it fails the run like a fault (`pp_fault_msg` = "oracle watchdog: ...",
longjmp) and the driver goes on with the next case. ROM sides were already bounded by the
mipsi instruction budgets. No driver source changed; production links no mipsi.
Checks: `gamecore/ported/test/wd_selftest.c` (in `ported/test.sh`): a hang fails in 1.2 s
with PP_CASE_SECONDS=1, the next case gets a fresh budget, a second hang is caught too. A real
infinite-loop mutant of func_800F87A0 under the loop batch's shared oracle: FAIL after 3 s
(PP_CASE_SECONDS=3), next case PASS. No false trips at the default: ported 34,812
differentials, wave-2 ui/loop/vehicle/world, boot, race, physics suites all PASS.
Not covered (own interpreters, not in my paths): `gamecore/race/test/oracle_race.c` and the
battle harness (their own test/mipsi.c copies).

### 13.4 rename.py at its fixpoint

`tools/port/rename.py` re-keyed `functable.json` by the evidence name, rewrote the
`"symbol"` fields and `static_copies` of `gen/manifest.json` and the symbol-keyed
`romslots.txt` — the opposite of what `gen_all.py` / `functable.py` / port.py expect (docs/059
sec. 14.2), so every run after a regen changed 3 files. Now: functable stays keyed by symbol
with `name`; manifest keyed by name with `"symbol"` kept; port.py inputs keyed by symbol
(`romslots.txt`, `linkaddrs.txt`, `context_ports.txt`) are never substituted. `rename.py
--check` (dry run, exit 1 on any change) is in `ported/test.sh`: `17 rows, 0 files to change`.

### 13.5 Results

`gamecore/ported/test.sh` PASS (2 min 45 s; regcheck 0 errors, 98 allow-listed; wave 1 930
ported, 0 FAIL); `gamecore/wave2/{ui,loop,vehicle,world}/test.sh` PASS (ui evidence 1558/1558
differentials, loop 3168/3197 = the KFAIL entity_spawn_init only, vehicle 3417/3417, world
1215/1215); `gamecore/boot/test.sh` PASS; race / physics test.sh PASS.

Open: the attract run's next own stubs (field 602: 0x800F6AB8 props_render, 0x800BB9B0);
the pak_manager no_catchup call has no reaching state; `oracle_race.c` / battle harness have
no C-side watchdog (own interpreter copies).
