# Address audit, slice D (lane S1-audit-d)

What game behaviour in `game/race`, `modes`, `battle`, `unlocks`, `objects`, `save`, `input`, `boot`, `crash`, `debugmenu`, `core`, `libultra`, `memory`, `inflate`, `math`, `libc` and `runtime` depends on N64 addresses or on the memory image, and what each place becomes in ordinary C. The rows are in `tools/native/address_audit_d.tsv` (one row per finding; columns below). `game/` is unchanged.

## Scope and method

Slice size: 512 files, 83776 lines (production = compiled into the production library or the headless runner: 448 files, 64986 lines; compiled only by the oracle/validation builds: 24 files, 6348 lines; test harness files, not audited: 40 files).

287 of the 448 production files have at least one row; the 161 without any are small accessors, adapter tables and numeric ports that touch only named state (by directory: save 36, math 27, memory 17, runtime 16, race 14, objects 13).

Four sources, merged by `tools/native/audit_build.py`:

1. **Lexical scan** (`audit_scan.py`): comments and strings blanked, functions split by brace depth, a variable counts as a pointer when it is the base of a load/store address in that function. Detectors per category (masks, ordering compares, stride steps, negative offsets, address literals by context, byte assembly, 64-bit access, bulk copies, DMA/cache/segment calls, allocator calls, frames). Mechanical classes with many sites (AV3, AV5, AV6, AV11, PA4, PA6, TP5, PC7) get one row per function with the site count and the first lines; every other class gets one row per line.
2. **Reading** (`audit_manual.py`): the allocator, resource relocation, overlay loader, host OS model, inflate, pak formats and the race/battle functions that model arrays and stale words on the emulated stack. Each is anchored to a source line; the builder resolves file, line and function.
3. **First-touch run** (`uninit_run.py`, `uninit_track.inc`): a scratch copy of `game/` (patched by the script, never committed) is built with the PP_TRACE recorder plus a byte-level tracker, and the 22 sessions of `tools/refactor/gram.py` (11 modes, 6 playthrough, 5 pak) are played with it. For every load it records whether the bytes were written since their region was created: heap payload since the allocator returned it, a frame since PP_FRAME opened it, any other address since power-on; and whether a heap block is read after `heap_free`. The patch also gives every `LD`/`ST`/`LDR`/`STR` access its source line, so execution counts exist for all accessor styles. `site_counts.py` turns the per-session site tables into `data/site_counts_d.tsv.gz` (counts and session numbers only).
4. **Committed recorder tables**: `record_layouts.tsv` (overlapping offsets per record type), `conflicts.tsv` (one address with two widths, overlapping fields), `record_strides.tsv` with `site_trace.tsv.gz` (offsets beyond the record stride).

Columns of the TSV: `id`, `category`, `subcategory`, `file`, `function`, `line`, `rom` (ROM address of the function when the file names it), `n_sites` (sites in the row; aggregated rows list the first other lines in `other_lines`), `production`, `relies_on`, `in_22_sessions` (`yes` the line itself ran, `func` only the function ran, `no` not reached, `n/a` not production code), `trace_evidence`, `native_replacement`, `snippet`, `source`.

## Counts

Rows are findings (an aggregated row counts once; `sites` adds its sites). `ran` / `func` / `no` count production rows by trace evidence.

| Category | rows | sites | production rows | line ran | function ran | not reached |
|---|---:|---:|---:|---:|---:|---:|
| AV Addresses used as values | 772 | 1863 | 749 | 168 | 291 | 290 |
| PA Pointer arithmetic beyond field access | 121 | 169 | 117 | 15 | 44 | 58 |
| OR Out-of-record accesses | 42 | 42 | 42 | 5 | 4 | 33 |
| TP Type punning and byte order | 395 | 875 | 390 | 105 | 143 | 142 |
| PC Reliance on prior memory contents | 459 | 459 | 457 | 190 | 172 | 95 |
| DM DMA, cache and segment-table interactions | 50 | 53 | 50 | 8 | 15 | 27 |
| **all** | 1839 | 3461 | 1805 | 491 | 669 | 645 |

By subcategory:

| Subcategory | meaning | rows | sites | line ran | function ran | not reached |
|---|---|---:|---:|---:|---:|---:|
| AV1 | ROM code address stored or passed as a value | 16 | 16 | 5 | 6 | 5 |
| AV2 | call through a code address held in memory | 34 | 34 | 9 | 10 | 15 |
| AV3 | direct call by ROM address (registry dispatch) | 74 | 148 | 1 | 7 | 59 |
| AV4 | address of a global stored into a field | 79 | 79 | 53 | 9 | 16 |
| AV5 | address of a global passed as a pointer argument | 232 | 637 | 28 | 102 | 95 |
| AV6 | static array base + index * stride | 196 | 710 | 33 | 98 | 58 |
| AV7 | end-address sentinel / identity compare with a global | 45 | 45 | 9 | 23 | 12 |
| AV8 | ordering compare of two addresses | 11 | 11 | 3 | 4 | 4 |
| AV9 | address used as identity key / state | 3 | 3 | 2 | 0 | 1 |
| AV10 | handle or identity that is an address | 4 | 4 | 2 | 1 | 1 |
| AV11 | address of a frame local passed to a callee | 78 | 176 | 23 | 31 | 24 |
| DM1 | PI DMA | 13 | 13 | 1 | 4 | 8 |
| DM2 | cache maintenance | 8 | 11 | 0 | 0 | 8 |
| DM3 | virtual <-> physical / segment table | 8 | 8 | 1 | 0 | 7 |
| DM4 | overlay area | 11 | 11 | 2 | 7 | 2 |
| DM5 | resource pointer relocation | 9 | 9 | 4 | 4 | 1 |
| DM6 | code images | 1 | 1 | 0 | 0 | 1 |
| OR1 | negative offset from the base | 40 | 40 | 5 | 2 | 33 |
| OR4 | array local aliasing the stack frame | 2 | 2 | 0 | 2 | 0 |
| PA1 | KSEG0/KSEG1 <-> physical mask | 14 | 14 | 1 | 0 | 13 |
| PA2 | uncached alias | 5 | 5 | 1 | 2 | 2 |
| PA3 | KSEG0 bit set | 9 | 9 | 0 | 0 | 8 |
| PA4 | alignment / rounding | 18 | 21 | 2 | 7 | 9 |
| PA5 | pointer difference | 1 | 1 | 0 | 1 | 0 |
| PA6 | pointer stride walk | 73 | 118 | 10 | 34 | 26 |
| PA7 | segment index / 24-bit offset | 1 | 1 | 1 | 0 | 0 |
| PC1 | never-written static read (dynamic) | 141 | 141 | 139 | 0 | 0 |
| PC3 | frame-slot read before write | 43 | 43 | 36 | 1 | 6 |
| PC4 | read after free (dynamic) | 1 | 1 | 0 | 1 | 0 |
| PC5 | allocator order / handle / relocation dependence | 65 | 65 | 14 | 21 | 30 |
| PC6 | zeroed power-on memory, memory-size dependence | 2 | 2 | 1 | 1 | 0 |
| PC7 | emulated stack frame | 207 | 207 | 0 | 148 | 59 |
| TP1 | mixed widths / kinds on the same bytes | 224 | 645 | 76 | 98 | 47 |
| TP2 | float <-> int bit reinterpretation | 8 | 8 | 0 | 2 | 6 |
| TP3 | byte-wise multi-byte assembly (endianness) | 20 | 20 | 5 | 4 | 11 |
| TP4 | 64-bit access | 39 | 39 | 16 | 6 | 17 |
| TP5 | bulk copy / clear | 104 | 163 | 8 | 33 | 61 |

Out-of-record, measured: 1517 recorder sites of the slice are placed in a static array; 850 of them are in one of the 24 record types with a known stride, and 0 of those reach beyond the stride (OR3). 0 site(s) of the first-touch run touch bytes outside the heap block their base pointer is in (OR2). Negative offsets from a base (OR1, code only): 40 rows.

## Key results

- **Code addresses as values**: 50 AV1 and AV2 rows (callbacks, thread entries, handler tables, comparators called through a stored ROM address) and 109 AV3 call-by-address sites; none of them is an address of data. They become function pointers or an enum plus one table.
- **The RDRAM heap is the main design dependence**: 65 PC5 rows (the allocator itself, its eight copies of `heap_free`, `heap_compact`/`heap_block_relocate` moving blocks, handles that are slot addresses, `heap_alloc_at` claiming overlay areas, 58 allocator call sites in the slice). Native code keeps tags, lock counts, owner slots and the reclamation points, and drops relocation and addresses.
- **Zero memory**: 141 source lines of the slice read static bytes (state fields, flags, tables) that no store, loader or DMA wrote in the run; every such read is zero-valued, so each object it names must be zero-initialised natively (static storage in C). No read of a never-written byte of a heap block was seen (the boot loader and `bzero` writes of overlay BSS and resources count as writes): 0 heap rows in the slice.
- **Stale reads**: 34 source lines of the slice read frame slots that an earlier frame left (non-zero in most of them), 1 read never-written frame slots (the stack-depth diagnostic); no line of the slice reads the previous occupant of a heap block (one line elsewhere does: `frontend/checkword.c`). Each reviewed row carries a `Triage:` note in the TSV; the real ones are `race_route_progress`, `pp_hud_place_counter_draw`, `pp_pak_poll`, `crash_effect_spawn`, `pp_object_box_car_collide`, the vector arguments of `pp_mat3_mul_vec3`/`pp_vec3_mul_mat3`, `pp_OverlapTarget`.
- **Emulated stack frames**: 207 functions of the slice keep locals in `PP_FRAME`/`PP_FRAME_ROM` (PC7), 176 sites pass the address of such a local (AV11), and 43 rows are reads of frame slots before they are written (PC3).
- **Byte order**: 20 TP3 rows (inflate bit buffer, pak/pfs checksums and ID blocks, circuit-code bit stream, SI packets); formats are converted at the boundary and checksums run over serialised bytes.
- **Overlays and resource relocation**: 11 DM4 and 9 DM5 rows; the two overlays share 0x8038A400..0x803BB380 and loaded resources contain absolute addresses of themselves that are rewritten when the heap moves them.
- **No RNG input from an address**: the generator is one 32-bit LCG (`g_seed`); the step appears in 22 source files of `game/`, every writer is an LCG step, and no seed in this slice derives from an address or a heap value.
- **The Expansion Pak flag derives from the memory size** (`heap_system_init.c`) and is referenced by 61 code lines in 42 files of `game/` (grep, all lanes); it becomes a build constant.
- **Out-of-record, measured**: of 2105132887 traced accesses with a `base + constant` address, 708710882 had a base inside a heap block and 0 of them touched bytes outside that block; 0 source lines of the slice read a freed block before its next allocation (dynamic PC4 rows).

## Where the findings concentrate

| Directory | AV | PA | OR | TP | PC | DM | total |
|---|---:|---:|---:|---:|---:|---:|---:|
| boot | 206 | 20 | 6 | 100 | 162 | 5 | 499 |
| battle | 124 | 20 | 29 | 67 | 12 | 0 | 252 |
| race | 80 | 10 | 2 | 34 | 51 | 1 | 178 |
| objects | 86 | 8 | 4 | 33 | 43 | 0 | 174 |
| save | 81 | 7 | 0 | 26 | 36 | 0 | 150 |
| modes | 38 | 5 | 0 | 25 | 40 | 5 | 113 |
| memory | 35 | 13 | 0 | 18 | 27 | 17 | 110 |
| runtime | 32 | 13 | 0 | 32 | 19 | 6 | 102 |
| input | 40 | 6 | 1 | 15 | 24 | 1 | 87 |
| core | 6 | 11 | 0 | 17 | 0 | 13 | 47 |
| inflate | 14 | 4 | 0 | 7 | 15 | 1 | 41 |
| math | 2 | 1 | 0 | 9 | 17 | 0 | 29 |
| crash | 4 | 0 | 0 | 3 | 11 | 0 | 18 |
| libc | 7 | 2 | 0 | 3 | 2 | 0 | 14 |
| unlocks | 7 | 0 | 0 | 6 | 0 | 0 | 13 |
| debugmenu | 9 | 1 | 0 | 0 | 0 | 0 | 10 |
| libultra | 1 | 0 | 0 | 0 | 0 | 1 | 2 |

## Findings that change design (found by reading)

Each of these has an explicit replacement in the TSV (`source` = `manual`). They are the ones a conversion lane cannot do mechanically.

**AV Addresses used as values**

- `D0017` memory/heap_handle_alloc.c:140 (`pp_heap_handle_alloc`) handle is slot address
- `D0018` memory/heap_block_find.c:29 (`pp_heap_block_find`) heap arg is handle or payload
- `D0019` boot/boot_sched.c:200 (`bs_append_list`) scheduler task lists linked by address
- `D0020` boot/boot_os.c:150 (`find_thread`) thread and queue identity by address
- `D0096` boot/boot_frontend.c:221 (`fe_pak_check_text`) frame local pointer stored in frame struct
- `D0097` save/rumble_thread_main.c:71 (`pp_rumble_thread_main`) frame local registered in global list
- `D0098` inflate/deflate_mem.c:68 (`pp_deflate_mem`) frame local stored in heap state
- `D0099` libc/bsearch.c:33 (`pp_bsearch`) bsearch comparator by address
- `D0100` objects/car_effects_update.c:91 (`pp_car_effects_update`) car effect callback by address
- `D0129` race/race_car_object_hit_test.c:62 (`pp_race_car_object_hit_test`) object type hit handler and shape test tables
- `D0130` save/pak_poll.c:241 (`pp_pak_poll`) pak error callback by address
- `D0131` input/frame_callbacks_run.c:28 (`pp_frame_callbacks_run`) per frame callback table
- `D0132` memory/tree_insert.c:32 (`pp_tree_insert`) tree compare function stored in header
- `D0285` inflate/_tr_init.c:98 (`pp__tr_init`) deflate tree descriptors stored in state
- `D0759` boot/boot_inflate.c:70 (`bi_word`) inflate input end compare
- `D0760` libc/memmove.c:21 (`pp_memmove`) memmove overlap direction
- `D0770` libultra/dcache_create_dirty_range.c:21 (`pp_dcache_create_dirty_range`) audio high water mark is a cache line rounded address
- `D0771` objects/tex_image_load_emit.c:94 (`pp_tex_image_load_emit`) texture load cache keyed by address
- `D0772` boot/boot_vi.c:45 (`bv_mode_build`) vi mode toggled by address identity

**PA Pointer arithmetic beyond field access**

- `D0773` core/core.h:53 (`(file scope)`) gc phys gc kseg0 macros
- `D0785` runtime/pp_rt.h:38 (`pp_p`) pp p address translation
- `D0786` runtime/pp_registry.c:62 (`pp_p_slow`) scratch region aliases physical 8mb
- `D0791` boot/boot_os.c:558 (`k_sp_task_load`) uncached alias read of vi mode
- `D0805` battle/src/bx_mem.c:48 (`bx_scratch_alloc`) battle scratch bump allocator
- `D0815` memory/heap_init.c:86 (`pp_heap_init`) round up to 32 heap start
- `D0893` objects/dl_image_addrs_rebase.c:33 (`pp_dl_image_addrs_rebase`) display list segment word rebase

**OR Out-of-record accesses**

- `D0934` race/race.c:178 (`race_finish_place`) finish place arrays alias frame
- `D0935` race/race.c:124 (`race_rank_update`) rank update arrays alias frame

**TP Type punning and byte order**

- `D1181` save/code_bits_write.c:28 (`pp_code_bits_write`) circuit code bit stream
- `D1182` core/core.c:265 (`gc_dump_read_slice_ex`) dump loader word windows
- `D1183` boot/boot_inflate.c:73 (`bi_word`) inflate word little endian over big endian mirror
- `D1184` save/pak_block_verify.c:39 (`pp_pak_block_verify`) pak block header layout
- `D1185` save/pak_block_checksum.c:23 (`pp_pak_block_checksum`) pak checksum over raw bytes
- `D1186` boot/boot_pfs.c:110 (`pf_data_crc`) pak data crc over bytes
- `D1187` boot/boot_pfs.c:268 (`pf_id_checksum`) pak id block checksum over halfwords
- `D1330` runtime/pp_rt.h:149 (`pp_copy`) pp copy pp zero bulk primitives

**PC Reliance on prior memory contents**

- `D1472` boot/boot_inflate.c:100 (`bi_huft_alloc`) huft pool bump allocator and frame padding
- `D1474` battle/src/battle_hud3.c:82 (`b_8038AA8C_player_hud`) player hud icon index uninitialised stack word
- `D1475` race/race_modes.c:36 (`race_route_progress`) route progress reads stale stack slot
- `D1476` race/sim_step.c:87 (`race_sim_step`) sim step step again flag stack garbage
- `D1511` battle/src/battle_hud2.c:135 (`b_80391650_status_icons`) status icon kind carried in uninitialised stack word
- `D1512` race/stunt_frame.c:163 (`race_stunt_frame`) stunt score reads word left by previous callee
- `D1513` battle/src/battle_hud2.c:191 (`b_80391864_weapon_icons`) weapon icon index carried in uninitialised stack word
- `D1514` battle/src/battle_weapons.c:62 (`b_8038D054_spawn_particle`) weapon type gt3 reads uninitialised stack word
- `D1515` memory/heap_free.c:87 (`pp_heap_free`) heap free poison and owner slot
- `D1574` inflate/deflate_mem.c:64 (`pp_deflate_mem`) deflate state heap blocks
- `D1575` memory/heap_alloc_at.c:51 (`pp_heap_alloc_at`) heap alloc at fixed address
- `D1576` memory/heap_alloc_top.c:19 (`(file scope)`) heap alloc top
- `D1577` memory/heap_alloc.c:42 (`pp_heap_block_alloc`) heap allocator layout
- `D1578` memory/heap_block_relocate.c:75 (`pp_heap_block_relocate`) heap block relocate
- `D1579` memory/heap_compact.c:102 (`pp_heap_compact`) heap compact relocates blocks
- `D1580` memory/heap_alloc.c:59 (`pp_heap_block_alloc`) heap no out of memory path
- `D1581` memory/heap_system_init.c:125 (`pp_heap_region_init`) heap size from os mem size
- `D1582` boot/boot_res.c:116 (`boot_res_power_on`) power on zeroed rdram
- `D1788` runtime/pp_rt.h:220 (`(file scope)`) shadow stack frame macro
- `D1789` boot/boot_os.c:478 (`k_create_thread`) thread stacks are scratch slices

**DM DMA, cache and segment-table interactions**

- `D1790` core/os_shim.c:231 (`osPiStartDma`) osPiStartDma
- `D1802` memory/res_load.c:53 (`pp_res_load`) resource load pi dma
- `D1811` core/os_shim.c:256 (`osVirtualToPhysical`) osVirtualToPhysical
- `D1819` boot/boot_res.c:159 (`boot_res_load_code`) overlay identity by destination address
- `D1820` memory/game_load_overlay.c:45 (`pp_game_load_overlay`) overlay load into fixed area
- `D1828` modes/playgame_state_change.c:72 (`pp_display_enable`) overlay unload by address
- `D1829` runtime/pp_registry.c:150 (`pp_ovl_resident`) resident overlay decided by flag bytes
- `D1830` memory/res_chunks_init.c:35 (`pp_res_chunks_init`) chunk table offsets to addresses
- `D1831` memory/res_chunks_rebase.c:45 (`pp_res_chunks_rebase`) chunk table rebase after move
- `D1832` memory/res_slot_fixup.c:102 (`pp_res_slot_fixup`) resource display list and record relocation
- `D1839` boot/boot_res.c:85 (`load_sections`) code ranges zeroed

## First-touch results for the whole game (all lanes)

The first-touch run covers every accessor of the game, not only this slice. Distinct source lines per class, and per top-level directory, (`tools/native/data/uninit_trace.tsv.gz`, one row per line and class; copy functions such as `memcpy`/`strcpy` included here, excluded from the TSV above):

| Directory | G:never_written | H:stale_previous_occupant | K:never_written | K:stale_earlier_frame |
|---|---:|---:|---:|---:|
| frontend | 66 | 1 | 0 | 29 |
| audio | 62 | 0 | 3 | 5 |
| boot | 24 | 0 | 1 | 11 |
| render | 26 | 0 | 0 | 9 |
| physics | 25 | 0 | 0 | 5 |
| camera | 10 | 0 | 0 | 12 |
| hud | 19 | 0 | 0 | 3 |
| modes | 22 | 0 | 0 | 0 |
| objects | 20 | 0 | 0 | 2 |
| input | 20 | 0 | 0 | 0 |
| race | 18 | 0 | 0 | 2 |
| math | 15 | 0 | 0 | 2 |
| save | 11 | 0 | 0 | 4 |
| runtime | 9 | 0 | 0 | 2 |
| crash | 0 | 0 | 0 | 10 |
| track | 4 | 0 | 0 | 6 |
| cars | 6 | 0 | 0 | 0 |
| libc | 3 | 1 | 0 | 2 |
| ai | 3 | 0 | 0 | 0 |
| memory | 2 | 0 | 0 | 1 |
| **all** | 365 | 2 | 4 | 105 |

## Rules for the conversion lanes

1. No N64 address, no `u32` pointer, no `0x80xxxxxx` literal survives in converted code. Every AV4/AV5/AV6/AV7/PA6 row becomes a typed object reference or an index with a bound from a named count constant (6 cars / 4 humans faithful, 16 online); end-address sentinels never survive.
2. Pointers stored in game state are typed pointers or indices; code addresses (AV1/AV2) are function pointers or an enum plus one dispatch table, initialised with function names. The state hash and the rollback serializer write indices/offsets, never an address (plans/online.md, desync detection).
3. Handles (AV10) are an opaque type whose payload pointer is read through it. The overloaded "payload address or handle" argument of the heap functions is split into two functions. Thread and message-queue identity by address is replaced by real object references.
4. The heap is replaced as a unit (PC5 rows): same call shapes, tags, lock counts and owner slots, explicit reclamation at the points where `heap_compact` ran, no relocation, no exposure of payload addresses, a checked allocation result. Frame buffers and inflate/deflate scratch become dedicated arenas.
5. Every object named by a PC1 row is zero-initialised at creation (static storage, calloc, or an explicit init function): the zero came from a zeroed RDRAM at power-on. The 22 sessions showed no read of a never-written heap byte, but `heap_alloc` does not clear its payload, so keep calloc semantics wherever an object can be read before all of its fields are written; `malloc` without clearing is a behaviour change there.
6. Every PC2 "stale previous occupant", PC3 and PC4 row is resolved by the lane that owns the function: give the value its real owner (a member, a static, an argument) or an explicit initialiser. A read of heap bytes after free (PC4) is a bug to remove, not a value to reproduce.
7. Remove `PP_FRAME`/`PP_FRAME_ROM` function by function. A slot read before it is written (PC3 and the manual PC3 rows) gets an initialiser with the value the trace shows (zero when every observed read was zero); a slot written back and read by the next call (battle HUD kinds, route progress index) becomes state of its owner. `&local` replaces `_fp + N` (AV11).
8. Do not reproduce the frame aliasing of `race_rank_update` and `race_finish_place` (OR4): ordinary arrays of MAX_CARS entries. The aliasing only changes results above 6 cars.
9. A record accessed at a negative offset from its base (OR1) is rewritten as a field of the enclosing record; a record accessed beyond the allocation (OR2: none observed in the 22 sessions) or beyond the array stride (OR3: none in the 850 checked sites) gets the struct sized for the farthest observed offset with a `static_assert`.
10. Multi-byte data of the pak, profile, circuit-code and resource formats is converted at the boundary with explicit big-endian helpers (TP3). Checksums (`pak_block_checksum`) run over the serialised byte form, never over a host struct. In-memory structs use native types and layout.
11. Float/int punning (TP2) stays only at the file-format, display-list and hash boundaries (`memcpy`). Mixed-width rows (TP1) get separate named fields of the real width; a union only where the record really holds two interpretations, with the byte order stated.
12. Bulk copies and clears (TP5) become struct assignment or `memcpy`/`memset` of one C type; a copy that spans several fields of different types is done field by field. Byte buffers of formats stay `u8` arrays.
13. Display lists remain a byte command buffer owned by the renderer. Image, vertex and segment references inside them are renderer handles or (resource id, offset); the in-place relocation of resource words (DM5) is replaced by one fix-up at load; no 24-bit wrap.
14. PI DMA, LZSS/inflate and cache maintenance (DM1/DM2) are replaced by a resource loader that reads the extracted files into typed allocations; cache calls are deleted. The two overlays (DM4) become two typed static modules with explicit init/teardown; their `.data` initial values come from the resource files, their BSS is zeroed by the init.
15. The Expansion Pak flag (`0x80156994`) is a build constant, never derived from a memory size; `osMemSize` is not read by game code.
16. The random generator is one 32-bit LCG state (`g_seed`) advanced by `rand` and by an inlined copy of the step in 22 source files of `game/`; the order and number of steps in a frame decide every later result. Keep the call sequence of each function exactly; no seed in this slice derives from an address.
17. The host OS model (threads, message queues, timers, PIF, VI) is rewritten as a deterministic scheduler over typed objects; game code names queue and thread objects, never addresses. Hardware registers and KSEG masks (PA1-PA3) live only inside the device/renderer boundary.
18. Rows whose `in_22_sessions` is `no` are not exercised by any of the 22 gate sessions, so the G-block/G-trace gates will not prove their conversion: the lane adds a targeted test or a trace case for each such row it converts (the count is in the table above).
19. Run the first-touch tool (`uninit_run.py`) again on the converted tree before the byte-order switch: the PC rows must be empty or each explained, and no new OR2 row may appear.

## Limits of this audit

- The scan is lexical. A pointer is recognised only as the base of a load/store address in the same function; pointers passed through unnamed temporaries, struct members read from memory, or computed in macros are missed. Counts are lower bounds for AV8, PA5, PA6 and OR1.
- Dynamic evidence covers the 22 gate sessions only (the longest, `pak_ghost`, runs 60,000 VI fields). A finding with `in_22_sessions` = `no` may still happen in play: it is reported from the code alone.
- The first-touch tracker cannot tell a zero byte written behind its back (the loader, a DMA, a host shim) from a byte nobody wrote. Non-zero host writes are detected (the byte differs from the tracker's shadow). Every `pp_p` call that is not the accessor of a traced access counts as a write of its range, but only above the static region (0x8017A640 and up: heap, overlay area, shadow stacks): below it the loader's data sections include the zeroed BSS, so a never-written verdict there means "state nobody set", and a read of zero is reported only when every byte of the access is unwritten and zero. Host writes that bypass `pp_p` (direct `gc_*` stores) and reads of an identical value written by the host are the remaining source of false stale reports; reviewed rows say so in their `Triage:` note.
- Frame tracking covers frames opened with `PP_FRAME`/`PP_FRAME_ROM`. The battle overlay's own bump allocator on the shadow stack (`bx_scratch_alloc`) and host-side writes with `pp_p` are not tracked as frames.
- Out-of-allocation accesses (OR2) are detected for sites whose address expression is `base + constant` with the base inside a heap block; static arrays are checked by offset against the record stride only for the 24 record types of `record_strides.tsv`, using the committed `site_trace.tsv.gz` (whose line numbers pre-date the LD/ST rewrite: the join is by function and text).
- The recorder keeps 16 distinct addresses per site; a site that sweeps more addresses is only sampled.
- Files compiled only by the oracle/validation builds (`input/input.c`, `modes/ghost.c`, `modes/pak.c`, `modes/stunt.c`, `objects/anim_path.c`, `objects/objmath.c`, `objects/texanim.c`, `unlocks/*.c`, `debugmenu/debugmenu.c`, the mipsi interpreter, the oracle driver) are scanned and listed with `production` = `no`; they are not covered by trace evidence and the oracle-only emulator files (mipsi, oracle, shim_oracle, pp_fallback_rom, survey) are left out.
- Display lists, audio buffers and the RDP/RSP microcode data are other lanes' state; the DL emission code in `objects/tex_image_load_emit.c` is reported only for its address dependences.

## Reproducing it

```sh
python3 tools/native/uninit_run.py --work /tmp/s1-audit-d        # scratch build + 22 sessions (RUSH_RESOURCES = extracted resources)
python3 tools/native/site_counts.py --work /tmp/s1-audit-d      # counts per source line
python3 tools/native/audit_build.py                              # address_audit_d.tsv
python3 tools/native/audit_report.py                             # this file
```

