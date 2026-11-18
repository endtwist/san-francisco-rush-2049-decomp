# Address and memory-image audit, lane S1-audit-c

Slice: `game/physics/`, `game/cars/`, `game/ai/`, `game/camera/`, `game/render/`, `game/track/` (top-level `.c` and `.h`; the `test/`, `tools/`, `fixtures/` and `upstream/` subdirectories are not game code and are not scanned).
Rows: `tools/native/address_audit_c.tsv` (745 rows). Regenerate with `python3 tools/native/audit_c_build.py`.

This is the result of reading the code and the 22-session recorder tables for one question: where does game behaviour depend on an N64 address or on the contents of the memory image, so that a native-struct conversion would change behaviour if it only replaced the accessors. `game/` is not changed.

## What was scanned

| Measure | Count |
|---|---|
| source files (.c / .h) | 297 / 9 (294 production .c files per `tools/refactor/rtree.py`; 3 `test_*.c` files are test harnesses) |
| source lines | 34882 |
| functions found (of which 253 are `pp_thunk_*` wrappers) | 834 |
| static memory-accessor sites (pp_ld/pp_st, LDW/STW-style macros, LDR/STR) | 12158 |
| recorder site rows reaching this slice (`site_trace_raw`) | 7089 |
| recorded sessions | 22 |
| candidate hits from the pattern detectors | 2158 |
| audit rows | 745 |

## Method

1. A parser (`audit_c_scan.py`) splits every file into functions and every function into accessor calls with their address expressions. A pointer variable is any name used as the first term of an address expression.
2. Detectors (`audit_c_detect.py`) flag ordering / equality / difference / mask uses of pointer variables, segment and alignment mask literals, literal RDRAM addresses outside an accessor, registry calls by ROM address, stores of addresses into memory, 32-bit loads compared with non-literals, record-stride indexing, emulated stack-frame use, overlapping accesses to one base, `osRecvMesg` / `osStopThread` sections, and allocator calls. Hit counts: stack_escape 794, lit 494, stride_index 317, alloc 169, seg 75, call_rom 62, store_lit_addr 34, stack_read_unwritten 31, dma 31, store_ptr_var 27, diff 27, cmp32 24, order 20, eq 17, pun_same_expr 12, rand 9, mask 6, sp 4, stride_step 3, pun_overlap 2.
3. Every hit of the value-use groups (order, eq, diff, mask, cmp32, store_ptr_var, store_lit_addr, seg, rand, dma, alloc, pun_same_expr, pun_overlap) was read in its source context. Real ones became manual rows (`audit_c_manual.py`, written after reading the code); the rest are under "Reviewed and excluded". The literal-address, stride, stack-frame, call-by-ROM-address and lock groups are mechanical and give one row per function and kind.
4. The recorder tables (`audit_c_trace.py`) give: whether a row is reached in the 22 sessions (per-site access counts, per-function session counts), reads of bytes that no traced store ever wrote, field-width overlaps (`record_layouts_sites`), and heap allocation extents (`site_trace_raw`: allocating port and size per recorded address).

Limits of the evidence:

- The recorder keeps up to 16 distinct addresses per source site and no event order. It can say "ever written" and "ever read", not "read before the first write". Shadow-stack accesses are aggregated without addresses, so stack-slot reads cannot be matched to slot writes from traces; that analysis is static only.
- Host code (the `rdl_*` display-list interpreter, `track_collision`, `track_render`, `track_mem`, `physics_host`, `helpers`, the adapters) does not use `pp_ld`/`pp_st`, so it has no recorder rows. Its rows say "host code".
- Resource loading (inflate, DMA of overlays and resources) writes memory without traced stores, so heap bytes that are read but never written are loaded data, not uninitialised memory.

## Counts by category

Reach: **line** = a recorded accessor at or within two lines of the row ran in the sessions; **func** = the function ran but no recorded access at the line; **host** = host code, not recorded; **none** = no recorded access in the function (not reached, or no memory access).
Risk: H = a naive conversion changes behaviour; M = needs care or a defined rule; L = mechanical.

| Category | What | Rows | line | func | host | none | H | M | L |
|---|---|---|---|---|---|---|---|---|---|
| addr-order | ordering compare of addresses | 1 | 0 | 1 | 0 | 0 | 0 | 1 | 0 |
| addr-identity | address / pointer equality used as object identity | 9 | 6 | 2 | 0 | 1 | 0 | 0 | 9 |
| addr-key | address or handle used as key, index source or stored in an integer field | 28 | 17 | 5 | 5 | 1 | 0 | 28 | 0 |
| addr-code | code (function) address used as a value | 51 | 29 | 16 | 2 | 4 | 0 | 51 | 0 |
| addr-data | address of a global / table / string / heap object passed or stored | 199 | 119 | 40 | 10 | 30 | 0 | 0 | 199 |
| ptr-diff | pointer difference | 3 | 0 | 2 | 1 | 0 | 0 | 3 | 0 |
| ptr-mask | mask or bit use on an address-sized word | 1 | 0 | 0 | 1 | 0 | 0 | 1 | 0 |
| ptr-region | range / containment test on addresses | 5 | 2 | 2 | 1 | 0 | 0 | 5 | 0 |
| ptr-stride | record-stride walk or index across records | 137 | 95 | 19 | 0 | 23 | 0 | 0 | 137 |
| oor | access outside the record or array | 8 | 7 | 1 | 0 | 0 | 8 | 0 | 0 |
| pun-width | same bytes accessed with different widths or types | 42 | 41 | 0 | 0 | 1 | 0 | 15 | 27 |
| pun-endian | sub-word access of a stored word or byte-order dependence | 6 | 4 | 1 | 1 | 0 | 0 | 6 | 0 |
| pun-float | float bits passed or assembled as integers | 2 | 1 | 0 | 1 | 0 | 0 | 2 | 0 |
| prior-unwritten | reads of bytes no traced store ever wrote | 97 | 11 | 85 | 1 | 0 | 0 | 16 | 81 |
| prior-zero | assumes zeroed / reset memory | 1 | 1 | 0 | 0 | 0 | 0 | 1 | 0 |
| prior-stale | reads stale, freed or leftover contents | 4 | 2 | 2 | 0 | 0 | 0 | 4 | 0 |
| alloc-order | allocator order, fixed-address allocation or free-space dependence | 19 | 11 | 4 | 0 | 4 | 19 | 0 | 0 |
| dma-load | DMA / inflate / resource load or relocation of loaded data | 3 | 1 | 0 | 1 | 1 | 0 | 3 | 0 |
| dma-cache | cache operations | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| seg-kseg | KSEG0 / physical / segment masks on address words | 19 | 1 | 1 | 14 | 3 | 0 | 19 | 0 |
| seg-dl | address words inside display lists | 8 | 6 | 0 | 0 | 2 | 0 | 8 | 0 |
| gfx-task | RSP task record with RDRAM / ROM addresses | 1 | 1 | 0 | 0 | 0 | 0 | 1 | 0 |
| stack-local | emulated stack frame used as locals / out-parameters | 87 | 15 | 52 | 1 | 19 | 0 | 0 | 87 |
| stack-spill | spill into the caller frame | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 1 |
| stack-uninit | read of an uninitialised stack slot | 1 | 0 | 0 | 1 | 0 | 0 | 1 | 0 |
| sync-lock | lock or thread stop that makes a state update atomic | 12 | 6 | 4 | 0 | 2 | 0 | 12 | 0 |
| **total** | | 745 | 377 | 237 | 40 | 91 | 27 | 177 | 541 |

By directory (rows):

| Directory | rows | most frequent categories |
|---|---|---|
| physics | 228 | addr-data 62, ptr-stride 49, prior-unwritten 40, stack-local 28, addr-code 13 |
| cars | 58 | addr-data 18, ptr-stride 14, prior-unwritten 8, addr-code 5, pun-width 3 |
| ai | 35 | prior-unwritten 8, addr-data 8, addr-code 6, ptr-stride 4, stack-local 4 |
| camera | 121 | addr-data 31, stack-local 22, prior-unwritten 16, ptr-stride 14, pun-width 12 |
| render | 228 | addr-data 56, ptr-stride 48, prior-unwritten 21, seg-kseg 19, pun-width 15 |
| track | 75 | addr-data 24, stack-local 16, ptr-stride 8, addr-identity 4, prior-unwritten 4 |

Basis of the rows: detector 470, manual 141, trace 134. `manual` = read and written by hand; `detector` = pattern hit, one row per function and kind; `trace` = from the recorder tables.

## Files with no row

62 of the 294 production `.c` files have no row because no detector hit them: they use named globals and pointer parameters through typed accessors, with no literal address used as a value, no record-stride walk, no frame and no recorded never-written read. Nine were also read by hand in this pass and nothing was found: `movcoll_body_set`, `camera_list_clear`, `visual_objects_update`, `scene_node_create_for_views`, `visual_part_show_set`, `results_stats_commit_by_mode`, `road_graph_nearest`, `scene_node_reparent`, `scene_node_orient_place`.

`ai/mainui_column_enabled.c`, `ai/set_catchup.c`, `camera/camera_list_clear.c`, `camera/gfx_lookat_build.c`, `camera/init_view3.c`, `camera/view_float_tables_reset.c`, `cars/check_if_finished_resurrecting.c`, `physics/PointInBody.c`, `physics/car_physics_pipeline.c`, `physics/car_reckon_snapshot.c`, `physics/downshift.c`, `physics/drivetrain.c`, `physics/movcoll_body_set.c`, `physics/pa_flag_reset.c`, `physics/pa_ground_speed.c`, `physics/pa_phase_f.c`, `physics/physai_adapters.c`, `physics/road_node_section_find.c`, `physics/scene_node_create_for_views.c`, `physics/segment_midpoint_store.c`, `physics/tire_slip_factor_get.c`, `physics/upshift.c`, `render/car_model_texture_get.c`, `render/car_slots_clear.c`, `render/dl_tri_winding_flip.c`, `render/mat3_rows_rotate_y.c`, `render/rdl_hostcull.c`, `render/rdl_pack.c`, `render/rdl_util.c`, `render/record_set_flag_8000.c`, `render/render_adapters.c`, `render/rgba5551_lerp.c`, `render/scene_cleanup_slots.c`, `render/scene_node_color2_set.c`, `render/scene_node_color_set.c`, `render/scene_node_id_set.c`, `render/scene_node_last_sibling.c`, `render/scene_node_orient_place.c`, `render/scene_node_release.c`, `render/scene_node_release_one.c`, `render/scene_node_reparent.c`, `render/screen_fade_set.c`, `render/tex_dim_log2.c`, `render/visual_objects_update.c`, `render/visual_part_show_set.c`, `render/visual_show_set.c`, `track/path_dist_to_section.c`, `track/path_point_next.c`, `track/path_point_prev.c`, `track/path_pos_advance.c`, `track/path_pos_retreat.c`, `track/path_walk_next.c`, `track/path_walk_prev.c`, `track/results_stats_commit_by_mode.c`, `track/road_graph_nearest.c`, `track/road_node_walk_check.c`, `track/trk_lerp3.c`, `track/trk_poly_mat.c`, `track/trk_polylist_decode.c`, `track/trk_rot01.c`, `track/trk_rot12.c`, `track/trk_vidx_decode.c`

## Findings that decide how the conversion is done

The rows hold every case. These are the ones where a straight replacement of the accessors would change behaviour or fail to compile to a sensible struct.

1. **Allocation order is behaviour.** The scene node table (`models[]`, first node whose id is 0xFFFF below the live count at 0x80156990, high-water mark at 0x801569A8), the polygon pool (first inactive record of 200, `prim_alloc`), the transform pool (`xform_alloc` increments first, so record 0 is never used, and has no capacity check), the skid-mark pool (0x80155220, recycles the oldest mark when empty), the effect-entity pool (0x8013F1E0, 100 x 88 bytes) and the level-object pool (0x80143FC8, 130 x 112 bytes at 0x8014D280) all hand out slots by a scan or a free list, and the slot index or address is then stored in other records (node handles, `animation.node`, `node.state`, car sound slots, per-view owners). A native pool must give out the same slot in the same order, and the stored reference must be an index or a typed pointer. Rows: `alloc-order`, `addr-key`.
2. **Allocator free space decides gameplay.** `cars/car_slots_shuffle_load.c` loads a random car model for a slot only if `heap_free_bytes(0) >= archive.bytes[model] + 512`, and tries following models otherwise; `cars/car_model_slot_init.c` allocates a 512-byte buffer only if free space is at least 512. Which cars appear therefore depends on everything allocated earlier. With native objects there is no such free-space number. A deterministic policy has to replace it (always fits, or a fixed budget per track and mode), and every online peer must use the same one.
3. **Two reads outside their array, both seen in the traces.** `scene_node_free` evaluates `models[count - 1].id` before `count > 0`, so freeing the last live node reads the u16 at 0x8012E6D0 (index -1 of the 68-byte table; 57 reads in 17 of 22 sessions). `poly_record_free` reads the active flag of the record before the pool (0x8015B210, a BSS word no traced store wrote; 75 reads in 18 sessions). The value does not matter in the ROM; in C it is undefined behaviour. Rows: `oor`.
4. **Display lists carry addresses and the renderer resolves them with segments.** DL words hold vertex-block, matrix-cursor, texture-image, palette-table, sub-list (`G_DL`) and colour-image addresses (`render_view`, `scene_walk`, `scene_node_model_draw`, `render_display_list`, `tex_tlut_load`, `gfx_fill_screen`). `display_list_traverse` normalises them (segment bits cleared, physical + 0x80000000) and compares them with a key; `dl_relocate` rewrites them in place after load; the host interpreter (`rdl_interp`) resolves `seg[(a >> 24) & 15] + (a & 0xFFFFFF)` against the 8 MB mirror; `rdl_obj` finds objects by scanning the RDRAM image for 88-byte headers; `rdl_blend` matches matrices by their distance below the frame DL. If the DL stays a byte buffer, its address words need a defined address space (arena offsets) that the renderer owns. Rows: `seg-kseg`, `seg-dl`, `dma-load`, `gfx-task`, `addr-key`.
5. **The Car array has 6 cars, not 8, and `Car`-typed pointers walk into other records.** `arrays.tsv` declares 8 cars at 0x8014A250 (stride 0x808) but physics loops end at `CARS_END = 0x8014D280` (6 cars), and 0x8014D280 is the base of the 130-entry, 112-byte level-object pool (venue nodes); the camera objects at 0x8014E1D0 and up sit on the same 112-byte lattice. In the recorder, 344 of the 1,645 `array:Car` sites in this slice have a recorded base at or above 0x8014D280, so the proposed `Car` and `Car+*` pointer types mix cars with pool nodes. The conversion must use the real count (6) and a separate node type. Rows: `ptr-stride`, `pun-width`.
6. **Records store addresses in integer fields.** `Car.typeAddr` / `type2Addr` (car-type tables, looked up through the `car_type_ptr` registry), the model record's car back-pointer and torque-curve address (`carsetup`), the wheel grid-cell and best-face caches inside the car (+0x3A0.., +0x648), `hit.face`, `node.state`, `animation.node`, scene node `owner`, the 50 transform handles (0x8013C238), the camera table (0x8013C300), the view descriptors' `bounds` pointers (0x8017A510 + n * 72 + 4), the skid state's pool node. Each becomes a typed pointer or an index; none may stay u32. Rows: `addr-key`, `addr-data`.
7. **Code addresses are data.** Five car-part callbacks, the anim and trail slot callbacks and the callback parameter of `display_list_traverse` are ROM function addresses stored in memory and called through the registry; `trk_scenery_cull` picks the per-track mask by reading the ROM switch jump table and matching code addresses; 24 functions in this slice make 62 calls to 50 distinct ROM functions by address through the registry. Callbacks stored in state become an enum (so state can be serialised and compared); the rest become direct calls. Rows: `addr-code`.
8. **Emulated stack frames.** 89 `PP_FRAME` frames in 76 files. Most are out-parameter vectors; several hold arrays whose capacity is only the frame layout and is not checked: the polygon index lists (`pa_wheel_force` 36 entries, `trk_surface_probe` 36, `world_raycast` 36, `pa_wheel_pre_pass` 142), `dl_relocate`'s ten-entry return stack, the ROM frame slots of `trk_surface_probe` (odd packing, `quad` at 274). `ai_path_nearest` spills its arguments into the caller's argument area. `trk_scenery_cull` has a documented read of an uninitialised stack slot for a track index of 19 or more. Rows: `stack-local`, `oor`, `stack-spill`, `stack-uninit`.
9. **Byte-order dependence.** `car_model_build` stores a node handle as an s32 and reads it back as the s16 at +2 (the low half only on a big-endian image); `tex_dl_scroll` edits bit fields of big-endian DL words; wide text is read as big-endian u16 out of a byte buffer; `text_cmd_queue_replay` assembles a u32 from four bytes and later reads it as a float; `physics_host` keeps a byte-swapped copy of the car record with a sub-word offset list (`kSubword`). Rows: `pun-endian`, `pun-float`.
10. **Reads of memory no traced store wrote.** Four BSS addresses (0x80149A78, 0x80149A7C in `race_stats_commit_mode2`, 0x80157244 = the abort flag in `attract_state_run` and `video_options_screen`, 0x8015B210 above) were only ever read with the zero-initialised BSS value in the 22 sessions (their writers are on paths the sessions do not reach). 817 (function, heap address) pairs are loaded resource data (display lists, text, model and track data). 25 (function, address) pairs in boot `.data` are static initial values (video size, viewport table). 3,687 (function, address) pairs in game `.data` are constants or defaults. `race_prepare_step` zero-fills fixed regions with the ROM `memset` and assumes they are zero afterwards. Rows: `prior-unwritten`, `prior-zero`.
11. **Threads and locks.** `update_game_data` and `setcamview` stop the sim thread (id 5, entry 0x800E7808) while they copy car state; the display, heap and sound-command queues are taken as locks around text, heap and audio updates. The native state is shared between the same threads, so these become explicit synchronisation or a defined handoff. Rows: `sync-lock`.
12. **Host mirror code goes away rather than converts.** `rdl_obj` (RDRAM scan for objects), `track_mem` (8 MB mirror with range checks and big-endian assembly), `physics_host` (`car_type_ptr` registry with a guessed 0xB0-byte window, byte-swapped car copies), and the host-style `track_collision` / `track_render` are second implementations that read game state by N64 address. They are deleted or merged into the typed versions.
13. **Negative results.** No address is used as RNG input (the nine `rand` sites in this slice pass sizes; seeds are the LCG words `g_seed` / 0x8011735C), no sort or hash is keyed by a game address (the `hash3` and signature cache in `rdl_blend` / `rdl_tmem` are host-side), no alignment mask is applied to a game address except display-list words and the 4-byte length round-up in `physics_host`, no cache-maintenance call and no DMA exist in this slice except the overlay load in `sync_maxpath_to_checkpoint`.


## Rules for the conversion lanes

Each rule is tied to the categories whose rows it governs. A conversion that follows the rules is expected to keep behaviour; a row that cannot be converted by these rules is a question for the owner.

**Identity and addresses**

- R1 (addr-key, addr-data). No integer holds an address. A field that holds an address becomes a typed pointer, an index or a handle type. A `u32`/`s32` member with the name or role of an address is a conversion defect. Where state is serialised, compared or hashed (online desync checks), use indices and ids only; heap addresses differ between sessions (28 of 8,436 recorded heap addresses belong to different allocations in different sessions).
- R2 (addr-identity). Pointer equality is allowed for objects of one array or pool. Compare indices where both sides are indices already (cells, faces, nodes). Never compare a pointer with a global's address to test for "none" (`n == g_grid_base` means child index 0).
- R3 (addr-order, ptr-region, ptr-diff). No ordering, containment or difference between pointers of different objects. Replace the heap block search, vertex-range test, last-record test, wheel-from-address test and matrix-slot-by-distance with index arithmetic on the owning array. A pointer difference inside one string or array is allowed only as `p - base`, and prefer an index.
- R4 (addr-key). The index of a scene node, pool entry or slot is its identity. Do not derive it from an address (`(node - 0x8012E700) / 68`); carry the index.
- R5 (addr-code). Function addresses are not data. Stored callbacks become an enum with a dispatch table; calls through the registry become direct calls; data keyed by code address (`k_mask_case`, ROM jump tables) becomes a switch or table keyed by the real selector.

**Arrays, pools and allocation**

- R6 (ptr-stride, oor). Array sizes are declared and asserted: cars 6, level-object pool 130, effect entities 100, polygon pool 200, xform pool with a declared capacity, the 15-entry 8-byte pool of mode 6. Loops use counts, not end addresses. The `arrays.tsv` count of 8 cars is wrong for this game. Every `oor` row is fixed by testing the bound first; no read at index -1 or past the end remains.
- R7 (alloc-order). Pools keep the ROM's slot selection and list orders: first-free scans, free lists ascending at start and LIFO after a remove, used lists newest first (their traversal order is the update order), pre-increment counters, high-water marks, and the skid-mark eviction walk (farthest mark from view 0, first maximum wins, tail node not examined). Write a test that replays the allocation sequence of the recorded sessions against the old and new pools.
- R8 (alloc-order). No behaviour depends on heap free space. `heap_free_bytes` tests become a deterministic budget rule, identical for every peer and documented in the code.
- R9 (alloc-order, dma-load). Overlays vanish. The overlay's `.bss` reset on each load (0x803B9A50..0x803BAE20 for the front end) becomes an explicit state reset at the same point; `heap_alloc_at(link address)` and `heap_free(0x8038A400)` are deleted.
- R10 (prior-stale). The ROM free routines poison freed memory (0x7FFF0BAD) and shrink counters over free slots; keep the counter logic, drop the poison (debug builds only), and make sure nothing reads a freed object.

**Initial values**

- R11 (prior-unwritten, prior-zero). Every value that is read before any traced write is initialised explicitly: BSS words and structs are zero-initialised by the language or by a reset function called where the ROM zeroed them (`race_prepare_step` regions, the overlay `.bss`); `.data` constants become `const` tables with the same values; loaded resources are filled by the loader. No struct may rely on a previous race's leftovers unless the ROM does (list them in the conversion notes if found).
- R12 (prior-stale). A return value that is a stale register in the ROM (`tex_dl_image_get` returns 0xDF) gets an explicit sentinel; a read of an uninitialised stack slot (`trk_scenery_cull`, track >= 19) gets a defined result and an assert.

**Stack frames**

- R13 (stack-local, stack-spill, stack-uninit). Frames become real locals. Out-parameter slots become local variables or arrays with declared capacity (assert on the count read from data: 36, 142). Spills into the caller frame are deleted. No code reads a slot it did not write. `PP_FRAME_ROM` frames lose their ROM-validation role.
- R14 (stack-local). Printf-style routines that reproduce the MIPS argument area (`rdl_hud`) use real varargs.

**Types and bytes**

- R15 (pun-width, pun-endian, pun-float). One named field per offset and one type per field. No sub-word read of a stored word and no word read over a pair of halfwords: handles are stored and read with the same type. Where two types really share bytes, write an explicit union and say which one is active. Floats are passed as floats; bit patterns go through one helper. Resources are converted to host byte order at load (a no-op on big-endian). Pointer types from `pointer_types.tsv` that merge several record kinds (`Car+*`, `ghost+*`, `track+*`, `hud_options+*`) are split before they become struct types.
- R16 (pun-endian). Packed bit fields of display-list words and vertex records use named bit-field helpers, not ad-hoc masks.

**Display lists and graphics**

- R17 (seg-kseg, seg-dl, gfx-task, dma-load). The display list stays a byte buffer of big-endian words. Every address word in it is an offset into a render-owned address space (frame arena for vertices and matrices; resource blobs for textures, palettes and sub-lists) in the 24-bit-plus-segment format the decoder reads. Game code never ORs or masks 0x80000000 and never calls a physical-address conversion; those belong to the renderer. Resource pointer fix-ups (`dl_relocate`) happen once at load. The OSTask record (`frame_task_submit`) is replaced by a submit call with sizes.
- R18 (addr-key). Draw-time object identity (`rdl_obj`, `rdl_blend`, `rdl_tmem`) uses ids assigned when objects are created, not addresses or an RDRAM scan.

**Threads**

- R19 (sync-lock). The sim, game and render threads keep the same atomicity: every lock or thread stop becomes a mutex or a handoff with the same scope. Single-threaded native builds may drop the lock but not the ordering of the update.

**Host code**

- R20. Host mirror helpers (`track_mem`, `physics_host`, `rdl_obj` scan, the standalone `track_collision` / `track_render`) are not converted; they are removed with the mirror, after their callers use the typed code.


## Facts from the recorder tables

**Memory map used to classify addresses** (section kinds and addresses from the resource manifest, which lists the link layout): boot code 0x80000400..0x8002AF80, boot `.data` 0x8002AF80..0x8002E8E0, boot `.bss` 0x8002E8E0..0x80086A50, game code 0x80086A50..0x8010FD80, game `.data` 0x8010FD80..0x801249F0, game `.bss` 0x801249F0..0x8017A640 (zeroed by `main` after the code image is inflated), heap above that, front-end overlay 0x8038A400..0x803BB380 (its `.bss` 0x803B9A50 is zeroed by the overlay loader).

**Heap allocations touched by this slice.** The 7,089 recorded sites of the slice touched 45 distinct heap allocations (allocating port and size). Of the 16,654 recorded (site, address) pairs placed inside an allocation, none lies outside it: no access below the block start and none at or past its end (16 addresses are kept per site, so this is a sample, not a proof). Largest by accesses (allocating port 0x80097798 unless noted):

| Size (bytes) | Accesses | Files in this slice | Highest recorded extent | Content |
|---|---|---|---|---|
| 93,312 | 30.4 M | 6 | 59,676 | texture / model part records |
| 351,456 | 30.0 M | 18 | 350,549 | track block (polygons, vertices, grid) |
| 19,072 | 9.5 M | 13 | 17,436 | collision / wheel data |
| 285,280 (via 0x800C937C) | 4.8 M | 5 | 258,832 | model and display-list data |
| 1,194,272 | 2.2 M | 10 | 1,194,176 | scene / track object block |
| 30,656 | 1.1 M | 15 | 30,625 | road graph and AI paths |

28 of the 8,436 recorded heap addresses belong to different allocations in different sessions, so numeric heap addresses are not stable across sessions.

**Reads no traced store wrote** (any function, 22 sessions; 92 ROM functions of the slice have at least one): game `.data` 3,687 (function, address) pairs, heap 817, boot `.data` 25, game `.bss` 5 pairs over 4 addresses. The `.bss` ones are listed in finding 10. The `.data` ones are float tables, curves, type tables and defaults (rows `prior-unwritten`, risk L). The heap ones are loaded display lists, text and track data (text strings 0x8019E185..0x8019F36A read by `text_draw_wrapped` and `text_wrap_line_count`; display-list bytes read by `dl_relocate` and `scene_walk`). The recorder has no event order, so reads that happen before the first write of a later-written address are not detected.

**Out-of-array reads seen** (finding 3): `scene_node_free` 57 reads of 0x8012E6D0 in 17 sessions; `poly_record_free` 75 reads of 0x8015B210 in 18 sessions. A scan of the 14 curated arrays with a declared count (`arrays.tsv`) for accesses within 64 bytes outside the array found only adjacent globals and the `Car`-array over-extension of finding 5.

**Car array extent.** `arrays.tsv`: 8 cars. `array_real_counts.tsv`: real count 6, last touched element 15. Physics: `CARS_END = 0x8014D280` = 0x8014A250 + 6 * 0x808. 344 of 1,645 `array:Car` sites have a recorded base at or above 0x8014D280.

**Stack.** 89 `PP_FRAME` frames in 76 files (two `PP_FRAME_ROM`: `pa_face_contact` 608 bytes, `rdl_hud` 0xB8 bytes). The 24-byte frame is the most common (18 frames).

**Field-width overlaps** (`record_layouts_sites`, sites in the slice): 45 pairs of accesses at overlapping offsets of one record type with different width or kind (19 same offset with different widths, 19 overlapping fields, 7 same position with different kind). Most are merged pointer types (`Car+*`, `ghost+*`, `track+*`, `hud_options+*`, `CarData+*`) where one pointer variable walks different record kinds; they are listed as `pun-width` rows with risk L and the note "merged pointer type".


## Reviewed and excluded

Detector hits that were read and are not address dependence, or that are covered by another row. Counts are detector hits before grouping.

- `order` (20), `eq` (17), `diff` (27), `mask` (6): hits on pointer variables used as operands. Kept (as rows): the address ordering and containment tests of the heap (`heap_find`, `heap_block_find`), `poly_record_free`, `track_bounds_compute`, the end-address loops (`pa_phase_a_tail`, `ai_moving_body_slow_factor`, `voices_update`, `audio_options_setup`), the identity compares (`ForceApart`, `pa_wheel_pre_pass`, `tire_force_calc`, `voices_update`, `trk_grid_descend`, `world_raycast`), the pointer differences of `scene_walk` and `text_draw_wrapped` / `text_wrap_line_count`. Excluded: 7 index compares in `respawn_node_select` (registers named a1..v1 hold node indices), the `->` of `rdl_live` seen as a subtraction (18 `diff` hits), `&&` / `||` split as bit operations (the 6 `mask` hits), the `video_options_exit` loop on a node index.
- `seg` (75): literals 0x80000000, 0x7FFFFFFF, 0xFF000000, 0x0F000000, 0x00FFFFFF and `& ~n`. Kept: display-list address words (`display_list_traverse`, `dl_relocate`, `dl_vtx_records_mark`, `rdl_*`). Excluded: node flag bit 31 as a flag mask (`scene_node_hide`, `scene_node_show`, `anim_state_update`, `car_draw_cb`, `car_visuals_update`, `scene_walk` line 1489; `track_render` line 108 is kept as a `ptr-mask` row only to name it), the float-to-unsigned idiom `f2i(f - 2^31) | 0x80000000` in `voices_update` (4 hits), opcode extraction `(w & 0xFF000000) >> 24` of DL commands in `tex_dl_*` and `dl_tri_winding_flip` (command decoding, not an address), and test-harness range checks in `test_collision` / `test_render`.
- `cmp32` (24): 32-bit loads compared with non-literals. Almost all are `>>` shifts mis-parsed as compares (`movcoll_*`, `init_camera_on_track`, `camera_scene_trigger_update`, `model_bbox_vertices`) or counter compares (`prim_alloc`, `xform_alloc`, `wheel_surface_flags_update`); the framebuffer compare of `frame_event_dispatch` and the face compare of `pa_wheel_pre_pass` are kept.
- `store_ptr_var` (27) and `store_lit_addr` (34): stores whose value is an address. All read; those that store an address in a record field are rows (`addr-key`, `addr-data`, `addr-code`, `gfx-task`). Excluded: index stores (`respawn_node_select` `p84`) and the argument spills of `pa_wheel_force` (covered by its `stack-local` row).
- `rand` (9): the sites use `pp_rand() & 32767`, `rand_float_max` and `frand` with size arguments. No address feeds them. The random choices that matter for state use the LCG words `g_seed` and 0x8011735C (`car_slots_shuffle_load`, `respawn_node_select`).
- `dma` (31): matched on the substrings `segment` (variable names in `path_pos_*`, `skid_*`, `wheel_surface_flags_update`) and `cache` (`rdl_tmem` texture cache, host). Kept: `gfx_fill_screen` (`osVirtualToPhysical`), `sync_maxpath_to_checkpoint` (overlay load, found by the `alloc` detector).
- `alloc` (169): 95 are `free` / `malloc` / `calloc` / `realloc` of host code (`rdl_*`, `track_mem`, `physics_host`, the test files), not game state. The rest were read; they are the pool and heap rows (`alloc-order`, `prior-stale`) and the sound-handle rows.
- `pun_same_expr` (12) and `pun_overlap` (2): 10 of the 12 same-expression hits are signed/unsigned reads of one width (not a pun). Kept: `update_model` (float read as s32) and `text_cmd_queue_replay` (u32 stored, float read); `pun_overlap` found `car_model_build` (handle word / halfword).
- `lit` (494 hits): literal addresses outside an accessor. Grouped into one row per function and region (`addr-data` for globals, tables, strings; `addr-code` for ROM code addresses). Excluded: the 0x80000000 flag constant and the host-test limit 0x80800000.
- `stride_index` / `stride_step`: grouped per function and stride; strides below 36 bytes are not listed (small element indexing).
- Not scanned: `physics/test/`, `physics/tools/`, `physics/upstream/`, `track/fixtures/` and `test_*.c` (test and tooling code); the `test.sh` and Makefile files. `memory/` (heap, resource and overlay loaders), `libultra/`, `audio/` and the other directories belong to other slices.

