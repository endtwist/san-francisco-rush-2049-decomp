# ROM and resources

This file describes the San Francisco Rush 2049 cartridge (USA, 12 MB): how its bytes are laid out,
how the game loads code and data from it, the two compression formats it uses, and the table of 183
resources that holds every texture, model, track, sound and text the game reads. It also describes
what the game reads from the cartridge at power-on and when a race loads.

Track, car and display-list formats inside the resources are in `tracks-and-roads.md`,
`cars-and-models.md` and `display-lists-and-textures.md`. The audio data is in `audio-musyx.md`.
Unused resources and the cut fifth stunt arena are in `hidden-and-cut-content.md`.

## Cartridge layout

The cartridge is 0xC00000 bytes. Every byte belongs to one of these groups:

| group | bytes | share | what it is |
|---|---|---|---|
| level data (geometry, placement, road, route, props) | 7,286,925 | 57.9% | resources 82-87 and 101-182 |
| audio (MusyX banks, 12 songs, sample pool) | 3,110,862 | 24.7% | resources 6-21 |
| code images (boot, game, two overlays) | 590,811 | 4.7% | compressed except the boot segment |
| zero padding between streams, and the tail from 0xB75B1B to the end | 567,893 | 4.5% | |
| front end | 413,589 | 3.3% | resources 54-60 |
| race HUD and effects | 283,827 | 2.3% | resources 61-81 |
| cars | 177,633 | 1.4% | resources 88-100 |
| battle, stunt, text, fonts | 118,324 | 1.0% | |
| header, IPL3, boot data, RSP microcode | 33,040 | 0.3% | |
| unreferenced gap | 8 | 0.0% | 0x36BCA8, between resources 59 and 60 |

The major regions, in cartridge order:

| cartridge range | contents |
|---|---|
| 0x000000-0x001000 | ROM header and IPL3 boot code |
| 0x001000-0x02F4E0 | boot segment, copied to 0x80000400 at power-on |
| 0x02F4E0-0xB0CB10 | the 183 resources, in id order |
| 0xB0CB10 | game code image (raw DEFLATE), runs at 0x80086A50 |
| 0xB5C534 | overlay A, the front end (raw DEFLATE), runs at 0x8038A400 |
| 0xB6FEC4 | overlay B, the battle HUD (raw DEFLATE), runs at 0x8038A400 |
| 0xB75B1B-0xC00000 | zero padding |

All three code images and all DEFLATE resources are raw DEFLATE streams (no zlib or gzip header).
Streams start on 16-byte boundaries.

## Code images

### Boot segment

At power-on the IPL3 copies 1 MB from cartridge 0x1000 to 0x80000400 and jumps there. The entry
`entrypoint` (0x80000400) clears 0x58170 bytes from 0x8002E8E0 (the boot segment's bss, up to
0x80086A50), sets the stack to 0x80086A50 and calls `main` (0x800020F0). The game image later
overwrites the rest of the 1 MB copy.

| RAM range | cartridge | contents |
|---|---|---|
| 0x80000400-0x8000C980 | 0x001000 | libultra, libc, scheduler, the inflate and LZSS decoders |
| 0x8000C980-0x8000C990 | 0x00D580 | `__osExceptionPreamble`: four instruction words that `osInitialize` (0x80007E80) copies as data to the exception vectors 0x80000000/80/100/180 |
| 0x8000C990-0x800277D0 | 0x00D590 | libultra and the MusyX library (the "boot tail") |
| 0x800277D0-0x80027DD0 | 0x0283D0 | three hand-written GSM 06.10 assembly routines (0x800277D0, 0x800278C4, 0x80027B44). Two small tables sit inside them and are read as data: 8 signed bytes at 0x800278BC and 4 u16 values at 0x80027978 |
| 0x80027DD0-0x80027EA0 | 0x0289D0 | RSP boot microcode (`rspboot`) |
| 0x80027EA0-0x80028CC0 | 0x028AA0 | RSP code that no CPU code references |
| 0x80028CC0-0x8002A050 | 0x0298C0 | graphics microcode text, F3DEX2.NoN.fifo 2.08 |
| 0x8002A050-0x8002AF80 | 0x02AC50 | audio microcode text (the MusyX RSP mixer) |
| 0x8002AF80-0x8002DDF0 | 0x02BB80 | boot .data/.rodata: the overlay ROM pointers at 0x8002B020 and 0x8002B024, DEFLATE tables, libc strings. A seven-instruction D-cache routine `func_8002C5E0` (0x8002C5E0) sits inside this block |
| 0x8002DDF0-0x8002E210 | 0x02E9F0 | graphics microcode data (RSP DMEM image) |
| 0x8002E210-0x8002E440 | 0x02EE10 | audio microcode data (RSP DMEM image) |
| 0x8002E440-0x8002E8E0 | 0x02F040 | build stamp, default display lists, the resource size table at 0x8002E580, the language byte at 0x8002E860 |
| 0x8002E8E0-0x80086A50 | | bss, zeroed by the entry |

`main` reads 16 words from cartridge address 0x00FFB000 with `osPiReadIo`. That address is past the
end of the 12 MB cartridge, so the read returns open-bus values and the game does nothing with them.

### Game image

`game_init` (0x80002238) inflates the game image from 0xB0CB10 to 0x80086A50 with `inflate_rom`
(0x80006814). The decoded image is 0x9DFA0 bytes (647,072).

| RAM range | contents |
|---|---|
| 0x80086A50-0x8010FD80 | code. `game_init` invalidates the instruction cache over exactly this range |
| 0x8010FD80-0x801249F0 | .data/.rodata, 85 KB: the resource tables, strings, jump tables. `game_init` invalidates the data cache over it |
| 0x801249F0-0x8017A640 | bss, zeroed by `game_init` after the inflate |

### Overlays

Both overlays run at 0x8038A400, so only one is resident at a time. Their cartridge offsets are read
from the boot data words 0x8002B020 (overlay A) and 0x8002B024 (overlay B).

| overlay | cartridge | code | data | bss |
|---|---|---|---|---|
| A, front end | 0xB5C534 | 0x8038A400-0x803AF978 | 0x803AF978-0x803B9A50 | to 0x803BAE20 |
| B, battle HUD | 0xB6FEC4 | 0x8038A400-0x80393B34 | 0x80393B34-0x80394F70 | to 0x8039B440 |

`game_load_overlay` (0x800A11E4, `game/memory/game_load_overlay.c`) takes the destination, a name,
the end and bss bounds, the address of a loaded-flag byte and the cartridge offset. If the flag is
already set it returns. Otherwise it reserves the destination range in the heap with
`heap_alloc_at`, locks that block, inflates the overlay into it, zeroes its bss and sets the flag.
The loaded flags are at 0x8011ED00 (A) and 0x8011ED04 (B). When the attract demo starts, the game
frees overlay A's heap block (the heap fills freed blocks with the word 0x7FFF0BAD) and loads
overlay B in its place.

## The resource table

The game addresses every resource by an id from 0 to 182. Four parallel tables describe them:

| table | element | meaning |
|---|---|---|
| 0x8011B5BC + 4*id | u32 | cartridge offset of the resource |
| 0x8002E580 + 4*id | u32 | decoded size in bytes (boot data) |
| 0x80123564 + 4*id | u32 | method: 0 raw (plain PI DMA), 1 LZSS, 2 raw DEFLATE |
| 0x801234AC + id | u8 | type flag, copied into the load slot (slot byte +3) |

The cartridge offset table and the method table are in the game image's data section, so they only
exist after the game image is loaded. The size table is in the boot data.

Every resource decodes to exactly its table size. Of the 183, 48 use LZSS, one (the sample pool,
id 9) is raw, and the rest use DEFLATE.

### Resource ids

The ids form families. Where the game computes an id from an index, the expression is given.

| ids | method | contents | how the game picks the id |
|---|---|---|---|
| 0-5 | DEFLATE | text tables, 655 strings each: English, Spanish, Italian, German, Dutch, French | the language byte 0x8002E860 |
| 6, 7, 8 | LZSS | MusyX project, pool and sample directory | constant |
| 9 | raw | MusyX sample pool (0x2D2A30 bytes at cartridge 0x39B40) | read in pieces by the audio engine |
| 10-21 | LZSS | songs 0-11 | `song + 10` |
| 22-37 | DEFLATE | font atlases for fonts 0-15 (OBJS containers with a FONT object) | `0x16 + font` |
| 38-53 | DEFLATE | font metrics (glyph tables) for fonts 0-15 | `0x26 + font` |
| 54 | DEFLATE | front-end menu art: buttons, backgrounds, cursor | constant |
| 55 | LZSS | an OBJS container with no objects (0x58 bytes) | loaded by code at 0x800CAD00 |
| 56 | DEFLATE | car-select garage: ENGINE, FRAME, TIRE, TRANS parts, turntable, SHEEN0-10 | constant |
| 57 | DEFLATE | trophy models (gold, silver, bronze), RUSH2049G/S | constant |
| 58 | DEFLATE | option widgets: sliders, arrows, bars, CONTROLS_LG/SM | constant |
| 59 | DEFLATE | screen frames and title bars, BACKWARDON/MIRRORON/SKULLON icons | constant |
| 60 | DEFLATE | track-select icons (TRK_*) | constant |
| 61 | LZSS | explosions NEXPLOSION 1-30, SMOKE, FIRE | constant |
| 62 | LZSS | race effects and HUD: coin glow, GEOMEXPSPHERE, arrows, countdown | constant |
| 63 | LZSS | battle HUD: BCOIN_*, HEALTHBAR, AMMOCOUNT | constant |
| 64 | LZSS | full-screen HUD gauges: TACHOMETER_LG, RADAR_LG, MAP_LG, ODOMETER | constant |
| 65 | LZSS | PLR_LOGO (2 and 3 player) | constant |
| 66 | LZSS | split-screen gauges: MAP_MD, RADAR_MD, TACHOMETER_MD/SM | constant |
| 67 | LZSS | stunt trick icons STNT_* | constant |
| 68 | DEFLATE | GOLDCOIN, SILVERCOIN | constant |
| 69 | LZSS | results-screen textures (never requested) | - |
| 70-75 | LZSS | HUD words as textures, one per language (never requested) | - |
| 76 | DEFLATE | battle weapons: WEP_*, WEPICON_*, WFX_*, WPR_* | constant |
| 77 | LZSS | WINGSWING1-3, WINGSFLAME1-3 and flame colours | constant |
| 78 / 79 | LZSS | start flag animation F1FLAG 28-47, F2FLAG, TRIGGERON/OFF (78); a smaller set with F2FLAG and TRIGGERON/OFF only (79) | 78 with the Expansion Pak, 79 without |
| 80 / 81 | LZSS | wheel WHEELWHEEL1_LOD with rims RIM01-21 and RIMB1-3 (80); with RIM14 and RIMB1 only (81) | 80 with the Expansion Pak, 81 without |
| 82-87 | DEFLATE | shared prop catalogs for TRACK1-6 (coins, cones, gondola and train objects) | `0x52 + track` |
| 88-100 | LZSS | car models, cars 0-12 | `0x58 + car` |
| 101-119 | DEFLATE | level geometry and textures | `0x65 + level` |
| 120-138 | DEFLATE | level placement tables | `0x78 + level` |
| 139-157 | DEFLATE | level road and collision files | `0x8B + level` |
| 158-176 | DEFLATE | level route files (AI routes) | `0x9E + level` |
| 177-182 | DEFLATE | backward route files for TRACK1-6 | `0xB1 + level` when the BACKWARD byte 0x80152570 is set |

The 19 levels are, in index order: TRACK1-6 (0-5), DM1-8 (the battle arenas, 6-13), STUNT1-4
(14-17) and OBSTACLE1 (18). Each level has exactly one resource in each of the four level families.
The 13 cars are listed in `cars-and-models.md`.

The 16 fonts by name, in id order: Monaco 9, Quiver 16, Quiver 12, Quiver 7, Quiver 20, HUD P16,
HUD P12, HUD P7, HUD P20, HUD P24, Aero Plain 12, Aero Plain 10, Aero Plain 7, Aero Plain 16,
Geneva 10, and font 15 "AERO-PLAIN7KA64". The font setters `text_font_set` (0x800B4200) and
`font_size_set` (0x800B42F0) are only ever passed ids 0-14. Font 14 is used only by the front-end
overlay. Font 15 is a near-copy of font 12 (the atlases differ in 93 bytes, the metrics are equal)
and nothing requests it.

### Who requests what

Every resource load goes through `res_request` (0x80097798). A scan of all four code images finds 41
direct calls to it and 6 more through the wrapper `res_ensure_active` (0x800C9334,
`game/memory/res_ensure_active.c`), which requests a resource only if no slot holds it yet and
then marks the slot active. The id expressions at those call sites are the ones in the table above.
The only other way an id changes is the language swap `lang_res_swap` (0x800A501C,
`game/save/lang_res_swap.c`), called from `lang_update` (0x800A510C, `game/frontend/lang_update.c`)
when the wanted language (s16 0x8013FEC8) differs from the loaded one (0x80140A10). It waits for
the graphics task count at 0x8002EB70 to reach zero, re-points the language slot to the new id and
reloads it.

No call site can produce ids 37, 53 or 69-75, so those resources are never loaded. Details are in
`hidden-and-cut-content.md`.

## Loading a resource

### Load slots

Loaded resources live in 64 slots of 20 bytes at 0x80156D38:

| offset | type | meaning |
|---|---|---|
| +0 | u8 | set to 1 by `res_load` when the data is in RAM |
| +1 | u8 | loaded and parsed (set by `res_slot_fixup`) |
| +2 | u8 | active (set by `res_slot_activate`) |
| +3 | u8 | type flag from 0x801234AC; 0 means "plain data, do not parse" |
| +4 | u8 | mirror state the models were last flipped to |
| +5 | s8 | heap kind; non-zero means the data word is a handle to a movable block |
| +6 | u8 | resource id |
| +8 | u32 | heap block size |
| +0xC | u32 | data pointer, or the handle when +5 is set |
| +0x10 | u32 | the data address at the last fix-up, used to rebase a moved block |

### Request

`res_request` (0x80097798) takes `(id, reload, async, heapKind, arena)` and returns a slot index.

1. With `reload == 0`, `res_slot_find` (0x80097694) looks for a slot that already holds the id with
   the same heap kind. If one is found and its type flag is set, the slot's models are re-flipped to
   the current mirror state (`res_models_mirror_apply`, 0x800965BC), and that slot is returned.
2. Otherwise the first slot with a null data word is cleared and given the id and heap kind. A buffer
   of the decoded size rounded up to 32 bytes is allocated from the arena: `heap_handle_alloc`
   (0x800974EC) for a movable block, `heap_alloc` (0x80097470) otherwise. `res_slot_type_init`
   (0x800972C4) copies the type flag.
3. With `async` set, the request waits until the loader thread is idle (queue 0x80035440), writes the
   slot index to 0x801569AC and posts to the loader queue 0x80156BB0. Otherwise it calls `res_load`
   directly.

If all 64 slots are busy, the ROM returns an undefined value.

The loader thread `loader_thread_main` (0x800AC75C, thread id 8, priority 3) waits on 0x80156BB0,
runs `res_load` on the posted slot, and signals 0x80035440.

### Load

`res_load` (0x80097164, `game/memory/res_load.c`) reads the slot's id and dispatches on the method
table:

- method 0: invalidate the caches over the destination and copy the bytes with one PI DMA
  (`osPiStartDma`, completion queue 0x80035410);
- method 1: `lzss_decompress` (0x80002660), which calls the LZSS decoder `lzss_decode` (0x80004AFC);
- method 2: `inflate_decompress` (0x800026C0), which calls `inflate_rom` (0x80006814).

Both decompressors hold a lock while they run (`decomp_lock_take` 0x80002598 and
`decomp_lock_give` 0x8000262C, a one-message queue at 0x8002F190), so only one decode runs at a
time. After the data is in RAM, `res_load` sets slot byte +0 and calls `res_slot_fixup`.

### Parsing containers

Most resources are OBJS containers: a chunk table followed by the chunks it points to.
`res_slot_fixup` (0x80096CA8, `game/memory/res_slot_fixup.c`) parses them after the load, and again
with a delta when a movable block has been moved.

The container header has two words: +0 the offset of the entry table (the top bit is clear while
it is still a file offset) and +4 the entry count. `res_chunks_init` (0x80096C28) makes the entry
pointer and every entry's offset absolute by adding the header address, and writes the absolute
entry pointer back into the header. `res_chunks_rebase` (0x80096BBC) adds a delta to all of them
after a move. Each entry is 12 bytes:

| offset | meaning |
|---|---|
| +0 | four-character key |
| +4 | offset of the chunk, absolute after parsing |
| +8 | count or byte size, depending on the chunk |

`res_chunk_find` (0x80096B00) and `lookup_with_output` (0x80096B5C) look a chunk up by key. The
keys the game reads:

| key | contents |
|---|---|
| `OBHD` | object (model) records, 88 bytes each; see `cars-and-models.md` |
| `TXHD` | texture records, 36 bytes each |
| `PLHD` | palette records, 24 bytes each |
| `IMAG` | texel and palette data |
| `TXLD` | texture-load display lists |
| `OBJS` | the F3DEX2 object streams and vertex pools |
| `PATH`, `PTHD` | animation paths and their headers (level geometry only) |

For each slot, `res_slot_fixup` stores the OBHD table pointer and count at 0x801161F4 + 8*slot, the
TXHD table at 0x80151AE8 + 8*slot and the PLHD table at 0x80138670 + 8*slot. For level geometry
(ids 101-119) it also stores the PTHD table at 0x801392D0 (count at 0x801392D4) and relocates the
two pointers at +0x18 and +0x1C of each PTHD record. It adds the IMAG address to word +0x18 of every
texture record and word +0x14 of every palette record. It also walks the TXLD display lists with `dl_image_addrs_rebase` (0x80096A00,
`game/objects/dl_image_addrs_rebase.c`), which adds the IMAG address to the low 24 bits of every
G_SETTIMG address and of every 0xE1 word that is followed by opcode 0x04.

On the first load it also adds the data address to the two pointers (+0x20 and +0x24 of each level
entry) of every model and relocates each model display list with `dl_relocate` (0x80096734). The
relocation gets a mask built from the player count and the BACKWARD option; it decides which
optional geometry blocks stay enabled (see `display-lists-and-textures.md`). Finally it sets slot
byte +1 and applies the mirror state.

## Compression formats

### LZSS (method 1)

`lzss_decode` (0x80004AFC) reads a flag byte, then uses its bits from the lowest up, one per item:

- bit 1: copy one literal byte;
- bit 0: read two bytes b0, b1. The distance is `((b0 & 0xF0) << 4 | b1) & 0xFFF` and the length is
  `(b0 & 0x0F) + 2`. Copy `length` bytes one at a time from `distance` bytes back in the output, so
  an overlapping copy repeats bytes.

A match with distance 0 and length nibble 0 ends the stream. The function returns the number of
bytes written. After eight items the next flag byte is read.

The decoder streams its input through two 4 KB buffers at 0x80084A50 and 0x80085A50.
`inflate_io_wait` (0x80004A10) waits for the pending PI DMA, starts the next 4 KB read into the
other buffer, advances the next-read cartridge address at 0x800354A0 by 0x1000 and toggles the
buffer flag at 0x80035480. After a stream of C compressed bytes, there have been
`R = ceil(C / 0x1000)` refills, so 0x800354A0 ends at `rom + 0x1000 * (R + 1)` and 0x80035480 at
`1 ^ (R & 1)`.

### DEFLATE (method 2 and the code images)

`inflate_rom` (0x80006814) takes `(rom, dst, alloc)` and decodes a raw DEFLATE stream from the
cartridge to RAM. It returns the decoded byte count. Its side effects:

| address | value |
|---|---|
| 0x800354B8 | output pointer: `dst` at entry, `dst + n` at exit |
| 0x800354D0 | `rom` |
| 0x800354B0, 0x800354B4 | the 4 KB input window 0x80084A50 |
| 0x800354D4 | 1 |

With `alloc != 0` it takes a 0x2EE0-byte work area from the heap with `heap_alloc_top` (0x800CC3C0)
and gives it back with `heap_free_locked` (0x800960D4). The input is read in 4 KB PI DMAs into the
same window as LZSS. The decoder reads at most 0xFF8 bytes past the end of its stream.

A second entry, `inflate_ram` (0x8000697C), inflates from RAM to RAM and does not touch the
cartridge. Saved ghosts are inflated through it on first use (`ghost_load_inflate`, 0x800CBE08,
`game/save/ghost_load_inflate.c`).

The game image also holds a one-pass zlib deflate, `deflate_mem` (0x800AAE68, `game/inflate/`,
with `deflate_slow`, `longest_match`, `build_tree` and the other zlib routines). See
`controller-pak-and-saves.md`.

## Other cartridge reads

Besides the resource loader, three code paths read the cartridge:

| path | what it reads |
|---|---|
| the IPL3 at power-on | 1 MB from 0x1000 into 0x80000400 |
| `inflate_rom` from `game_init` and `game_load_overlay` | the three code images |
| `dma_list_next` (0x8008ABE4, `game/memory/dma_list_next.c`) | MusyX sample streaming from the raw sample pool, id 9 |

`dma_list_next` works through a list descriptor at 0x80153F10 (byte +0 active, u16 +2 request count,
u16 +4 next index, +8 pointer to 12-byte requests of size, cartridge address and RAM address, +12
completion queue). It starts one `osPiStartDma` per call (priority 1, completion queue 0x80153E68)
and returns 0 when the list is exhausted. Sample reads land anywhere inside cartridge range
0x050238-0x2D0280 of the sample pool. `rom_addr_to_pi` (0x8010FD60) converts a cartridge offset to
a PI address: `(addr & 0x0FFFFFFF) | 0xB0000000`. The audio driver writes `0xB0000000 |
(0x39B40 + offset)` into each sample directory entry it loads.

No other code reaches the PI. `osPiStartDma` is also called by the inflate and LZSS window refills
(sites 0x80004AC8, 0x80004B88, 0x800067D4, 0x800068AC), but those only continue the stream of a
request above.

## What the game reads, in order

At power-on:

1. the IPL3 copy of the boot segment (its data sections are what the game later reads);
2. the game image, inflated by `game_init`;
3. the language text resource (id = language byte 0x8002E860), requested by `lang_init`
   (0x800A5158) into the slot index kept at 0x80140AF0;
4. the front-end overlay, the MusyX project, pool and sample directory (6-8), the menu song, the
   fonts and font metrics, the front-end art and the track-select icons, and from then on sample
   streaming from id 9.

When a race loads, after car select, the level's four files (geometry, placement, road, and the
route or backward route) are requested with the level expressions above, along with the prop
catalog of a race track and the car models (`0x58 + car`). The attract demo
frees overlay A and loads overlay B. Language resources 1-5 load only when the language option is
changed.

The full start of a race goes through the game state machine: SELECT TRACK (state 0x80), car select
(state 0x100), the race load (`set_next_game_state(0x40000)`, 0x800B5570) and the first race frame
(state bit 0x200000 in 0x801174B4). See `front-end-screens.md` and `race-rules.md`.

## Not known

- The code that gives the audio engine the base address of the sample pool (id 9) has not been
  identified; the address is not a literal anywhere outside the resource table.
- Objects and textures inside resources that are loaded but never drawn (for example some front-end
  icons such as KEYICON, DEWICON, PRACTICE and RECORDS) have not been audited one by one.
