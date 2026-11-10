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
