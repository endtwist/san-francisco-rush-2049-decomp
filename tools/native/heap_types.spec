# tools/native/heap_types.spec -- structures that no access table has, written by hand from the game code that builds them.
# Read by gen_native.py: each `struct NAME SIZE` becomes a native struct (and an enum constant NAT_SID_NAME for nat_obj_at);
# each member line is `name N64_OFFSET KIND [TARGET]`, KIND one of s8 u8 s16 u16 s32 u32 s64 u64 f32 f64 ptr; for ptr, TARGET
# is a struct name (omitted: untyped). Sources are named per struct; the offsets are the ones the ported code uses.

# The game heap (game/memory/heap_*.c: heap_init, heap_block_alloc, heap_free, heap_alloc_at, heap_alloc_top, heap_compact)
# Heap header: heap_init stores magic +0, next heap +4, first block +8, last block +12, end address +16 (set by the caller),
# handle limit +20 (u16), handle table {count +24, slot array +28, next table +32}. Size: the first block starts at (heap + 67) & ~31.
struct Heap 36
  magic        0  u32
  next         4  ptr Heap
  first        8  ptr Block
  last        12  ptr Block
  end         16  u32
  max_handles 20  u16
  tbl_count   24  s32
  tbl_slots   28  ptr
  tbl_next    32  ptr

# Block header, 32 bytes before the payload: magic 0xFEDCBA98, neighbours, payload size (a multiple of 32), owner = the address of
# the handle slot that holds the payload address (0: none), used flag, tag, lock count.
struct Block 32
  magic        0  u32
  next         4  ptr Block
  prev         8  ptr Block
  size        12  u32
  owner       16  ptr
  used        20  s8
  tag         21  s8
  lock        22  u8

# Global scalars of the state that state_map.tsv has no field for (they are reached through a computed base). Proposals for the
# naming lane (tools/refactor/names): the name and the type are the ones the ported code uses.
#   race_clock: the race clock in seconds, written by race_clock_preset (game/race/race_clock_preset.c) as time_offset * tick_len
global race_clock 0x801543CC f32

# Pointer fields the access tables do not show as pointers (a record type, the byte offset, the record type pointed to).
#   the next-sibling link of a tree node (game/memory/tree_walk.c, tree_insert.c)
ptrfield heap_800992AC_960 4 heap_800992AC_960

# ---- lane c2-battle-objects: the effect-node pool (game/objects/effect_node_*.c, the node callbacks in game/objects/).
# The state map has the pool as a 35-element array that only shows the touched bytes, a counter pair no table lists, and the free-list
# head as a u32; the pool is 100 nodes of 24 bytes (effect_node_pool_init). Field names are the Node.* names of the ported code.
#   handle: scene-node handle (-1: none); state: the car (or -1) the effect belongs to; value: countdown; link: the model or object it drives
struct EffectNode 24
  next      0  ptr EffectNode
  count     4  s16
  handle    6  s16
  state     8  s16
  link     12  ptr
  value    16  f32
  unk_14   20  u32
root effect_node_pool 0x80138880 EffectNode 100
global effect_node_count 0x8012E66C s16
global effect_node_peak 0x8012E678 s16
global effect_free_list 0x801392C8 ptr
# Lane S2-frontend-1: a byte of the attract demo that the access trace shows (game/frontend/attract_demo_race.c: set once the demo race
# has been set up, cleared when it ends) and no state-map block holds. The name is the unnamed-state convention (address), no meaning is claimed.
global unk_80114154 0x80114154 s8
# lane S2-frontend-3 proposals (names for the naming lane; unk_ names are the generator's own for an address with no name)
global unk_801543D4 0x801543D4 u8
count arr_8011650C 32
count results_boxes 4
count results_title_boxes 2
count results_menu_boxes 3
count players 4
global unk_80140800 0x80140800 s32
global unk_8015698C 0x8015698C s32
# the sound command pool (game/audio/snd_cmd_alloc.c): 128 blocks of 24 bytes; +0 marker, +2 command kind (written by the front end), +3 busy
struct SndCmdSlot 24
  id    0 s16
  kind  2 u8
  used  3 s8
global arr_80142DD8 0x80142DD8 SndCmdSlot 128
global unk_80156998 0x80156998 u32 4
global unk_80146119 0x80146119 u8
# ---- lane c2-hud: blocks the state map fragments (only the bytes some port touched have members, so a block indexed at run time
# or passed around by address has no struct). Roots below take their bytes before every other block (gen_native.py: root, array).
#   Blit: one HUD element object of the pool at 0x80146210, 64 bytes each, 200 of them (hud_obj_pool_init; blit_pool at 0x80149450
#   lists them). Field names: names/rec_fields.tsv (rec13) and the Blit.* names of the ported code; unk_NN where there is none.
struct Blit 64
  name         0  u32
  image        4  u32
  info         8  ptr heap_80097798_16416
  tex_index   12  u16
  x           14  s16
  y           16  s16
  state       18  u16
  width       20  s16
  height      22  s16
  alpha       24  u8
  flip        25  u8
  hide        26  s8
  active      27  u8
  top         28  s16
  bot         30  s16
  left        32  s16
  right       34  s16
  color       36  s16
  anim_func   40  u32
  anim_id     44  u32
  unk_30      48  s32
  render_slot 52  u16
  unk_38      56  s32
  child       60  ptr Blit
root blits 0x80146210 Blit 200
ptrfield blit_pool_t 0 Blit

#   Unlock tables of the profile, one row of flags per player (unlocks.h: u8[player][n]; the code indexes both at run time).
struct UnlockCarRow 13
  car 0 s8[13]
struct UnlockCircuitRow 4
  circuit 0 s8[4]
struct UnlockTransRow 8
  trans 0 s8[8]
struct UnlockEngineRow 9
  engine 0 s8[9]
struct UnlockTireRow 5
  tire 0 s8[5]
struct UnlockFrameRow 6
  frame 0 s8[6]
root unlock_cars 0x80150E30 UnlockCarRow 4
root unlock_circuits 0x80150E88 UnlockCircuitRow 4
root unlock_trans 0x80150EB8 UnlockTransRow 4
root unlock_engines 0x80150ED8 UnlockEngineRow 4
root unlock_tires 0x80150F00 UnlockTireRow 4
root unlock_frames 0x80150F40 UnlockFrameRow 4

#   Digit rows of time_to_digits' caller (results_order_build): six rows of eight digits, terminated by 0.
struct TimeDigitRow 8
  digit 0 u8[8]
root time_digits 0x801439D8 TimeDigitRow 4
# merge of the c2 lanes: the catch-up mode byte (game/ai/set_catchup.c reads 0x80150F14); the table unlock_tires ends at 0x80150F13
global unk_80150F14 0x80150F14 s8

# ---- U2-types-model, part 5: the language text.
# The text context lang_text_parse fills (0x8017A4E0, 40 bytes; game/frontend/lang_text_parse.c) and the data block it parses: the language
# resource, read into the heap block that res_slot_data_get(unk_80140AF0) names (heap record heap_80097798_12864 at 0x8019D4E0: the resource
# data starts 0x20 bytes into it). The data is a byte stream (u32 counts, u16 / u32 tables, text) that lang_text_parse relocates in place,
# so the block is bytes (the biggest language the sessions load ends at 0x801A0758, 12888 bytes: the array is 12896): every byte of it has a home, which is what a replay of the loader callees (res_slot_activate writes the whole
# resource) needs. Table pointers are into that byte run.
struct LangText 40
  count0   0 u16
  strs     4 ptr
  count1   8 u16
  count2  10 u16
  header  12 ptr
  strings 16 ptr
  count3  20 u16
  count4  22 u16
  count5  24 u16
  data3   28 ptr
  data4   32 ptr
  ptrs5   36 ptr
root lang_text 0x8017A4E0 LangText 1
array lang_data 0x8019D500 u8 12896

# ---- U2-types-model, part 4: members for the units whose literal address had none.
# xform_alloc (game/render/xform_alloc.c): the transform pool at 0x8015F740, 48-byte records: the 3x3 matrix (mat3_copy writes 9 floats,
# +0..+35), the position +36..+44; the count of records in use and its high-water mark. 131 records: index 130 is the highest
# any session reaches (xform_peak in the recorded calls; trace evidence, not a loader fact). scene_reset zeroes the count.
struct Xform 48
  m     0 f32[9]
  pos_x 36 f32
  pos_y 40 f32
  pos_z 44 f32
root xform_pool 0x8015F740 Xform 131
global xform_count 0x80156BAC s32
global xform_peak 0x80156BD0 s32
# scene_reset stores the address 0x8011EA18 in the layer table (arr_80140640[6].handle, and race_load stores it at unk_801403DC.unk_2DC):
# the default viewport record, 24 bytes before the viewport words at 0x8011EA30 (viewport_fullscreen_set writes it). No port reads a member
# of it, only its address is taken; the words are named by position.
struct ViewRecord 24
  w 0 u32[6]
root default_view 0x8011EA18 ViewRecord 1
# scene_reset and race_load store the default viewport's address at 0x801406B8 (the state map calls it element 6 of the layer table at
# 0x80140640, whose elements are 20 bytes; the model has it as the word unk_801403DC.unk_2DC, the other bytes of that element are not state): the
# word is a pointer to the viewport record
global viewport_ptr 0x801406B8 ptr
ptrglobal viewport_ptr ViewRecord

# ---- U2-types-model, part 2: the pointee of the global pointer words typed from the trace.
# Each line is a ptrfield (a member of a state struct that types.h declared u32) or a ptrglobal (a global pointer word, a root of kind ptr). The
# pointee is the record type that took all the observed bases of the word in the 22 sessions (pointer_types_extra.tsv; the share is in the comment).
ptrfield hw_t 652 heap_8010FC80_3328   # hw.voice_slots 0x80038294: 16934276/16934276 of the observed bases in heap_8010FC80_3328 (trace)
ptrfield hw_t 656 heap_8010FC80_3328   # hw.voice_block 0x80038298: 1056/1056 of the observed bases in heap_8010FC80_3328 (trace)
ptrfield hw_t 712 heap_8010FC80_7744   # hw.sfd_current 0x800382D0: 140832/140832 of the observed bases in heap_8010FC80_7744 (trace)
ptrglobal unk_80038338 heap_8010FC80_1920   # 0x80038338: 1122/1122 of the observed bases in heap_8010FC80_1920 (trace)
ptrglobal unk_80038350 heap_8010FC80_6144   # 0x80038350: 1122/1122 of the observed bases in heap_8010FC80_6144 (trace)
ptrglobal head_038358 heap_8010FC80_6144   # 0x80038358: 932/932 of the observed bases in heap_8010FC80_6144 (trace)
ptrglobal unk_8003835C heap_8010FC80_6144   # 0x8003835C: 320/320 of the observed bases in heap_8010FC80_6144 (trace)
ptrfield data_lookup_t 0 data_registry_t   # data_lookup.macro_result 0x80042640: 8485/8485 of the observed bases in data_registry (trace)
ptrfield data_lookup_t 56 data_registry_t   # data_lookup.curve_result 0x80042678: 589/589 of the observed bases in data_registry (trace)
ptrfield seq_t 8 seq_t   # seq.current_context 0x8004BE80: 34763/37699 of the observed bases in seq (trace)
ptrfield vid_list_t 520 vid_list_t   # vid_list.free_nodes 0x80050C54: 91094/91094 of the observed bases in vid_list (trace)
ptrfield snd_buffers_t 0 heap_800C84FC_320   # snd_buffers.listener 0x8011025C: 220/220 of the observed bases in heap_800C84FC_320 (trace)
ptrfield snd_buffers_t 4 heap_800C84FC_2816   # snd_buffers.voice_manager 0x80110260: 704/704 of the observed bases in heap_800C84FC_2816 (trace)
ptrglobal unk_80114638 heap_80097798_285280   # 0x80114638: 1206856/1206856 of the observed bases in heap_80097798_285280 (trace)
ptrfield ghost_8012E6F8_t 0 heap_800CDEEC_160   # ghost_8012E6F8.slot_table 0x8012E6F8: 352/352 of the observed bases in heap_800CDEEC_160 (trace)
ptrglobal venue_scene_records heap_80097798_1194272   # 0x801392D0: 1738/1738 of the observed bases in heap_80097798_1194272 (trace)
ptrfield road_graph_t 4 heap_80097798_30656   # road_graph.branches 0x801407FC: 465118/725614 of the observed bases in heap_80097798_30656 (trace)
ptrfield snd_voices_t 0 heap_800A4CB8_384   # snd_voices.table 0x80144C48: 1259323/1259323 of the observed bases in heap_800A4CB8_384 (trace)
ptrfield level_t 80 heap_80097798_17056   # level.placement_keys 0x801497C0: 242606/281381 of the observed bases in heap_80097798_17056 (trace)
ptrfield text_t 112 heap_80097798_1088   # text.bank 0x801497F0: 39981435/61077271 of the observed bases in heap_80097798_1088 (trace)
ptrfield text_t 128 heap_80097798_17952   # text.glyphs 0x80149800: 1150920/1155684 of the observed bases in heap_80097798_17952 (trace)
# 0x801407F4 (stunt_rules.route_pts): the pointee has no native struct (heap_80097798_4896: the sessions' accesses through the word name no
# member); the block is the route point list, 4896 bytes, typed as that block of bytes
struct RoutePtsBlock 4896
  raw 0 s8[4896]
ptrglobal route_pts RoutePtsBlock
# 0x801526F0: the word right after the four chase_cam[] floats (0x801526E0..0x801526EF; the state map's array of 6 had grown over it): the
# pointee is the 351456-byte heap block (heap_80097798_351456) that took all the observed bases
global chase_cam_target 0x801526F0 ptr
ptrglobal chase_cam_target heap_80097798_351456

# ---- U2-types-model, part 2, the pointer words with no trace evidence: the pointee decided from the code that uses the word.
#   tail 0x80038354: the other end of the sample cache's line list whose head (0x80038358) the trace types as heap_8010FC80_6144
#   (hw_sample_cache_resolve.c moves nodes between the two, node links next_node / prev_node)
ptrglobal tail heap_8010FC80_6144
#   heap_8010FC80_6144.next_node (+0): the node's other link, same type (hw_sample_cache_resolve.c, unlink / move to front)
ptrfield heap_8010FC80_6144 0 heap_8010FC80_6144
#   heap_800CA3B4_89056.next (+4): this record type is the heap block header at the places heap_compact.c reads it (Block.next at +4,
#   written as `STR(heap_800CA3B4_89056, tail, next, ...)` and `cursor + 4 /*Block.next*/` in the same statement): the pointee is Block
ptrfield heap_800CA3B4_89056 4 Block
#   a 3x3 matrix, the pointee of the matrix argument car_orient_on_path.m (nine floats: matrix_heading and the stores m[0], m[5], ...)
struct Mat3x3 36
  m 0 f32[9]

# ---- U2-types-model, part 1: where a sample's bytes come from (game/native/loaders/nl_samplebank.h; design_decisions.tsv: cart-address,
# region-mask).  A SampleSource is a value, not an address: kind (SRC_BANK 1 / SRC_STREAM 2 / SRC_RESIDENT 3 / SRC_NONE 0), the byte offset in
# the sample bank, the length.  SampleBank is the resource handle of the bank (resource id 9, the loader's NlSamples extent) with the cartridge
# offset it starts at (audio_init stores 0x39B40).  Neither is an N64 record: they are native-only types, so the sizes are the native ones; the
# state words that hold a source (the sample directory's data word, the codebook and sample cache tags) stay u32 words the serializer maps
# byte for byte, and nl_sample_source_from_word / _to_word are the only code that reads the segment nibble.
struct SampleSource 12
  kind   0 u8
  offset 4 u32
  length 8 u32
struct SampleBank 12
  rom_base 0 u32
  size     4 u32
  bytes    8 ptr

# music_start (game/audio/music_start.c) indexes the song table at 0x8011F070 (4-byte rows, the sound group id at +2) by song number (the songs
# are resources 10..21: 12 rows) and audio_init walks rows 12..15 (0x8011F0A0..0x8011F0AF) for the four sample groups: 16 rows. The state map
# had the first six rows as an array and the rest as words of other blocks (music.group_id, unk_8011F092.unk_10[]); the spec root takes those bytes.
struct SongRow 4
  unk_0    0 u16
  group_id 2 u16
root song_table 0x8011F070 SongRow 16

#   recs 0x8003802C: the PI DMA request list, 12-byte requests {length +0, source (ROM address) +4, destination (RAM) +8}; nrec (0x80038028) counts
#   them (hw_codebook_fetch.c: recs + nrec * 12, +4 the id, +0 0x100, +8 the buffer; hw_sample_cache_resolve.c DMA_ENTRY)
struct PiRequest 12
  length 0 u32
  src    4 u32
  dst    8 u32
ptrglobal recs PiRequest

# ---- U2-types-model part 2b: pointee decisions for global pointer words with no trace evidence, read off the code that uses them.
# A pointer to a scalar is `ptrfield TYPE OFFSET u16` / `ptrglobal NAME u16` (the C type pointed to; the serializer makes no object for it).
#   0x80116FE4 code_symbols.chars: the symbol table the code string encoder indexes by byte (code_string_encode.c, fe10_ptcir.c)
ptrfield code_symbols_t 0 u8
#   0x801391F0 freelist: the head of the effect node free list (effect_node_free.c: head->next); the pool is effect_node_pool
ptrglobal freelist EffectNode
#   0x801409E8 (unk_801403DC +0x60C): the track vertex table, 6-byte elements of three s16 (track_bounds_compute.c: vertex = base + i * 6)
ptrfield unk_801403DC_t 1548 s16
#   0x80156948 checkword's static match pointer: a byte of the word being matched (checkword.c)
ptrglobal unk_80156948 u8
#   0x8015B250 gfx_frame.block: the frame's display list block, addressed by byte offsets (+640 lookats, +40128 the command area: frame_task_submit.c)
ptrfield gfx_frame_t 0 u8
# display list cursors: the next command word pair (gfx2p, gfxp, the list pointers of scene_walk.c) -- 8-byte commands {w0, w1}
struct GfxCmd 8
  w0 0 u32
  w1 4 u32
ptrglobal gfx2p GfxCmd
ptrglobal gfxp GfxCmd
ptrglobal unk_80161430 GfxCmd
#   0x80161434: the vertex array render_view.c writes (16-byte vertices, the object-space position is three s16 at +0)
struct VtxRec 16
  ob 0 s16[3]
ptrglobal unk_80161434 VtxRec
#   0x801497F8 g_polys: the collision polygons (track_collision.h, trk_poly_test.c): type +0, vertex count +2, the 3x3 s16 matrix +4, vertex index offset +22
struct CollPoly 24
  type 0 u16
  cnt  2 u16
  body 4 s16[9]
  off 22 s16
ptrglobal g_polys CollPoly
#   0x80149770 level.object_tree: the object tree, 28-byte nodes (race_car_object_hit_test.c)
struct ObjTreeNode 28
  flags  3 u8
  minx   4 f32
  maxx   8 f32
  minz  12 f32
  maxz  16 f32
  count 20 u16
  first 22 u16
  child2 24 u16
  child3 26 u16
ptrfield level_t 0 ObjTreeNode
#   0x801526DC (unk_801526D8 +4) the road header: six u16 counts, the tables follow it 16 bytes on (road_tables_init.c)
struct RoadHeader 16
  count 0 u16[6]
ptrfield unk_801526D8_t 4 RoadHeader
#   0x80150F38 movcoll_bodies: the moving-collision body table, 64-byte entries in one 832-byte heap block (ai_moving_body_slow_factor.c, object_box_car_collide.c)
ptrglobal movcoll_bodies heap_800B2DF8_832
