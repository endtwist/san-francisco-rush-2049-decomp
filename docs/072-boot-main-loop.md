# 072 — boot: the game runs from its own decompiled main loop

Workstream "boot" (playable-first step 2, docs/056 sec. 9). Owned paths:
`gamecore/boot/`, `tools/playable/`, `dumps/boot/`, this doc (plus `gamecore/core/`,
`gamecore/ported/shims/`, not changed this batch). Build dir `GC_BUILD_DIR=/tmp/boot-build6`.
No emulator capture was needed: every validation state is an archived dump
(`dumps/m64ctl`; batch 8 also the front-end lane's archived screen dumps
`gamecore/frontend/fixtures/*.bin.gz`, and read-only the audio lane's idle capture for sec. 4.7).

**Frontend batch (previous update; owned paths `gamecore/boot/`, `gamecore/frontend/`,
`tools/playable/`, `dumps/boot/`, this doc; build dir `/tmp/frontend-build6`).** The main
menu now runs on real C: its set-up `0x8038FFD8`, per-frame update `0x8038F79C`, its UI
draw callback `0x803AE1C0` and 3D text layer `0x803ADDA8` (`gamecore/boot/boot_menu.c`),
plus two main-image helpers on that path, `title_pos_calc 0x800A6244` (owner decided:
front end, sec. 5) and `0x8008E398` (the registry's generated port drops its return
value, sec. 7). The scripts now navigate the real menu (rows read from the ported text
layer) and every mode script reaches the players screen; the next own stub is its handler
`0x8039842C` (sec. 5). Audit items fixed: sec. 4.6. The changes are in sections 0, 2, 4, 5,
6, 7, 8, 9 and 10 below.

**Frontend batch 8 (this update; same owned paths plus `docs/072-*`; build dir
`/tmp/frontend-build6`).** The players screen (state 0x20) and SELECT MODE (0x40) run on real,
oracle-validated C: 17 new functions (`gamecore/boot/boot_players.c`, `gamecore/boot/boot_mode.c`,
sec. 11), so every mode script now walks players -> SELECT MODE -> SELECT TRACK (0x80) with the
right game mode (race 0, stunt 4, battle 6 with two players); the next own stub of the state machine
is the SELECT TRACK handler `0x8038E5DC`. Boot kernel: the PI DMA cartridge address fix and the AI
"buffer done" interrupt (sec. 8; audio tasks are now built under the booted game: 1197 in the
1200-field title_menu run, where there were 0). The attract death is real and its root cause is
found: another lane's port (sec. 4.7). New development tool: `tools/playable/run --discover`
(sec. 9) lists everything the game reaches past the first stub; its worklist up to car select is
sec. 5. Gate: title 439 frames / 0 own stubs (unchanged), every mode 203 frames before its first
own stub (= the value at the start of the batch, recorded in `dumps/boot/modes_table_batch8_start.txt`).

## 0. Result

| | |
|---|---|
| boot | power-on -> `0x80000400` entry -> `boot_main` -> idle / main / VI manager / scheduler / loader / sim / game / gfx-list threads, all game code; `game_loop 0x800FD464` runs every frame from the game thread; 30 frames/s (2 fields per frame, as the ROM) |
| title | start-up screen (3 s jingle deadline) -> title "press start" (state 0x40000000): **0 own stubs**, 900 fields / 439 frames (`tools/playable/scripts/title.txt`) |
| main menu | START, START -> state 4 -> main menu (state 0x10) at field 362 / frame 172; **the whole menu runs on C**: handler `0x80390418`, set-up `0x8038FFD8`, update `0x8038F79C`, UI callback `0x803AE1C0`, text layer `0x803ADDA8`, `title_pos_calc 0x800A6244`; the menu stays stub-free for its whole scripted length (`title_menu`: 591 frames, 0 stubs). Rows: PLAYERS / RECORDS / OPTIONS / AUDIO / VIDEO / WEB SITE / CHEATS / DEBUG / PATH EDITOR / EXIT GAME (strings read through the ported text layer from a real menu dump) |
| main-menu screens | OPTIONS (0x200) and AUDIO (0x800) run stub-free for the whole script (892 frames); VIDEO (0x1000) reaches the main-image draw callback `0x8010F218` (front end, unported) at field 502 |
| race / battle / stunt / obstacle | A on PLAYERS -> players screen (0x20) at field 422 / frame 203, **its handler and logic run on C** (sec. 11): A on every pad -> SELECT MODE (0x40) at field 482, **real C** -> SELECT TRACK (0x80) at field 542 (race, game mode 0), 622 (stunt, 4), 642 (obstacle script: OBSTACLE is locked on a fresh boot, it reaches mode 0, sec. 5), 602 (battle, mode 6, two players). First own stub, still frame 203: the players screen's per-player draw `0x80394DD8` (then `0x800D91A0` and the UI draw callback `0x803A9EEC`); the state machine's next own stub: the SELECT TRACK handler `0x8038E5DC` |
| other lanes' stubs reached | none. Other lanes' code that breaks the run: the attract death (sec. 4.7, wave-2 ui port of 0x800CA3B4) |
| hand ports | 134 dispatch entries: 81 game functions (53 main image incl. the two resource endpoints, the two menu helpers and the two slot releases 0x800D7DC4 / 0x800D7D40; 28 front-end overlay) + 15 libultra controller/timer functions + 38 hardware endpoints / kernel |
| oracle | `gamecore/boot/test.sh`: **72 functions VALIDATED, 0 FAIL, 0 VACUOUS**, 1659 case lines (1656 differentials, 2 invalid as before) on the real dumps of sec. 4.1 (+ the front-end lane's players / SELECT MODE / track / car emulator dumps `gamecore/frontend/fixtures/*.bin.gz`) + designed perturbations, ROM branch outcomes 1254/1296 = 96.8 %; the 17 new functions 86.7..100 % each (sec. 11.2) |
| mutation | `BOOT_MUTATION=1 gamecore/boot/test.sh`: **3916/4185 mutants killed = 93.6 %**, every file >= 85 % (sec. 4.3, 11.3); batch 8: `boot_players.c` 1045/1106 = 94.5 %, `boot_mode.c` 427/442 = 96.6 %, `boot_menu.c` re-run 752/762 = 98.7 % (unchanged) |
| LZSS endpoint | `test/lzss_check.c`: the ROM decoder in mipsi vs `bsp_lzss_decode` on all 48 LZSS resources: output, return value, `0x800354A0`, `0x80035480` identical (sec. 4.5) |
| regcheck | not affected: nothing under `gamecore/ported/` changed (sec. 7) |

Per-mode table (`tools/playable/run --modes`, archived in `dumps/boot/modes_table.txt`;
per-run stub reach order in `dumps/boot/<mode>.log`; new columns: the game mode 0x8014A110 at the end
and the front-end states visited):

```
mode         fields  frames   first_own_stub_field   first_own_stub stubs  final_state            game_mode states
attract      1800    291      -1                     0x00000000   ?      0x00000008(DIED)       -         1>2>40000000>4
battle       2400    203      422                    0x80394DD8   5      0x00000080             6         1>2>40000000>4>10>20>40>80
menu_audio   1800    892      -1                     0x00000000   0      0x00000800             0         1>2>40000000>4>10>800
menu_options 1800    892      -1                     0x00000000   0      0x00000200             0         1>2>40000000>4>10>200
menu_video   1800    243      502                    0x8010F218   1      0x00001000             0         1>2>40000000>4>10>1000
obstacle     2400    203      422                    0x80394DD8   5      0x00000080             0         1>2>40000000>4>10>20>40>80
race         2400    203      422                    0x80394DD8   5      0x00000080             0         1>2>40000000>4>10>20>40>80
stunt        2400    203      422                    0x80394DD8   5      0x00000080             4         1>2>40000000>4>10>20>40>80
title_menu   1200    591      -1                     0x00000000   0      0x00000010             0         1>2>40000000>4>10
title        900     439      -1                     0x00000000   0      0x40000000             0         1>2>40000000
```

Boot gate of batch 8, recorded before any change (same build dir, `dumps/boot/modes_table_batch8_start.txt`):
title 439 frames / 0 own stubs, every mode 203 frames before its first own stub (0x8039842C). Now:
title unchanged, every mode 203 >= 203. The first own stub stays at frame 203 because the players
screen's draw functions (0x80394DD8, 0x800D91A0, 0x803A9EEC + 0x803A7B58; ~3100 instructions) run in
the same frame as its handler and are not ported yet; the logic past them now runs: frames reached
per mode before the state machine meets an unported handler: race 265 (SELECT TRACK at field 542),
stunt 305 (622), obstacle 315 (642, game mode 0: OBSTACLE locked), battle 295 (602, two players).
The battle script now sets two players (main-menu row 0 count-up) and confirms on pad 2 (new script
field 6 = pad); the old battle run could not reach BATTLE at all (mode 6 is disabled for one player in
the game's table 0x803B4679, docs above).


Boot gate of the previous (frontend) batch, recorded before its changes (same build dir, cold): with
`other_lanes.txt` as it stood, every mode reported `frames_before=0` (first own stub
0x80020598 at field 1: three MusyX callees the audio lane's new port of 0x800A5D34 reaches,
not yet listed as audio); classified honestly (they are audio) the value was 172 for all
four modes (the main-menu stub 0x8038FFD8 at field 362), title 439 frames / 0 own stubs.
Now: title unchanged (439, 0 own stubs), every mode 203 >= 172. The mode scripts were
rewritten: the old ones chose main-menu rows 0 / 2 / 3 / 4 assuming they were modes;
the ported text layer shows those rows are PLAYERS / OPTIONS / AUDIO / VIDEO, so the old
"race / stunt / battle / obstacle" runs were really OPTIONS / OPTIONS / AUDIO / VIDEO
(kept as `menu_options`, `menu_audio`, `menu_video`); the mode scripts now go PLAYERS ->
players screen -> SELECT MODE (item 0 SINGLE RACE, 4 STUNT, 5 OBSTACLE, 6 BATTLE) -> track
-> car -> race load. `attract` is new (sec. 5).

"frames" = game_loop passes (`0x80142AFC`) before the first stub that is not
listed as another lane's (`tools/playable/other_lanes.txt`); -1 = none reached.
"final_state" after a stub is not meaningful as game behaviour (the menu runs
without its enter/update functions: its row table is never filled), it only
shows how far the spine keeps running.

## 1. Architecture

```
host (boot_os.c, boot_res.c)                         game code (pp_call dispatch: boot hand > hand > registry > shim > stub)
-----------------------------                        ---------------------------------------------------------------------
power-on: IPL3 copy data/boot.bin -> 0x80000400  ->  0x80000400 entry (bss clear) -> boot_main 0x800020F0
CPU thread switch (one host pthread per N64         idle 0x800021A4 -> main 0x80002238 -> osCreateScheduler 0x80000450,
  thread, a single baton, libultra priorities)        inflate_rom(game code), loader 0x800AC75C, sim 0x800E7808,
VI retrace (60 Hz) / SP+DP done / SI done /           game_late_init, sound_init, game 0x800024FC -> for(;;) game_loop
  COUNT==COMPARE -> __osEventStateTab events      ->  viMgrMain, __scMain (scheduler), __osTimerInterrupt, pad read ...
PIF (joybus status / read)  <- __osSiRawStartDma  <-  osContInit / osContStartReadData / osContGetReadData (ported)
PI DMA / resource files      <- osPiStartDma, inflate_rom / LZSS endpoints  <- resource loader 0x80097164 / 0x80097798
RSP task start -> hook (gfx / audio), osViSwapBuffer -> present hook
```

**Threads.** Every `osCreateThread` gets a host pthread; exactly one holds the
baton. It moves only where libultra's `__osDispatchThread` would run: a blocking
`osRecvMesg` / `osSendMesg`, `osStartThread`, `osSetThreadPri`, `osYieldThread`,
`osStopThread` / `osDestroyThread`, a send that wakes a higher-priority thread,
or a hardware event delivered to a waiting higher-priority thread. FIFO among
equal priorities as `__osEnqueueThread`. Result: deterministic runs (every run
of a script prints the same log).

**Hardware time.** The CPU is infinitely fast: time passes only when every
thread waits (idle thread `b .`) or a thread busy-waits (`game_loop`'s spin on
the gfx-task count `0x8002EB70`). Then the next event is delivered: started RSP
task done (SP; a gfx task's DP right after), SI done, COUNT reaching COMPARE
(timer interrupt, exact count), else the VI retrace (COUNT = field x 781250).
`osGetTime` / `osGetCount` read that COUNT. The scheduler sees retrace / SP / DP
messages exactly like on the N64 (its own `__scMain` is ported).

**Resources.** One folder (`--resources DIR` / `$RUSH_RESOURCES`), written once by
`tools/playable/make_resources.py DIR` from the ROM (the same one-time
extraction step as the texture export; nothing ROM-derived is compiled into
gamecore):

| file | content | served by |
|---|---|---|
| `data/boot.bin` | cartridge 0x1000..0x101000 (the IPL3 copy) | power-on, raw PI reads in that range |
| `data/code_XXXXXX.bin` | decoded code image at ROM offset XXXXXX (game code 0xB0CB10, overlays *(0x8002B020) / *(0x8002B024)) | `inflate_rom 0x80006814` endpoint |
| `data/NNN.bin` | resource NNN as the loader leaves it in RDRAM (raw / LZSS / DEFLATE decoded), 183 ids | method 0: PI DMA (`osPiStartDma`), 1: LZSS endpoint `0x80004AFC`, 2: `inflate_rom` |
| `data/MANIFEST.txt` | provenance (ROM sha1, per file id / ROM offset / method / size / sha1) | — |

Lookups go through the game's own tables in the mirror (id -> ROM offset
`0x8011B5BC`, sizes `0x8002E580`, method `0x80123564`). The app's resources
folder is `Rush2049-Mac/Resources/` (docs/061 sec. 0.5); the app lane should
install `data/` there (the runner default is `$GC_BUILD_DIR/resources`, made on
first run).

## 2. Hand ports (`gamecore/boot`)

All 1:1 from the ROM disassembly (`tools/playable/mdis.py ADDR fn [--dump D]`),
ROM frame sizes kept (`PP_FRAME_ROM`), so address-taken locals sit where the ROM
has them relative to the thread's stack.

| file | ROM functions |
|---|---|
| `boot_spine.c` | entry 0x80000400, boot_main 0x800020F0, idle 0x800021A4, main 0x80002238, game thread 0x800024FC, FCSR 0x800049F0, VI mode index 0x80001DFC, decompressor lock 0x80002540 / 0x80002598 / 0x8000262C, lzss 0x80002660, inflate 0x800026C0, **game_loop 0x800FD464**, loader thread 0x800AC75C, pad read 0x800E73D8, sim thread 0x800E7808, resource request 0x80097798, frame-time restart 0x80001350; endpoints inflate_rom 0x80006814, LZSS 0x80004AFC |
| `boot_sched.c` | osCreateScheduler 0x80000450, __scMain 0x8000063C, 0x80000780, retrace 0x80000880, RSP done 0x80000950, RDP done 0x80000ACC, task ready 0x80000BA4, task complete 0x80000C54, append 0x80000D6C, exec 0x80000E20, yield 0x80000F88, schedule 0x80000FE8, VI mode tick 0x80001D60 |
| `boot_vi.c` | viewport_setup 0x80001B44, VI mode build 0x800015F0, time enable/disable 0x800013C0 / 0x800013DC, deadline set/add 0x800014F0 / 0x8000153C, 9 empty `jr ra` functions 0x800013D4..0x800015E4 |
| `boot_gfx.c` | gfx start-up 0x800C8B8C (registry label "hud_setup"; it creates the command-queue lock 0x80142728 and the thread 0x800992AC) |
| `boot_libultra.c` | osContInit, __osContGetInitData, __osPackRequestData, osContStartQuery, osContGetQuery, osContStartReadData, osContGetReadData, __osPackReadData, __osSiCreateAccessQueue / Get / Rel, osSetTimer, __osInsertTimer, __osSetTimerIntr, __osTimerInterrupt |
| `boot_frontend.c` | image-A overlay: start-up screen 0x8039A2A0, its text 0x803A6A28, title 0x8038A400, its text 0x803AF744, after-title 0x8038F454, its text 0x803AE51C, main menu 0x80390418, row enabled 0x8038F744, button-sequence matcher 0x8038F648 |
| `boot_menu.c` | image-A overlay: main-menu set-up 0x8038FFD8, per-frame update 0x8038F79C, UI draw callback 0x803AE1C0 (flat list when the 3D menu is not set up), 3D text layer 0x803ADDA8; main image: title_pos_calc 0x800A6244, object-create wrapper 0x8008E398 |
| `boot_players.c` (batch 8) | image-A overlay, players screen: handler 0x8039842C, set-up 0x80397FFC, per-pad status 0x80394834, row flags 0x80394564, enter sub-state 0x80394B00, player entry 0x80397AD8, cursor / choose (sub-state 0) 0x80396FA0 with its tests 0x80395E24 / 0x80396F44 / 0x80396EE8, leave 0x803949CC; main image: slot releases 0x800D7DC4 / 0x800D7D40 (sec. 11) |
| `boot_mode.c` (batch 8) | image-A overlay, SELECT MODE: handler 0x80399D10, set-up 0x803998C0, animation 0x803993EC, mode enabled 0x80399394 (sec. 11) |
| `boot_os.c` (host) | osCreateThread, osStartThread, osSetThreadPri, osStopThread, osDestroyThread, osYieldThread, osRecvMesg / osSendMesg / osJamMesg (blocking), osCreateViManager + __osViInit + viMgrMain, osViSetMode / Black / SetEvent / SwapBuffer / GetCurrent / GetNext / SetSpecialFeatures, osCreatePiManager, osPiStartDma, osPiReadIo, osInitialize, osGetCount, osGetTime, cache ops, osSetIntMask, __osDisableInt / __osRestoreInt, osSpTaskLoad / StartGo / Yielded / Yield, osDpSetNextBuffer, __osSiRawStartDma (PIF), __osSetCompare, osAiSetNextBuffer |
| `boot_overlay.c` | overlay-aware dispatch (sec. 3) |
| `boot_adapters.c` | `hand_boot_register()` (game ports), `boot_install()` |

The host entries (`boot_os.c`) are installed only by `boot_install()` inside
`boot_run()`: they block and preempt, which only makes sense with the boot
thread machinery (the oracle and the app keep the host shims of docs/060).

## 3. Overlay-aware dispatch (correctness fix found by the run)

The registry's 42 overlay entries are all image-B (battle HUD) hand ports
registered by address. While the front end (image A) is resident the same
addresses are front-end functions: the first run dispatched the title screen
`0x8038A400` to `battle_*`'s `ovl2_empty_8038A400`. `boot_overlay.c` wraps every
overlay-range entry: image B resident -> the battle port, image A -> an image-A
port (`boot_frontend.c`) or the loud stub. `inflate_rom` records which image is
resident (`boot_res_overlay`). Needed in production too (sec. 7).

## 4. Validation

### 4.1 Oracle (`gamecore/boot/test.sh`, `test/oracle_boot.c`)

Same method as the race lane's `oracle_hand.c` (docs/064): REF = ROM function in
mipsi, CAND = the C port with every callee as ROM code; 8 MB RDRAM + return
value compared. Stub log formats added this batch: `ADDR[:V0][/N][f][g][x]` (`g` logs
f14, the second float argument; `x` skips a0 when the first argument is a float, as
o32 then leaves a0 undefined). The display-list / text callees of the menu draws fault in
mipsi without a live RDP list; they are stubbed on both sides with every argument logged,
so those cases compare the full call sequence; `title_pos_calc`, the row test and sprintf
run as ROM code. The call-log cases also cover the menu set-up / update with every leaf
callee logged (their effect would otherwise land in stack locals the compare excludes). States: 10 real dumps (front end a1, c1, fr_900, menu_dl_main,
rdram_carselect, s_before; race rdram_race, rdram_race3, ai_live, rdram_T4) and
designed perturbations (`test/gen_cases_boot.py` -> `test/cases_boot.txt`, 697
lines): fake tasks / timers / queues in the page 0x807F0000 (zero in every
dump). Callees mipsi cannot run (a send that wakes a thread ends in `eret`;
RCP / COP0 registers) are stubbed identically on both sides; **every stubbed
call is logged into RDRAM (0x807FC000..; `ADDR[:V0][/N][f]` logs N argument
words and f12)**, so the compare covers the call sequence and arguments too
(the evidence for functions whose only effect is calls, e.g. the text
callbacks). Result: 49/49 VALIDATED (`dumps/boot/oracle_summary.txt`).

### 4.2 Branch coverage: 533/552 outcomes; the 19 open ones

| function | address | why not covered |
|---|---|---|
| handle_rsp / handle_rdp | 0x8000096C / 0x80000AE8 | `if (task == NULL) {}` assert: a NULL current task faults on the next load on both sides |
| schedule | 0x80001190, 0x800011A4 | tests right after the bit was cleared (always 0) / a compare with no effect |
| game_loop | 0x800FD4F4, 0x800FD500 | the busy-wait on 0x8002EB70 != 0: mipsi has no interrupts (ROM spins forever); covered by the boot run |
| res_request | 0x80097908 | all 64 slots busy: the ROM returns an undefined v0 (the port stops loudly) |
| mode_build | 0x80001850/84, 0x8000195C/90 | the IDO float->unsigned "flags set" arm: on the R4300 the first cvt.w traps first (pp_f2i_u32, docs/058); dead alive |
| timer_int | 0x8000C1A4 | `value_hi < 0` unsigned: dead |
| fe_after | 0x8038F4B8, 0x8038F4D4, 0x8038F580, 0x8038F610 | `bne v1,v1`, a re-test of -1 just stored, a deadline the same call re-arms |

### 4.3 Mutation

`test/mutate_boot.py` (the race lane's `mutate_hand.py` method): every mutant
(comparison / arithmetic operator, constant +1, deleted store or call) of the
oracle-tested function bodies, the oracle over that file's targets, killed =
any FAIL. Not mutated (as the race lane's `/* frame */` lines): stores into the
ROM frame slots (`pp_st_*(fp + N, ..)`: shadow-stack mirroring, not RDRAM) and
the PPArg count literal of a `pp_call`. Gate: >= 80 % per file.

| file | killed | rate |
|---|---|---|
| boot_sched.c | 253 / 270 | 93.7 % |
| boot_spine.c | 282 / 302 | 93.4 % |
| boot_vi.c | 248 / 268 | 92.5 % |
| boot_gfx.c | 144 / 167 | 86.2 % |
| boot_libultra.c | 211 / 247 | 85.4 % |
| boot_frontend.c | 554 / 621 | 89.2 % |
| boot_menu.c | 752 / 762 | 98.7 % |
| **total** | **2444 / 2637** | **92.7 %** |

Survivors: `dumps/boot/mutation.txt` (193). Against the previous run's 187: the priority
ones of the audit are killed (game_loop's store `0x80149438 = 0` and its +1 offset, both
by cases where the latch is stale; pad_read's per-controller strides, the status `& 8`
test on the status side, the stick zeroing of a pad with a status error, the deleted
`rec+4 = 0` and the `rec+10..13 = 0` stores, all by four distinct controllers with stale
records), plus 3 in boot_sched.c and 4 more in boot_spine.c (stale frame counter, run
word with only its high byte set, stale frame time): boot_spine.c 40 -> 20 survivors,
boot_sched.c 20 -> 17. boot_frontend.c now also mutates the three menu-handler functions
(0x80390418, 0x8038F744, 0x8038F648; 621 mutants instead of 411): rows 6 / 7 confirm
paths are killed by the new cases (sec. 4.6). The 10 boot_menu.c survivors are
equivalent: `<` -> `<=` where equality stores the same value (the highlight / speed
clamps, the depth clamp at exactly 2.5, the s16 clamp at exactly -32768.0 whose
truncation is 0x8000 too) or cannot occur (the lit threshold 0x803B99D0 lies inside the
hidden window, so a row at exactly the threshold is never drawn). Remaining in other
files (worklist): sp-relative / queue arguments of stubbed OS calls (osCreateMesgQueue,
osRecvMesg flags), the pad errno `& 8` on the pad side (libultra only produces
0 / 4 / 8 / 0xC there: equivalent), gfx start-up stores whose target is already the
stored value in every dump.

### 4.4 Playable smoke

`test.sh` also boots 600 fields: frames advance (> 100), nobody dies.

### 4.5 LZSS endpoint (`test/lzss_check.c`, run by `test.sh` when the ROM is present)

The endpoint serves decoded bytes from the resources folder, so its globals cannot be
checked by the oracle. The ROM decoder 0x80004AFC double-buffers the compressed stream
through 4 KB windows at 0x80084A50 / 0x80085A50: its refill 0x80004A10 waits for the
pending PI DMA, starts the next one from `*(0x800354A0)`, adds 0x1000 there and toggles
`0x80035480`. With C compressed bytes read there are R = ceil(C / 0x1000) refills, so the
ROM leaves `0x800354A0 = rom + 0x1000 (R + 1)` and `0x80035480 = 1 ^ (R & 1)` (the port
used to leave rom + 0x1000 and 1, the values after the first fill only). C comes from the
resources folder (`MANIFEST.txt` column 7, written by `make_resources.py`; the runner
remakes an older folder). The check runs the ROM decoder in mipsi on the c1 state with its
PI side modelled (osPiStartDma copies cartridge bytes and posts a message; osRecvMesg
NO_BLOCK takes one) for all 48 LZSS resources of the game's tables: decoded bytes, return
value and both globals identical (`PASS lzss_check: 48 LZSS resources, 0 mismatch`).

### 4.6 Audit fixes of this batch

- fe_menu rows 6 / 7 confirmed: cases with 0x801164A1 set (row 6) and 0x80156944 & 0x100
  (row 7); their state requests (0x08000000 / 0x10000000) are compared, both mutants killed.
- mutation survivors: sec. 4.3.
- `bsp_lzss_decode` final globals: sec. 4.5.
- `osAiSetNextBuffer 0x8000BE70` (boot_os.c): models the ROM's `hdwrBugFlag` (u8
  0x8002C3C0): the DMA address register gets `buf - 0x2000` while the flag is set, then
  the flag becomes `((buf + size) & 0x1FFF) == 0` (the RDRAM byte is written as the ROM
  writes it). The subtraction compensates the AI's 8 KB-boundary address bug, so the
  samples played start at `buf`: the audio hook receives `buf` (sec. 8).
- the attract-demo claim of the previous version ("without input the title leads to the
  attract demo and the run dies at field 601") did not reproduce: without input the
  title stays in state 0x40000000 (2400 fields checked). What does reproduce: one START
  (field 300) -> state 4, whose 5 s deadline -> attract (state 8) -> the run dies at field
  601, a NULL+0xC load in the generated port of 0x80095FD8 (registry label
  "audio_reverb_update") called from 0x800C8FA4 ("display_enable") from the state change
  0x800CA3B4 (host backtrace). The audio start-up 0x800A5D34 is ported now and the fault
  remains, so the earlier guess (data the stubbed audio start-up would create) is
  refuted; the cause is open (sec. 5, `scripts/attract.txt`).

### 4.7 The attract death (batch 8): real, root cause in another lane's port

Re-checked on this build: one START (field 300) -> state 4, its 5 s deadline -> attract (state 8)
-> the run dies at field 601 (`scripts/attract.txt`; without input the title stays in 0x40000000, as
sec. 4.6 says, so "the attract demo dies at field 601" holds only for this path). Root cause (host
backtrace with `lldb`, mirror at the fault saved by the new `run --dump-on-die`): the state change
0x800CA3B4 runs the production port `gamecore/wave2/ui/gen/playgame_state_change.c` (wave-2 ui lane;
"PASS 52/52"), which carries its own static copies of display_enable 0x800C8FA4 and of the heap free
0x80095FD8. Leaving the front end, display_enable (0) frees image A (`0x80095FD8 (.., 0x8038A400,
0)`). In the ROM the free takes the address in **a1** and the tag in **a2** (0x80095FD8 starts
`jal 0x80095F8C; move a0,a1`; every ROM caller sets a1 / a2, e.g. 0x800C8FE4 / 0x800C8FF0, 0x800960FC
/ 0x80096104) and passes a1 / a2 unchanged to the block lookup 0x80095EF4 (heap, addr, tag). The
wave-2 ui copy calls `pp_call_i(0x80095EF4, "i", .., 1, heap)`: one argument, so the lookup gets
addr = 0, tag = 0, finds no block and returns NULL, and the next load `block + 0xC` faults (NULL+0xC,
the "bad address 0x0000000C"). The heap on the dump at the fault has image A's block intact
(0x8038A3E0, next 0x803BB380, tag 0); the same free run through the generated
`gen/audio/audio_reverb_update.c` (address in its a0, as all the generated callers pass it) on that
mirror succeeds. Fix (wave-2 ui lane, not my paths): pass (heap, address, tag) to 0x80095EF4 in the
static copy (or call the registry's 0x80095FD8). The same state change runs at every race load
(display_enable (0) when the front end is unloaded), so it also blocks the race-load step of every
mode script once SELECT TRACK / car select are ported. Note for the registry owner: the generated
0x80095FD8 (`gen/audio/audio_reverb_update.c`, "byte-matched") takes the address in a0 while the ROM
reads a1; the generated callers and it agree with each other, so it only breaks with a ROM-convention
caller (the boot ports call it the ROM's way only through display_enable, which is wave-2 ui code).

**Why "without input -> attract" did and did not reproduce (the audio lane's finding, docs/063
sec. 14).** In the audio lane's emulator capture of an idle power-on (`/tmp/m64-audio2/cap/idle`,
frames 91 / 92) the ROM goes start-up (2) -> state 4 by itself, and the batch-6 claim came from that
path; the boot goes to the title 0x40000000 and waits. Both are the ROM's behaviour, for different
controller hardware: the start-up screen requests 0x40000000 in both (0x8039A2A0, 0x80149414 = 0;
the port is identical to the ROM there), but the title 0x8038A400 leaves at once to state 4 when a
pad's Controller Pak has room for a save (0x800A1A3C (c) pak present, 0x800A35BC (c) free pages
>= 0x800A3508 (0x810), 0x800A3518 (c) a free note entry). The idle capture (and the front-end lane's
fixtures) were made with one pad and mupen64plus's default Controller Pak (0x80156CF0 records 1, 0, 0,
0; pak flag 0x80144031 set for pad 1); the boot's PIF model (sec. 8) has four pads and no pak, as the
m64ctl captures a1 / c1. Modelling a pak would need the joybus pak read / write commands and a
32 KB pak image in the host (a blank, game-formatted pak is hardware state, not ROM data): open, for
the boot lane. Until then the attract demo is reached by one START (`scripts/attract.txt`).

## 5. Stub worklist in reach order (own lane: boot / front end)

From the discovery runs (`tools/playable/run --discover`, sec. 9; archived `dumps/boot/discover_<mode>.log`,
made on the build at the start of batch 8, so they list the functions ported since too). Ported in
batch 8: the players screen's handler and logic and SELECT MODE (sec. 11). Remaining, in reach order
(size in bytes from the ROM function bounds):

| field / state | address | size | what |
|---|---|---|---|
| 422 / 0x20 | 0x80394DD8 | 0x103C | players screen: per-player 3D entry animation / draw (index = low byte of the caller's sp+0) — **first own stub** |
| 422 / 0x20 | 0x800D91A0 | 0xF14 | main image, called every players-screen frame (unlabelled, no registry entry) |
| 422 / 0x20 | 0x803A9EEC (+0x803A7B58) | 0x4EC, 0xC7C | players screen UI draw callback (0x803A7B58 takes s2) |
| 482 / 0x40 | 0x803A6B50 | — | SELECT MODE UI draw callback (front-end lane T1 C in `gamecore/frontend/fe_draw_mode_select.c` as a reference) |
| 542 / 0x80 | **0x8038E5DC** | 0xE78 | SELECT TRACK handler — **next own stub of the state machine** |
| 542 / 0x80 | 0x8038DFEC, 0x8038ACB0, 0x8038CD14, 0x8038B834, 0x8038C93C, 0x8038A634, 0x8038C5EC, 0x8038BBB4, 0x8038B3EC, 0x8038AE50, 0x8038AEB0, 0x8038A820 | 0x5F0, 0x1A0, 0x12D8, 0xFC, 0x3A8, 0x1EC, 0x348, 0xA38, 0x448, 0x58, 0x4D8, 0x490 | its callees (0x8038ACB0 reads only a1, 0x8038A820 a3, 0x8038BBB4 a2 / a3: livein.py) |
| 542 / 0x80 | 0x803AE63C, 0x803AE940, 0x803AECE4 | — | SELECT TRACK UI callbacks |
| 602 / 0x100 | 0x8038B940, **0x803A1EAC** | 0x274, 0x1BC0 | track-screen exit, car-select handler |
| 602 / 0x100 | 0x803A0FD8, 0x803A0498, 0x8039D300, 0x8039156C, 0x80391470, 0x8039FF04, 0x8039E3BC, 0x8039D494, 0x8039EF08, 0x80390DCC, 0x80390BC0, 0x8039ED20, 0x8039E444, 0x8039D6A4, 0x80390A28 | 0xED4, 0xB40, 0x194, —, —, 0x594, 0x88, 0x210, 0xFFC, —, —, 0x1E0, 0x8DC, 0xB5C, — | car-select callees |
| 602 / 0x100 | 0x803A3DA4, 0x803A4134, 0x803A3A6C, 0x803A4340, 0x803A44FC | — | car-select UI callbacks |
| race load | 0x800FBF88 (race lane, ported) -> 0x800CA3B4 state change | — | blocked by the wave-2 ui fault of sec. 4.7 until that lane fixes it |
| 502 / 0x1000 | 0x8010F218 (+0x8010EA08) | 0x98C | VIDEO screen draw callback (main image), menu_video |

Mode reach facts (from the ported SELECT MODE and its table 0x803B4679): one player can choose
modes 0..5 (BATTLE needs 2+ players); OBSTACLE (5) also needs a player's unlock byte 0x80150DD8 +
19 i + 0x12 (0x800F7644 (0x12)), clear on a fresh power-on, so from power-on no scripted input
reaches OBSTACLE yet (the obstacle script reaches SELECT TRACK with mode 0 and says so). How the
unlock gets set is open (not invented here).

**Implicit interfaces.** The players-screen statics do not follow o32: they take
registers and caller stack slots from their caller (`tools/playable/livein.py`, CFG
liveness with delay slots, likely branches and jump tables): 0x80394B00 reads s0 (player)
and s1; 0x80396FA0 reads s0, fp, s4, s6 and the caller's sp+0; 0x80394DD8 and
0x80397AD8 read the byte at the caller's sp+3 (the low byte of a word the caller stores
at sp+0: the player index); 0x80395E8C reads s0, s1; 0x803968C0 s3 and sp+0; 0x803A7B58
s2. A C port makes each an explicit parameter; where the ROM value is whatever the
register held (e.g. 0x80395E8C's s1 on paths where 0x8039842C has not set it), the port
must carry that value, not invent one: to be settled per path when 0x8039842C is ported.

**0x800A6244 owner: front end** (decided this batch). It is the UI projection
(`title_pos_calc`: 3D node -> s16 screen x / y for screen record idx), called by every
3D front-end draw and by the results screens; ported in `boot_menu.c`, registered in the
boot table (`hand_boot_register()`), oracle-validated (48 cases, 12/12 outcomes,
mutation survivors equivalent). The STUBS.md / registry label "brake_light_update" is
wrong.
## 6. Stubs owned by other lanes (reached, in order)

Batch 8: none (the discovery runs, which also run every unported function past the first stub as
ROM code, reach no other lane's stub up to car select either: everything they list is front-end
overlay A code or main-image functions only the front end calls, sec. 5). Another lane's *port*
breaks the attract run and will break every race load (sec. 4.7). `other_lanes.txt` unchanged
(status comment updated).

Previous batch: none. At the start of this batch the runs reached, at field 1, 0x80020598,
0x80010840 and 0x8001536C (MusyX start-up callees of the audio lane's then-new port of
0x800A5D34; `other_lanes.txt` did not list them, so every mode reported
`frames_before=0`) and 0x800992AC (music thread). During the batch the audio lane
registered ports of all of them; the runs now reach no audio stub and the boot runs 12
threads (the MusyX pair included; the thread table limit was raised from 11 to 16, the
per-thread shadow-stack slice reduced to 15 KB, deepest use measured 0x381 bytes, printed
as `stack_hw` in the SUMMARY line). `other_lanes.txt` keeps the five entries, with this
status.

## 7. Needs from the registry owner (`gamecore/ported`, owned by nobody this batch)

- **Registration.** The boot game ports are not registered globally yet
  (`gamecore/ported/hand/boot_adapters.c` not written): in production they would
  change the app's behaviour (it drives frames itself and keeps host shims for
  the OS calls these ports make). Proposed split: register the pure game ports
  (`hand_boot_register()` minus game_loop / threads / endpoints) once the app
  boots through `boot_run`.
- **Overlay-aware dispatch** (sec. 3) belongs in `rt/pp_registry.c`: an overlay
  entry needs its image, not only its address.
- **Supersedes:** musyx `audio_frame_sync` holdback (0x80097798 is the resource
  request; boot hand port validated, sec. 4); `game_loop` (STUBS.md #5) ported.
- **Concurrent lanes:** `hand/audio_adapters.c` (audio lane, this batch)
  registers `osYieldThread 0x80010110` and `osAiSetNextBuffer 0x8000BE70`
  globally; inside `boot_run` the boot kernel entries replace them (blocking
  yield; AI buffer -> the audio hook). The audio lane's thread code should run
  under `boot_run` the same way (the two audio stubs of sec. 6 are its entry).
- **0x8008E398 return value.** The generated port (`gen/game_loop/sign_extend_call.c`,
  registry 'v') drops the return value of 0x8008E26C that the ROM returns in v0; the main
  menu stores it as each row's object handle. The boot table registers a correct port
  (`boot_menu.c fe_object_create_s16`, 'i', oracle-validated); the registry entry should
  become 'i' (label: object-create wrapper, not "sign_extend_call").
- **0x800A6244** is the front end's `title_pos_calc` (sec. 5): it has no registry entry;
  the boot table carries it until the boot game ports are registered globally.
- **Batch 8, main image:** 0x800D7DC4 / 0x800D7D40 (labels "render_results_screen" /
  "render_replay_ui" are wrong: they release the 4 player slots' objects 0x80111998 + 0x440 q and the
  sound 0x80113ED8; 0x800D7D40 takes the slot in s4) have only unvalidated wave-2 ui copies
  (`gamecore/wave2/ui/unvalidated/`), no registry entry; the boot table carries validated ports
  (sec. 11). The registration of all boot game ports through `gamecore/ported/hand/boot_adapters.c`
  (`hand_boot_register()`) is still not done: that path is not in this lane's owned paths; the
  front-end overlay entries need `pp_ovl_dispatch(1, ..)` there (docs/073 sec. 1).
- **Batch 8, 0x80095FD8** (`gen/audio/audio_reverb_update.c`): the ROM reads the address in a1 and
  the tag in a2, the generated port reads a0 / a1 (sec. 4.7).
- **Signatures seen:** `music_tempo_adjust 0x800BE9E8` registry "iii", ROM
  callers pass 5 words (0x803A6AD8); `hud_setup` label for 0x800C8B8C is the
  graphics start-up; `audio_dma_sync 0x80097470` / `audio_task_complete
  0x800974EC` are arena allocators, `audio_loop_control 0x800962D4` a clear,
  `sound_play_menu 0x800CC3C0` / `audio_effect_process 0x800960D4` the heap
  alloc / free used by inflate_rom.

## 8. Documented divergences (host hardware, invisible to the game)

- Message-queue waiters are kept host-side (the ROM links them into
  `mtqueue`/`fullqueue`; those lists stay `__osThreadTail`). Only libultra reads
  them.
- Thread stacks are slices of the 256 KB scratch above RDRAM (the ROM's stack
  areas in RDRAM stay as the game left them); hand-port frames are the ROM's.
- No PI manager thread (`__osDevMgrMain`): DMA completes synchronously at
  `osPiStartDma` (completion message at once).
- `inflate_rom` / LZSS endpoints: output bytes from the resources folder; the
  compressed bytes in the 4 KB window 0x80084A50 and the decoder tables in the
  0x2EE0-byte work area are not reproduced (scratch the game never reads back);
  globals, heap calls and return values are the ROM's.
- `osSetIntMask` returns 0; `__osDisableInt` returns 1 (thread context); events
  are never delivered inside a disable/restore pair anyway.
- PIF: four standard controllers, no Controller Pak (status 0x02, as the menu
  captures a1/c1); pad 1 from the script.
- RSP tasks complete at the next hardware step (no RSP timing); `osSpTaskYielded`
  is 0.
- `boot_main`'s a0 (whatever the IPL3 left) is 0; it only travels as the thread
  arguments.
- PI reads past the 12 MB ROM return open-bus data (low address half twice).
- LZSS endpoint: the two 4 KB windows keep their previous contents (the ROM leaves the
  last compressed bytes there; never read back); the globals are the ROM's (sec. 4.5).
- AI (batch 8): the two-entry DMA FIFO. A buffer plays len / 4 stereo frames at
  osViClock / (AI_DACRATE + 1) frames/s (AI_DACRATE from `osAiSetFrequency` 0x8000BF00, the audio
  lane's host variable `gc_ai_dacrate`; one field while none is programmed); when the playing buffer
  ends the next queued one starts and the AI interrupt is raised (OS_EVENT_AI 6, delivered through
  `__osEventStateTab` like the other events, ordered with the timer and VI events by COUNT).
  `osAiSetNextBuffer` returns -1 and writes nothing while the FIFO is full (what `__osAiDeviceBusy`
  0x8000FB60 reads, AI_STATUS bit 31); otherwise as before: the audio hook gets the played range
  `buf` / `size`, the RDRAM `hdwrBugFlag` 0x8002C3C0 is the ROM's (sec. 4.6). This is the audio
  lane's proposal (docs/063 sec. 11.4, `tools/audio/boot/boot_ai_event.patch`) applied, plus the
  FIFO-full case. Effect: the AI thread 0x80010A40 gets its events and the audio frame builds
  tasks under the booted game (title_menu, 1200 fields: 1197 audio tasks, 2296 AI events; 0 / 0
  before). For the audio lane: the patch is in; `tools/audio/boot/build.sh` needs no BOOT_DIR copy.
- PI DMA (batch 8): `osPiStartDma` reads cartridge offset `devAddr & 0x0FFFFFFF` (the PI manager's
  DMA routine 0x8000DDA0 writes `PI_CART_ADDR = (0xB0000000 | devAddr) & 0x1FFFFFFF`), so the KSEG1
  addresses MusyX's sample streaming builds (0xB0xxxxxx) read the right bytes; the OSIoMesg keeps
  the caller's devAddr (docs/073 sec. 6). Those streams now run: 651 PI DMAs in title_menu.

## 9. Tools

- `tools/playable/run [--resources DIR] [--fields N] [--script F] [--trace] [--verbose] [--stop-at-stub] [--dump-on-die FILE]`
  — one run; `--modes` runs every `tools/playable/scripts/*.txt` (table: + game mode 0x8014A110 and
  the states visited). Script lines: `FIELD BUTTONS_HEX [X Y] [HOLD] [PAD]` (PAD 0..3, default 0 =
  pad 1). `--dump-on-die` writes the 8 MB mirror at a fault (big-endian) for analysis.
  SUMMARY adds `ai=` (AI interrupts), `game_mode=`, `players=`.
- `tools/playable/run --discover [args | --modes]` — DEVELOPMENT-ONLY reach discovery
  (`tools/playable/discover.c`, linked into a second binary `run_discover` instead of the
  production stub sink): an unported call is recorded exactly like a stub, then the resident ROM
  code runs in the mipsi interpreter on the live mirror (every `jal` to a ported address goes back
  to the C port, shims included), so the run continues past the first stub and lists what the game
  reaches next (label `rom@SITE` = reached from inside a ROM-run function). Nothing it runs counts
  as a port; it never ships. Known limit: a ROM function that busy-waits on another thread (the
  SELECT TRACK screen's resource wait at 0x8038BA20) exhausts the per-call budget (20 M
  instructions) every frame, which makes the car-select part slow.
  Output: `STUB` (reach order: field, game frame, state), `STATE` changes,
  `PLAYABLE` (first own stub), `SUMMARY` (swaps, gfx / audio tasks, SI reads,
  resource loads, inflates, threads), on a fault `DIED` + thread table.
- `tools/playable/make_resources.py DIR` — the resources folder.
- `tools/playable/mdis.py ADDR [N|fn] [--dump D]` — disassembly (capstone) with
  registry names; `--dump` for overlay code (a1/c1/s_before: image A).
- `tools/playable/livein.py ADDR.. [--dump D] [--calls]` — implicit interface of a ROM
  function: registers it may read before writing them (CFG backward liveness; delay
  slots, likely branches, jump tables; overlay callees' live-ins propagate to the call
  site; callee-saved spill / reload pairs are not uses) and the caller-frame words it reads.
- scripts: `title`, `title_menu`, `attract`, `menu_options`, `menu_audio`, `menu_video`,
  `race`, `stunt`, `obstacle`, `battle` (sec. 0).
- `gamecore/boot/test.sh` — oracle + smoke (+ `BOOT_MUTATION=1`).

## 10. Files

batch 8: new `gamecore/boot/boot_players.c`, `gamecore/boot/boot_mode.c`, `tools/playable/discover.c`,
`dumps/boot/{modes_table_batch8_start.txt,discover_*.log}`; changed `boot_os.c` (PI DMA offset, AI
FIFO + interrupt), `boot.h` (ai_events), `boot_menu.c` (`fe_marker_follow` shared), `boot_frontend.c` /
`boot_adapters.c` (registration), `test.sh`, `test/{oracle_boot.c (IPA register logging flags a/b/c/k,
target argregs, .gz dumps, 40 stubs), gen_cases_boot.py, cases_boot.txt, mutate_boot.py}`,
`tools/playable/{run (--discover, table columns), run.c (pad field, --dump-on-die, SUMMARY fields),
other_lanes.txt, scripts/battle.txt, scripts/obstacle.txt (note)}`, `gamecore/frontend/STATUS.md`
(note), `dumps/boot/*`.


frontend batch: new `gamecore/boot/boot_menu.c`, `gamecore/boot/test/lzss_check.c`,
`tools/playable/livein.py`, `tools/playable/scripts/{attract,menu_options,menu_audio,menu_video}.txt`;
changed `boot_os.c` (thread limit, stack high-water, osAiSetNextBuffer), `boot_res.c`
(compressed sizes), `boot_spine.c` (LZSS globals), `boot_frontend.c` / `boot_adapters.c`
(registration), `boot.h`, `test.sh`, `test/{oracle_boot.c,oracle_stubs.c,gen_cases_boot.py,
cases_boot.txt,mutate_boot.py}`, `tools/playable/{run,run.c,make_resources.py,other_lanes.txt}`,
the four mode scripts, `dumps/boot/*`.

new: `gamecore/boot/{boot.h,boot_os.c,boot_res.c,boot_spine.c,boot_sched.c,boot_libultra.c,boot_vi.c,boot_gfx.c,boot_overlay.c,boot_frontend.c,boot_adapters.c,test.sh}`,
`gamecore/boot/test/{oracle_boot.c,oracle_stubs.c,gen_cases_boot.py,cases_boot.txt,mutate_boot.py}`,
`tools/playable/{run,run.c,make_resources.py,mdis.py,other_lanes.txt,scripts/*.txt}`,
`dumps/boot/*` (mode logs, oracle summary, open branches), this doc.

## 11. Batch 8: the players screen and SELECT MODE on real C

### 11.1 Ports

All hand-written 1:1 from the disassembly (`mdis.py ADDR fn --dump gamecore/frontend/fixtures/players.bin.gz`
/ `mode.bin.gz`), ROM frame sizes kept, every ROM store and call kept in order; the header comment of
each function states its behaviour and data. They supersede the front-end lane's mirror-API T1 C
(`gamecore/frontend/fe_mode_select.c`, used as a reading aid only, every line re-derived from the ROM)
and register-level translations (`fe_t3_gen.c`) for these addresses; the boot run never used those.

| address | function (boot name) | notes |
|---|---|---|
| 0x8039842C | `fe_players_screen` | state 0x20; entry check of the cars (default slot 0x80146150 + 4 i or listed in 0x8012E6E0) -> straight to 0x40, else the screen; jump table 0x803B94EC over the per-player sub-state 0x803BACE0 |
| 0x80397FFC | `fe_players_setup` | one-time set-up; the rows-that-fit division keeps the IDO `break 7 / 6` traps as a fault (`pp_div_s32`) |
| 0x80394834 | `fe_players_pads` | per-pad slot status 0x803BAC20 (-4 / -1 / -2 / -3 / car count) and busy word 0x803BAC68 |
| 0x80394564 | `fe_players_rows` | a1 = player or -1 (a0 not read): the 14-byte row flags 0x803BAD00 / 0x803BAD40 + 14 p and their count 0x803BAD78 |
| 0x80394B00 | `fe_players_enter` | s0 = player, s1 = new sub-state (0 / 3 / 4 special) |
| 0x80397AD8 | `fe_players_entry` | player = low byte of the caller's word sp+0: the 22 records of block 0x803B470C + 0x580 p |
| 0x80396FA0 | `fe_players_choose` | sub-state 0, s0 = player: cursor rows 0..13, the car-object list walks (R+0 next, R+4 back, head 0x8012E6E0 / tail 0x8012E6E4) |
| 0x80395E24, 0x80396F44, 0x80396EE8 | `fe_players_car_taken`, `_other3`, `_other4` | (a0 obj, a2 player) / (a1 player): pure tests, s8 loop counters |
| 0x803949CC | `fe_players_leave` | releases the 22 x n objects, UI elements, sound; layout count 1 |
| 0x800D7DC4, 0x800D7D40 | `fe_slots_release`, `fe_slot_release` | main image; 0x800D7D40 takes the slot in s4 |
| 0x80399D10 | `fe_mode_screen` | state 0x40 (jump table 0x803B9560: mode = selection, CIRCUIT -> 0x4000, others -> 0x80) |
| 0x803998C0 | `fe_mode_setup` | the selection from player 1's car (0x800CDED8, table 0x803B9548: 1..6 kept) |
| 0x803993EC | `fe_mode_animate` | the bar's follow speed 0x803BAC18 uses the main menu's limiter, now shared (`fe_marker_follow`, boot_menu.c) |
| 0x80399394 | `fe_mode_enabled` | table 0x803B4679 [players * 7 + mode]; OBSTACLE also 0x800F7644 (0x12) |

**Implicit interfaces (sec. 5 "to be settled per path", done for these):** every s-register / stack
input livein.py reported was checked against the paths. Real inputs, made explicit parameters: s0
(0x80396FA0, 0x80394B00, 0x80395E8C), s1 (0x80394B00), s3 (0x803968C0), s4 (0x800D7D40), the caller's
sp+0 low byte (0x80394DD8, 0x80397AD8), a1 / a2 without a0 (0x80394564, 0x80395E24, 0x80396F44,
0x80396EE8). Not inputs (written before every read on every path, livein's report is conservative
through callee live-ins): s4 / s6 / fp of 0x80396FA0, s1 of 0x80395E8C; 0x80396FA0 and 0x803968C0
store s0 / s3 into the caller's home slot sp+0 and read it back (a spill into the caller's frame,
shadow stack here, never read by the caller before it rewrites it). Every caller already sets the
input on every path (the handler writes sp+0 before each 0x80394DD8 call; s1 = 0 before each
0x80394B00 call), so no "whatever the register held" value is involved.

### 11.2 Validation

Oracle (`gamecore/boot/test.sh`): the oracle gained (all in `test/oracle_boot.c`, my path)
- target `argregs`: where REF gets the arguments of a front-end static (`"s0,s1"`, `"sp+0"`, `"s4"`);
- stub log flags `a` / `b` / `c` / `k`: a second log entry with s0 / s1 / s3 / the caller's sp+0
  word at the call, so a stubbed callee's implicit interface is compared too (only the flagged
  registers: logging every s-register would compare caller garbage);
- `.gz` dumps (the front-end lane's emulator dumps of each screen, unpacked once to `$BOOT_ORACLE_CACHE`
  or /tmp) and 40 stubs per case.

| target | differentials | ROM branch outcomes | open outcomes |
|---|---|---|---|
| fe_players 0x8039842C | 63/63 | 100/102 | 0x803989F4 (blez a1 under s1 < a1), 0x80398AAC (confirm 2 with no players: the all-in-sub-state-1 test makes it confirm 1): dead |
| fe_pl_setup 0x80397FFC | 22/22 | 26/30 | the division traps (break 7 / 6) |
| fe_pl_pads 0x80394834 | 14/14 | 28/28 | |
| fe_pl_rows 0x80394564 | 33/33 | 33/34 | 0x80394790: shown flag B[1] is never 0 (dead) |
| fe_pl_enter 0x80394B00 | 65/65 | 37/40 | sign test of byte << 2, empty list on the listed path, walk ending without the listed object: dead |
| fe_pl_entry 0x80397AD8 | 18/18 | 26/26 | |
| fe_pl_choose 0x80396FA0 | 167/167 | 183/194 | 11 open, list-walk mismatch arms of the search / up / down loops (`dumps/boot/branches_unexecuted.txt`) |
| fe_pl_taken / oth3 / oth4 | 144 / 36 / 36 | 100 % | |
| fe_pl_leave 0x803949CC | 9/9 | 12/12 | |
| slots_rel 0x800D7DC4 / slot_rel 0x800D7D40 | 10/10, 24/24 | 100 % | |
| fe_mode 0x80399D10 | 53/53 | 65/66 | 0x8039A118 confirm 1 with selection >= 7 (the enabled-mode search runs first): dead |
| fe_mode_setup 0x803998C0 | 22/22 | 10/10 | |
| fe_mode_anim 0x803993EC | 19/19 | 41/42 | |
| fe_mode_en 0x80399394 | 51/51 | 4/4 | |

States: real emulator dumps of the players screen (`m64ctl/fr_1200`, `menu_dl_p1`,
`fixtures/players`), SELECT MODE (`fixtures/mode`), plus designed perturbations: fake car objects /
lists laid out as the game links them (node -> R: next, back, id chain), every sub-state, input
bit, cursor row, list position, unlock / player-count combination (`test/gen_cases_boot.py`, the
"players screen" / "SELECT MODE" sections). Callees the interpreter cannot run (object / text /
display-list allocators on dumps without a live pool) are stubbed on both sides with their
arguments logged.

Mutation: sec. 11.3.

### 11.3 Mutation

`python3 gamecore/boot/test/mutate_boot.py --file gamecore/boot/<file>` (the batch's method, sec. 4.3;
targets and function lists for the two new files added to `test/mutate_boot.py`):

| file | killed | rate |
|---|---|---|
| boot_players.c | 1045 / 1106 | 94.5 % |
| boot_mode.c | 427 / 442 | 96.6 % |
| boot_menu.c (re-run: `marker_follow` -> shared `fe_marker_follow`) | 752 / 762 | 98.7 % |

A first run (boot_players.c 991/1106 = 89.6 %, boot_mode.c 419/442) showed deleted stores whose
target already held the stored value in every case; designed stale-value cases were added (layout
floats 0x803B5D0C.., per-player bytes / s16 / words, confirm request, slot words, mode positions) and
killed 62 of them. Remaining survivors (`dumps/boot/mutation.txt`): `<` -> `<=` / constant + 1 on
row bounds where the extra row is rewritten later in the same function (the 8 row flags, the copy of
B[3..10]) or cannot occur (cursor rows 3..10 / 14: the row word is never 2 / 13 there, as the entry
search already moved it); deleted `x * 1.0` stores (identity for every non-NaN; the ROM's
`mul.s .., 1.0` is kept in the port); loads of a neighbouring byte whose value equals the original in
every state (input word +5 vs +4, both 0 on the paths that reach the sound calls); address + 1 on
the word clears of words already 0 (0x80154618, 0x803BA868, 0x803B5ED4). They are not
behaviour-changing on any reachable state found so far; worklist for more designed cases: nonzero
input words on the 0x2000 / 0x400 / 0x800 paths of 0x80396FA0.

