# gamecore/modes — STATUS (docs/048-stunt-ghost-save.md)

`test.sh` builds `test_modes.c` + `stunt.c` + `ghost.c` + `pak.c` + core and must print 11 PASS lines.

| function | addr | size | tier | validation | state |
|---|---|---|---|---|---|
| stunt_award (trick award + landing bonus/score commit) | 0x800C1B60 | 1188 | T1 hand | 1500 mipsemu diff cases (ROM code) + live emulator landing capture (bp 0x800C1C70→0x800C1FF4, record/detector slices byte-equal); write-watch on SR_BEST fired at 0x800C1F20 | **validated** |
| stunt_detect_wheelie (type 7) | 0x800C2004 | 520 | T1 hand | 600 mipsemu diff cases | **validated** |
| stunt_detect_endo (type 8) | 0x800C220C | 524 | T1 hand | 600 mipsemu diff cases | **validated** |
| ghost_frame (record + playback + PAL/NTSC rate fix-up) | 0x800E5D64 | 1296 | T1 hand | 1500 mipsemu diff cases (616 record / 653 playback / 42 rate-adjust returns) + live: write-watch on ghost buffer fired at 0x800E6098; last recorded frame of a real GHOST RACE re-encoded from car state | **validated** (float→u32 overflow fix-up path not exercised) |
| pak_err_map | 0x800A1E94 | 132 | T1 hand | mipsemu diff, inputs −2..19 | **validated** |
| pak_str_encode (ASCII→pak charset) | 0x800A150C | 312 | T1 hand | 400 mipsemu diff cases + reproduces the note name in the emulator-written .mpk | **validated** |
| pak_dirty_mark (cache dirty bitmap set/clear) | 0x800A1DD4 | 192 | T1 hand | 500 mipsemu diff cases | **validated** |
| pak_dirty_next (first dirty run) | 0x800A1C6C | 360 | T1 hand | 500 mipsemu diff cases | **validated** |
| pak_pfs_list / pak_pfs_read (host .mpk reader) | — | — | host | emulator-written .mpk: 1 note NRUE/5D/"RUSH2049ABC"/"P"/9 pages, bytes == RAM cache @0x8028A580, pak-state slot == osPfsFileState | **validated** |

Mapped (static disassembly only, NOT decompiled):

| function | addr | what the code shows |
|---|---|---|
| pak flush | 0x800A1F18 | loop pak_dirty_next → osPfsReadWriteFile(PFS_WRITE) → pak_dirty_mark(clear) |
| pak note state check | 0x800A1A60 | osPfsFileState + 32-byte compare with cached state |
| pak_create | 0x800A2D4C | args (port, name, ext, size, company@sp+0x10, game_code@sp+0x14); size rounded to 256; osPfsAllocateFile |
| pak manager | 0x800A377C | osPfsInitPak / osPfsRepairId / osPfsFreeBlocks / osPfsFileState |
| player-note create | 0x800CD104 | pak_create(name, "P", 0x810, 0x3544, 'NRUE') |
| ghost-note create | 0x800CC040 | pak_create(sprintf("%s%d%s", ?, ghost#+1, "B"/"F"), "G", heap-block size, 0x3544, 'NRUE') |
| other stunt detectors | 0x800C2430 (types 0,1), 0x800C26C4 (4), 0x800C2944 (2,3), 0x800C2BE0 (5,6,9,11), 0x800C3578 (11) | callers of stunt_award |
| stunt results draw | 0x80101D84 | prints SR_TOTAL/SR_BEST with "%d" |

Stubs: `stunt_award` with type 10 or ≥12 prints a one-time `STUB:` line. The ROM reads an uninitialised stack word in that case. No ROM caller passes those types (all 12 call sites checked).
