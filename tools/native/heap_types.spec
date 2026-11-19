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

# ---- lane r1-B3 (round 1, batch B3): MusyX voice manager state that the state map holds in fragments. A spec root takes its
# declared bytes before every other block; only the members declared here are taken, the rest of each voice stays where it was.
#   VidNode: the 32 public voice-id nodes (16 bytes) of the sorted used list and the free list; vid_list.head and .free_nodes point at them
struct VidNode 16
  next      0  ptr VidNode
  previous  4  ptr VidNode
  key       8  u32
  value    12  s32
root vid_nodes 0x80050A50 VidNode 32
ptrfield vid_list_t 516 VidNode
ptrfield vid_list_t 520 VidNode
#   ChannelLink: 4-byte links of the voice free list (0x80050440, one per voice; head/tail in voice_pool); the priority lists at 0x800504C8
#   have the same shape (arr_800504C8)
struct ChannelLink 4
  previous  0  u8
  next      1  u8
  active    2  u16
root voice_free_links 0x80050440 ChannelLink 32
#   portamento-active bytes (set * 16 + channel) and last-started voice bytes (set * 16 + channel) of the 8 MIDI sets
array porta_active 0x800560C0 u8 128
array last_started_sets 0x80056160 u8 128
#   VoiceState: one SoundMacro voice of the synth, 416 bytes, from 0x8004BEB8 (the engine setting is 32 voices; the trace shows
#   fields of two more at 0x8004F2B8, so 34). Names are the decomp's (VoiceState.* of
#   the ported code, rec2 and arr_8004BEB8 of the state map) where there is one.
struct VoiceState 416
  command00        0  ptr
  current04        4  ptr
  next_identifier 16  u32
  parent_identifier 20 u32
  entry18         24  ptr VidNode
  trap1C          28  u32
  trap20          32  u32
  flags           36  u32
  age_count       40  u32
  age_speed       44  u16
  channel2E       46  u8
  midi_channel    74  u8
  midi_set        75  u8
  is_external     76  u8
  note            80  u16
  identifier      96  u32
  vibrato_time   108  u32
  vibrato_period 112  u32
  vibrato_key_range 120 u8
  vibrato_cent_range 121 u8
  glide_start    140  u32
  glide_end      144  u32
  glide_current  148  u32
  deadline       156  u32
  wait_base      160  u32
  wait_clock     164  u32
  detune         192  s8
  variables      384  s16[16]
root voices 0x8004BEB8 VoiceState 34
#   ranked lists of owner ids (records_remove_owner): 12 groups, each three lists of five s32 ids (60 bytes), and the f32 values
#   that go with them (96-byte groups, three lists of five from +4)
struct RankIds 60
  id 0 s32[15]
root rank_ids 0x80151690 RankIds 12
struct RankWeights 96
  weight 4 f32[15]
root rank_weights 0x80150F88 RankWeights 12
#   the part of a checkpoint section (80 bytes, checkpoints[]) that gate_table_load clears and the state map holds as separate
#   half-words of one flat block: s16 cells at +56 .. +73 (the cells before it, +34 .. +55, are members of Checkpoint)
struct CheckpointCellsTail 80
  cell 56 s16[9]
root checkpoint_cells_tail 0x80151CF4 CheckpointCellsTail 10
#   skid marks (game/audio/skid_marks_fade.c, pool at 0x80155220): the pool header (head of the active list +16, free list +20) and the
#   100 nodes of 36 bytes from 0x80155B30. Only the node members the fade reads or writes are declared.
struct SkidMark 36
  next    0  ptr SkidMark
  start   8  f32
  handle 12  s32
  bytes  28  u8[4]
  enabled 32 s32
root skid_marks 0x80155B30 SkidMark 100
struct SkidPool 24
  active 16  ptr SkidMark
  free   20  ptr SkidMark
global skid_pool 0x80155220 SkidPool
#   car model parts (game/audio/car_part_texture_set.c, car_model_tables_init.c): 4 cars x 13 parts of 64 bytes from 0x80139320; the
#   scene node handle of the part is at +20 (the state map holds only the first two entries, by what the sessions touched)
struct CarPartSlot 64
  node 20 s32
root car_part_slots 0x80139320 CarPartSlot 52
# ---- lane r1-B3, second part
#   the priority of a sound node (heap_800992AC_5440, +28): the comparator of the priority tree reads it, the record table names no field there
field heap_800992AC_5440 0x1C s32 priority
#   moving collision (movcoll_restore_tag): the item table is 32-byte records behind the pointer word at 0x801525EC (count: the s16 at
#   0x8015267C); each item holds the id, the index of its poly (24-byte records of g_polys) and of its vertex (8-byte records of g_verts)
#   and the 18 and 8 bytes of poly and vertex data it restores
global movcoll_items 0x801525EC ptr
struct MovcollItem 32
  id     0 u16
  poly   2 u16
  poly_data 4 u8[18]
  vertex 22 u16
  vertex_data 24 u8[8]
#   car model tables (car_model_tables_init): the 13 s16 model slots at 0x80142B08, the four bytes written at 0x80138664, the 24 texture
#   definition pointers at 0x80143F68, 157 texture ids at 0x801427C0 (156 and the one after), 10 ids at 0x80161368
array car_model_slot 0x80142B08 s16 13
array rgb_four 0x80138664 u8 4
struct TexDefRef 4
  def 0 ptr
root texdef_ref 0x80143F68 TexDefRef 24
count texframes 157
count arr_80161368 10
#   the AI road graph (gate_node_cross_find): road_graph.branches (0x801407FC) points at 16-byte branch records (type +0, point count +10,
#   points +12), each with 6-byte points (x +0, z +4)
struct RoadPoint 6
  x 0 s16
  z 4 s16
struct RoadBranch 16
  type 0 u8
  num  10 u16
  pts  12 ptr RoadPoint
ptrfield road_graph_t 4 RoadBranch
#   the model record an effect node drives (EffectNode.link; effect_node_texture_anim_step): the record table has no struct for it, only the
#   members that function uses are declared (the scene node, the object kind row, the frame shown, the first frame and the frame count)
struct TexAnimModel 96
  id    14 s16
  type  16 s16
  cur   80 s16
  base  88 s16
  count 90 s16
