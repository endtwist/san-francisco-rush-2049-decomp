# 125 — cleanup lane C4: pak / settings hand ports, the pause menu, the HUD panels

Scope (6 functions, docs/117 sec. 6): track_process_main 0x800A2D4C, draw_speedometer 0x800C7818 (both UNTESTED,
no production port), track_render_process 0x800A377C, replay_save_prompt 0x800DABDC, func_80105EA8 0x80105EA8,
func_80109468 0x80109468 (V1). Rules: docs/056 sec. 9 and the owner decisions appended to it (exclusions only as
`written` rows of the approved classes; no thread-only outcome excluded), docs/080 levels.

## 1. Result

| | at the lane start (main 62d4558) | after |
|---|---|---|
| scope (6) done | 0 | **5 V3** (2 new hand ports registered in production, sec. 2) |
| scope not done | 6 (UNTESTED 2, V1 4) | **1**: track_render_process V1 (sec. 6) |
| live inventory done (`reachmap.py report`) | 1632 of 1664 | **1637** of 1664 (V3 1366, 100 with HWONLY rows) |

No other function changed class (`levels.tsv` compared before / after the regeneration of wave1, wave2/ui, wave2/world).
Also fixed on the way (sec. 3): four lane-H pak ports that were credited V3 but never registered in production, and a
port bug in one of them.

## 2. Hand ports registered in production (fe10 oracle, `gamecore/frontend/fe10_ptpak.c`)

1:1 from the ROM disassembly (`tools/playable/mdis.py`), every ROM store and call in ROM order, registered through
`fe10_ptpak_validated` (`hand_playthru_register()`); fe10 oracle targets `tpm` / `dsp` (`test/fe10_t_ptpak.inc`),
designed cases `test/gen_cases_fe10_c4.py`; mutation `mutate_fe10.py --funcs/--targets`, every mutant (no sampling).

| function | addr | oracle target | differentials | branch outcomes | mutation | level |
|---|---|---|---|---|---|---|
| `track_process_main` | 0x800A2D4C | tpm | 118/118 | 52/52 | 321/333 = 96.4% (1 equivalent by object) | V3 |
| `draw_speedometer` | 0x800C7818 | dsp | 96/96 | 81/81 (1 constant-trip row) | 153/153 = 100% | V3 |

What they are (from the code; both inventory names are historical and kept):

- **0x800A2D4C = the Controller Pak note open / create** (o32: controller, name, extension, size, company / game code in
  the caller's sp+0x10 / +0x14; frame 0x118). Under the pak lock queue 0x801497D0 it converts name / extension to pak
  font codes (0x800A150C), calls osPfsAllocateFile until it succeeds (an error -> the record's error code 0x800A1E94,
  unlock, the error callback *0x80144008 with the retry byte, re-lock; "note exists" with retry: the slot of the same
  name / ext / codes is found and its open handle deleted, 0x800A2680; class 6 refuses the retry), then osPfsFreeBlocks,
  osPfsFileState until it returns a size, takes a node of the free list 0x801460E0, fills the note object (controller,
  note, size, pages, the image 0x800974EC with the dirty bitmap set), links it (0x800A2D0C) and returns it.
- **0x800C7818 = the player / settings note check and repair** (implicit interface, `800C7818 fp,sp+4`: handle in fp,
  repair flag in the caller's outgoing word sp+4; s0..s7 used unsaved). Version byte +0xC must be 0x10 (repair: the note
  is deleted); every block's stored checksum (0x800B466C) is compared; with repair a bad block is reset (option defaults
  through the setter 0x800B4818, the name defaults 0x800C77C4, cleared record tables, the 13 records rebuilt by
  0x800C760C) and written (0x800A2504). Returns 1 when something was bad.

Designed states (fe10, both sides identical): the real entry capture of the PAK CREATE session
(`dumps/b15F/emu/pakcreate/cap/f800A2D4C_0`) with osPfsAllocateFile / osPfsFileState / the note delete / the error
callback jumped to small routines poked into free RDRAM (scripted results, outputs and arguments logged, the retry
bytes, one clears the lock-created flag so the re-lock arms run), osPfsFreeBlocks stubbed; draw_speedometer on a
designed 0x810-byte note image (mostly zero: a zero run sums to 0; one byte per block, every block given its correct
sum, then single blocks / the version spoiled, repair 0 / 1).

Production: both ports are live. The new pak-gate session `create` (sec. 7) creates a player note on a fresh pak
through 0x800CD104 -> 0x800A2D4C (osPfsAllocateFile = 0, FreeBlocks, FileState, the flush 0x800A1F18 writes the note;
the image passes mpk_check with exactly 1 note). draw_speedometer is not reached by any gate session: booting with a
pak that already holds a player note stops earlier at a stub of 0x800A2990 (sec. 6).

## 3. Port bugs and harness fixes

- **Lane H's four pak ports were never registered.** docs/117 sec. 2 calls 0x800A1F18, 0x800DE20C, 0x800CD104 and
  0x800CC040 "registered in production", but they were only in `fe10_ptpak_entries` (the oracle list), not in
  `fe10_ptpak_validated`; production ran a stub there while `levels.tsv` credited them V3 (lane-doc evidence does not pass
  the draft check). Now registered (with this lane's two ports). Owner note: lane-doc V3 claims of fe10 entries that
  are only drafts are not caught by `reachmap.py` (only `unshipped.tsv` is).
- **Port bug in 0x800CD104 (ghost note create, lane H):** it called the new-profile initialiser 0x800CCCCC with no
  argument (`CV(0x800CCCCC, "", 0)`), but 0x800CCCCC reads the note slot from s5 (IPA map `800CCCCC s5`; the ROM sets
  s5 = 0x8013C128 + 64 c + 4 n before the jal). Its port therefore read slot 0 and faulted (`pakcreate` in the runner:
  "pp_fault: bad address 0x0" at field 1379, inside pp_func_800CCCCC). The fe10 lines of docs/117 hid it (they stubbed
  0x800CCCCC). Designed test line (`gen_cases_fe10_ptrec.py`, "0x800CCCCC run"): the same capture with 0x800CCCCC run on
  both sides; it **failed before** (C side: bad address 0 at 0x800CCCD4) and **passes after** (ghostnew 24/24). Fix:
  `CV(0x800CCCCC, "i", .., A(s5))`.
- **pak_ghost_entry_add 0x800C7EC8 (fe10_ptu.c)** passed draw_speedometer's repair flag only in its own outgoing word
  sp+4 (fine for the ROM fallback, lost for a C callee). Now it passes it as the callee's second argument (the IPA map
  places it at sp+4 for the ROM as before); ptu_pakadd stays 30/30.
- `tools/port/hwonly.py scan --gcb DIR` rewrites the whole table from the branch lists in DIR: with a build dir that ran
  only some suites it drops every row of the other parts (tried here: 813 -> 554 rows; reverted). The rows of this lane
  were added as `written` rows without a scan; a full-gate scan keeps them.

## 4. Exclusions (tools/port/data/hwonly.tsv, method `written`) and reviewed equivalents

23 rows, each with its proof in the row:

| function | outcomes | class | proof in short |
|---|---|---|---|
| draw_speedometer | 0x800C7D74 taken | constant trip count | the +0x66C table loop runs exactly once ($s2 0 -> 0x18, loops while < 0x18) |
| replay_save_prompt | 0x800DACDC / 0x800DAD38 fallthrough | value range | `break 6` needs the dividend 0x80000000; it is 0xD2 - 2 h1 - h2 with two sign-extended 16-bit font heights (0x800B3F50), so it lies in [-98091, 98514] |
| replay_save_prompt | 0x800DAD80 fallthrough | shipped constant never written | the cursor search wraps only if items 0..13 of the table 0x80116D14 are all zero; the table is main-image .data [0, 1, ..., 1] and no store in any code image addresses it (lui 0x8011 scan; only address-taking addiu followed by loads) |
| func_80109468 | 0x80109624 / 0x80109678 / 0x80109864 / 0x801098BC fallthrough | value range | `break 6` of the four map divides: the dividends are (s16 extent or s16 point delta) x (a value of magnitude <= 32776 when the divisor is -1); a low word of 0x80000000 needs \|product\| = 2^31 = 2^i 2^(31-i) with 2^i <= 65535 and 2^(31-i) <= 32776: impossible |
| func_80109468 | 0x801096D8 / 0x80109778 fallthrough | dominated by an earlier test | bgez after blez on the same register; the point loop head only re-entered when the same slt is 1 |
| func_80109468 | 0x80109700 / 0x80109724 / 0x80109960 fallthrough | value range | products / differences of values in [0, 32767] with 0 <= index < width (the clear loop stores only zero bytes, which cannot set bit 31 of the reloaded width) |
| func_80109468 | 0x8010978C .. 0x801097F4 (5 branches, both) | arm of the row above | the sub-path run lookup 0x80109780..0x80109808 is entered only through 0x80109778 fallthrough |

Not excluded (data-dependent, stay in the denominator): the `break 7` divide-by-zero arms of replay_save_prompt (font
heights) and func_80109468 (map extents), the font-height -1 arms, func_80109468 0x80109530 / 0x801098DC / 0x801098F0 /
0x8010993C, func_80105EA8's negative font-height fix-ups 0x80106024 / 0x80106284.

Reviewed equivalent (`tools/port/data/mutation/equivalent_manual.tsv`): replay_save_prompt `' + ' -> ' - ' line 62`
(the first cursor test reads 0x80116D14 + 4 * index right after line 61 stored index 0: + 0 and - 0 address the same word).

## 5. Per function (before -> after)

Before = main's `evidence.tsv` / `levels.tsv` (docs/117 sec. 5); after = regenerated from `/tmp/cC4-build`
(`reachmap.py evidence --parts wave1,wave2/ui,wave2/world`; fe10 ports from sec. 2). Branch % of 2 x branches after the
HWONLY rows; kill = killed / counted (`--per 8`), equivalents removed.

| function | addr | part | before | branch / kill before | after | branch / kill after | what was done |
|---|---|---|---|---|---|---|---|
| track_process_main | 0x800A2D4C | fe10 | UNTESTED | - | V3 | 52/52 / 321/333 | hand port, registered (sec. 2) |
| draw_speedometer | 0x800C7818 | fe10 | UNTESTED | - | V3 | 81/81 (1 HW) / 153/153 | hand port, registered (sec. 2) |
| track_render_process | 0x800A377C | wave2/ui | V1 | 22% of 67 | V1 | 22% of 67 | not reached (sec. 6) |
| replay_save_prompt | 0x800DABDC | wave2/ui | V1 | 72% of 18 / 6/8 | V3 | 82% of 18 (3 HW) / 7/7 (1 equiv.) | 16 front-end direct lines (the menu objects are built only in front-end states: 0x800DAE24 taken), 3 rows |
| func_80105EA8 | 0x80105EA8 | wave2/world | V1 | 50% of 43 (12 HW) / 5/8 | V3 | 88% of 43 (12 HW) / 8/8 | 479 designed lines on the 35 real entries (modes 4 / 5 / 6, flag bytes, negative times, team flag / team -1, local player 1, 0 / 4 players) |
| func_80109468 | 0x80109468 | wave1 | V1 | 67% of 57 / 5/7 | V3 | 92% of 57 (19 HW) / 7/7 (1 equiv.) | 21 designed lines (divisor -1 in both branches, no points, width 1, the negative margin), 19 rows |

Designed lines: `gamecore/ported/test/cases_gate_c4.txt`, `gamecore/wave2/ui/test/cases_gate_harvest_c4.txt`,
`gamecore/wave2/world/test/cases_gate_harvest_c4.txt` (all PASS, 0 INVALID).

## 6. What stays not done and why

| function | addr | level | why |
|---|---|---|---|
| track_render_process | 0x800A377C | V1 (22 % of 67) | the per-controller Controller Pak poll (osPfsInitPak with a whole OSPfs in its frame, osMotorInit, osPfsRepairId, FreeBlocks / FileState per note, the cross-controller pack-ID compare, the error callback with retry, the lock queue). 88 of its 134 outcomes are only reached with a pak whose library calls succeed or fail in chosen ways. The real pak captures exist (`dumps/b15F/emu/{pakcreate,pakhotplug,rumble,ghost,ghost2}/cap/f800A377C_*`, unused so far; with `os=1` and the SI calls stubbed they PASS but return early, 192 instructions), but scripting the library needs code routines poked into RDRAM (as the fe10 cases of sec. 2 do), and a wave-2 case line is limited to 512 characters (`gamecore/ported/rt/oracle.c` `char line[512]`), too short for them. Next step: raise that limit (or add an oracle option that installs a routine from a file), then script osPfsInitPak (set pfs->queue, return the scripted code), osMotorInit / osPfsRepairId / osPfsFileState returns, on those captures, and walk the record bytes +1..+0xB. Not a thread-only outcome; no exclusion proposed. |

Owner items:
- **0x800A2990 drone_set_catchup is credited V3 (`report:wave2/vehicle`) but production does not register it**: booting
  with a pak that already holds a player note hits its stub in pak_ghost_entry_add 0x800C7EC8 (field 30), before
  draw_speedometer. It is outside this lane's scope; it should go into `unshipped.tsv` or be registered.
- The four lane-H functions of sec. 3 were miscredited until this branch (now registered and live).

## 7. Gates

- `GC_BUILD_DIR=/tmp/cC4-build bash gamecore/run_all.sh --only ported,wave2/ui,wave2/world,frontend,modes,hud`: 6 PASS,
  0 FAIL (frontend: `PASS fe10`, every target VALIDATED incl. tpm 118/118, dsp 96/96, ghostnew 24/24, ghostsave 28/28,
  paktdd 92/92, saveset 52/52; wave2/world 46/47 PASS, 1 UNTESTED as on main).
- `GC_BUILD_DIR=/tmp/cC4-build tools/gate/pak.sh`: **PASS** (selftest 59/59, boot2, rumble, hotplug, ghost, **create**
  (new: player note created, osPfsAllocateFile 1, written), create image 1 note, 6 session images mpk_check).
- `GC_BUILD_DIR=/tmp/cC4-build tools/playable/playthru_gate.sh --resources Rush2049-Mac/Resources`: **6/6 PASS**, 0 stubs.
- `tools/playable/run --resources Rush2049-Mac/Resources --modes`: **PASS**.
- `GC_BUILD_DIR=/tmp/cC4-build tools/gate/no_rom.sh --strict`: **PASS** (51833 cartridge accesses, 0 ROM reads, 0 misses).
- Mutation: `mutate_fe10.py` (tpm, dsp: every mutant), `mutgate.py --names func_80109468 --per 8`, `mutgate_w2.py ui
  --names replay_save_prompt --per 8`, `mutgate_w2.py world --names func_80105EA8 --per 8` (archived by mutarchive).
- `make -C gamecore/ported regcheck` (0 errors), `reachmap.py evidence --build-dir /tmp/cC4-build --parts
  wave1,wave2/ui,wave2/world`, `lane_evidence.py`, `replaced.py`, `reachmap.py report`: done 1637 / 1664.

## 8. Files

| file | what |
|---|---|
| `gamecore/frontend/fe10_ptpak.c` | the two hand ports, their entries, the registration of six ports, the 0x800CCCCC call fix |
| `gamecore/frontend/fe10_ptu.c` | pak_ghost_entry_add passes draw_speedometer's flag as an argument |
| `gamecore/frontend/test/gen_cases_fe10_c4.py`, `fe10_t_ptpak.inc`, `fe10_w_ptpak.inc`, `gen_cases_fe10.py`, `gen_cases_fe10_ptrec.py` | fe10 targets / cases (the failing-before line of sec. 3) |
| `gamecore/ported/test/cases_gate_c4.txt`, `gamecore/wave2/ui/test/cases_gate_harvest_c4.txt`, `gamecore/wave2/world/test/cases_gate_harvest_c4.txt` | designed lines |
| `tools/port/data/hwonly.tsv` (+23 written rows), `tools/port/data/mutation/*` (archive, 1 reviewed equivalent) | exclusions, mutation |
| `tools/gate/pak.sh`, `tools/playable/scripts/pak/create.txt` | the pak gate's create session |
| `tools/coverage/lane_evidence.py` (reads this doc's sec. 2), `tools/coverage/data/*` | evidence, report |
