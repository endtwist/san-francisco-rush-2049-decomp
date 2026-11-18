"""tools/native/audit_c_manual.py -- reviewed findings of lane S1-audit-c that need a reading of the code (not just a pattern).

Each entry: (file, line, category, relies_on, native_replacement). The function name is taken from the source line.
Categories are defined in tools/native/address_audit_c.md. Entries were written after reading the code at the cited lines;
the trace column of the output is computed from the recorder tables, not typed here.
"""

M = []


def m(file, line, cat, relies, repl, func=None):
    M.append((file, line, cat, relies, repl, func))


# ---------------------------------------------------------------- scene graph, pools, heap (render/)
m('render/scene_walk.c', 1505, 'addr-key',
  'node index recovered from the node address, (node - 0x8012E700) / 68, and stored as an s16 index in scene_extra.root_a',
  'walk by node index (s16) and keep the index; models[idx] when the pointer is needed. The 68-byte divide goes away')
m('render/scene_walk.c', 1513, 'addr-key',
  'same as line 1505 for scene_extra.root_b',
  'store the node index, not a pointer difference')
m('render/scene_node_create.c', 26, 'alloc-order',
  'the node index is the first slot whose id word is 0xFFFF below the live count (0x80156990), else the count; the index is the node identity that other records store (handles, model_part, anim slots), so slot order is behaviour',
  'models[] as a fixed array with the same first-free-slot scan and the same high-water count; indices must be allocated in the same order as the ROM. Keep id = 0xFFFF as the free mark (or a separate used bit)')
m('render/scene_node_create.c', 38, 'alloc-order',
  'gObjectMaxCount (0x801569A8) tracks the high-water mark of the live count',
  'plain int high-water counter; no address involved')
m('render/scene_node_free.c', 71, 'oor',
  'loop condition reads models[count - 1].id before testing count > 0; with count 1 -> 0 it reads the u16 at 0x8012E6D0 (index -1, 20 bytes into the record before the array), which is another global (also read and written millions of times by ROM 0x8008A148). Trace: 57 reads of 0x8012E6D0 by scene_node_free in 17 of 22 sessions. The value is not used (the && fails on count > 0)',
  'test count > 0 first, then models[count - 1].id; with a real array this is an out-of-bounds read otherwise')
m('render/scene_node_free.c', 69, 'prior-stale',
  'freeing the last live slot shrinks the live count past every trailing free slot (id == 0xFFFF); the count after a free depends on which slots are free, not only on what was freed',
  'keep the shrink loop on the same array and counter')
m('render/poly_record_free.c', 19, 'ptr-region',
  'is-last-record test by address: record + 88 == 0x8015B268 + count * 88',
  'compare the record index with count - 1 (the record is prim_pool[idx])')
m('render/poly_record_free.c', 25, 'oor',
  'after the last record is freed, the shrink loop decrements count and reads the active s16 of the record before it (index -1, 0x8015B210, the u16 just before the pool) before testing count > 0; the read is a BSS word that no traced store ever wrote (zero). Trace: 75 reads of 0x8015B210 by poly_record_free in 18 of 22 sessions. Both outcomes of the read leave the loop',
  'test count > 0 first; no read of prim_pool[-1]')
m('render/prim_alloc.c', 26, 'alloc-order',
  'record = first record with active == 0 below the live count, up to 200; the record address is returned and stored by callers (skid marks, hud polys)',
  'prim_pool[200] with the same first-free scan and count; return the index or a pointer into the array')
m('render/prim_alloc.c', 29, 'oor',
  'capacity 200 is checked here, but the 200 x 88-byte pool (0x8015B268..0x8015F728) is followed directly by the frame index byte at 0x8015F72D and the xform pool at 0x8015F740; other writers of the pool (poly_record_set) rely on the same bound',
  'static_assert the capacity (200 * 88 bytes) and keep the bound check')
m('render/xform_alloc.c', 22, 'alloc-order',
  'the count at 0x80156BAC is incremented first and used as the index, so record 0 of the 48-byte pool is never handed out; the returned address (0x8015F740 + count * 48) is stored by callers in handle tables (car_effect_pools_init, view_scene_nodes_create). There is no capacity check',
  'xforms[] array allocated 1-based (or count - 1) with the same order; hand out pointers into the array and give the pool a declared capacity (the global at 0x80161430 lies about 154 records after the pool base)')
m('render/xform_alloc.c', 27, 'addr-key',
  'returns the record address as the handle the callers keep',
  'return Xform * (or index) - never an integer address')
m('render/heap_free_locked_tail.c', 39, 'ptr-region',
  'heap_find returns the heap of a list (0x801527C8) whose [start, end) range contains the freed address',
  'free() on a block owned by an allocator object: store the owner in the block header or use one arena; no range search by address')
m('render/heap_free_locked_tail.c', 63, 'ptr-region',
  'handle-pool containment test: addr in [pool.base, pool.base + count * 4) means addr is a handle slot and is replaced by the pointer stored in it',
  'typed handle type (Handle *) distinct from raw pointers; resolve through the handle table, no address-range test')
m('render/heap_free_locked_tail.c', 73, 'addr-order',
  'heap_block_find walks the block list testing tag and addr < block, addr >= block.next: block lookup by ordering of addresses inside the heap',
  'if the heap survives as a game allocator keep block records with an explicit payload pointer; if allocations become native objects there is no search')
m('render/heap_free_locked_tail.c', 95, 'prior-stale',
  'heap_poison fills the freed payload and absorbed block headers (32 bytes) with the word 0x7FFF0BAD; later reads of freed memory would see that value. No traced reader of a poisoned block was identified',
  'debug-only: poison in debug builds; no game logic may read freed memory')
m('render/heap_free_locked_tail.c', 103, 'alloc-order',
  'free merges the block with free neighbours and rewrites prev/next links with block addresses; heap layout (and so later allocation addresses) depends on the free order',
  'native objects allocated by new/malloc; if an arena is kept, keep its order as an implementation detail not visible to game state')
m('render/display_enable.c', 29, 'alloc-order',
  'heap_free(0x8038A400, 0): the front-end overlay block is freed by its fixed link address',
  'overlays disappear when all code is linked in; replace with an explicit "front-end overlay state reset"')
m('track/sync_maxpath_to_checkpoint.c', 48, 'alloc-order',
  'heap_alloc_at(0x8038A400, size): the overlay is allocated at its link address (fixed-address heap allocation); allocations around it depend on that fixed hole',
  'remove: code is linked in; keep only the overlay-state reset of the next row')
m('track/sync_maxpath_to_checkpoint.c', 50, 'dma-load',
  'inflate_decompress of the overlay from ROM offset 0x00BDA100 (compressed image) to the link address, then bzero of the overlay .bss 0x803B9A50..0x803BAE20 so its globals start at zero on every load',
  'no load; reinitialise the front-end overlay globals to zero at the point the ROM loaded it (state reset), once per load')
m('cars/car_slots_shuffle_load.c', 64, 'alloc-order',
  'model selection depends on heap_free_bytes(0) >= archive.bytes[model] + 512 (free memory of heap 0): which car models load, and so which random car a slot gets, depends on allocator free space, which depends on everything allocated before',
  'replace with an explicit deterministic policy (always fits, or a fixed memory budget constant per track/mode) so the choice does not depend on a native heap; online peers must agree')
m('cars/car_slots_shuffle_load.c', 109, 'alloc-order',
  'same free-bytes test for the slot-own model in vehicle mode 2',
  'same deterministic budget rule')
m('cars/car_model_slot_init.c', 35, 'alloc-order',
  'a slot gets its 512-byte buffer only if heap_free_bytes(0) >= 512; heap_alloc(0, 512) address is stored in the slot (+20)',
  'allocate a native buffer unconditionally (or a fixed pool of 6 x 512 bytes) and store a pointer/index')
m('camera/level_object_pools_init.c', 39, 'alloc-order',
  'pool_init(0x80143FC8, 0x8014D280, 130, 112): 130 entries of 112 bytes at fixed memory 0x8014D280, chained into a free list through the first word of each node (ascending address order); obj_pool_alloc pops the free head and pushes the node on the front of the used list (linked through +0 prev, +4 next when the pool is doubly linked); pool_node_remove pushes the node on the free head. Entry address = identity (node back-pointers, animation.node) and used-list order = traversal order',
  'Node pool[130] with an intrusive or index list that keeps the same orders: free list ascending at start and LIFO after removes, used list newest first. The first 8 bytes of a pooled node are list links, not payload')
m('camera/level_object_pools_init.c', 60, 'alloc-order',
  'heap_alloc(0, 120) for the 15 x 8-byte pool at 0x80151AA8 in mode 6 only',
  'static array of 15 entries')
m('physics/effect_entity_pool_init.c', 23, 'alloc-order',
  'pool 0x8013F1E0: memory 0x8013C378, 100 entries of 88 bytes chained through their first words by pool_linked_list_init; the free-list order decides which effect entity is handed out and the used-list order its update order',
  'Effect pool[100] with the same free and used list orders (see camera/level_object_pools_init.c)')
m('physics/car_skids_update.c', 71, 'alloc-order',
  'skid mark nodes come from obj_pool_alloc(0x80155220). When the pool is empty the mark farthest from view 0 (squared distance to 0x80150B70+36) is recycled: the used list is walked newest to oldest through the prev word, a strict > keeps the first maximum, the last node of the walk is not examined and the head is the starting candidate (lines 72-92); poly_record_free and pool_node_remove then release it. The node address is stored in the car record (ns+0) and tested non-zero (line 196)',
  'fixed pool of skid segments with the same used-list order and the same walk (tie-breaking and the skipped tail node are behaviour); store an index (or pointer) and test for -1/NULL')
m('physics/car_skids_update.c', 119, 'addr-key',
  'the per-tire skid state stores the pool node address (u32) and later tests it != 0 as "skid active"',
  'Skid * or index with an explicit active flag')
m('physics/venue_object_spawn_node.c', 214, 'alloc-order',
  'venue objects come from obj_pool_alloc(0x80143FC8) (the 130-entry pool); node pointer stored in animation.node (+12) and node.state (+108) holds addresses of scene records (venue_scene_records + j * 36, 0x80150E98 / 0x80118DDC tables)',
  'Node pool[130]; node.state becomes a typed pointer to a SceneRecord or a record index; animation.node a Node *')
m('physics/venue_object_spawn_node.c', 71, 'addr-key',
  'animation + 12 holds the node address (back-pointer)',
  'Node * field')
m('physics/venue_object_spawn_node.c', 105, 'addr-key',
  'node.state (+108) = an address read from a per-category table (0x80150E98 / 0x80118DDC + category * 4), plus index * a per-category record size from a byte table at 0x80117510: a pointer into one of several record arrays chosen by (category, index)',
  'two-level index (category, index) into typed arrays; derive the pointer from them')
m('physics/model_node_tree_create.c', 36, 'addr-data',
  '0x80149D94 holds the address of the current node tree root',
  'a global pointer')
m('camera/anim_object_start.c', 139, 'addr-key',
  'camera object address appended to a table at 0x8013C300 (counter at 0x8013F1DC), later used as identity (node + 12 = cam, line 182)',
  'Camera *list[]; the camera objects live in the 112-byte pool, so Camera is that pool element type')
m('track/road_tables_init.c', 22, 'addr-data',
  'the header block pointer is also kept at 0x801526F0 (a heap address: 351456-byte track block)',
  'a typed pointer to the track data struct; the block is one allocation at load time')

# ---------------------------------------------------------------- display lists, KSEG0, segments
m('render/display_list_traverse.c', 31, 'seg-kseg',
  'DL branch addresses are normalised: a word with segment bits (0x0F000000) set has them cleared (& 0xF0FFFFFF), a word with no high byte gets 0x80000000 added (physical -> KSEG0); the result is compared with `match` (addr == match) and followed as a pointer',
  'DL address words keep their 32-bit format in the byte buffer, but the walker must resolve them through the render-side address space (segment table + arena offsets), never through host pointers; `match` becomes a DL handle/offset')
m('render/display_list_traverse.c', 38, 'seg-kseg',
  'physical-to-KSEG0 add of 0x80000000 on a DL address word',
  'use one DL address encoding (arena offset) end to end')
m('render/display_list_traverse.c', 92, 'addr-code',
  'cb is a code address called through the registry (pp_call_i(cb, ...)) with the DL cursor: callbacks tex_dl/dl_tri_winding_flip are called by ROM address',
  'function pointer (or enum of the two callbacks) in the signature')
m('render/dl_relocate.c', 48, 'seg-kseg',
  'adds `base` to the low 24 bits of the address word of every DL command that carries one and keeps or replaces the segment nibble (0x0F000000 / & 0xFFFFFF, seg & 15); rewrites commands in place (0xE0 sub-code 1 becomes a 0xDE01 branch)',
  'load-time relocation of a model DL: native loader emits DL words with arena offsets directly (offset + base) and a segment id; the relocation walk with its own 10-entry return stack becomes a loader step')
m('render/dl_relocate.c', 22, 'stack-local',
  'emulated frame of 144 bytes holds the DL return stack (10 words at _fp+0) addressed as an array with pointer compares sp >= _fp / sp < _fp + 40',
  'local u32 stack[10] and an int depth; the compares become depth bounds')
m('render/dl_vtx_records_mark.c', 25, 'seg-kseg',
  'ORs 0x80000000 into the vertex-block address (physical -> KSEG0) before walking its 16-byte vertex records',
  'DL vertex addresses as arena offsets; no KSEG0 bit')
m('render/gfx_fill_screen.c', 28, 'seg-kseg',
  'G_SETCIMG word = osVirtualToPhysical(frame buffer address): the DL carries a physical address',
  'frame buffer identified by id/offset in the DL address space; physical conversion is a renderer detail')
m('render/tex_dl_image_get.c', 29, 'seg-dl',
  'reads the image address word (w1) of a texture DL; callers use it as a texture identity/source address',
  'texture DL words keep a texture handle; accessors return the handle')
m('render/tex_dl_set_image.c', 28, 'seg-dl',
  'writes an image address into w1 of a texture DL',
  'store a texture handle in the DL word')
m('render/tex_dl_scroll.c', 42, 'pun-endian',
  'edits bit fields of two DL words in place (tile size x/y in bits 12-23 / 0-11) with masks on big-endian words',
  'bit-field helpers on the u32 DL words; DL stays big-endian words in the byte buffer or is converted once at load')
m('render/render_view.c', 58, 'seg-dl',
  'viewport / vertex block / matrix addresses are written into DL words as gfx_frame.block + n * view (render-arena addresses); 0x80161434 is the vertex cursor address',
  'DL address words = offsets into the render frame arena (block.vtx, block.mtx), produced by the arena allocator')
m('render/scene_walk.c', 58, 'seg-dl',
  'palette table address (tex+20) and texture image address (tex+24) are copied into G_SETTIMG words; vertex block and matrix cursor addresses written into G_VTX / G_MTX words (lines 1698-1756)',
  'texture/palette handles resolved at GPU submit; matrix/vertex addresses are arena offsets')
m('render/scene_walk.c', 1756, 'seg-dl',
  'vertex block pointer `vtx` written into a DL word and the display-list cursor `gp` is an address that grows by 8 per command (gfx cursor compared/bumped as an address)',
  'Gfx *cursor as a typed pointer into the DL buffer; capacity-checked')
m('track/scene_node_model_draw.c', 39, 'seg-dl',
  'copy of the texture bind sequence: palette/image address words, same as render_display_list',
  'same as render_display_list')
m('render/render_display_list.c', 34, 'seg-dl',
  'G_SETTIMG/LOADBLOCK/SETTILE sequences copy the image address (tex+24) and palette table address (tex+20 of a 24-byte palette record) into DL words',
  'texture/palette handle words')
m('track/frame_task_submit.c', 47, 'gfx-task',
  'builds the OSTask record: ucode 0x80028CC0, ucode_data 0x8002DDF0, boot 0x80027DD0 (size 0x80027EA0 - 0x80027DD0), dram_stack 0x8007BA50 (1024), output buffer 0x8007CA50..0x80084A50, yield data 0x8007BE50, msgq 0x8002ECF8, task pointer into the frame record. All are RDRAM/ROM addresses read by the RSP scheduler',
  'GPU submit is a host call with a Gfx buffer and sizes; no RSP addresses in game code. The ucode/boot size difference is sizeof(table)')
m('track/frame_task_submit.c', 64, 'addr-data',
  'STR(msgq, 0x8002ECF8) and message = record + 92: queue and message addresses stored in the task record',
  'drop; completion is a callback/event from the renderer')
m('track/frame_event_dispatch.c', 48, 'addr-identity',
  'osViGetNextFramebuffer() == osViGetCurrentFramebuffer(): frame buffer addresses compared to decide whether a new frame can start; also the frame owner view framebuffer word (0x8002E8E8+636) is compared with another address',
  'buffer index/handle compare (front == back index) provided by the display layer')
m('track/frame_event_dispatch.c', 26, 'stack-local',
  'PP_FRAME 8 bytes holds the received message pointer; the event type is read through it (osRecvMesg(queue, _fp+0, 1))',
  'local EventMessage *msg filled by the queue receive')

# ---------------------------------------------------------------- callbacks as code addresses stored in state
m('render/car_part_slots_init.c', 28, 'addr-code',
  'visual slot +16 (func) holds the ROM address of its update callback (0x8008BD9C, 0x8008BC94, 0x8008BB8C, 0x8008BA84, 0x8008B964), invoked later through the registry by address',
  'function pointer field, or better an enum of callback kinds (serialisable); the five functions are car_draw_cb-family callbacks')
m('render/car_anim_slot_init.c', 33, 'addr-code',
  'slot cb field = ROM address 0x80091874 (car_draw_cb family) stored in the car record',
  'enum/function pointer')
m('render/car_trail_slot_init.c', 32, 'addr-code',
  'slot cb field = ROM address 0x800924F4 (car_visuals_update) stored in the car record',
  'enum/function pointer')
m('physics/split_views_setup_2p_narrow.c', 40, 'addr-data',
  'view descriptor (72 bytes at 0x8017A510) field +4 `bounds` stores the address of a global rectangle record (0x80149870, 0x80149B00, 0x80149B20, 0x80149B40, 0x80149B58, 0x80149B68, 0x80149B78)',
  'ViewBounds *bounds pointing at the named globals; same in render/split_views_setup_2p_full_width.c and camera/viewport_fullscreen_set.c')
m('render/split_views_setup_2p_full_width.c', 38, 'addr-data',
  'same view bounds pointer stores (see physics/split_views_setup_2p_narrow.c)',
  'same')
m('camera/viewport_fullscreen_set.c', 28, 'addr-data',
  'same view bounds pointer store (0x80149870)',
  'same')

# ---------------------------------------------------------------- physics and collision
m('physics/pa_phase_a_tail.c', 43, 'ptr-stride',
  'loop over the later cars `for (o = car + 0x808; o < CARS_END; o += 0x808)` with CARS_END = 0x8014D280 = 0x8014A250 + 6 * 0x808: the car count (6) is an address end',
  'for (int j = i + 1; j < N_CARS; j++) cars[j], N_CARS = 6 (race limit); the same loop shape is in pa_phase_a.c users')
m('physics/pa_phase_a_tail.c', 52, 'addr-identity',
  'corner loops c != car + 0xF4 + 48 compare a walking address with an end address; corners are 12-byte records',
  'for k < 4 over car->corner_world[k]')
m('physics/ForceApart.c', 28, 'addr-identity',
  'car == a: the two bodies are tested for being the same car by address',
  'compare Car pointers (same array) or indices')
m('physics/pa_wheel_pre_pass.c', 50, 'addr-identity',
  'grid cell identity by address: a wheel cell is skipped if the same (cell address, slot) was already collected; cells are heap addresses returned by coll_quad_find',
  'compare cell pointers (all inside the one track block) or (cell index, slot)')
m('physics/pa_wheel_pre_pass.c', 76, 'addr-identity',
  'face address equality (LDUW(hit+0) == face) to skip the pending face; faces are g_g_polys + index * 24',
  'face index or Poly * compare')
m('physics/pa_wheel_pre_pass.c', 36, 'stack-local',
  'frame of 392 bytes: hit record (48 bytes from a template copy at 0x801174DC), face index list `list` (u16 x 142 between fp+52 and fp+336, filled by trk_polylist_decode with no bound on cnt), slots[4], cells[4], vectors. The list capacity is a stack-layout assumption',
  'local arrays with declared sizes: u16 list[142] (assert/clamp), s16 slots[4], Cell *cells[4], ContactHit hit = template')
m('physics/pa_wheel_pre_pass.c', 81, 'prior-stale',
  'faces are marked in the shared track polygon table with bit 0x4000 while tested and unmarked afterwards; a pass that is cut short would leave marks, and the test assumes every mark was clear on entry',
  'keep the mark/clear pair (or a per-pass visited set); precondition: no marks at entry')
m('physics/pa_wheel_force.c', 59, 'addr-key',
  'the car caches the grid cell address at car+0x3A0+4*wheel (u32) and passes it back to coll_quad_find as the starting node; car+0x648 caches the best face address',
  'Cell * / Poly * fields in the car (NULL = none); stored pointers must stay valid for the track data lifetime')
m('physics/pa_wheel_force.c', 37, 'stack-local',
  'frame holds list/pt/dep/cslot/bidx and the spills of the six arguments (s_basis, s_car, s_code, s_pos, s_out) as 32-bit words: pointer arguments spilled and re-read as s32/u32 (lines 42-78)',
  'locals; the spills are dead. Pointer arguments typed as pointers (no s32 round trip)')
m('physics/pa_face_contact.c', 226, 'addr-key',
  'hit.face (hit+0) = face address, read back by the pre-pass to detect a pending contact',
  'Poly * face (NULL = none) in ContactHit')
m('physics/pa_face_contact.c', 53, 'stack-local',
  'PP_FRAME_ROM 608 bytes: recursive; frame holds idx[], org, d, pts[4x3], pv, mtx (3x3), a conv word at sp+276; ROM callees are validated against the frame layout (pp_frame_rom_sp)',
  'locals; remove the ROM-frame validation hook with the oracle')
m('physics/car_integrate.c', 101, 'addr-key',
  'CAR_TYPE(car) resolves car->typeAddr (an N64 address) through car_type_ptr(): a table lookup keyed by address (physics_host.c); typeAddr/type2Addr are u32 N64 addresses in the host Car struct',
  'const CarType *type, const CarTune *tune pointers in Car, set once at carsetup from the tables')
m('physics/physics_host.c', 54, 'addr-key',
  'registry from N64 table address to host table (bind by hand or pull a 0xB0-byte window from the RDRAM mirror on first use): the window size 0xB0 is a guess about the table length, not a real size',
  'delete the registry; tables are C arrays, Car points at them. The 0xB0 window disappears')
m('physics/physics_host.c', 96, 'pun-endian',
  'physics_car_from_rdram / physics_car_to_rdram copy the 0x808-byte record word by word with a byte swap, and keep the byte/halfword fields listed in kSubword (offsets 0x008, 0x3F4, 0x488, 0x4E4, 0x5A8, 0x61C, 0x730, 0x7C6, 0x7E0) in place: the host struct is a byte-swapped copy of the big-endian image',
  'delete: one Car struct, no copy. The kSubword offsets list is the set of sub-word fields that must be real s8/u8/s16 members')
m('physics/car_physics.h', 29, 'addr-key',
  'Car.typeAddr / type2Addr hold N64 addresses (ROCKET ZX 0x801108D0, 0x801116D0 ...) as u32 fields at +0 and +4',
  'pointer fields to the type tables')
m('physics/helpers.c', 67, 'pun-float',
  'ro_f64 assembles a double from two big-endian words read from the mirror (gc_r32(a) << 32 | gc_r32(a+4)) and memcpy-casts it; sinf/cosf kernels use memcpy(&ix, &x, 4) to read float bits (lines 81, 102)',
  'constants as C double literals; float bits via a union/memcpy helper that is byte-order independent', func='ro_f64')
m('physics/ai_driver.c', 71, 'addr-data',
  'gc_read_f32s(0x80153F68, g_throttleIntB, 16): bulk copy of 16 floats from an RDRAM address into a host array (AI throttle integrators)',
  'the integrators are arrays in the AI state struct; no copy')
m('cars/carsetup.c', 53, 'addr-key',
  'the model record (m+0) stores the car record address (back-pointer); m+1036 stores the address 0x8011F724 of the torque curve table',
  'Car *owner and const TorqueCurve *curve fields')
m('cars/update_model.c', 109, 'pun-float',
  'passes pp_ld_s32(car+1812) to race_car_snapshot(s32, s32) but car+1812 is a float (read as f32 at lines 192/196): the float bit pattern travels through an integer argument',
  'pass the f32; give race_car_snapshot a float parameter')

# ---------------------------------------------------------------- camera, text, tires
m('camera/tire_force_calc.c', 82, 'addr-key',
  'wheel index derived from address: tire == m + 1072 + 2*92 or + 3*92 selects the rear wheels (tires are 92-byte records inside the 1072.. area of the car record)',
  'pass the wheel index (0..3) and test index >= 2')
m('camera/ai_moving_body_slow_factor.c', 26, 'ptr-stride',
  'loop `for (p = tbl; p < tbl + (count - 1) * 64; p += 64)` over 64-byte records with the end computed as an address',
  'for (i = 0; i < count - 1; i++) tbl[i]')
m('camera/voices_update.c', 73, 'ptr-stride',
  'backward walk over the voice table in 4-byte steps `while (p >= 0x801460CC)`: the table base address is the loop bound',
  'for (i = n - 1; i >= 0; i--) voices[i]')
m('camera/voices_update.c', 129, 'addr-identity',
  'compares a computed address (temp + var) with a pointer loaded from a voice record (+12): voice-to-sound-handle identity by address',
  'compare Voice * / handle ids')
m('camera/text_draw_wrapped.c', 95, 'ptr-diff',
  'string scan positions are pointers into the text buffer: last_space != scan - step, count - (scan - last_space) / step; step is 1 or 2 (wide text when the first byte is 0xFF)',
  'index into char/uint16 text with explicit positions; wide strings as uint16_t[]')
m('camera/text_draw_wrapped.c', 50, 'pun-endian',
  'wide text is detected by the first byte 0xFF and then read as big-endian u16 characters out of the same byte buffer (pp_ld_u16 on the text)',
  'decode text resources once into uint16_t[] at load; narrow strings stay char[]')
m('camera/text_wrap_line_count.c', 95, 'ptr-diff',
  'same pointer-difference scan as text_draw_wrapped (space != p - step)',
  'index arithmetic')
m('ai/audio_options_setup.c', 47, 'ptr-stride',
  'loop `for (rec = 0x801102B4; rec != 0x801102B4 + 768; rec += 64)`: 12 records of 64 bytes with an address end test',
  'for (i = 0; i < 12; i++) rec[i]')
m('ai/race_stats_commit_mode2.c', 93, 'prior-unwritten',
  'reads lap-sample floats at 0x80149A78 + player*32 + sample*4; no traced store wrote them in the 22 sessions (other code paths may), so every recorded read saw the zero-initialised BSS value',
  'zero-initialised array in the stats state; initialise explicitly at race start')
m('physics/attract_state_run.c', 48, 'prior-unwritten',
  'reads g_abort_flag (BSS byte 0x80157244, set by the abort paths of the race state machine); no traced store wrote it in the 22 sessions, so every recorded read saw the zero-initialised value; also read by render/video_options_screen.c',
  'zero-initialised member, initialised at game start')
m('render/video_options_screen.c', 170, 'prior-unwritten',
  'reads the same g_abort_flag (0x80157244), never written in the 22 sessions',
  'same')

# ---------------------------------------------------------------- track data
m('track/track_bounds_compute.c', 42, 'ptr-region',
  'vertex address containment: vertex >= range.points && vertex < range.points + range.count * 6 and kind == 1 finds which vertex range a vertex pointer belongs to',
  'vertex index range test (first <= idx < first + count)')
m('track/trk_grid_descend.c', 32, 'addr-identity',
  'child index 0 is detected as n == g_grid_base (address of the root node): the null child is encoded as index 0, tested through the address',
  'test the child index == 0 (or NULL pointer)')
m('track/world_raycast.c', 154, 'addr-identity',
  'node == endNode compares quadtree node addresses; frame arrays at _fp+24..96 (hit points, poly index list u16 x ?) are out-params of trk_poly_segment_test',
  'node pointer/index compare; local arrays for the out-params')
m('track/text_cmd_queue_replay.c', 71, 'pun-endian',
  'builds a u32 from four bytes read big-endian (b0 << 24 | ...) and stores it to a frame slot that is later read as a float (pun-width u32/f32 on _fp+0)',
  'memcpy-free explicit float decode from 4 bytes, or store floats in the command queue')
m('track/track_mem.c', 25, 'ptr-region',
  'host mirror: every access checks va - 0x80000000 + n <= 8 MB and aborts otherwise; big-endian byte assembly per access (trk_r16/32); a 4 KB touched-page map; fixture loaders (TRKPAGE1) are RDRAM page images',
  'test/support code for the standalone track host; not game code. In the native build the track code reads typed structs and this file is deleted with the fixtures')
m('track/track_collision.c', 47, 'addr-key',
  'host-style collision code: every game structure is reached by N64 virtual address through trk_r32/trk_rf (polys, polylists, vertex indices, grid nodes) and indices are multiplied by record sizes (24, 20, 8, ...)',
  'port to typed structs (Poly[], GridNode[], ...) used by the pp_ versions; the two implementations should be merged into one native one')
m('track/track_render.c', 121, 'addr-key',
  'host-style scenery cull/LOD code reading scene nodes and model records by N64 address (TRK_MODEL_TABS + (id >> 10) * 8, record + 0x20 + 16 * level)',
  'typed scene node / model record structs; model id = (table, record) pair')
m('track/track_render.c', 108, 'ptr-mask',
  'scenery flag bit 31 (0x80000000) cleared/set in the node flags word to cull; not an address but the same constant as KSEG0',
  'named flag NODE_HIDDEN = 1u << 31')

# ---------------------------------------------------------------- stack spill to the caller frame
m('ai/ai_path_nearest.c', 27, 'stack-spill',
  'writes its four register arguments to pp_sp+4/8/0xC/0x10, the caller\'s outgoing-argument area (ai_path_search frame slots 4..0x13), to match what the ROM leaves in memory (the ROM function has no frame of its own)',
  'delete: dead stores in native code. No function in this slice reads those slots (ai_path_search uses fp+0x38 and fp+0x60); the RDRAM-comparing oracle sees them, native tests do not')

# ---------------------------------------------------------------- host renderer (rdl_*)
m('render/rdl_interp.c', 59, 'seg-kseg',
  'F3DEX2 address resolution seg[(a >> 24) & 15] + (a & 0xFFFFFF) masked to 24 bits: DL words are segmented addresses into the 8 MB mirror; KSEG0 (0x80) prefix is ignored by masking',
  'keep as the DL address model (segment table + 24-bit offset) over the render arenas, or move DL words to arena offsets and drop the mask')
m('render/rdl_interp.c', 142, 'seg-kseg',
  'stream and dl_addr identities are OR-ed with 0x80000000 so they read as KSEG0 addresses in the frame record handed to the Metal side',
  'plain offsets; the 0x80000000 tag has no meaning')
m('render/rdl_obj.c', 68, 'addr-key',
  'rdl_scan_objects scans the RDRAM image for 88-byte object headers recognised by a [A-Z0-9_]{2,15} name at +0x0C, f32 radius at +0x10 and 16-byte LOD records: object identity is recovered from memory contents and DL stream addresses (stream -> object, LOD)',
  'explicit registration: the model loader records (name, lod, stream handle) when it builds a model; no image scan')
m('render/rdl_obj.c', 189, 'addr-key',
  'rdl_object_lookup(stream & 0xFFFFFF) maps a drawn DL stream address back to model record and LOD',
  'lookup by stream handle/id')
m('render/rdl_blend.c', 251, 'ptr-diff',
  'matrix-pool slot = frame.dl_start - xform.mv_src (distance of the modelview matrix below the frame DL, accepted only if 0 < d <= 0x40000; 0 means none) used when matching states between the two interpreted frames (rdl_blend_match)',
  'give each matrix an id when it is created (arena index); match frames by (object id, lod, matrix id)')
m('render/rdl_tmem.c', 408, 'seg-kseg',
  'texture source addresses computed from the load commands (ld->src + off) are OR-ed with 0x80000000 and used as texture identity keys together with a 64-entry signature cache (memcmp of header + hashed texel data)',
  'texture handle from the texture loader as identity; keep content hashing only if needed for GPU upload dedupe')
m('render/rdl_live.c', 95, 'dma-load',
  'rdl_live_build runs the ROM frame functions on the RDRAM mirror inside a setjmp: a bad N64 pointer longjmps out (pp_fault_jmp) and is reported as a fault',
  'host debug harness; with native pointers a fault is a crash/assert; remove')
m('render/rdl_hud.c', 52, 'stack-local',
  'PP_FRAME_ROM 0xB8: the varargs text routines keep format arguments at caller sp + 4k with an 8-byte aligned sp (slot 3 is 4 mod 8), i.e. the printf argument area layout of the MIPS ABI is reproduced in memory',
  'real C varargs (va_list) with typed arguments; the ABI layout disappears')
m('render/race_prepare_step.c', 261, 'prior-zero',
  'race start zero-fills fixed regions with the ROM memset: 0x80149428 (16 bytes), 0x8015256C (4), 0x80152038 (0x1E0), and the 0x7C-byte records from 0x801569B8 to 0x80156BA8: these structures are assumed zero at race start',
  'explicit Struct = {0} reset functions per state struct, called at the same point')
m('render/race_prepare_step.c', 45, 'addr-data',
  'osRecvMesg(0x80142728, 0, 1): the message queue is passed by address',
  'queue handle/object')

# ---------------------------------------------------------------- added after the second reading pass
m('track/track_render.c', 94, 'addr-code',
  'the scenery mask is chosen by reading the code address of the ROM switch jump table (TRK_SCENERY_JT + track * 4) and matching it against a table of case addresses (k_mask_case[i].code == code): the per-track behaviour is keyed by compiler-generated code addresses',
  'switch (track) / a per-track mask table (19 entries); no code addresses as data')
m('track/track_render.c', 91, 'stack-uninit',
  'for track index >= 19 the ROM switch reads an uninitialised stack slot (the port prints STUB and returns); the result depends on stale stack contents',
  'define behaviour for track >= 19 (bounds-checked table; no culling change), and assert it never happens: the traces never reach it')
m('render/tex_dl_image_get.c', 34, 'prior-stale',
  'when the walk meets G_ENDDL (0xDF) before an image command the ROM returns the stale op register (0xDF) as the "image address"; callers receive 0xDF',
  'return an explicit sentinel (and have the callers test it); keep 0xDF only if a caller compares with it')
m('physics/car_physics.h', 232, 'pun-width',
  'ROM field aliases: localVecA = acc (+0x028), flags = flags710 (+0x710), timers = suspA (+0x5DC, 4 floats): the same memory carries different names in different functions',
  'one field name per offset (acc, flags, susp_a); the alias macros are deleted when the code is renamed')
m('render/scene_node_create.c', 45, 'addr-key',
  'node.owner (+8) holds the address of the owner object; position is read from owner + 36..44 (scene_node_world_pos, scene_walk): every owner must be a 48-byte transform record (3x3 matrix then position) from xform_alloc',
  'Xform *owner in the node struct; the +36 offset becomes xform->pos')
m('render/scene_node_world_pos.c', 21, 'addr-key',
  'sums the positions of the node and all its ancestors by reading owner + 36/40/44 through the u32 at node + 8 of each ancestor (parent found by scene_parent_find scans, not stored)',
  'walk node->owner->pos with parent indices; parent search disappears if a parent index is kept')
m('render/render_view.c', 503, 'alloc-order',
  'vertex buffer bump allocator: the cursor at 0x80161434 is an address advanced by count * 16 after each polygon and also written into a G_VTX word (line 500); no capacity test is visible in the code',
  'vertex arena with a capacity check (the arena size per frame is a ROM constant of gfx_frame.block); the DL word is an arena offset')
m('render/render_view.c', 322, 'pun-width',
  'copies 8 bytes of texture coordinates (two s16 pairs) into the vertex record with a byte copy (rom_memcpy of 8 bytes) after writing the position as three s16: the vertex is built as raw bytes whose layout is the F3DEX2 Vtx (16 bytes)',
  'build a Vtx struct (typed fields, big-endian output only where it is written to the DL buffer)')
m('physics/car_wheel_fx_spawn.c', 94, 'alloc-order',
  'effect entities from obj_pool_alloc(0x8013F1E0) (the 100-entry pool); the pool order decides which entity is recycled',
  'same free-list order in a native pool')
m('physics/venue_object_node_activate.c', 46, 'alloc-order',
  'animation records (24 bytes) from effect_node_alloc(); the record address is stored in node+12 / animation.node',
  'native pool + typed back pointers')
m('camera/anim_object_start.c', 177, 'alloc-order',
  'effect_node_alloc() for the camera path node; node+12 = cam',
  'same native pool')
m('physics/impact_state_reset.c', 26, 'addr-key',
  'frees sounds through handles kept in 0x80140AE0[slot] (u32 words, -1 = none): the handle is the audio allocation address',
  'sound handle type (id or pointer) with an explicit "none" value')
m('render/car_visuals_update.c', 108, 'addr-key',
  'frees the car sound through the u32 at model + 1020 (the sound handle)',
  'sound handle member')
m('ai/audio_options_setup.c', 95, 'addr-data',
  'snd_cmd_alloc() returns the address of a command slot in the audio command ring; the slot is filled in memory and its address is posted with osSendMesg(0x801427A8, msg)',
  'pass a SndCmd value or a slot pointer through the audio thread queue; same for render/race_prepare_step.c post_status and snd_cmd_music_fade_handle')
m('camera/car_effect_pools_init.c', 29, 'addr-key',
  '50 xform_alloc() addresses are stored as integers in a table at 0x8013C238 and later used as the owner addresses of effect nodes',
  'Xform *effect_xforms[50]')
m('camera/view_scene_nodes_create.c', 40, 'addr-key',
  'xform_alloc() address stored per view (count at 0x80151AD0) as the owner of the view scene nodes',
  'Xform * per view')

m('cars/car_model_build.c', 52, 'pun-endian',
  'the node handle is stored as an s32 (handles + 20, `.value`) and read back as the s16 at +2 (`.parts.id`, lines 54, 55, 82, 85): that is the low half of the word on a big-endian image and the high half on a little-endian one',
  'one s16 node-handle field (or an s32 with an explicit (s16) cast at the read); never a sub-word read of a stored word')
m('render/car_part_slots_init.c', 31, 'pun-endian',
  'slot records (24 bytes) mix s16 state (+0), s16 id (+2) and owner (+4) written as separate halfwords while other code reads +0..+3 as one word: field order in memory is the contract',
  'struct { s16 state; s16 id; s16 owner; ... } with real members; no word-wide access over a pair of halfwords')
m('render/dl_relocate.c', 38, 'dma-load',
  'loaded model resources contain 32-bit pointer words (display-list branches, vertex block addresses, LOD stream pointers in the 88-byte object headers) stored as file-relative offsets and fixed up to RDRAM addresses by dl_relocate at load time; the loaded data is therefore only meaningful at the address it was relocated to',
  'resource loader produces typed structs with pointers (or arena offsets) once at load; the resource file keeps offsets; no in-place relocation pass over the DL bytes')

# ---------------------------------------------------------------- stack buffer capacities (static out-of-record assumptions)
m('physics/pa_wheel_force.c', 70, 'oor',
  'trk_polylist_decode writes n u16 entries into `list` (fp+0xB4 .. pt at fp+0xFC = 72 bytes = 36 entries) with n read from the track data and no bound in the caller; the capacity is the emulated frame layout',
  'u16 list[36] with an assert (or clamp) on n; measure the real maximum from the track data at load time')
m('camera/trk_surface_probe.c', 83, 'oor',
  'trk_polylist_decode output goes to ROM frame slot 172 (`list`, 72 bytes up to slot 244 `pt` = 36 entries); n comes from the track data and is not checked; the slots are ROM stack offsets (data/romslots.txt) with odd packing (s16 `quad` at 274, `idx` at 278)',
  'named locals (u16 list[36], s16 quad, ...); assert n <= 36')
m('track/world_raycast.c', 112, 'oor',
  'trk_polylist_decode output goes to _fp+96 of a 168-byte frame: 72 bytes (36 entries) to the end of the frame; an n above 36 would run into the caller\'s frame',
  'u16 list[36] with an assert on n')
m('physics/pa_wheel_pre_pass.c', 72, 'oor',
  'cnt entries accumulate over up to four cells into `list` (fp+52 .. slots at fp+336 = 142 entries) with no bound on cnt + end',
  'u16 list[142] with an assert, or a vector sized from the track data maximum')

m('camera/level_object_pools_init.c', 30, 'addr-key',
  'pool_linked_list_init chains the free nodes through their first word with raw node addresses (m + i * size), so every pooled node starts with a pointer-valued word; pool headers hold list heads (+16 used, +20 free) as addresses',
  'index- or pointer-based intrusive lists inside a typed pool object; no node begins with an address word that the payload also uses')

# ---------------------------------------------------------------- files the pattern detectors did not reach
m('physics/PhysicsObjectList_Update.c', 40, 'addr-code',
  'walks the effect-animation list at 0x801391F0 (records linked through their first word) and calls the callback stored at record+20 by ROM address through the registry; the next pointer is read before the call, so a callback may unlink or free its own record',
  'callback enum or function pointer in the record; iterate with the next index/pointer read before the call, as now')
m('physics/init_collision.c', 31, 'addr-key',
  'each of the four per-wheel grid-cell words at car+928 (0x3A0) is set to the track grid base address (word 0x80124EEC): "start the next lookup at the root"; coll_quad_find treats a cell word equal to the root (or 0) as the root',
  'Cell *wheel_cell[4] initialised to the grid root (or NULL meaning root); keep one convention in init_collision, pa_wheel_force and coll_quad_find')
m('track/coll_quad_find.c', 23, 'addr-identity',
  'n == 0 means "start at the root" (0x80124EEC grid base); node links are s16 indices scaled by 20 from the grid base; the returned leaf address is what callers cache in the car',
  'NULL = root, links as indices, return Cell *')
m('physics/player_xform_table_clear.c', 19, 'addr-key',
  'the per-player transform table at 0x80124FD0 holds transform record addresses (set by view_scene_nodes_create) and is cleared to 0 = none; N = the human-player count at 0x80151AD0',
  'Xform *player_xform[4] cleared to NULL')
m('camera/anim_object_start.c', 139, 'oor',
  'the camera pointer table at 0x8013C300 has 30 entries (camera_list_clear) but the append at 0x8013F1DC++ has no bound check',
  'Camera *list[30] with an assert on the count')
m('camera/view_setup.c', 19, 'addr-data',
  'view descriptor (72 bytes at 0x8017A510) fields `first` and `bounds` (+4) store the u32 arguments, which callers pass as addresses of global view-parameter records (0x80149B00.., 0x8011EA90..)',
  'ViewParams *first, *bounds')
m('render/tex_tlut_load.c', 30, 'seg-dl',
  'palette table address read from the palette record (+20) and written into a G_SETTIMG word; the same address is cached in g_track_render.last_palette_table (0x8017A4B0) and compared with the next palette to skip a reload',
  'palette handle in the DL word; the cache compares handles')
m('render/scene_node_matrix_get.c', 16, 'addr-key',
  'returns the owner address stored at node+8 as an s32; callers use it as the transform record',
  'return Xform *')
m('camera/voice_play_3d_checked.c', 17, 'addr-data',
  'voice_play_3d receives pointers to a position (and a second object) that the audio side keeps and reads again on later frames, so the pointed-to vectors must stay valid for the voice lifetime',
  'pass a stable Vec3 * (member of the owning object) or copy the position per update; document the lifetime')
