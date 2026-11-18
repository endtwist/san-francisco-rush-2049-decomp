# Address audit, lane S1-audit-a: game/frontend and game/hud

Where game behaviour in `game/frontend/` and `game/hud/` depends on N64 addresses or on the RDRAM image. Rows are in `tools/native/address_audit_a.tsv` (columns: file, function, line, category, subcategory, evidence, relies_on, traced, native_replacement), produced by `tools/native/address_audit_a.py`. Nothing under `game/` was changed.

## Scope and method

- Files: 172 C files of the two directories (161 production files, the 10 harness files and the generated `fe_t3_gen.c`); `hud/test_hud.c` and `frontend/test/` are test code and are excluded. 838 functions analysed in the production files (134 registry thunks skipped); 11,154 load/store sites in them (1,946 at literal addresses, 2,672 through named state fields, 1,056 in emulated frame slots, the rest through pointers).
- Static analysis: the sources with comments and strings blanked and same-file macros expanded; every `pp_ld_*`, `pp_st_*`, `LD`, `ST`, `LDR`, `STR` site and every call is decoded (address expression = constant + base terms + index terms), pointer-typed locals are inferred from how they are used as address bases, and comparisons, differences, masks, walks, stored values and call arguments are classified.
- Traces: `tools/refactor/data/site_trace_raw.tsv.gz` (per source site, the addresses of the 22 recorded sessions with the heap allocation of each), `access_trace.tsv.gz` (per running port and address, read/write counts and sessions). The site trace was recorded at `f9308911`; its line numbers are mapped to the current files with a line diff (4324 source lines of the slice carry recorded accesses, 0 unmapped).
- `traced` column: `site:N` the finding's own line ran N times in the 22 sessions; `fn:N` the function ran (N recorded accesses) but the finding's line has no recorded access (for example a comparison); `no` the function never ran in the 22 sessions; `port:N` port-level evidence (no source line); `n/a` the harness cluster. Of 417 production functions with at least one load/store site, 290 ran in the sessions and 127 did not.
- Precision: the pointer inference is by naming and use, and the ports reuse MIPS register names (`v0`, `s1`, `a0`) for integers and pointers in different parts of one function, so a few `ptr_order` / `ptr_identity` rows can be integer compares; rows of that kind carry the compared expressions in `relies_on` so they can be checked at the line. Recall is bounded by the same inference: an address held in a variable that is never used as an address base in its function is not seen. Counts below are rows, not distinct hazards (one comparison can give two rows, one for each operand shape).

## The harness cluster is not part of the game

`frontend/fe_t3_gen.c` (48,559 lines, 142 translated functions: 6,956 loads, 3,675 stores through `fe_r32`/`fe_w32` and friends, 2,655 calls by ROM address) and the files `fe_draw_main_menu`, `fe_draw_mode_select`, `fe_ext`, `fe_frontend`, `fe_mode_select`, `fe_ram`, `fe_registry`, `fe_state`, `fe_t3`, `fe_ui_core` run the ROM's front-end state machine on a private 8 MB mirror with a MIPS register file (`c->r[n]`, gotos). None of their exported symbols is referenced outside `game/frontend/` and `game/frontend/test/` (`fe_diff.c`, `fe_nav_demo.c`; checked by symbol search over all of `game/`); `boot/boot_mode.c` states that the hand-ported boot path supersedes them and the boot run does not use them. They are listed in `lib.mk` only. They depend on the memory image in every statement, so each translated function has one summary row (`register_machine`) and the other files are audited like production code with `traced = n/a`. Rule: delete the cluster with the conversion; do not convert it. (250 rows, all with `traced = n/a`.)

## Counts

| Category | Rows (production) | Rows (harness) |
|---|---|---|
| 1. Addresses used as values | 1447 | 106 |
| 2. Pointer arithmetic beyond field access | 762 | 2 |
| 3. Out-of-record accesses | 221 | 0 |
| 4. Type punning and byte-order dependence | 215 | 0 |
| 5. Reliance on prior memory contents | 630 | 0 |
| 6. DMA, cache and segment interactions | 81 | 0 |
| 7. Emulated machinery (frames, register machine) | 153 | 142 |
| Total | 3509 | 250 |

Per subcategory (production rows; traced columns: own site ran / function ran / function never ran):

| Category | Subcategory | Rows | site | fn | no |
|---|---|---|---|---|---|
| ADDR_VALUE | `ptr_identity` | 22 | 4 | 5 | 13 |
| ADDR_VALUE | `ptr_order` | 12 | 1 | 3 | 8 |
| ADDR_VALUE | `ptr_vs_static_addr` | 53 | 3 | 45 | 5 |
| ADDR_VALUE | `rom_fn_addr_store` | 8 | 2 | 2 | 4 |
| ADDR_VALUE | `rom_fn_addr_arg` | 9 | 0 | 9 | 0 |
| ADDR_VALUE | `indirect_call` | 8 | 3 | 4 | 1 |
| ADDR_VALUE | `addr_literal_store` | 68 | 49 | 18 | 1 |
| ADDR_VALUE | `stack_addr_store` | 17 | 13 | 0 | 4 |
| ADDR_VALUE | `static_addr_arg` | 802 | 103 | 548 | 151 |
| ADDR_VALUE | `stack_addr_arg` | 306 | 53 | 208 | 45 |
| ADDR_VALUE | `rng_state` | 2 | 0 | 0 | 2 |
| ADDR_VALUE | `ptr_stored_as_int` | 2 | 2 | 0 | 0 |
| ADDR_VALUE | `member_addr_arg` | 132 | 19 | 83 | 30 |
| ADDR_VALUE | `elem_addr_store` | 6 | 3 | 3 | 0 |
| PTR_ARITH | `resource_reloc` | 20 | 11 | 6 | 3 |
| PTR_ARITH | `align_mask` | 14 | 8 | 4 | 2 |
| PTR_ARITH | `stride_walk` | 204 | 19 | 158 | 27 |
| PTR_ARITH | `ptr_offset_var` | 141 | 75 | 28 | 38 |
| PTR_ARITH | `ptr_index` | 210 | 121 | 45 | 44 |
| PTR_ARITH | `interior_ptr` | 173 | 156 | 17 | 0 |
| OUT_OF_RECORD | `interior_base` | 219 | 219 | 0 | 0 |
| OUT_OF_RECORD | `heap_unknown_alloc` | 2 | 2 | 0 | 0 |
| PUNNING | `width_mismatch` | 103 | 103 | 0 | 0 |
| PUNNING | `block_copy` | 83 | 5 | 60 | 18 |
| PUNNING | `string_buffer` | 25 | 3 | 18 | 4 |
| PUNNING | `bsearch_cmp` | 2 | 2 | 0 | 0 |
| PUNNING | `checksum_over_memory` | 2 | 1 | 0 | 1 |
| PRIOR_MEM | `pool_permutation` | 3 | 2 | 1 | 0 |
| PRIOR_MEM | `static_local_in_rdram` | 1 | 1 | 0 | 0 |
| PRIOR_MEM | `read_never_written` | 248 | 248 | 0 | 0 |
| PRIOR_MEM | `stack_read_before_write` | 16 | 9 | 0 | 7 |
| PRIOR_MEM | `overlay_state` | 353 | 220 | 87 | 46 |
| PRIOR_MEM | `alloc_order` | 5 | 0 | 0 | 5 |
| PRIOR_MEM | `alloc_size_math` | 4 | 0 | 4 | 0 |
| DMA_CACHE_SEG | `dl_addr_word` | 25 | 19 | 6 | 0 |
| DMA_CACHE_SEG | `dl_buffer_addr` | 2 | 0 | 2 | 0 |
| DMA_CACHE_SEG | `cache_writeback` | 2 | 2 | 0 | 0 |
| DMA_CACHE_SEG | `phys_addr` | 3 | 3 | 0 | 0 |
| DMA_CACHE_SEG | `resource_load` | 28 | 19 | 7 | 2 |
| DMA_CACHE_SEG | `pak_io` | 18 | 4 | 6 | 8 |
| DMA_CACHE_SEG | `msgqueue` | 3 | 0 | 2 | 1 |
| EMU_FRAME | `frame_slots` | 153 | 0 | 110 | 43 |

Static-array indexing (`literal base + i * stride`, `LD(arr, i, f)`) is not in the rows: 739 sites, all into arrays the state map already names; rule R4 covers them.

Rows by file (production, top 15): `fe10_ptpak.c` 241, `fe10_ptrec.c` 215, `fe10_ptpg.c` 201, `fe10_tracksetup.c` 178, `fe10_ptcir.c` 150, `fe10_carfns1.c` 145, `fe10_attract.c` 143, `fe10_menudraw.c` 139, `fe10_trackframe.c` 111, `fe10_carfns2.c` 91, `fe10_cardraw.c` 86, `ui_frame_draw.c` 77, `fe10_mainui.c` 62, `fe10_carsetup.c` 61, `fe10_car.c` 58.

## What the findings are

### 1. Addresses used as values

- **ROM function addresses as callbacks** (`rom_fn_addr_store`, `rom_fn_addr_arg`, `indirect_call`). `Blit.AnimFunc` in `hud/NewMultiBlit.c` holds a ROM function address that is called with the blit (`pp_call_i(pp_ld_u32(curblit + 40), ...)`); `battle_rules_x.tex` of a sprite slot is called as a function in `ui_frame_draw` (it runs in the sessions); `opt_check` / `unlock_fix` in `fe10_car.c` / `fe10_carsetup.c` take the entry address of an unlock test (`0x800F7604`, `0x800F75D0`, `0x800F75B0`) and call it through the registry; `fe10_ptpak.c` stores `0x80094C28` / `0x800949D4` into pak records (`ghost_note_create_port`, `ghost_record_save_port`, `fe10_ptu.c:pak_ghost_entry_add`) and `0x8039A24C` into a frame slot for `prompt_box_update`; `pak_error_callback` is called through `cb`. Any such pointer in state that is hashed or serialised (online) must be an enum id into a fixed table; in UI-only state a typed function pointer is enough.
- **One field, two meanings.** `Blit.Info` (+8) holds a `TexDef` pointer, or the animation function address when the texture name is -1; `Blit.Image` (+4) holds an image pointer, 0, the static image `0x80110664` (`InitBlit`) or the blit's own address (`ptr_stored_as_int`, 2 rows). A typed conversion needs a tagged union or two fields.
- **Pointer identity as a key.** `RemoveBlit` finds a blit in the 200-entry pointer pool by identity (traced, 6,780 accesses in the function); `ui_palette_set` returns early when `img` equals the last image pointer cached at `0x8012E6D0` (traced 2.57 million times) and so treats "same address" as "same image", which a recycled block address would break; `fe_car_ghost_next` walks a ghost list comparing node addresses to cursors (not traced). `ptr_order` is used inside the game heap code (`heap_block_resize.c`, `ghost_entry_images_release.c`: `addr >= b && addr < next`) and in `checkword` (`*(0x80156948) < wp`, same string).
- **Static addresses and stack addresses as arguments** (`static_addr_arg`, `stack_addr_arg`, `member_addr_arg`, `addr_literal_store`, `stack_addr_store`, `elem_addr_store`): the front end passes the N64 address of tables, text buffers, matrices, message queues (`osSendMesg(0x801461D0, ...)`, the heap lock `0x80152770`) and `fp + off` out-parameters, and stores element addresses (`ghost_slot_table[i] = base + 44 i` in `profile_slots_init`, `heap_alloc` results in `snd_listener_voice_pools_init`).
- **RNG** (`rng_state`, 2 rows): `hud/car_effect_entities_update.c:pp_rand` is a local copy of the game generator: it advances the global seed `g_seed` in RDRAM, the seed that `game/math/rand.c` and the physics, car and audio code also use; `results_standings_text.c:w2_rand` is a local LCG seeded from a float. No random generator in the slice takes an address, a pointer difference or a heap position as input (checked: every `rand`/`seed` use in both directories is listed).

### 2. Pointer arithmetic beyond field access

- `ptr_index` (pointer from memory + `i * stride`) and `ptr_offset_var` (pointer + byte offset in a variable) are the heap-record accesses with a computed element or byte offset (`mblit + i * 36`, `list + 20 + i * 20`, `a1 + v0`, `fp + lo`); `stride_walk` is `p += K` over tables and records (the main loops of the car, track, record and pak screens walk static tables by address with an end address as the loop bound: `for (a = 0x803B9AA0; a != 0x803B9B60; a += 4)`).
- `resource_reloc` (20 rows, `lang_text_parse.c`): offsets in the loaded language resource are turned into addresses in place (`*(p) += base`) and counts are read as u32 and stored as u16 with `(count + 1) & ~1` padding, so the resource layout and the relocation are part of the code.
- `align_mask` (`fe10_tracksetup.c`: `alloc(sz + 7)` then `(vb + 7) & ~7`; `heap_block_resize.c`: round to 32), `seg_mask` (1 row: `fe10_cardraw.c` sets bit 31 of a flag word; not an address mask). No KSEG0/KSEG1 mask (`& 0x1FFFFFFF`, `| 0xA0000000`) occurs in the slice; physical addresses appear only through `osVirtualToPhysical` (below).
- `interior_ptr` (record types that are `T+N` or `T+*` in `records.h`: sprite slots `battle_rules_x`, `Car_x`, `hud_options_x`, `ghost_49188`, ...): a working pointer into the middle of a record or a pointer that walks sub-records.

### 3. Out-of-record accesses

From `site_trace_raw` every recorded address carries the heap allocation it fell in (allocating port, size, offset). For each production site with an address of the form `base + const` the access range was compared with the allocation, and the base pointer was compared with the allocation start. Weighted by access count: 71,070,347 accesses fell inside an allocation, 4,074,559 in the overlay image block (reported as `overlay_state`), 225,122,125 at addresses with no allocation (static region, mostly), 28,387,354 in the shadow stack. Result: no access past the end of an allocation (`beyond_alloc` 0) and no base outside its allocation (`base_outside_alloc` 0); 2 sites (`checkword`) read heap-range addresses that belong to no live allocation (`heap_unknown_alloc`); 219 sites access through a base that points inside an allocation rather than at its start (`interior_base`: record arrays such as the 1,536-byte attract animation state block, the 4,064-byte track-select display-list block, the 16,416-byte map block of `AnimateTrackMap`). Those are the typed-member / array-element cases that need a record type for the interior piece. Not covered: overruns of the static arrays by index (`LD(arr, i, f)` with `i` past the declared length) are invisible to an allocation trace; the 34 arrays in `array_real_counts.tsv` (real count below the 16-element static fold) include front-end arrays (`0x803B30C0`, `0x803B42F4`, `0x803B5F28`, `0x803B7CE4`) and need a bound check per conversion, not an audit row.

### 4. Type punning and byte-order dependence

- `width_mismatch` (trace-derived: the same bytes touched with different widths or int/float by different sites anywhere in the game): the video size `g_video` (s32 at `0x8002AFC0`) is also read as s16 at `0x8002AFC2` (low half, big-endian position) by `gfx_frame_begin`; `text_glyphs_emit` reads `0x80149B2A` / `0x80149B0A` (s16 halves) of the words at `0x80149B28` / `0x80149B08`; `hud_laptime_popup_anim` reads an f32 array that another site touches as bytes. These are sub-word accesses whose result depends on the mirror being big-endian. In a host-order state block each would read the wrong half or byte. Each needs its own typed field.
- `block_copy`, `string_buffer`, `bsearch_cmp`, `checksum_over_memory`: ROM `memcpy` / `memmove` / `memset` on records and tables (`rom_memcpy(fp + 0x5C, 0x803B7604, 0xC)`, `pp_copy(_fp, 0x801149B4, 88)`), ROM string functions on RDRAM buffers, `rom_bsearch` with a comparator given as a ROM address (`res_record_find_by_name`, `MBOX_FindTexture_Err`), and `pak_block_checksum` over a record's bytes. The checksum and the pak copies make the in-memory layout the file layout.
- Float bit tricks use `memcpy` between an f32 and a u32 local (`fabs32` in `fe10_carfns1.c`, `fe10_plydraw.c`), which is host-order independent but a pun.

### 5. Reliance on prior memory contents

- `read_never_written` (248 clusters, 9,690 distinct addresses; trace, whole game): reads of bytes no recorded session ever wrote. All fall in the static region (data tables, strings, zeroed BSS); there are none in the heap or the overlay block. Their initial values come from the image, not from code. Per port the cluster rows give the address range, read count and sessions.
- `overlay_state` (353 rows, one per function and 0x40-byte window): the front end keeps its state at fixed addresses in `0x8038A400..0x803BB380`, the range the battle HUD overlay also uses; the trace places it in one 200,576-byte heap block allocated under `playgame_state_change` (0x800CA3B4), the game-state change that brings the overlay in. `fe10_adapters.c` registers the front-end ports for the front-end image only because the addresses coincide. The state therefore depends on what the overlay load left at those addresses and on the other overlay's use of the same bytes.
- `stack_read_before_write` (16): frame slots read before any store in the function (`fe10_ptpg.c` `fe_records_counts` reads `fp + 0x68` "set on the first row", `fe_records_p7`, `p8`, `p9`; `results_standings_stunt_draw`, `fe_md_name`): the value is whatever the emulated stack held.
- Allocator (`alloc_order`, `alloc_size_math`, `pool_permutation`, `static_local_in_rdram`): `heap_block_resize.c` and `ghost_entry_images_release.c` contain the game heap itself (block headers before the payload, address-ordered scan, coalescing by header rewrites, 32-byte rounding, `heap_poison`); `fe10_tracksetup.c` allocates `size + 7` and rounds the pointer up in place (it keeps the unrounded pointer to free); `heap_block_use_count_adjust` (4 call sites) writes a use count into the block header; the blit pool is an array of object pointers whose order is the free list (`RemoveBlit` swaps, `hud_obj_pool_init` fills it with `0x80146210 + 64 i`); `checkword` keeps three C statics at `0x80156940..0x80156950` across a recursive call. Blocks from `heap_alloc` are written or `memset` before being read in every case found (`heap_content_assumed`: 0 rows). `use_after_free`: 0 rows.

### 6. DMA, cache and segment interactions

- `dl_addr_word` (25 rows): N64 addresses written into word 1 of display-list commands: static light and viewport tables (`gfx_frame_begin`: `0x8002E528`, `0x8002E4A0`), `osVirtualToPhysical` of the colour buffer, and heap vertex buffers (`fe10_tracksetup.c:ribbon`, `fe10_trackframe.c`: `*(0x803BABE8 + 4 v) + 16 t`). `dl_buffer_addr` (`ui_dl_begin`, `ui_dl_end`): two 19,200-byte list buffers at `0x80124FE8 + 19200 i`, a write cursor kept as an address, and the start address returned as a value. The lists stay byte buffers; the addresses inside them and the buffer addresses are what to replace.
- `phys_addr` (3, `gfx_frame_begin`), `cache_writeback` (2, `fe10_ptpak.c` `osWritebackDCache` of the note image and dirty runs), `msgqueue` (3 `osCreateMesgQueue` at fixed addresses `0x801497D0` / `0x801527E4`), `resource_load` (28: `res_request`, `res_slot_data_get`, `track_data_decompress_port`; the loaded blob is then parsed in place), `pak_io` (18). No `osPiStartDma` and no segment-prefixed address (`0x0E......`) occurs in the slice; the only top-byte-0x06 words are display-list opcodes (`0x06000802`, G_TRI2-style), not segment references.

### 7. Emulated machinery

153 production functions use an emulated stack frame (`PP_FRAME` / `PP_FRAME_ROM`, locals as `fp + off`); `frame_slots` has one row each with the frame size and slot count. Frame addresses escape to callees as out-parameters (`stack_addr_arg`) and as stored values (`stack_addr_store`: the outgoing argument slot `fp + 0x10` of `fe10_menudraw.c` holds the address of another frame slot).

## Rules for the conversion lanes

- **R1 Pointers.** No `u32` holds an address in converted code. Every field or local that holds an address becomes a typed pointer (`T *`). Stored pointers are written by the generated serialiser and hash as offsets from the state block start (plans/online.md); a pointer into a heap record has no meaning outside that run.
- **R2 Comparisons, differences, masks.** `ptr_order`, `ptr_diff`, `align_mask` and `seg_mask` rows are replaced by an index compare, an index difference, or removal. Equality on pointers is allowed only between pointers to game objects that live in the same array or pool (`RemoveBlit`, ghost list nodes) and never on a pointer that stands for a freed-and-reallocated thing (`ui_palette_set` image cache: key it on an image id).
- **R3 Callbacks.** A ROM function address stored, passed or called becomes a function pointer. In state that is hashed, serialised or rolled back it becomes an enum id with a static id-to-function table; function pointers stay out of the sim state block. `opt_check` / `unlock_fix` style parameters become function-pointer parameters.
- **R4 Static tables.** `literal + i * stride` and `LD(arr, i, f)` become `arr[i].f` over a declared array of the record type with its real length. Loops that walk a static table by address with an end address (`for (a = 0x...; a != 0x...; a += 4)`) become index loops. Indices stay unchecked in the ROM; assert in range in debug builds and report the 34 arrays of `array_real_counts.tsv` that need a bound.
- **R5 Frames.** No `PP_FRAME`. `fp + off` slots become locals; `fp + off` arguments become `&local` (out-parameters) or local arrays; `base + const` arguments become `&rec->field`. A slot read before any store (`stack_read_before_write`) is initialised at its declaration to the value the traces show, or 0 where the function never ran.
- **R6 Overlay state.** The front-end state in `0x8038A400..0x803BB380` becomes one struct per overlay image (front end, battle HUD), initialised when its screen is entered. Every `overlay_state` window is a field group of the front-end struct; nothing of it may be read as battle-HUD data.
- **R7 Initial image contents.** Static data read but never written (`read_never_written`, 9,690 addresses in 248 clusters) is either a const table or a zero-initialised global; its values come from the extraction step that produces the web build's resources, never from a runtime snapshot of RDRAM.
- **R8 Allocator.** The game heap is replaced by the host allocator. `heap_block_resize.c` and the `pp_heap_*` copy in `ghost_entry_images_release.c` are deleted, not converted. `heap_alloc(0, n * K)` becomes `calloc(n, sizeof(rec))` (the explicit `rom_memset` stays where present); `+ 7` slack, in-place round-up, `heap_poison`, `heap_block_use_count_adjust` and `heap_free(p, tag)` tags go away; free order and block addresses carry no meaning.
- **R9 Display lists and the GPU.** Display lists stay byte command buffers owned by a native writer object (array + cursor index). A command that carries an address takes a typed pointer or a table index and the backend resolves it; `osVirtualToPhysical`, the fixed buffer addresses and the returned start address disappear from game code.
- **R10 Resources and saves.** Loaded resources reach game code as typed, host-order, relocated objects (`lang_text_parse` relocation and u32-counts-as-u16 layout move into the loader). Pak records are serialised to the big-endian file layout at the pak boundary; `pak_block_checksum` runs over the serialised bytes; `osWritebackDCache` and `osCreateMesgQueue` at fixed addresses go away.
- **R11 Punning.** Every `width_mismatch` is resolved to one typed field per datum before the host-order switch (phase 3): halves and bytes of words become fields, f32/u32 puns use a helper, fields that are two things (`Blit.Info`, `Blit.Image`) become a tagged union or two fields. Block copies are struct assignment; a struct that contains pointers is never copied with `memcpy` into serialised data.
- **R12 RNG.** `g_seed` lives in the sim state block (shared with `game/math/rand.c`) and the local `pp_rand` copy is replaced by the shared generator; `w2_rand` stays local. Nothing in these directories may seed or advance a generator from an address.
- **R13 Pools.** The blit pool becomes an array of 200 `Blit` structs with an active count or free list; remove-by-pointer is an index lookup in that array.
- **R14 Registry and harness.** `PPPortInfo` records, thunks and `pp_call` by ROM address are removed with the conversion of their callee (typed direct calls); the harness cluster of the section above is deleted.

## Not covered

- Sub-record overruns of static arrays by index, values left in static data by earlier code paths (only the whole-game write footprint is used), and anything in the production functions that never ran in the sessions: they have static rows only (`traced = no`; for example parts of the pak screens in `fe10_ptpak.c`, `fe10_ptu.c`, the heap routines).
- Addresses held in variables that are never used as an address base in their function are not seen by the pointer inference; the traces cover only what the 22 sessions did.
- The initial values of the never-written static data were not examined (no ROM data is read by this audit).
