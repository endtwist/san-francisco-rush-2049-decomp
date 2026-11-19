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
# ---- lane r1-B4 (game/render scene nodes): the scene-node pool. The state map cut `models` at 61 records because the bytes after them are
#      claimed by unrelated placeholder blocks, but the sessions keep up to 373 nodes live (scene_node_find_parent over every recorded call: the
#      count at 0x80156990 reaches 373). 373 is the evidence-based length (highest node in use in the 22 sessions); the real capacity is not known.
root models 0x8012E700 ModelRec 373
#      two words of overlay data that scene_node_world_pos reads as the f32 z of a node object: the trace holds only the upper halfword of each (a u16 member of
#      another block), so the f32 had no home (diffcheck of pt_circuit cases 217 and 219)
global unk_8034696C 0x8034696C f32
global unk_803479AC 0x803479AC f32
# ---- lane r1-B4 (game/render poly_record_*.c, prim_alloc.c): the polygon-record pool, 200 records of 88 bytes at 0x8015B268 (no table has the array:
#      the state map holds a few touched fields of record 0 under unrelated names). A record is a small header (+0 vertex count, 0 = free; +2 flags;
#      +4 the texture parameter, (table << 10) | record; +6 z) and four 20-byte vertices from +8. The vertices sit inline in the record, so they are
#      four arrays with the record stride (poly_vertices_k[r] is vertex k of record r); the spec structs are flat. Names are the ones of the ported code
#      (Record88.flags, Vertex20.x ...); the count of a record is the `active` flag of prim_alloc.
struct PolyRecord 88
  count      0  s16
  flags      2  u16
  parameter  4  u16
  z          6  s16
struct PolyVertex 20
  x       0  f32
  y       4  f32
  z       8  f32
  s      12  s16
  t      14  s16
  color  16  u32
root poly_records 0x8015B268 PolyRecord 200
root poly_vertices_0 0x8015B270 PolyVertex 200 88
root poly_vertices_1 0x8015B284 PolyVertex 200 88
root poly_vertices_2 0x8015B298 PolyVertex 200 88
root poly_vertices_3 0x8015B2AC PolyVertex 200 88
# ---- lane r1-B4 (game/render car slots): the 21 slots of a car's scene-node slot table, 24 bytes each from car + 272 (CarData is 952 bytes, six cars).
#      The state map has these bytes only as scattered members of CarData under other names (slot_12C, state_15C, ...), none of them an array. Fields used
#      by car_slots_clear, car_part_slots_init, car_visuals_hide and the slot callbacks: +4 state (-1: none), +6 handle (scene node, -1: none), +8 index (the
#      car), +20 cb (code address of the slot's callback, 0: none). One root per car (the spec structs are flat and the car stride is not the slot stride).
struct CarSlot 24
  state   4  s16
  handle  6  s16
  index   8  s16
  cb     20  u32
root car_slots_0 0x80152928 CarSlot 21
root car_slots_1 0x80152CE0 CarSlot 21
root car_slots_2 0x80153098 CarSlot 21
root car_slots_3 0x80153450 CarSlot 21
root car_slots_4 0x80153808 CarSlot 21
root car_slots_5 0x80153BC0 CarSlot 21
# the player records at 0x80139320 are one per car (64 bytes: the six scene-node ids of a car's parts, the car's node ...): six, not the two the sessions touch
root arr_80139320 0x80139320 arr_80139320_t 6
# ---- lane r1-B4 (game/render car_light_tex_select.c): the three eight-entry u16 tables of light texture indices at 0x8011B57C / B58C / B59C (the state map
#      has each entry as a scalar of its own; the function copies a whole table)
array unk_8011B57C 0x8011B57C u16 8
array unk_8011B58C 0x8011B58C u16 8
array unk_8011B59C 0x8011B59C u16 8
# ---- lane r1-B4 (game/render prompt_box_open.c): the prompt boxes, 44 bytes each, two per player from 0x80153FD8 (so player * 2 + j). The state map holds only
#      the first box of each player under the members of the 88-byte pair, without the box index.
struct PromptBox 44
  busy       0  s8
  enabled    1  s8
  unk_2      2  s8
  player     3  s8
  primary    4  u8[4]
  secondary  8  u8[4]
  previous  12  u8[4]
  present   16  s8
  mode      20  s32
  arg       24  s16[4]
  unk_20    32  s32
  deadline  40  u32
root prompt_boxes 0x80153FD8 PromptBox 8
# ---- lane r1-B4 (game/audio voice_req_find.c): the head and tail of the active voice-request list are pointers to the 48-byte request records
ptrfield voice_req_active_list_t 8 heap_800A4CB8_1536
ptrfield voice_req_active_list_t 12 heap_800A4CB8_1536
# ---- lane r1-B4 (game/render car_light_tex_select.c): the 512-byte light object a car's light entry points to (arr_8013FEE0[car].data, allocated
#      by car_model_slot_init). Only the eight u16 light texture indices at +320 are used here; the data word of the entry is a pointer to it.
struct LightObject 512
  v  320  u16[8]
ptrfield arr_8013FEE0_t 20 LightObject
count arr_80157248 1024
# car_light_tex_select: a car whose light entry has no object (data == 0) still gets the eight u16 stored, at address 0 + 320 (the ROM does not test it)
global unk_80000140 0x80000140 u16 8
# split_views_setup_2p_full_width: the left edge of the top-right quarter view's clip rectangle (0x80149B58), which the state map files under the stick bytes
array split_quad_top_right_left 0x80149B58 s16 1
# split_views_setup_2p_full_width: the float at 0x80154188 (the ROM reads it as nav_seg_len of car 6, one record past the six cars), the field-of-view base
array unk_80154188_f32 0x80154188 f32 1
# tex_anim_update: the flag byte at 0x80156994 (set while a race is shown), which the state map files only under the track record
global unk_80156994 0x80156994 s8
