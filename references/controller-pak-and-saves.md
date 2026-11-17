# Controller Pak, Rumble Pak and saves

Rush 2049 saves player profiles and ghosts on the Controller Pak and drives the Rumble Pak. This file
covers the pak notes the game writes, the per-port pak state and the pak poll, the note cache with its
dirty bitmap, the 0x810-byte player profile and every field in it, the ghost save block, the global
records tables, the Rumble Pak thread and the Controller Pak manager screen.

Code: `game/save/` (most pak and profile functions), `game/frontend/fe10_ptpak.c` (note open, note
flush, check and repair, ghost and profile note creation, the pak error box, the pak manager screen),
`game/modes/pak.c` (dirty bitmap helpers), `game/boot/boot_pfs.c` and `game/boot/boot_pak.c` (the libultra
pak library and the emulated accessory used by the apps). What the unlock rules read from the profile is
in `unlocks-and-cheats.md`; the ghost input recording itself is in `stunt-mode-and-ghosts.md`.

## The accessory, as the game sees it

The game talks to the pak through libultra over the joybus. Facts the game's code depends on:

- Controller status byte: bit 0 = an accessory is present, bit 1 = it changed since the last status
  (libultra reports this as PFS_ERR_NEW_PACK). 0x02 alone means no accessory.
- Command 0x02 reads and 0x03 writes 32 bytes at a 16-bit address, with an address CRC and a data CRC
  (CRC-8, polynomial 0x85).
- Controller Pak: 32 KB of SRAM at 0x0000-0x7FFF. A blank, formatted pak has four copies of the 32-byte
  pack ID (blocks 1, 3, 4, 6), the inode table and its mirror (pages 1-2), an empty 16-entry directory,
  and 123 free pages (pages 5-127).
- Rumble Pak: reads of 0x8000-0x8FFF return 0x80, which is how libultra tells it from a memory pak; a
  write to 0xC000-0xCFFF sets the motor (data byte 0 nonzero = on).
- Every pak carries its own serial number in the pack ID. The game tells paks apart by the whole
  32-byte ID, so two paks with identical IDs look to it like one pak moving between controllers.

At power-on with two paks inserted the game makes 2 `osPfsInitPak`, 2 `osPfsFreeBlocks` and 32
`osPfsFileState` calls (16 directory entries per pak). Booting with no Controller Pak shows the
NO CONTROLLER PAK DETECTED screen.

## The libultra pak library

These routines are in the boot segment. The game calls `osPfsInitPak`, `__osMotorAccess`,
`osMotorInit`, `osPfsRepairId`, `osPfsFileState`, `osPfsDeleteFile`, `osPfsAllocateFile`,
`osPfsReadWriteFile` and `osPfsFreeBlocks`; the others are internal.

| ROM | Function | ROM | Function |
|---|---|---|---|
| 0x80009C10 | `osPfsInitPak` | 0x8000E620 | `__osPfsGetStatus` |
| 0x80009E18 | `__osPfsCheckRamArea` | 0x8000E6F0 | `__osPfsRequestOneChannel` |
| 0x80009F20 | `__osMotorAccess` (start / stop) | 0x8000E7B4 | `__osPfsGetOneChannelData` |
| 0x8000A088 | `_MakeMotorData` | 0x8000E850 | `__osPfsSelectBank` |
| 0x8000A194 | `osMotorInit` | 0x8000E8D0 | `__osContRamRead` |
| 0x8000A2F0 | `osPfsRepairId` | 0x8000EB00 | `__osSumcalc` |
| 0x8000A350 | `osPfsFindFile` | 0x8000EB74 | `__osIdCheckSum` |
| 0x8000A520 | `osPfsFileState` | 0x8000EC70 | `__osRepairPackId` |
| 0x8000A700 | `osPfsDeleteFile` | 0x8000EFC0 | `__osCheckPackId` |
| 0x8000A8D8 | `__osPfsReleasePages` | 0x8000F124 | `__osGetId` |
| 0x8000A970 | `osPfsAllocateFile` | 0x8000F2D0 | `__osCheckId` |
| 0x8000ACA4 | `__osPfsDeclearPage` | 0x8000F3A4 | `__osPfsRWInode` (one-bank inode cache) |
| 0x8000ADF0 | `__osPfsGetNextPage` | 0x8000F680 | `__osContRamWrite` |
| 0x8000AEC4 | `osPfsReadWriteFile` | 0x8000F9F0 | `__osContAddressCrc` |
| 0x8000B240 | `osPfsFreeBlocks` | 0x8000FAC0 | `__osContDataCrc` |
| 0x8000B3E0 | `osPfsChecker` | 0x8000B918 / 0x8000BBF0 | `corrupted_init` / `corrupted` (checker helpers) |

`osPfsIsPlug` (0x80010160) and its helpers are in the ROM but never called. Library data: `__osPfsPifRam`
0x80037F60, `__osContLastCmd` 0x80037AE0, `__osPfsLastChannel` 0x8003C4C0, the inode cache 0x80037CB0
(channel 0x8003C4D0, bank 0x8003C4D4), `__osMotorPifBuf` 0x80037B30.

OSPfs layout: status +0, queue +4, channel +8, id[32] +0xC, label[32] +0x2C, version +0x4C, dir_size
+0x50, inode_table +0x54, minode_table +0x58, dir_table +0x5C, inode_start_page +0x60, banks +0x64,
activebank +0x65.

## The game's notes

| | Value |
|---|---|
| Game code | `NRUE` |
| Company code | `5D` (0x3544) |
| Note name | `RUSH2049` followed by the player's name, in Controller Pak font codes |
| Player note | extension `P`, 0x810 bytes rounded up to 0x900 (9 pages of 256 bytes) |
| Ghost note | extension `G`; name built with `sprintf("%s%d%s", ..., ghost number + 1, "B" or "F")`, B / F probably the track direction |

The game finds its notes by name: `pak_note_scan` (0x800C813C) walks each port's note list and keeps
notes whose name (+18) matches the game's note name (string 0x801211BC). A note whose suffix (+53)
matches 0x801211C8 is a ghost and goes to `pak_ghost_entry_add` (0x800C7EC8).

`profile_note_create` (0x800CD104) creates a new player note named `RUSH2049` + the typed name. On a
name clash it writes retry numbers over the tail of the name. With an empty typed name and an existing
note named just `RUSH2049`, the retry digits never reach the string and it loops forever.

### Pak font codes

`pak_str_encode` (0x800A150C) and `pak_str_decode` (0x800A1644) convert between strings and pak font
codes through the 256-entry halfword table at 0x8011EAEC.

- Input to encode is either single bytes ended by 0, or 0xFF followed by big-endian halfword characters
  ended by a zero halfword. Each character is looked up in the table and its index written; characters
  with no match are skipped; the output is zero-padded to the limit.
- Decode drops trailing codes 0 and 15. If any code is above 65 the output uses the 0xFF form with two
  bytes per character; otherwise one byte per character. Embedded 0 codes become 15 first.

## Per-port pak state

Each controller port has a 772-byte (0x304) record at 0x80144030 + port * 0x304.

| Offset | Meaning |
|---|---|
| +0x00 | present flag, written at the end of each poll (`pak_present_get` 0x800A361C) |
| +0x01 | enabled (`pak_enabled_get` 0x800A1A3C, `pak_is_disabled` 0x8008A6A4) |
| +0x02 | inserted (`pak_insert_poll`) |
| +0x03 | changed, so the next poll re-reads the port |
| +0x05 | set when the error callback answers with its first result flag; kept across a reset |
| +0x06 | Rumble Pak present (set when `osMotorInit` succeeds) |
| +0x07 | busy (during a flush) |
| +0x08 | result of the last flush |
| +0x09 | retained: keep the port enabled when its last note closes |
| +0x0A | files active |
| +0x0B | modified: some note has unsaved changes |
| +0x0C | OSPfs (0x68 bytes) |
| +0x74 (116) | game error code (from `pak_err_map`) |
| +0x78 | free bytes (from `osPfsFreeBlocks`) |
| +0x7C (124) | motor on |
| +0x7D (125) | requested rumble level (at most 40) |
| +0x7E (126) | current rumble level |
| +0x80 | rumble phase counter 0..9 |
| +0x84 + 40 f | 16 file entries of 40 bytes: +0 active, +1 modified, +2 partial-read flag, +4 dirty length (bytes), +8 `OSPfsState` copy (file size first) |

| Other state | Address |
|---|---|
| Pak system active | 0x8011EAE0 |
| Port showing an error | 0x8011EAE8 |
| Rumble enabled (0 = off) | 0x8011EAE4 |
| Error callback pointer | 0x80144008 (`pak_error_box` 0x800DE20C) |
| Pak lock | one-slot message queue 0x801497D0 (buffer 0x801527E4), created on first use when flag 0x8011194C is 0 |
| Note handles | 64 handles at 0x80144C60 pointing at 76-byte records from 0x80144DC0; free list 0x801460E0 |
| Per-port note list | 0x80144D60 + port * 16 (head at +8) |
| Controller status bytes | 0x80149440 + port * 4 + 2 |

Note object fields: +4 node, +8 completion callback, +16 port, +17 file index, +18 name, +53 suffix,
+64 image length, +72 image pointer.

`pak_err_map` (0x800A1E94) maps libultra error codes to the game's: 0->0, 1->2, 2->3, 3->4, 4->5, 5->7,
6->9, 7->6, 8->6, 9->8, 10 and 11->10, anything else ->15.

### Start-up and the pak thread

`pak_system_init` (0x800A4508) stores the error callback, fills the handle free list, initialises the
four note lists, resets each port record (keeping byte 5), creates and starts the pak thread (thread 2,
entry `rumble_thread_main` 0x8008A77C, priority 6), sets the active flag and runs `pak_insert_poll` once.

`pak_insert_poll` (0x800A43FC) reads each port's controller status byte: bit 0 set and bit 1 clear sets
the port's inserted byte; otherwise a previously inserted pak is cleared and the changed byte set.

### The pak poll (pak_poll, 0x800A377C)

Under the pak lock, for each port (only the port showing an error, if there is one):

1. A port with no controller, no pak or a changed pak has its notes closed (`pak_notes_close_all`
   0x800A3640) and its record reset (`pak_state_reset` 0x800A3724).
2. A newly inserted pak is set up with `osPfsInitPak`, the OSPfs kept in the poll's own stack frame.
   If InitPak failed before setting `pfs->queue`, the port counts as having no pak. Errors go through
   the error callback with codes 10 to 13 and can be retried, using `osPfsRepairId`.
3. When there is no memory pak it tries `osMotorInit`; success records a Rumble Pak (+6).
4. The pak's 32-byte ID is compared with the one stored for the port:
   - same pak: the free-block count is refreshed and the notes are checked for unsaved changes;
   - the same pak found on another port: its note list and file table move to this port;
   - another pak: the port's modified notes are flushed (`pak_port_flush`), then the 16 directory
     entries are read with `osPfsFileState` and a note handle made for each file (names decoded with
     `pak_str_decode`, linked with `pak_note_link` 0x800A2D0C).
5. With the second argument nonzero, errors are not reported and the port is just marked not enabled.
6. At the end a per-port flag is stored into byte 0 of each record.

### Opening, loading and deleting notes

- `pak_note_open` (0x800A2D4C). Arguments: controller, name, extension, size, and the company and game
  codes in the caller's stack words. Under the pak lock it converts name and extension to font codes,
  then calls `osPfsAllocateFile` until it succeeds. An error is mapped into record +116, the lock is
  released and the error callback runs with a retry flag. On "note exists" with retry, the note of the
  same name, extension and codes is found and its open handle deleted (`pak_note_delete`); error class
  6 refuses the retry. It then calls `osPfsFreeBlocks` and `osPfsFileState` until a size comes back,
  takes a handle from the free list, fills the note object (controller, note, size, pages, a RAM image
  with the dirty bitmap set) and links it.
- `pak_note_load` (0x800A2990) reads a note into RAM: allocates the image plus one dirty byte per
  256-byte page (length in file entry +4), clears the dirty bytes, and reads with
  `osPfsReadWriteFile` (size rounded up to 32) under the pak lock. A partial read is flagged in the
  file entry. Error 9 deletes the note.
- `pak_note_delete` (0x800A2680) deletes the file with `osPfsDeleteFile`, retrying while the error
  callback asks for it, refreshes the free blocks and runs the object's completion callback.
- `pak_note_image_free` (0x800A25C0) frees a note's RAM image under the heap lock 0x80152770.
- `pak_free_pages` (0x800A35BC), `pak_free_notes_count` (0x800A3518), `pak_bytes_to_pages`
  (0x800A3508) and `pak_file_active_set` (0x800A3424) are small helpers on the port record.

### The note cache and dirty bitmap

Each open note has a RAM image followed by a dirty bitmap: one bit per 32-byte block, one byte per
256-byte page (9 bytes for a player note).

| Function | ROM | What it does |
|---|---|---|
| `pak_dirty_mark` | 0x800A1DD4 | set (or clear) the dirty bits of a byte range |
| `pak_dirty_next` | 0x800A1C6C | find the first run of dirty blocks. Quirk: an all-clean bitmap byte does not end a run. |
| `pak_note_mark_dirty` | 0x800A2504 | mark a range dirty and set the file's and the port's modified bytes |
| `pak_note_flush` | 0x800A1F18 | write every dirty run with `osPfsReadWriteFile` and clear it; an error goes to the error box with a retry flag |
| `pak_note_flush_locked` | 0x800A2378 | the same under the pak lock |
| `pak_port_flush` | 0x800A21A4 | flush every modified note of a port, stopping at the first failure |
| `pak_port_dirty_refresh` | 0x800A1BB4 | clear the port's modified byte when no note is modified any more |

`pak_error_box` (0x800DE20C) is the modal pak error message, a loop around `prompt_box_update`.

## Block checksums

`pak_block_checksum` (0x800B466C) folds bytes into an accumulator; the low three bits of each byte pick
the operation: 0 subtract, 1 or, 2 and, 3 xor, 4 multiply, 5 divide, 6 and 7 add. Every block of the
profile starts with such a checksum word, and every setter recomputes it and marks the block dirty.

`pak_block_verify` (0x800C7110) checks a loaded save block (arguments in t0, t1, t2): byte +4 must be 0x11 and
`checksum(block + 4, 0x40)` must equal the word at +0; with `both` set, `checksum(block + 0x58,
length at +0x3C)` must also equal the word at +0x44. A failure returns 1, or with `del` set deletes the
note and returns 0.

## The player profile

Each player's profile is a 0x810-byte (2064) image of the player note. The four profile slots
(records 0x801391F8, 48 bytes each) have bodies at 0x8013A028 + 0x810 * i; `profile_slots_init`
(0x800CDEEC) sets them up at start-up.

From a player's record 0x8014A118 + p * 0x4C: `+0x48 -> X`, `*X -> Y`, `*(Y + 0x2C) -> Z`, `*Z` is the
profile (Z = 0: no profile). The profile object holds the player name at +20.

| Offset | Size | Contents |
|---|---|---|
| +0x00 | 12 | header words (not decoded) |
| +0x0C | 1 | version, must be 0x10 |
| +0x0D | | player name |
| +28 (0x1C) | 4 | checksum of the general options |
| +32 (0x20) | 21 | general options, selectors 0-20 (live copy at 0x80146108) |
| +56 (0x38) | 4 | checksum of the control config |
| +60 (0x3C) | 11 | control config (default 1, 2, 19, 9, 15, 16, 14, 8, 13, 7) |
| +71 (0x47) | 1 | current game mode (selects the mode block below) |
| +72 | 20 | modes 0-3 block: checksum, +76 track, +77 car, +78 colour, +79 view, +80..+89 per-track options for race tracks |
| +92 | 16 | mode 6 (battle) block: checksum, +96 track, +97 car, +98 colour, +99 view, +100 per-track options for arenas |
| +108 | 20 | mode 4 (stunt) block: checksum, +112 track, +113 car, +114 colour, +115 view, +116 per-track options for stunt arenas |
| +128 | 12 | mode 5 block: checksum, +132 track, +133 car, +134 colour, +135 view, +136 per-track options for other venues |
| +140 + 96 t | 96 x 12 | track blocks: tracks 0-5 at +140, tracks 19-24 at +716. Each: +0 checksum, +4 best times (3 classes x 5 floats, 20 bytes per class), +88 mileage s32 (x10), +92 coin flags u16 |
| +1292 + 64 k | 64 x 4 | stunt arena blocks (modes 14-17): checksum, +12 stunt points s32, +60 coin flags u16 |
| +1548 + 12 k | 12 x 8 | battle arena blocks (modes 6-13): checksum, +8 battle points u16 |
| +1644 | 24 | block for any other mode: checksum + 20 bytes |
| +1668 + 28 k | 28 x 4 | circuit records: checksum, +4 races, +6 / +8 / +10 counts of 1st / 2nd / 3rd places, more counters and a score sum |
| +1780 | 76 | circuit session block |
| +1856 + 16 c | 16 x 13 | per-car set-up: checksum word, then 12 option bytes at +1860 + 16 c (option 1 engine, 2 tires, 3 frame; options 10-11 from float tables as `value * 100 - 75`) |

Absolute offsets used by the unlock rules, for comparison: mileage +0xE4 + 0x60 k, race coins +0xE8 +
0x60 t, stunt points +0x518 + 0x40 k, stunt coins +0x548 + 0x40 k, battle points +0x614 + 0xC k,
circuit placings +0x68A, +0x6A6, +0x6C2.

Accessors (all in `game/save/`):

| Function | ROM | What it does |
|---|---|---|
| `profile_init` | 0x800CCCCC | builds a default profile: clears object and data, version 16, default controls, default part options for all 13 cars, the 21 general options and, for each of the 19 track indexes, the 20 per-track options; car 2 and view 2 for every mode; mode byte 0 |
| `profile_load` | 0x800CCEFC | reads the note, runs `pak_note_check_repair` (pass 0, then pass 1 if needed), applies the stored control config; also the developer-name check (see `unlocks-and-cheats.md`) |
| `profile_load_or_init` | 0x800CD058 | load from the note if there is one, else `profile_init` |
| `pak_note_check_repair` | 0x800C7818 | checks version byte 0x10 (repair: delete the note) and every block's checksum; with repair, a bad block is reset (options through `profile_option_set`, default controls, cleared record tables, the 13 cars' parts rebuilt) and written. Returns 1 when something was bad. |
| `profile_option_get` / `_set` | 0x800B4B94 / 0x800B4818 | selectors 0-20 general; 21 and up per-track, placed by the track index 0x8014978C: indexes 0-5 and 19-24 the +80 table, 6-13 the +100 table, 14-17 the +116 table, others +136 |
| `profile_options_sync` | 0x800B4DA4 | first call loads the 21 general options into 0x80146108; later calls write them back |
| `profile_track_get` / `_set` | 0x800CDC3C / 0x800CDAE0 | track byte of a mode; set also makes it the current mode |
| `profile_car_get` / `_set`, `profile_colour_get` / `_set`, `profile_view_get` / `_set` | 0x800CDE88 / 0x800CCA04, 0x800CDDE8, 0x800CDE38 / 0x800CC8C8 | car, colour and view of the current mode block |
| `profile_mode_get` | 0x800CDED8 | the mode byte +71 |
| `profile_car_part_get` / `_set` | 0x800CDA60 / 0x800C7578 | one part option of a car |
| `profile_car_parts_default_set` | 0x800C760C | default part options of one car (byte tables 0x8011103C .. 0x801115C0, float tables 0x801112DC / 0x801113E0) |
| `profile_ctrl_config_set` | 0x800CCE5C | store a new control config |
| `profile_stats_commit`, `profile_coins_commit`, `profile_circuit_commit` | 0x800CD8EC, 0x800CD798, 0x800CD6E0 | recompute and mark dirty a stats, coin or circuit block |
| `option_default_get` | 0x800CCB40 | default of option 0..40; option 9 defaults to 1 when the TV type word 0x80000300 is 0 |
| `profile_progress_erase` | 0x800CD544 | erases a profile's progress: clears +140 (1152 bytes), +1292 (256), +1548 (96), +1644 (24), +1668 (112), +1780 (76), then flushes the note |

## Global records and totals

The RECORDS and TOTALS screens read RAM tables that mirror the profile sections:

| Table | Address | Layout |
|---|---|---|
| best times per track | 0x80150F88 | 12 x 96 bytes (as the profile track blocks) |
| stunt | 0x80151410 | 4 x 64 |
| battle | 0x80151578 | 8 x 12 |
| other | 0x801515F8 | 1 x 24 |
| circuits | 0x80151618 | 4 x 28 |
| record owners | 0x80151690 | 12 tracks x 3 classes x 5 entries |
| names | 0x80151968 | 260 bytes |

`records_tables_clear` (0x800C9404) and `records_reset` (0x800C9480) clear them; `records_merge_player`
(0x800C734C) inserts a player's five saved times per track and class into the global top 5;
`stats_totals_accumulate` (0x800F769C) adds a player's statistics into the totals.

## Ghost saves

A ghost race records three bytes per frame (see `stunt-mode-and-ghosts.md`). Saving it:

1. `pak_ghost_compress` (0x800CC50C) compacts the three n-byte streams to 3n bytes, checksums them and
   deflates them with zlib (level 9, windowBits 10, memLevel 4; see `audio-musyx.md`). The pak block
   is an 88-byte header (+0 checksum, +4 format byte 0x11, +60 / +64 lengths, +68 / +72 checksums)
   followed by the compressed data.
2. `pak_ghost_save` (0x800CC040) writes it to a ghost note, replacing an older ghost of the same track,
   car and name.

Loading: `ghost_slot_bind` (0x800CBF2C) loads the note and verifies the block; `ghost_load_inflate`
(0x800CBE08) inflates the data at +88 (size at +60) into a new buffer with `inflate_ram`, and the frame
count is the inflated size divided by 3.

Ghost tables in RAM: the table 0x8012E6F8 has rows of `u8 0x8013FECA` slots of 44-byte records (1 slot,
or 3 with the Expansion Pak; 3 or 36 records are allocated); lists 0x8012E6D8, 0x80152020 (pending,
sorted by the float at +32) and 0x80152028.

The ghost save screen (`ghost_save_update` 0x800F1930) keeps a slot (0x801460C0, 0..3) and a row
(0x80144DA0). `ghost_record_match` (0x800F0F44) gives each slot a status: -4 no controller, -1 pak not
enabled, -2 record byte 5 set, -3 a Rumble Pak (byte 6) instead of a memory pak, 0 or more otherwise.

## The Rumble Pak thread (rumble_thread_main, 0x8008A77C)

Creates the queue 0x80154378 and registers as a scheduler client. On each scheduler message, under the
pak lock, for every port with a Rumble Pak (+6):

- the phase counter (+0x80) cycles 0..9;
- the requested level (+125, at most 40) becomes the current level (+126), falling by at most one per
  step;
- rumble switched off (0x8011EAE4 = 0) or level 0: motor off; level 10 and above: motor on; levels 1..9 follow
  the bit pattern at 0x8011ECEC[level], indexed by the phase;
- motor commands go through `__osMotorAccess`, with one `osMotorInit` retry on failure.

`rumble_init_all` (0x800A13E8) is the related set-up routine. During a race the HUD shows INSERT RUMBLE
PAK for players without one (`hud-and-minimap.md`), and the pause menu's RUMBLE PAK page
(`pause_rumble_status_draw` 0x8010BC84) lists each player's pak status.

## The Controller Pak manager screen (state 0x04000000)

Holding START at power-on opens the pak manager (`fe_pak_screen` 0x803990D0). Pages (page word
0x803B9BB0): 0 the controller list, 1 the note list, 2 the delete confirmation, 3 and 4 message pages.
Note slots 0x803B9BB4, selected controller 0x803B9BBA, free pages 0x803B9BBC, selected note 0x803B9BC0.

- Controller list: A tests the controller and goes to its note list or a message page; B and START
  leave.
- Note list: up / down with an 8-row scrolling window; A (or START and A) opens the delete
  confirmation.
- A message box on top takes the input first.
- `fe_pak_draw` (0x803A7918) draws the title and the page (`fe_pak_draw_ctrls`, `fe_pak_draw_notes`,
  `fe_pak_draw_delete`).

## Not known

- The first 12 bytes of the player note (for a profile named ABC: `00000001 00002409 009E0940`).
- The first `%s` of the ghost note name.
- The meaning of the remaining counters in the circuit records and of the 24-byte "other mode" block.
