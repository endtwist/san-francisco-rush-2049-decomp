# 111 — Controller Pak and Rumble Pak (batch 15, lane P)

Goal: give the boot path (runner and apps) a working Controller Pak and Rumble Pak, so that the game's own
pak code runs, and close the 28 live PLATFORM rows of docs/070 "Batch 14, item 1" (the whole Controller
Pak file system and rumble, plus `dll_remove`, `__osPopThread`, `__osProbeTLB`) under the docs/056 sec. 9
rule: a PLATFORM function is done (REPLACED) when a named host replacement exists in a platform-layer file
and a gate runs it.

## 1. Summary

- **Hardware, emulated:** `gamecore/boot/boot_pak.c` is the accessory slot of each controller: a Controller
  Pak (32 KB SRAM in an image file, the real libultra layout), a Rumble Pak (a motor), or nothing. The PIF
  model of `boot_os.c` routes the joybus accessory commands (status byte, 0x02 read, 0x03 write) to it.
- **Library, replaced:** `gamecore/boot/boot_pfs.c` is the ROM's libultra Controller Pak file system and
  Rumble Pak code, hand-ported from the decomp's byte-matched C (and from the ROM words where the decomp
  has no C), running on the RDRAM mirror and reaching the hardware only through the SI calls of the boot
  lane. So the game's own sequence of pak commands, CRCs, retries, ID repair and checker runs against the
  emulated accessory. 33 entries at the ROM addresses, installed by `boot_install()`.
- **Without an accessory nothing changes:** status byte 0x02 as before, accessory commands unanswered as
  before, and the library is never called (the game checks the status first). Every no-pak gate is
  unchanged (sec. 7).
- **The game with a pak now behaves as in the emulator** where the port has the game code: boot with two
  paks makes exactly the emulator's library calls (2 osPfsInitPak, 2 osPfsFreeBlocks, 32 osPfsFileState)
  and goes to the title by itself; a Rumble Pak is detected and the motor runs in races; pulls, re-inserts
  and swaps are seen; a whole ghost race runs with a pak.
- **Two game-side fixes were needed** (sec. 5): the pak manager port `track_render_process` 0x800A377C had a
  frame bug that made every pak NOPACK (and overran its caller's frame), and the factory-blank image needs
  a per-pak serial, because the game tells paks apart by the whole ID.
- **Coverage:** PLATFORM 28 -> 0; live done 1049 -> **1077** of 1664 (REPLACED 91 -> 119).
- **Apps:** controller 1 has a Controller Pak by default (image in the app's data folder); `RUSH_PAK`
  chooses (`1:rumble`, `none`, ...). Rumble Pak motor -> SDL GameController rumble (Windows) / Game
  Controller haptics (Mac).
- **Still open:** the CONTROLLER PAK manager screen 0x803990D0 is still not reached in the port, for reasons
  outside the pak (sec. 8): holding START at power-on is not seen by the first state-2 pass (boot timing,
  docs/084 sec. 3a), and the PLAYER 1 screen's CONTROLLER PAK row runs unported front-end code
  (players_sub3 0x803968C0). Creating a note from the menus needs the same row.

## 2. The accessory (`boot_pak.c`, emulated hardware)

| Joybus | Controller Pak | Rumble Pak | none |
|---|---|---|---|
| status (0x00 / 0xFF), byte 3 | 0x01 (| 0x02 once after a change) | 0x01 (| 0x02 once after a change) | 0x02 (unchanged) |
| 0x02 read {addr hi, addr lo / CRC} | 0x0000-0x7FFF SRAM; 0x8000+ reads 0 | 0x8000-0x8FFF reads 0x80, else 0 | unanswered (rx 0x80) |
| 0x03 write | 0x0000-0x7FFF SRAM (written through to the file at once); 0x8000+ ignored | 0xC000-0xCFFF: motor = data byte 0 != 0 | unanswered (rx 0x80) |
| data CRC | CRC-8 polynomial 0x85 over the 32 bytes (same bit order as `__osContDataCrc`) | same | - |

- The 0x02 "changed" bit is what libultra's `__osPfsGetStatus` reports as PFS_ERR_NEW_PACK. It is set by an
  insert or swap after power-on and cleared by the next status answer; accessories inserted before power-on
  are not a change (`boot_pak_power_on`, called by `boot_run`).
- No bank switching on the 32 KB pak: libultra's ID repair (`__osRepairPackId`) then counts one bank, as on
  a real 32 KB pak.
- A missing image file is created blank and formatted the way a new pak leaves the factory: four copies of
  the 32-byte pack ID (blocks 1, 3, 4, 6; formatted bit set, 1 bank, checksums), inode table and mirror
  (pages 1-2: pages 5-127 free, checksum byte), empty 16-entry directory, zero data. Hardware state, nothing
  from the ROM. Each pak gets its own serial (FNV-1a of the file name, or "PAK1".."PAK4" for a pak in memory):
  see sec. 5.2. The image format is the raw 32 KB SRAM, the same as a mupen64plus per-pak .mpk file.
- API (`boot.h`): `boot_pak_insert(port, kind, path)` (any time: hot-plug; MEM with path NULL puts the same
  pak back, or a blank one), `boot_pak_kind`, `boot_pak_motor`, `boot_pak_motor_hook`, `boot_pak_image`,
  `boot_pak_counts`, `boot_pak_format[_serial]`, `boot_pak_crc`; PIF side `boot_pak_status`,
  `boot_pak_joybus`; tests `boot_os_pif_exec` (one 64-byte block through the PIF model).

## 3. The library (`boot_pfs.c`, REPLACED)

Hand-ported from `SFRush2049-decomp/src/rom/lib_a810 .. lib_f700` (byte-matched, full-ROM SHA-1 gate) and,
for the four functions the decomp only has as words (`__osPfsRWInode`, `__osContRamWrite`, the two CRCs)
and `osPfsRepairId` (asm only), from the ROM words. Everything works on the mirror the way the ROM does
(OSPfs, directory entries, inode tables, the game's buffers; local buffers in a frame on the thread's
shadow stack); the SI is reached only through `__osSiGetAccess` / `__osSiRelAccess` (boot_libultra.c),
`__osSiRawStartDma` and `osRecvMesg` on the caller's queue (boot_os.c). Mirror data from the ROM's lui/addiu
pairs: `__osPfsPifRam` 0x80037F60, `__osContLastCmd` 0x80037AE0 (shared with boot_libultra.c's controller
reads: after a pak command the next `osContStartReadData` rebuilds its block), `__osPfsLastChannel`
0x8003C4C0, the inode cache 0x80037CB0 with channel 0x8003C4D0 and bank 0x8003C4D4, `__osMotorPifBuf`
0x80037B30.

The ROM's symbol names are partly wrong for this library (docs/060 already found osPfsChecker_full =
osStopThread, osPfsReAllocate = osGetThreadPri). The real identities, from the matched C and the words:

| ROM addr | inventory / decomp name | real libultra function | source |
|---|---|---|---|
| 0x80009C10 | osPfsInitPak | osPfsInitPak | lib_a810 C |
| 0x80009E18 | __osTimerInterrupt | __osPfsCheckRamArea | lib_a810 C |
| 0x80009F20 | osMotorInit | __osMotorAccess (osMotorStart / osMotorStop) | lib_ab20 C |
| 0x8000A088 | __osMotorAccess | _MakeMotorData | lib_ab20 C |
| 0x8000A194 | osMotorStart | osMotorInit | lib_ab20 C |
| 0x8000A2F0 | osMotorStop | osPfsRepairId | ROM words |
| 0x8000A350 | osPfsAllocate | osPfsFindFile | lib_af50 C |
| 0x8000A520 | osPfsDeleteFile | osPfsFileState | lib_b120 C |
| 0x8000A700 | osPfsRename | osPfsDeleteFile | lib_b300 C |
| 0x8000A8D8 | osPfsFindFile | __osPfsReleasePages | lib_b300 C |
| 0x8000A970 | osPfsReadWriteFile | osPfsAllocateFile | lib_b570 C |
| 0x8000ACA4 | __osPfsDeclearPage | __osPfsDeclearPage | lib_b570 C |
| 0x8000ADF0 | osPfsGetFileStat | __osPfsGetNextPage | lib_b9f0 C |
| 0x8000AEC4 | osPfsGetFileSize | osPfsReadWriteFile | lib_b9f0 C |
| 0x8000B240 | osPfsFreeBlocks | osPfsFreeBlocks | lib_be40 C |
| 0x8000B3E0 | osPfsChecker | osPfsChecker | lib_bfe0 C |
| 0x8000B918 | __osPfsCheckPages | corrupted_init | lib_bfe0 C |
| 0x8000BBF0 | __osPfsPageCheck | corrupted | lib_bfe0 C |
| 0x8000E620 | osContStartReadData | __osPfsGetStatus | lib_f160 C |
| 0x8000E6F0 | __osContBuildRequest | __osPfsRequestOneChannel | lib_f160 C |
| 0x8000E7B4 | __osContParseResponse | __osPfsGetOneChannelData | lib_f160 C |
| 0x8000E850 | __osPfsSelectBank | __osPfsSelectBank | lib_f450 C |
| 0x8000E8D0 | __osContRamRead | __osContRamRead | lib_f4d0 C |
| 0x8000EB00 | __osSumcalc | __osSumcalc | lib_f700 C |
| 0x8000EB74 | __osIdCheckSum | __osIdCheckSum | lib_f700 C |
| 0x8000EC70 | __osRepairId | __osRepairPackId | lib_f700 C |
| 0x8000EFC0 | __osCheckId | __osCheckPackId | lib_f700 C |
| 0x8000F124 | __osGetId | __osGetId | lib_f700 C |
| 0x8000F2D0 | osPfsReadWriteFile_pages | __osCheckId | lib_f700 C |
| 0x8000F3A4 | __osPfsRWInode | __osPfsRWInode (one-bank inode cache) | ROM words |
| 0x8000F680 | __osContRamWrite | __osContRamWrite | ROM words |
| 0x8000F9F0 | __osContAddressCrc | __osContAddressCrc | ROM words |
| 0x8000FAC0 | __osContDataCrc | __osContDataCrc | ROM words |

The game calls 0x80009C10, 0x80009F20, 0x8000A194, 0x8000A2F0, 0x8000A520, 0x8000A700, 0x8000A970,
0x8000AEC4 and 0x8000B240; the others are internal. Before this lane the three called ones the docs/060 shim
table had (0x80009F20, 0x8000A194, 0x8000A520) answered "no pak" (1) with a STUB line, and the rest were
loud stubs (osPfsInitPak returned 0). Those shims stay for the non-boot builds; on the boot path the
boot_pfs.c entries come first (hand table).

Divergences, none visible to the game:
- frame layouts are the host's (PLATFORM functions are never compared word for word);
- `osPfsAllocateFile` writes directory bytes +8 (status) and +9 (reserved) as 0 where the ROM leaves its
  frame bytes; a new note therefore reads PFS_ERR_BAD_DATA until its first write, which sets the
  "occupied" status bit (the ROM's value depended on stack contents);
- `_MakeMotorData` writes 0 data bytes where the ROM leaves stack bytes (`__osMotorAccess` overwrites them
  before every send).

`BOOT_PFS_TRACE=1` prints one stderr line per call of a game-called entry point with its arguments and
result (the pak gate counts them).

The three other live rows: `__osDequeueThread` 0x8000C050 (decomp `dll_remove`) and `__osPopThread`
0x8000D10C are what the host scheduler of boot_os.c does in `reschedule()` / `highest_runnable()` and the
state changes of stop / destroy / blocking (no ROM queue is walked); `__osProbeTLB` 0x8000FCB0 is the TLB
branch of osVirtualToPhysical, answered as on an N64 with no TLB entry mapped (the game maps none): -1,
loudly (`pp_shim_osVirtualToPhysical`, used by `k_sp_task_load`). Named in the doc comments of that code
(boot_os.c, gate modes).

## 4. Runner, sessions, gate

`tools/playable/run`:
- `--pak P:KIND[:FILE]` (P 1..4; `none`, `mem` (FILE = image, created when missing; no FILE: in memory),
  `rumble`); `--pak-env`: the session's `#env M64COV_PADS=...` line (the emulator's pak setup) sets them;
  `--pak-dump P FILE` writes the image at the end.
- Either one turns on the session command `pak P none|mem|rumble` (hot-plug; ignored as before without
  them, so every existing script runs unchanged). Lines `PAKSET`, `RUMBLE field=.. port=.. on=..`, and at
  the end `PAK port=.. kind=.. reads=.. writes=.. motor_on=..`.

`tools/playable/scripts/pak/`: `boot2` (two paks to the MAIN MENU), `rumble` (copy of the emulator session
rumble), `hotplug` (race and pause parts of pakhotplug2; its power-cycle part needs `reset hard`, which the
runner does not have), `ghost` (the emulator session ghost with its pak). They include the emulator
sessions' `_to_*.inc` files from tools/coverage/sessions.

**Gate `tools/gate/pak.sh`** (the gate of boot_pfs.c and boot_pak.c in `tools/port/replaced.py`):
1. `tools/gate/pak_selftest.c`: the library at the ROM addresses (through the dispatch table) against the
   accessory through the PIF model, with the SI reduced to the block moves (59 checks): no accessory
   (NOPACK), blank pak (geometry, 123 free pages, empty directory, osMotorInit = DEVICE), allocate (free
   pages 123 -> 97), find, file state, BAD_DATA before the first write, write / read back 0x1A00 bytes,
   partial read across a page, invalid offsets, EXIST, DATA_FULL, 15 more notes, DIR_FULL, delete (pages
   back), checker on a sound pak, pull (NOPACK) and put back from the file (NEW_PACK, then the notes and
   data are there), swap to another pak (NEW_PACK on the old OSPfs), broken primary ID (backup used, all
   four copies rewritten), broken chain (osPfsChecker drops the note, CORRUPTED), all IDs broken
   (ID_FATAL, ID_BROKEN; osPfsRepairId writes a new ID after the bank count), Rumble Pak (InitPak = DEVICE,
   osMotorInit, motor on / off with the 0xEB / 0x00 answers, pulled = 0x80).
2. `tools/gate/mpk_check.py`: an independent check of the images (written from the libultra layout, not
   from boot_pak.c): ID checksums, inode checksum and mirror, chains, no shared or free-marked used page.
3. The game booted with accessories (the four sessions above), verdicts in sec. 6.

`tools/port/replaced.py`: GATE map entries for boot_pfs.c / boot_pak.c (gate `pak`); and the ROM address now
wins over the name when it decides which platform file replaces a row (with scrambled names, the name match
had credited e.g. 0x80009E18 "__osTimerInterrupt" to the real timer code in boot_os.c).

## 5. Game-side fixes found by the first runs with a pak

### 5.1 track_render_process 0x800A377C (wave2/ui override; the pak manager poll)

The ROM keeps a whole OSPfs in its frame at sp+0x138 (0x68 bytes) and after `osPfsInitPak` tests
`lw t9, 0x13C(sp)` (pfs->queue, still 0 when InitPak failed before setting it) to force NOPACK. The override
had a 48-byte frame, copied the 0x68-byte OSPfs to `_fp+8` (over the caller's frame), tested a C local
instead of pfs->queue (so every pak was NOPACK), compared the pack ID at `_fp+16` instead of `_fp+20`
(ROM sp+0x144 = pfs->id, 0x800A3D68 / 0x800A3EFC), and let the osRecvMesg message slots (ROM sp+0xFC.., outside
the OSPfs) overlap it. Now: frame 0x100, OSPfs at `_fp+8`, the queue test reads `_fp+12`, the ID compares
use `_fp+20`, the message slots `_fp+0x70`.. (never read). Copied to gen/ (the production build compiles
gen/). The wave2/ui oracle still passes on every context it has (53/53 differentials, 11 REF-faulted, 10
lines without their dump here). None of these paths run without a pak.

### 5.2 One serial per pak

With two factory-blank paks of identical IDs, the poll's other-port loop (block at 0x800A3EC8: the new pak's
ID against every other port's pak) took them for one pak moving between controllers and re-initialised the
ports alternately every 30 fields (100 osPfsInitPak per pak in 2200 frames; the emulator: 1). Real paks
carry distinct serial numbers; boot_pak.c writes one into serial_mid. Afterwards the calls equal the
emulator's.

## 6. Results

Pak gate (`GC_BUILD_DIR=/tmp/b15P-dev tools/gate/pak.sh`): **PASS**

| step | result | reference |
|---|---|---|
| selftest | 59 / 59 checks | - |
| selftest images | valid; A 15 notes, B empty, C 14 notes (checker removed one) | mpk_check.py |
| boot2 (two paks) | osPfsInitPak 2 (= 0), osPfsFreeBlocks 2, osPfsFileState 32; title at frame 246; MAIN MENU; 0 stubs | emulator pakhotplug2 / bootstart boot: 2 / 2 / 32, title at frame 242 |
| rumble | boot: osPfsInitPak = 11 (DEVICE) -> osMotorInit = 0; motor on 47 times in the race, __osMotorAccess 97 calls | emulator rumble: InitPak 1, osMotorInit 1 at boot, __osMotorAccess 68 (race) + 14 (pause) |
| hotplug | 5 inserts (pak, Rumble Pak swap, pak, controller 2 pak, pause), 7 osPfsInitPak, osMotorInit = 0 after the Rumble Pak swap, 11 (DEVICE) on the pak after it | emulator pakhotplug2 race phase: 4 osPfsInitPak |
| ghost | ghost race with a pak to the results (0x800000), 0 stubs | - |
| session images | 5 images valid | mpk_check.py |

Stubs in the pak sessions are the known game-code gaps only: voice_stop 0x800B438C (also without a pak) and
the pause menu's RUMBLE PAK item handler 0x8010BC84 (docs/095).

Coverage (`python3 tools/port/replaced.py`, `python3 tools/coverage/reachmap.py report`): PLATFORM 28 -> 0;
live 1664, **done 1077** (V3 841 + EMPTY 6 + NOMUT 109 + NOOUT 2 + REPLACED 119); batch 14: 1049.
`replaced.tsv`: the 8 rows still not done are not live (no ROM call site): osWritebackDCache_full, guLookAt,
guMtxL2F, osDpGetCounters, __umoddi3_alt, and the pak presence scan osPfsIsPlug 0x80010160 with its helpers
__osPfsRequestData 0x800102EC / __osPfsGetInitData 0x800103A0 (dead in this ROM).

No-pak gates: sec. 7.

## 7. Original behaviour without a pak

Without an accessory the PIF answers exactly as before (status 0x02, accessory commands unanswered), the
library entries are never called, and the boot is unchanged. Gate runs (distinct build dirs):

| gate | result |
|---|---|
| `GC_BUILD_DIR=/tmp/b15P-m tools/playable/run --modes` | **PASS**: modes table identical to batch 14 (/tmp/b14m: frames, stubs, final states, state paths of all 11 scripts); verdict PASS (the resources folder made with `GC_ROM` pointing at the main checkout ROM, the worktree has none) |
| `sh tools/gate/app_selftest.sh` (`/tmp/b15P-a`) | **ALL PASS** (build, swift build / test, 6 self-tests, main_thread_oracle 80/80, test_blend_mid x3) |
| `sh tools/gate/no_rom.sh --strict` (`/tmp/b15P-n`) | **PASS** (51833 cartridge accesses, 0 ROM reads, 0 misses, 0 code-guard stops) |
| `sh tools/gate/playable_keys.sh` (`/tmp/b15P-k`) | **PASS** (c02, v00, v14: 14 gated structures each, 0 mismatches) |

## 8. Open

1. **CONTROLLER PAK manager 0x803990D0 not reached.** Holding START at power-on: with a pak the boot now
   goes 2 -> 4 -> 8 as in the emulator, but the first state-2 pass still sees no START: the sim thread's pad
   read (0x800E73D8) delivers the first held word at field 31 (docs/084 sec. 3a: boot timing of the sim
   thread / SI, not the pak). From the menus: PLAYER 1 screen -> CONTROLLER PAK row runs players_sub3
   0x803968C0 (LANE, unported; first stub of the emulator session pakcreate in the runner).
2. **Note creation / reading from the game.** In the emulator only pakcreate writes a note (CREATE PLAYER),
   through players_sub3, track_process_main 0x800A2D4C (UNTESTED, not in production) and
   track_data_decompress 0x800A1F18; the pak manager's delete / copy paths call AdjustSpeed 0x800A2680
   and drone_set_catchup 0x800A2990 (both UNPORTED; names scrambled). The library calls they make are
   covered by the selftest; the game code is the front-end / ui lanes' work.
3. The pause menu's RUMBLE PAK item 0x8010BC84 (unported) and voice_stop 0x800B438C.
4. The runner has no `reset hard`, so pakhotplug2's power-cycle part does not run.

## 9. Apps

- gcb (`Rush2049-Mac/Sources/GameCoreBridge`): `gcb_pak_set(port, kind, path)`, `gcb_pak_kind`, `gcb_rumble(port)`,
  `gcb_pak_setup(dir)` (from `RUSH_PAK`, default `1:mem`; images `controller_pak_<n>.mpk` in `dir`), called
  before `gcb_boot_start`.
- Mac: images in `~/Library/Application Support/Rush2049`; each boot tick drives `Rumble` (PadInput.swift):
  a continuous CoreHaptics event on the first Game Controller's haptics engine while the motor runs.
- Windows: images in `SDL_GetPrefPath("Rush2049", "Rush2049")` (`%APPDATA%\Rush2049\Rush2049`);
  `SDL_GameControllerRumble` on the first controller, renewed every 400 ms while the motor runs.
- No controller or no rumble support: nothing happens. `RUSH_PAK=none` gives the no-pak boot (NO CONTROLLER
  PAK DETECTED screen); `RUSH_PAK=1:rumble` a Rumble Pak in controller 1 (an N64 controller holds one
  accessory). The image survives quits and crashes (every block write goes through to the file).

## 10. Files

New: `gamecore/boot/boot_pak.c`, `gamecore/boot/boot_pfs.c`, `tools/gate/pak.sh`, `tools/gate/pak_selftest.c`,
`tools/gate/mpk_check.py`, `tools/playable/scripts/pak/{boot2,rumble,hotplug,ghost}.txt`.
Changed: `gamecore/boot/{boot.h,boot_os.c,boot_adapters.c}`, `gamecore/wave2/ui/{overrides,gen}/track_render_process.c`,
`tools/playable/{run,run.c}`, `tools/gate/standalone.sh`, `tools/standalone/equiv.sh` (source lists),
`tools/port/replaced.py` (+ `data/replaced.tsv`), `tools/coverage/data/*` (regenerated),
`Rush2049-Mac/Sources/{GameCoreBridge/gcb.c,GameCoreBridge/include/gcb.h,Game/Game.swift,Input/PadInput.swift}`,
`Rush2049-Win/src/game.c`, `README.md`.
