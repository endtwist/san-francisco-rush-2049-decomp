# 126 — Shipped-port audit gate

Owner rule (docs/056 sec. 9, `tools/coverage/data/unshipped.tsv`): a port that production does not run is never
credited. Until now nothing checked it mechanically. The done count (`tools/coverage/reachmap.py report`) credits
ports from oracle evidence (`evidence.tsv`) and lane documents (`lane_evidence.py`). Its only view of production was
`data/dispatch.tsv`, from `make -C gamecore/ported regcheck`, which sees the merged registry and the hand lanes. It
does not see `boot_install()`, the fe10 `*_validated` lists as the boot path installs them, the overlay wrappers,
or the Mac bridge's own adapters. Two cleanup lanes then found credited ports that production never ran (the four
fe10_ptpak ports and drone_set_catchup). This gate reads the dispatch table from the production programs themselves
and checks every live done function against it.

## 1. Method

### 1.1 What production can dispatch: `boot_list_ports()`

`pp_call(addr)` resolves through `pp_lookup()` (gamecore/ported/rt/pp_registry.c): the hand table first, then the
merged registry (`registry_prod.c`, tools/port/merge.py). On a miss it calls the production `pp_unported_call`
(shims/pp_shim_fallback.c), which tries the shim table `pp_shim_table` before the loud stub. The hand table is
built at run time, and every write to it goes through `pp_hand_add` / `pp_hand_add_list`
(gamecore/ported/hand/hand_adapters.c). These are all the production registration paths found in the code:

| path | where | what |
|---|---|---|
| `pp_hand_install()` built-ins | ported/hand/hand_adapters.c | the 13 race hand ports |
| hand lanes (auto-discovered) | ported/hand/<key>_adapters.c via the generated `pp_hand_discovered_register()` | battle, crash10, fe10 (incl. the fe10 group lists), load10, physai, playthru (`fe10_*_validated`), race, raceframe, render, snapfree, audio |
| `boot_install()` | gamecore/boot/boot_adapters.c | `g_boot_hand`, `boot_inflate_entries`, `boot_libultra_entries`, `boot_os_entries`, `boot_pfs_entries()` |
| `boot_overlay_install()` | gamecore/boot/boot_overlay.c | wraps every overlay-range hand or registry entry: image A (origin `'A'`) or image B |
| `boot_frontend_install()` | gamecore/boot/boot_frontend.c | `boot_frontend_entries` as image-A ports |
| `boot_online_install()` | gamecore/boot/boot_online.c | only with `--online` / RUSH_ONLINE (NEW, not the reference version): not production |
| `gcb_init()` | Rush2049-Mac/Sources/GameCoreBridge/gcb.c | the app's adapters (`mine[]`, `rdl_hud_vararg_ports()`); `hi_sp_task` and `gc_sound_cmd_attach` only off the boot path |
| temporary tables | gcb.c `frame_sync`, render/rdl_live.c | a wrapper of an existing entry, prepended for one call and then restored |
| shim tier | ported/shims/shims.c `pp_shim_table` | reached only when no port matches |

Test and tool programs (gate/walls_rom.c, gate/crash_compare.c, render/rdl_frame_oracle.c, audio/native, oracles)
also register entries, but they are not production.

Changes:
- `hand_adapters.c` now records where each hand entry came from. `pp_hand_add_list_from(src, list)` stores a label;
  without one it stores the return address of the registering call, which is symbolized with `dladdr`.
  `pp_hand_source()` reads the record back. The generated `hand_discovered.c` labels every lane with its adapter
  file (ported/Makefile). `boot_install()` labels its five lists. The overlay wrapper records a source for image A
  and image B separately.
- `boot_list_ports(FILE*)` (boot_overlay.c, declared in boot.h) writes one TSV row for every ROM address that
  `pp_lookup` (or the shim tier) resolves to C. Columns: `addr image name origin tier source shadows`. `image` is
  `main`, or `A` / `B` for an overlay wrapper (one row per image that has a port). `tier` is `hand`, `registry` or
  `shim`. `shadows` names the registry entry that a hand entry hides.
- `tools/playable/run --list-ports FILE` writes the table after the run ends, so it covers `boot_install` and
  anything registered later. This is the headless runner, which uses the apps' boot path (`boot_run`).
- `gcb_list_ports(path)` (gcb.c) runs the app's default configuration: RUSH_BOOT=1 as GameCore.swift sets it,
  `gcb_init()`, then `boot_install()` as `boot_run` does. `tools/gate/standalone_app.sh --list-ports FILE`
  calls it. It is built from the same libgamecore_app.a and gcb.c as the app. The Windows app shares gcb.c.

The two tables differ at 9 addresses, all from `gcb_init`. sinf and cosf move from the shim tier to gcb adapters.
Seven game addresses get gcb adapters: four are wrappers and three are different hand ports (sec. 2).

### 1.2 The check: `tools/coverage/shipped.py`

Input: the ports lists (`--ports run=… --ports app=…`) and `data/levels.tsv` (the report's class and level
source for every function). The tool checks every live done function (dead `-`, class V3 / NOMUT / NOOUT /
EMPTY / REPLACED):

- **V3, NOMUT, NOOUT, EMPTY:** the address must be dispatched in every list at the function's image. The image is
  `main` for static / game, `A` for ovl1 and `B` for ovl2. If it is not, the finding is **MISSING** (production
  runs the loud stub). EMPTY follows docs/056 sec. 9, "C body of the registered port": the empty port must be
  registered, because the loud stub is not the ROM's `jr ra`.
- The code that runs must be the credited implementation, otherwise the finding is **OTHER_IMPL**:
  - `report:<part>`: the registry entry of that part and name, with no hand entry in front of it (checked
    against the merge manifest);
  - `lane:` / `hand_empty.tsv`: a hand entry;
  - `SHIM`: the shim tier.
  All lists must also run the same implementation.
- **REPLACED:** the replaced.tsv row must hold up, otherwise the finding is **BAD_REPLACED**. For direct / doc
  rows, the replacement file exists and names the address or the name. For via rows, every routine named is
  itself a REPLACED row. Native rows are libgcc and need no file. The gate script must exist (modes →
  tools/playable/run, pak → tools/gate/pak.sh, selftest, run_all, keys, norom). Whether production dispatches the
  address is not checked, because a replaced routine can be internal to a replaced library call. For the record:
  74 direct rows are dispatched; 14 direct, 12 doc, 22 via and 17 native rows are not.
- **Reviewed exceptions** are rows in `data/shipped_review.tsv`, checked on every run. `inside` means the code
  runs only inside another port (an IPA helper that the container's C calls directly, or a ROM tail); the
  container must be dispatched in every list. `wrapper` means a host wrapper calls the credited port unchanged in
  the default configuration; every list must run either the credited port or exactly that wrapper. Rows the
  review covers are written as REVIEWED_INSIDE / REVIEWED_WRAPPER and do not fail the gate. A failing or stale
  review row is BAD_REVIEW.

Output: `data/shipped.tsv` and `data/shipped_ports.tsv`. `data/shipped.tsv` has one row per finding, with the
dispatch per list, the ports for that address found in the source tree, and the evidence row's `dispatch` column.
`data/shipped_ports.tsv` is the production table, with one column per list and `same` yes/no. The tool exits 1
on any finding that is not REVIEWED.

### 1.3 Gate and report wiring

- `tools/gate/shipped.sh [--no-app] [--resources DIR] [--levels FILE]` builds the runner
  (`$GC_BUILD_DIR`, default /tmp/shipped-build) and the app library (`$GC_BUILD_DIR-app`), writes both lists, and
  runs shipped.py. Resources come from `--resources`, else `$RUSH_RESOURCES`, else `$GC_BUILD_DIR/resources`
  (made from the ROM by tools/playable/make_resources.py).
- `reachmap.py report --shipped [FILE]` is a separate, opt-in step. With the flag, every non-REVIEWED finding in
  `data/shipped.tsv` (or FILE) whose class is done is reclassified UNPORTED, with the source
  `shipped.tsv: FINDING reason`. This is applied after the unshipped.tsv rule in `ev_class`. Without the flag the
  report is byte-for-byte what it was. Current effect: done 1642 → 1563 on a freshly regenerated report.

## 2. Results (branch at main 592d774, merged)

The gate checked 1637 live done functions, using the committed levels.tsv. That file is stale: a regenerated
report gives 1642, and the findings are the same on both. It found 79 findings to decide (61 MISSING, 18
OTHER_IMPL) and 14 reviewed ones. No REPLACED row failed.

Method check: on 62d4558, before the lane C4 merge, the gate also listed track_data_decompress 0x800A1F18,
save_settings 0x800DE20C, func_800CD104 and func_800CC040 as MISSING. All four are dispatched on 592d774
(playthru_adapters.c). It still lists drone_set_catchup. It also catches cases that `dispatch.tsv` cannot
show: sign_extend_call (boot_install) and the app-only adapters. For the 60 report-credited rows, the evidence
row's own `dispatch` column already said `not-in-production`; the report never read that column.

### 2.1 MISSING: validated report ports that merge.py keeps out (60)

Each of these has a PASS evidence row at V3 / NOMUT on the batch's own C file (`dispatch` not-in-production).
func_8001E0D4 is EMPTY with an UNTESTED row. tools/port/merge.py excludes them only because the batch's
STATUS.md still says UNTESTED, a verdict from the first-stage dump oracle that never reached them. The C file is
already in the merge input, so production runs the loud stub only because the merge reads the old verdict.

**Fix: register it.** Promote them into registry_prod.c: have merge.py admit a port whose evidence row is PASS at
V1 or above, or update the batch STATUS.md verdicts. The alternative is the func_800CCE5C precedent (unshipped.tsv:
uncredit until the batch's own test.sh shows PASS). That applies to any of these whose batch oracle cannot run
the designed lines.

- wave2/vehicle: AdjustSpeed 0x800A2680, drone_set_catchup 0x800A2990, stat_race_start 0x800FE080 (V3)
- wave2/world: draw_ui_element 0x800C7110 (V3, override wave2/world/overrides/draw_ui_element.c)
- wave2/loop: func_800C8918 0x800C8918 (V3)
- wave2/ui: menu_back 0x800CBE08 (V3)
- wave2/musyx, 54 functions (41 V3, 12 NOMUT, 1 EMPTY): 0x80094A54 audio_channel_priority, 0x80004A10
  inflate_io_wait, 0x800108E0, 0x800109C0, 0x80010D3C (NOMUT), 0x80014140 (override), 0x80014434 (NOMUT), 0x800144F0,
  0x80014C18, 0x80014C40, 0x80014C60, 0x80014D30, 0x80014EBC, 0x80014EE8, 0x80015720, 0x800158D8, 0x80015A0C,
  0x80015C0C, 0x800161A0, 0x80016EE0, 0x80016F58, 0x800177EC (NOMUT), 0x80017824 (NOMUT), 0x80018FA4 (NOMUT),
  0x8001906C (NOMUT), 0x80019144 (NOMUT), 0x80019370 (NOMUT), 0x80019490, 0x80019AA8, 0x80019BE4, 0x80019C8C,
  0x80019F48, 0x8001B744 (NOMUT), 0x8001CC9C (NOMUT), 0x8001CCC0 (NOMUT), 0x8001CCDC, 0x8001D084, 0x8001D4CC (NOMUT),
  0x8001D944, 0x8001DA74, 0x8001E0D4 (EMPTY; override, evidence UNTESTED), 0x8001E940, 0x800206AC, 0x80020DA8,
  0x800215A8, 0x8002165C, 0x80021700, 0x80021F68, 0x80022324, 0x80023754, 0x80023AD4, 0x80023B50, 0x80024BF0,
  0x80024C9C

### 2.2 MISSING: a SHIM credit with no shim (1)

- osPiSetDeviceTiming 0x8000DDA0 (NOMUT, SHIM). reachmap's `SHIMS` takes every 0x8… literal in shims.c, and this
  address appears only in a comment (shims.c:291). There is no shim and no port. The routine is the PI manager's
  DMA routine, and production replaces the PI manager in boot_os.c (osCreatePiManager entry; boot_os.c:812 stores
  the address, :830 describes it). **Fix: uncredit the SHIM claim.** Build `SHIMS` from the `pp_shim_table` block
  only. The function can then become REPLACED through tools/port/replaced.py (boot_os.c names the address, gate
  modes) if the owner accepts that.

### 2.3 OTHER_IMPL: the boot layer runs in front of a credited shim or port (14)

On the boot path (runner and app), `boot_install` registers the boot OS / libultra / pak replacements, so the
credited shim or registry port never runs. The shim runs only in the non-boot tools. **Fix: uncredit the SHIM /
report credit and class the rows REPLACED.** The replacement is the boot file named below; the gate is modes, or
pak for boot_pfs.c, as for their 28 boot_pfs siblings. reachmap would need to stop crediting SHIM where a boot
entry is in front of the shim. The inventory names are partly scrambled (docs/060, docs/111), which is why the
running entry's name differs at some addresses.

| addr | credited | runs (source) |
|---|---|---|
| 0x80007080 | osStartThread SHIM NOMUT | osStartThread (boot_os.c) |
| 0x800071D0 | osSetGlobalIntMask SHIM NOMUT | osSetIntMask (boot_os.c) |
| 0x80007270 | osRecvMesg SHIM NOMUT | osRecvMesg (boot_os.c) |
| 0x80007440 | osSendMesg SHIM NOMUT | osJamMesg (boot_os.c) |
| 0x800075E0 | osJamMesg SHIM NOMUT | osSendMesg (boot_os.c) |
| 0x80008630 | __osPiRawStartDma SHIM NOMUT | osPiStartDma (boot_os.c) |
| 0x80009450 | __osContBuildPacket SHIM NOMUT | osContInit (boot_libultra.c) |
| 0x80009F20 | osMotorInit SHIM NOMUT | __osMotorAccess (boot_pfs.c) |
| 0x8000A194 | osMotorStart SHIM NOMUT | osMotorInit (boot_pfs.c) |
| 0x8000A520 | osPfsDeleteFile SHIM NOMUT | osPfsFileState (boot_pfs.c) |
| 0x8000BD90 | osPfsChecker_full SHIM NOMUT | osStopThread (boot_os.c) |
| 0x8000C4B0 | __osDisableInt SHIM NOMUT | __osDisableInt (boot_os.c) |
| 0x8000C520 | __osRestoreInt SHIM NOMUT | __osRestoreInt (boot_os.c) |
| 0x8000F680 | __osContRamWrite V3 report:wave2/musyx | __osContRamWrite (boot_pfs.c); the alternative is to drop it from `boot_pfs_entries` so the V3 port runs |

### 2.4 OTHER_IMPL: sign_extend_call 0x8008E398 (1)

The credit is NOMUT for the wave1 generated port. Production (boot_install, `g_boot_hand`) runs boot_menu.c's
`object_create_s16`, because the generated port is declared `'v'` and drops the return value that the menu row
set-up stores (boot_menu.c:494, docs/072 sec. 7). The running port has only a LANE claim (docs/072, no level).
**Fix: uncredit it** (unshipped.tsv) until object_create_s16 has its own level evidence.

### 2.5 OTHER_IMPL: the app runs a different hand port than the runner (3)

`gcb_init` adds gcb.c adapters that the headless runner does not have, and the app runs them on its default
boot path:

| addr | credited (runs in the runner) | app runs |
|---|---|---|
| 0x800AC9BC | func_800AC9BC V3 report:wave1 | trk_grid_descend(hand) (gamecore/track, "validated PAIR") |
| 0x800AD4C8 | race_frame_edge_near V3 lane docs/106 (load10_adapters.c) | trk_edge_near(hand) (gamecore/track) |
| 0x800E681C | func_800E681C V3 report:wave1 | in_car_controls(hand) (gamecore/input, 547/547 frames, docs/023) |

**Fix: register it.** Make the app run the credited port on the boot path: skip `hi_grid`, `hi_edge` and
`hi_car_controls` in `gcb_init` when RUSH_BOOT=1, as it already does for `hi_sp_task` and the sound-command
attach. Then the app and the runner dispatch the same thing. Otherwise, uncredit these three for the app.

### 2.6 Reviewed, not failing (14; data/shipped_review.tsv)

- inside (8): seven battle PRIVATE / IPA helpers that hand ports call directly. 0x8038A95C is called from
  0x8038AA8C player_hud; 0x8038D200, 0x8038D328, 0x8038D498, 0x8038DA78 and 0x8038E088 from 0x8038E114
  weapons_update; 0x8038F938 from 0x8038FCE0 battle_frame. The eighth is highscore_entry_anim 0x80104A58, the
  ROM tail of 0x80104704 (docs/105). All the containers are dispatched in both lists.
- wrapper (6): the app's gcb.c wrappers that call the credited code unchanged by default. They are
  car_update(guard) 0x800E56F8, route_next(watchdog) 0x800B9338, car_pre_phase(hand) 0x800E32CC and
  car_integrate(hand) 0x800D0424 (both delegate unless GCB_STEP_HANDPHYS is set), and sinf / cosf
  0x80008730 / 0x800088F0, which call the same gc_rom_sinf / gc_rom_cosf as the shim.

## 3. Running it

```
GC_BUILD_DIR=/tmp/shipped-build tools/gate/shipped.sh --resources DIR     # both lists, exit 1 on findings
tools/gate/shipped.sh --no-app                                             # runner only
python3 tools/coverage/shipped.py --ports run=A.tsv --ports app=B.tsv [--levels FILE]   # compare saved lists
python3 tools/coverage/reachmap.py report --shipped                       # opt-in: uncredit the findings
```

A fresh worktree has no resources folder. Use `--resources` with an existing one (for example the main
checkout's build dir), or set `$GC_ROM` so that make_resources.py can extract one.
