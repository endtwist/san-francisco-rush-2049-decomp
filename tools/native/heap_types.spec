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
# ---- lane r1-B5: bytes of the car record that the access tables left to placeholder blocks over the same bytes (the record has no member
# there, so a Car * cannot reach them). `field TYPE OFFSET KIND NAME`: one more member of an existing record type (gen_native.py load_spec_fields).
#   second front wheel-height word, read by view1_suscomp_offset (camera/view1_suscomp_offset.c)
field Car 0x760 f32 unk_760
#   antispin_gain_get (physics/antispin_gain_get.c): the gain table is 5 traction rows of 3 floats (row = traction type * 12, column = tune type * 4)
#   from 0x801111E0 to the traction-factor table at 0x8011121C; the state map has it as 3 records of one float at stride 16 (the touched words)
struct AntispinRow 12
  gain 0 f32[3]
root antispin_gain 0x801111E0 AntispinRow 5
#   the four per-wheel collision-grid cell words of the car (init_collision: each starts at the grid root g_grid_base)
field Car 0x3A0 u32 unk_3A0
field Car 0x3A4 u32 unk_3A4
field Car 0x3A8 u32 unk_3A8
field Car 0x3AC u32 unk_3AC
#   player_xform_table_clear (race/..: physics/player_xform_table_clear.c): the per-player scene transform table, 4 slots of one pointer
#   (set by view_scene_nodes_create, cleared to none); the state map has the first word and a one-word block
struct XformSlot 4
  xform 0 ptr
root player_xform 0x80124FD0 XformSlot 4
#   race_lap_state_reset (race/race_lap_state_reset.c): 3 rows of 5 signed bytes at 0x80151AC0, all set to -1 (the state map has the
#   first byte of each row as places[].player and the other four bytes as placeholders)
struct PlaceRow 5
  slot 0 s8[5]
root places 0x80151AC0 PlaceRow 3
#   impact_point_record (physics/impact_point_record.c): 4 players x 5 contact points of 24 bytes from 0x80140808 (player * 120 + point * 24):
#   strongest force, its vector, a timestamp and a flag. The state map has the touched words of a 120-byte row.
struct ImpactPoint 24
  force     0 f32
  vector    4 f32[3]
  timestamp 16 f32
  flag      20 s32
root impact_points 0x80140808 ImpactPoint 20
#   billboard_yaw_mtx (camera/billboard_yaw_mtx.c): the yaw billboard matrix the renderer builds each view, a 4x4 float matrix (libultra
#   guLookAtF layout, 64 bytes) at 0x80124F30 next to the view matrix at 0x80124EF0; the state map has the nine touched words as pieces of
#   three other blocks
struct Mtx4F 64
  f 0 f32[16]
root billboard_mtx 0x80124F30 Mtx4F 1
#   The car's parameter records (ROM tables the car record points at; enginetorque, find_best_gear, transmission, whatslips,
#   steer_constants, carsetup, tire_desc_copy). Car+0 is the record of the car type (180 bytes, six distinct ones from 0x801108D0,
#   chosen through the pointer table at 0x80110D08), Car+4 the tuning record (44 bytes, from 0x801116D0, chosen by tune_type_B).
#   Names of the ported code (Parameters.enginvmi, .clutchmaxt, Tuning.clutch_gain, Car.tire_info, Car.tire_positions), else unk_<offset>.
struct CarSpec 180
  unk_C            0xC f32
  unk_10           0x10 f32
  unk_14           0x14 f32
  unk_50           0x50 f32
  unk_54           0x54 f32
  tire_info_0      0x60 ptr TireDesc
  tire_info_1      0x64 ptr TireDesc
  tire_info_2      0x68 ptr TireDesc
  tire_info_3      0x6C ptr TireDesc
  tire_positions   0x78 f32[12]
  unk_90           0x90 f32
  enginvmi         0xA0 f32
  unk_A4           0xA4 f32
  clutchmaxt       0xA8 f32
root car_specs 0x801108D0 CarSpec 6
#   a tire description: six floats copied into the car's tire record (tire_desc_copy)
struct TireDesc 24
  v 0 f32[6]
root tire_descs 0x8011F814 TireDesc 2
struct CarTuning 44
  unk_8        0x8 f32
  unk_C        0xC f32
  clutch_gain 0x10 f32
  scale       0x20 f32
root car_tunes 0x801116D0 CarTuning 3
ptrfield Car 0 CarSpec
ptrfield Car 4 CarTuning
#   gear ratios: eight transmission types of six floats from 0x80110EC0 (the symbol D_80110EC0 to D_80110F80), entry type * 6 + gear; the
#   gear below the first (-1) reads the last slot of the row before (find_best_gear, transmission)
struct GearRatios 192
  v 0 f32[48]
root gear_ratios 0x80110EC0 GearRatios 1
#   engine torque factors: three floats per car category (nine categories, 0x801110C4 to D_80111130), one per tune type (enginetorque)
struct TorqueFactorRow 12
  factor 0 f32[3]
root torque_factors 0x801110C4 TorqueFactorRow 9
#   the torque curve (enginetorque): 12 s16 per throttle step, 9 steps and the row above the last: 10 rows, 120 words from 0x8011F724
#   (carsetup stores its address in Car.torquecurve)
struct TorqueCurve 240
  v 0 s16[120]
root torque_curve 0x8011F724 TorqueCurve 1
ptrfield Car 0x40C TorqueCurve
#   the car record bytes steer_constants and skid_quad_init use that no port touched in the sessions: the second steering constant
#   (steer_constants writes it) and the wheel heights of the rear wheels (skid_quad_init)
field Car 0x3C8 f32 unk_3C8
field Car 0x764 f32 unk_764
field Car 0x768 f32 unk_768
#   a skid-mark effect object: the pool at 0x80155B30 holds 100 of 36 bytes (poly_pool_reset: Pool.mem / count / size). Names of the ported
#   code (EffectObj.pos, .color, .f8, .f20, .dl, .next); dl is the poly record of the mark
struct EffectObj 36
  next  0 ptr EffectObj
  f8    8 f32
  dl   12 ptr
  pos  16 f32[3]
  color 28 u8[4]
  f20  32 s32
root effect_objs 0x80155B30 EffectObj 100
#   a skid mark in progress under one tire (car_skids_update's ns, segment_midpoint_store, skid_quad_init): 92 bytes, four per car, two
#   cars (the update does nothing with three or more humans), from 0x80155290. Names of the ported code (.obj .start .pos .lenSq .dir
#   .quad .left .right)
struct SkidMark 92
  obj      0 ptr EffectObj
  start    4 f32[3]
  pos     16 f32[3]
  len_sq  28 f32
  dir     32 f32[3]
  quad    44 f32[6]
  left    68 f32[3]
  right   80 f32[3]
root skid_marks 0x80155290 SkidMark 8
#   the 64 resource slots (20 bytes each from 0x80156D38; player_state_get reads the state byte, player_coin_count and player_cleanup_slots
#   reach the others through res_slot_find). The state map gives slot 0's bytes +1, +4 and +6 to blocks over the same bytes, so the
#   array's record lost those members for every slot. Names of the state map (arr_80156D38[i].loaded .active .mode .sub .type .p0C .w10);
#   +3 and +8 are the access trace's.
struct ResSlot 20
  loaded  1 s8
  active  2 u8
  loaded_3 3 s8
  mode    4 u8
  sub     5 s8
  type    6 u8
  unk_8   8 u32
  p0C    12 u32
  w10    16 u32
root res_slots 0x80156D38 ResSlot 64
#   the view descriptors (arr_8017A510, 72 bytes: view_setup, view_projection_set, viewport_scale, split_views_setup_2p_narrow,
#   viewport_fullscreen_set): word +0 points at the view's libultra viewport (16 bytes, scale s16[4] then translate s16[4], from
#   0x8011EA30 at 16-byte steps, seven of them), word +4 at its clip rectangle (four s16: left, top, right, bottom). The rectangles the
#   layouts use lie at irregular addresses of the block the state map names split_view_bounds (D_80149870, 784 bytes), between words
#   of other state (the four or_enable bytes at 0x80149B64, the text gap at 0x80149B70, stick_dpad at 0x80149B74), so each one is a root
struct Vp16 16
  scale     0 s16[4]
  translate 8 s16[4]
root viewports 0x8011EA30 Vp16 7
struct Rect16 8
  left   0 s16
  top    2 s16
  right  4 s16
  bottom 6 s16
root view_rect_full 0x80149870 Rect16 1
root view_rect_two_top 0x80149B00 Rect16 1
root view_rect_two_bottom 0x80149B20 Rect16 1
root view_rect_quad_tl 0x80149B40 Rect16 1
root view_rect_quad_tr 0x80149B58 Rect16 1
root view_rect_quad_bl 0x80149B68 Rect16 1
root view_rect_quad_br 0x80149B78 Rect16 1
ptrfield arr_8017A510_t 0 Vp16
ptrfield arr_8017A510_t 4 Rect16
#   car_effect_pools_init (camera/car_effect_pools_init.c): the six per-car effect records (60 bytes from 0x80154FD8) and the six per-car
#   particle pools (400 bytes from 0x80154660, five slots at 84-byte steps) whose first word is a handle (-1: unused). The state map has
#   the first record's word inside the track block and only the first slot of each pool.
struct CarEffectRec 60
  handle 0 s32
root car_effect_recs 0x80154FD8 CarEffectRec 6
struct CarParticlePool 400
  handle_0   0 s32
  handle_1  84 s32
  handle_2 168 s32
  handle_3 252 s32
  handle_4 336 s32
root car_particle_pools 0x80154660 CarParticlePool 6
#   car_model_slot_init (cars/car_model_slot_init.c): the 512-byte data buffer a car model slot (arr_8013FEE0, +20) points at; the slots
#   share one buffer per car kind when the heap is short. Typed so the slot's word is a pointer; the buffer's own words are the car
#   model's (no member: no port of this lane reads them).
struct CarModelBuf 512
  unk_0 0 u32
#   The slot table: 24-byte slots, the sessions use indices -3 .. 28 (the car slots 0..5, the front end's, and -1..-3 for the ghost / empty
#   slots) from 0x8013FE98 (index -3); the state map had only slots 0..11 from 0x8013FEE0, so the writes at -3..-1 and 28 fell in other
#   blocks. Field names of the state map (arr_8013FEE0[i].flag .active .marker .value .data).
struct CarModelSlot 24
  flag     0 u8
  active  16 u8
  marker  17 u8
  value   18 u16
  data    20 ptr CarModelBuf
root car_model_slots 0x8013FE98 CarModelSlot 32
#   tex_tlut_load (render/tex_tlut_load.c): a 36-byte texture record; first / last palette entry (bytes) and the palette table's address
#   word (a display-list address word: the table lies in a loaded resource and goes into G_SETTIMG as it is)
struct Texture36 36
  first 16 u8
  last  17 u8
  table 20 u32
#   wheel_surface_flags_update (physics/wheel_surface_flags_update.c): the effect-level curves, 28 bytes per channel from 0x80120EEC: five
#   s32 thresholds, then the two flag thresholds (floats). The state map has the first word and the two floats of each row only. The
#   state map's count of rows is 18 (other ports read later rows).
struct SurfaceCurve 28
  level   0 s32[5]
  first  20 f32
  second 24 f32
root surface_curves 0x80120EEC SurfaceCurve 18
#   carsetup (cars/carsetup.c): the pointer table of the car parameter records (13 car types at 0x80110D08, several types share a record),
#   the index table of the mode / type parameter (s8, 13 per mode, 0x8011128C up to 0x801112D0) and the three floats it selects from
struct CarSpecPtr 4
  spec 0 ptr CarSpec
root car_spec_table 0x80110D08 CarSpecPtr 13
struct CarParamIdx 68
  v 0 s8[68]
root car_param_idx 0x8011128C CarParamIdx 1
struct CarParamVals 12
  v 0 f32[3]
root car_param_vals 0x801112D0 CarParamVals 1
#   road_node_section_find (physics/road_node_section_find.c): the road graph's branch table, the one heap block of 30656 bytes (1916
#   branches of 16 bytes: type u8 +0, next s8 +1, nextPos u16 +2, prev s8 +4, ...) road_graph.branches points at; the block's size is fixed
#   by its allocation site (heap_80097798_30656, every observed base of the word lands in it). Kept as the bytes the road graph code reads
#   at record * 16 + offset.
struct RoadBranchTable 30656
  b 0 u8[30656]
ptrfield road_graph_t 4 RoadBranchTable
