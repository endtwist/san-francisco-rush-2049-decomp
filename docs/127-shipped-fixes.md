# 127 — fix lane S: the shipped-port findings fixed, the shipped check on by default

Scope: the 79 credited functions that production did not run as credited (docs/126 sec. 2), with the fixes the owner
approved on 2026-11-15, plus three tool fixes (the shim list, the shipped check as a default, a safe hwonly scan).
Branch: main + cleanup lanes C1 (docs/122), C2 (docs/123) and the shipped-port audit (docs/126), merged first.

## 1. Result

| | before (docs/126, shipped check applied) | after (this branch, shipped check on by default) |
|---|---|---|
| shipped-check findings to decide | 79 (61 MISSING, 18 OTHER_IMPL) + 14 reviewed | **0** + the same 14 reviewed (8 inside, 6 wrapper) |
| live done (`reachmap.py report`) | 1563 of 1664 (1642 without the check) | **1663 of 1664 (99.9 %)**: V3 1390 (109 with HWONLY rows), NOMUT 120, REPLACED 139, EMPTY 7, NOOUT 7 |
| not done | | 1: track_render_process 0x800A377C V1 (lane C4, docs/125 sec. 6; not in this scope) |

Of the 79: **63 registered** (the 60 of docs/126 sec. 2.1, plus lane C1's func_800CC50C and func_800CCE5C and
__osContRamWrite, which the same rule admits), **15 reclassed REPLACED** (the 14 boot-layer cases and
osPiSetDeviceTiming), **3 aligned** in the apps (the gcb_init hand ports), **1 port bug fixed** (sign_extend_call).
Nothing was uncredited: no port, once live, broke a gate or disagreed with the ROM, so `unshipped.tsv` gained no row.
Classes of the 63 admitted ports after the run: 49 V3, 12 NOMUT, 1 EMPTY, 1 REPLACED (__osContRamWrite) — the same
levels their evidence rows had, now for code production runs.

Against the merged tree's own (unchecked) report, 1655 -> 1663: the 14 boot-layer rows and osPiSetDeviceTiming move
NOMUT/V3 -> REPLACED (still done), and 8 functions of the merged lanes C1/C2 reach V3 in the evidence rebuild
(playgame_state_change, func_800DA2C0, control_settings, mode_select_handler, attract_or_transition, debug_collision,
func_80100B8C, func_80105480; their work, docs/122 / docs/123).

## 2. Registered: validated ports that merge.py kept out (docs/126 sec. 2.1)

**Mechanism.** `tools/port/merge.py` kept a wave-2 port out of `registry_prod.c` when its batch STATUS.md said
UNTESTED / UNTESTABLE / NO-SOURCE. That verdict comes from each batch's first-stage dump oracle, which never reached
these ports. The shared evidence oracle (`tools/port/report.py` -> `tools/coverage/data/evidence.tsv`) had since
validated them on the batch's own C file. merge.py now reads `evidence.tsv` and **admits** such a port when its
row is PASS at V1 or above, or EMPTY (`tools/port/empty.py`: the ROM body is `jr ra`, the C body is empty). KFAIL /
FAIL, `known_failures.txt` and `holdback.txt` are never overridden. Every admission is a `merge.log` line
(`admit <part> <addr> <name>: STATUS.md UNTESTED, evidence.tsv <part> PASS <level>`), and the summary line counts
them. The STATUS.md files stay generated output; nothing is hand-edited.

Lane C1 (docs/122) had registered three ports by hand-editing their STATUS.md rows (func_800CCE5C wave2/ui,
func_800C8918 and func_800CC50C wave2/loop). Those edits are reverted to the generated rows: the three are now
admitted by the same rule, from their PASS evidence rows. One mechanism for all of them.

**Admitted: 63 ports** (merge.log of the final tree):

- the 60 of docs/126 sec. 2.1: wave2/musyx 54 (41 V3, 12 NOMUT, func_8001E0D4 EMPTY), wave2/vehicle AdjustSpeed
  0x800A2680, drone_set_catchup 0x800A2990, stat_race_start 0x800FE080, wave2/world draw_ui_element 0x800C7110,
  wave2/loop func_800C8918 0x800C8918, wave2/ui menu_back 0x800CBE08;
- __osContRamWrite 0x8000F680 (wave2/musyx V3). It is registered, but the boot layer's boot_pfs.c entry runs in
  front of it, so it is classed REPLACED (sec. 3);
- func_800CC50C 0x800CC50C (wave2/loop) and func_800CCE5C 0x800CCE5C (wave2/ui), lane C1's two.

**Production runs them.** `tools/gate/shipped.sh` on the final tree lists every one of the 63 addresses as
dispatched to the `registry` tier (`generated registry (registry_prod.c)`) in both the runner and the app, except
0x8000F680 (boot_pfs.c hand entry, sec. 3). Lane C1 reported menu_back and func_80014140 as credited but not run:
both are dispatched now, so the shipped check no longer lists them.

**Gates with them live.** Every gate in sec. 8 ran with the 63 ports in the production registry. None failed, none
disagreed with the ROM, so none went to `unshipped.tsv`. No port bug was found among them.

## 3. Reclassed REPLACED: the boot layer runs in front (docs/126 sec. 2.3)

On the boot path (runner and app), `boot_install()` registers the boot OS / libultra / pak replacements as hand
entries, so the credited shim (13 rows) or registry port (__osContRamWrite) never runs. Under the docs/056 REPLACED
rule, these are runtime-library functions the app replaces; each row names its host replacement and the gate that
runs it.

`tools/port/replaced.py` has a new `how` = **boot**: an address that production's dispatch table
(`tools/coverage/data/shipped_ports.tsv`, written by `tools/gate/shipped.sh` from the running runner and app)
resolves, in every list, to an entry of `boot_os.c boot_os_entries`, `boot_libultra.c boot_libultra_entries` or
`boot_pfs.c boot_pfs_entries`, while a `pp_shim_table` entry or an evidenced registry port exists for the same
address. The boot file is the replacement; its gate is the existing per-file gate (modes for boot_os.c /
boot_libultra.c, pak for boot_pfs.c). `tools/coverage/reachmap.py` checks a boot row first, so it beats the shim and
report credit of code that does not run; `tools/coverage/shipped.py` checks the row (file exists and names the
address or name, gate script exists).

| addr | inventory name | runs (boot entry) | replacement | gate |
|---|---|---|---|---|
| 0x80007080 | osStartThread | osStartThread | boot_os.c | modes |
| 0x800071D0 | osSetGlobalIntMask | osSetIntMask | boot_os.c | modes |
| 0x80007270 | osRecvMesg | osRecvMesg | boot_os.c | modes |
| 0x80007440 | osSendMesg | osJamMesg | boot_os.c | modes |
| 0x800075E0 | osJamMesg | osSendMesg | boot_os.c | modes |
| 0x80008630 | __osPiRawStartDma | osPiStartDma | boot_os.c | modes |
| 0x80009450 | __osContBuildPacket | osContInit | boot_libultra.c | modes |
| 0x80009F20 | osMotorInit | __osMotorAccess | boot_pfs.c | pak |
| 0x8000A194 | osMotorStart | osMotorInit | boot_pfs.c | pak |
| 0x8000A520 | osPfsDeleteFile | osPfsFileState | boot_pfs.c | pak |
| 0x8000BD90 | osPfsChecker_full | osStopThread | boot_os.c | modes |
| 0x8000C4B0 | __osDisableInt | __osDisableInt | boot_os.c | modes |
| 0x8000C520 | __osRestoreInt | __osRestoreInt | boot_os.c | modes |
| 0x8000F680 | __osContRamWrite | __osContRamWrite | boot_pfs.c | pak |

(The inventory names are partly scrambled, docs/060 / docs/111; the address is what counts.)
Before: 13 NOMUT (SHIM) + 1 V3 (report:wave2/musyx). After: 14 REPLACED (boot). No other row changed `how`.

## 4. The Mac and Windows apps dispatch what the runner dispatches (docs/126 sec. 2.5)

`gcb_init()` (Rush2049-Mac/Sources/GameCoreBridge/gcb.c) installed three hand ports of its own on every path:
0x800AC9BC trk_grid_descend, 0x800AD4C8 trk_edge_near, 0x800E681C in_car_controls. On the boot path
(RUSH_BOOT=1, the apps' default) they are now skipped, as gcb_init already skipped the RSP task hook and the
sound-command attach. The app then runs the credited ports: func_800AC9BC and func_800E681C from the merged
registry, race_frame_edge_near from load10_adapters.c. The snapshot path (RUSH_VENUE quick start, RUSH_SELFTEST)
keeps them. The Windows app has no adapters of its own (Rush2049-Win/src registers nothing); it compiles the same
gcb.c and sets RUSH_BOOT=1 before gcb_init (game.c), so it follows. Check: `shipped.sh` reports the runner and app
lists identical at all three addresses (`same` = yes in `shipped_ports.tsv`); app selftest ALL PASS.

## 5. sign_extend_call 0x8008E398: port bug fixed, the boot substitute removed (docs/126 sec. 2.4)

**Bug.** ROM 0x8008E398 is `addiu sp,-0x18 / sll a2,a2,16 / sw ra / sra t6,a2,16 / jal 0x8008E26C / move a2,t6 /
lw ra / addiu sp,+0x18 / jr ra`: it returns 0x8008E26C's v0 untouched. Its callers store that v0 as a text-object
handle (the main-menu row set-up, the mode and players screens, the car-select set-up). The decomp types it void,
so the generated port returned 0, and the boot layer ran its own substitute (`boot_menu.c` object_create_s16,
registered in `g_boot_hand`). The credit (NOMUT, report:wave1) was for code that did not run.

**Fix.** Override `gamecore/ported/overrides/sign_extend_call.c` returns the callee's v0, registry ret `'i'`
(gen/sources.mk, gen/registry.c, gen/manifest.json as gen_all.py writes an override; the pointer_offset_wrapper
precedent of docs/080). The substitute `fe_object_create_s16` / `fe_8008E398` is deleted from boot_menu.c and
boot_adapters.c, so production dispatches the registry override (shipped.sh: `registry sign_extend_call`).

**Tests that fail before and pass after** (return value compared):
- wave-1 oracle, `gamecore/ported/test/cases_gate_cS.txt`: 6 designed direct lines with the main menu's arguments on
  the emulator's main-menu states (c1.bin, menu_dl_main.bin).
  Before (the generated body, built into a copy of the tree with ret 'i' so the return is compared): FAIL 2/6, the
  four menu_dl_main lines `ret DIFFERENT` (memory identical). After: PASS 6/6. In the full ported suite the override is
  PASS 34/34 (all wave-1 lines of sign_extend_call, return compared).
- boot oracle: the 12 `obj_create16` lines of `gamecore/boot/test/cases_boot.txt` now call the override
  (oracle_boot.c links `ported/overrides/sign_extend_call.c`). Before (the generated body as the 'v' registry entry
  hands it back, r.i = 0): FAIL 6/10 identical, 4 return-value differences (ROM 0x12, C 0). After: VALIDATED 10/10
  (2 lines INVALID: the ROM itself faults on that state, as before).

Level: NOMUT, report:wave1, now on the running code: PASS 34/34 differentials, 4 contexts, 100 % branch outcomes (the
function has no conditional branch), mutgate: 5 of 5 lines executed, 0 mutable sites (tools/port/mutate.py's operators find none in the single call),
re-measured on the override and archived in
tools/port/data/mutation/wave1.json. The boot mutation list (`mutate_boot.py`) no longer names the deleted substitute.

Also fixed on the way: `gamecore/boot/test/oracle_stubs.c` lacked `boot_overlay_add_from` (added by docs/126), so the
boot oracle did not link and the boot suite failed on the merged tree.

## 6. osPiSetDeviceTiming 0x8000DDA0 and the shim list (docs/126 sec. 2.2)

`reachmap.py`'s `SHIMS` took every 0x8… literal in shims.c; 0x8000DDA0 appears there only in a comment. `SHIMS` now
reads the `pp_shim_table` block only (the same set production's `pp_shim_lookup` searches). No other credited
address depended on a comment (checked: the only literals outside the table are 0x80000000, 0x8000DDA0, 0x8000DF08,
and only 0x8000DDA0 is an inventory function). 0x8000DDA0 is the PI manager's DMA routine; production replaces the
PI manager in boot_os.c (osCreatePiManager stores 0x8000DDA0 into the manager record, boot_os.c:812, and implements
what it does). replaced.py classes it REPLACED `direct` (boot_os.c, gate modes). Before: NOMUT (SHIM). After:
REPLACED.

## 7. The shipped check is the default

- `reachmap.py report` applies `data/shipped.tsv` (tools/gate/shipped.sh output) **by default**; `--no-shipped`
  skips it (exploration only, printed as such); `--shipped FILE` reads another findings file. A missing
  shipped.tsv is an error.
- Every non-REVIEWED finding whose function would otherwise count as done is reclassified UNPORTED, and **report
  exits 1** after writing its outputs, listing each one.
- No flip-flop: levels.tsv has a new last column `credit_before_shipped` (`CLASS|source` the finding took away, `-`
  otherwise). `shipped.py` re-checks that credit, so a finding stays until production runs the credited code, rather
  than vanishing after one report run (it would otherwise see UNPORTED and drop the finding).
- `tools/gate/shipped.sh` is in the gate list (docs/070, README).
- Pipeline order: `shipped.sh` needs only the build; run it after replaced.py and before report. When report or
  replaced.py changed a class (e.g. a new REPLACED row), re-run `shipped.py` on the saved lists
  (`--ports run=$GC_BUILD_DIR/shipped/ports_run.tsv --ports app=$GC_BUILD_DIR/shipped/ports_app.tsv`, the
  files shipped.sh printed) and report once more; the result is stable.

## 8. `hwonly.py scan` refuses a partial build dir

`scan` rewrote hwonly.tsv from the uncovered-branch lists in the build dir, so a build dir that had not run, say,
wave2/musyx silently deleted every mechanical musyx row (three lanes hit this). It now maps every mechanical row to
its part (the function's evidence.tsv part; fe10 for the rest) and, when the build dir has no uncovered-branch list
for a part that has rows (wave1 `ported/branches_unexecuted.txt`, wave2/<b> `wave2-<b>/*/evidence/…`, fe10
`fe10-test/branches_unexecuted.txt` + `logs/frontend.log`), prints which parts and how many rows, and exits 2 with
hwonly.tsv untouched. `written` rows were already kept. Checked on an empty build dir: refused, file unchanged.

## 9. Gates (final tree)

| gate | result |
|---|---|
| `GC_BUILD_DIR=/tmp/cS-build W2_EV_JOBS=8 bash gamecore/run_all.sh` | **21 pass, 0 fail**, 2 skip (ai: no test.sh; track: legacy /tmp dumps) |
| `make -C gamecore/ported regcheck` | 1525 registry entries, 250 hand entries, **0 errors** |
| `hwonly.py scan --gcb /tmp/cS-build` | 845 rows in 133 functions (written 243); see below |
| `reachmap.py evidence` + lane_evidence + replaced + report | done **1663/1664**, report exit 0 (0 shipped findings) |
| `tools/gate/shipped.sh` | **PASS**: 1663 live done functions checked, 0 non-reviewed findings; runner and app 1925 addresses each |
| `tools/playable/playthru_gate.sh` | **PASS 6/6** |
| `tools/playable/run --modes` | **PASS** (11 modes, 0 stubs) |
| `tools/gate/no_rom.sh --strict` | **PASS** (51833 cartridge accesses, all named resources, 0 ROM opens) |
| `tools/gate/pak.sh` | **PASS** |
| `tools/gate/app_selftest.sh` | **ALL PASS** |
| `tools/sbs/gate.sh` (side by side) | FAIL as known: frames 0..472 clean, **first divergence 473** (not earlier) |

The production gates ran on the tree after the C1 / main merges and the STATUS.md fold (production code identical to
the final commit; the later changes are tools, test scripts, data and docs).

**hwonly.tsv.** Two more silent-deletion causes were found while running the scan here, both now refused (sec. 8):
(1) `gamecore/frontend/test.sh` filtered the fe10 oracle's `COVER` lines out of the suite log, so a scan of a
run_all build dir had no fe10 function addresses and dropped all 83 fe10 rows; the suite log now keeps them, and a
log without COVER lines counts as no fe10 coverage. (2) Without `SFRush2049-decomp/data/rom_symbols.json` (a
gitignored checkout, missing in a fresh worktree) every overlay function has no size; the scan now refuses. With
both fixed, the scan's changes are: 36 `written` rows of 0x80100E58 / 0x80102F30 are now mechanical `fpe` / `arm`
rows (the same outcomes, now that the fe10 list reaches them), and new mechanical rows for 0x800D816C (6) and
0x80104704 (4). No row was lost.

## 10. Files

- `tools/port/merge.py` — evidence admission (`evidence_admits`, `admit` log lines)
- `gamecore/wave2/loop/STATUS.md`, `gamecore/wave2/ui/STATUS.md` — lane C1's hand edits reverted to the generated rows
- `Rush2049-Mac/Sources/GameCoreBridge/gcb.c` — the three app hand ports only off the boot path
- `gamecore/ported/overrides/sign_extend_call.c` (new), `gamecore/ported/gen/{sources.mk,registry.c,manifest.json}`,
  `gamecore/ported/STATUS.md`, `gamecore/ported/test/cases_gate_cS.txt` (new)
- `gamecore/boot/boot_menu.c`, `boot_adapters.c` — substitute removed; `gamecore/boot/test/{oracle_boot.c,oracle_stubs.c,mutate_boot.py}`, `gamecore/boot/test.sh`
- `tools/coverage/reachmap.py` — SHIMS from the table, boot REPLACED first, shipped check default, exit 1, `credit_before_shipped`
- `tools/coverage/shipped.py` — re-checks `credit_before_shipped`, accepts `how` = boot
- `tools/port/replaced.py` — `how` = boot
- `tools/port/hwonly.py` — scan refuses a build dir without a part's coverage / without the symbol table
- `gamecore/frontend/test.sh` — keeps the fe10 COVER lines in the suite log
- data: `tools/coverage/data/{evidence.tsv,levels.tsv,gaps.tsv,reachmap.*,shipped.tsv,shipped_ports.tsv,dispatch.tsv,lane_evidence.tsv,...}`,
  `tools/port/data/{replaced.tsv,hwonly.tsv,mutation/wave1.json}`
- docs: this file, docs/070 (pipeline + gate list), docs/056 (owner decision note), README (status, gates)
