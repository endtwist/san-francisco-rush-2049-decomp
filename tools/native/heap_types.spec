# tools/native/heap_types.spec -- structures that no access table has, written by hand from the game code that builds them.
# Read by gen_native.py: each `struct NAME SIZE` becomes a native struct (and an enum constant NAT_SID_NAME for nat_obj_at);
# each member line is `name N64_OFFSET KIND [TARGET]`, KIND one of s8 u8 s16 u16 s32 u32 s64 u64 f32 f64 ptr; for ptr, TARGET
# is a struct name (omitted: untyped). Sources are named per struct; the offsets are the ones the ported code uses.
# A member kind may be an array: KIND[N] (N elements one width apart) or KIND[N:ES] (N elements ES bytes apart, as in a table of records).
# `root NAME ADDR STRUCT COUNT [STRIDE] [fixed]`: a global array of a spec struct; `fixed` keeps COUNT (the generator otherwise grows an array over
# free bytes the sessions touched). `extend BLOCK` + indented member lines: members added to a generated block (a root of the state map, by its
# name) before overlaps are settled; an extension member replaces the generated members that share a byte with it.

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

# ---- lane r1-B7: bytes of existing blocks that the access trace never touched but the converted functions read or write.
# `extend BLOCK` adds members to a generated block (root name) or record type; N64 offsets inside the record; KIND[N:ES] is N elements ES bytes apart.
#   prompt boxes: 4 players x 2 slots of 44 bytes in one 88-byte record; the generated members cover slot 0, these are slot 1 (+44) of the
#   fields prompt_box_mark_done and prompt_box_mode_clear use (busy +0, mode +20, pressed buttons +32 of a slot)
extend arr_80153FD8
  slot1_busy    44 s8
  slot1_mode    64 s32
  slot1_pressed 76 s32
#   the 2D clip rectangle (game/frontend/ui_clip_rect_set.c writes it, ui_fill_rect / ui_dl_begin / draw_tex_rect read it): four words the state
#   map splits over other blocks by width (routes, arr_8012E670); names are proposals for the naming lane
global ui_clip_left 0x8012E60C s32
global ui_clip_right 0x8012E610 s32
global ui_clip_top 0x8012E668 s32
global ui_clip_bottom 0x8012E674 s32
#   Controller Pak: the port record (772 bytes) holds 16 file entries of 40 bytes from +128: the size word of an entry at +12 (+140), a
#   'modified' byte at +5 (+133; replaces the generated byte raw_85, the byte of entry 0); the 256-entry halfword code table at pak+12
#   (pak_str_encode searches it; the generated block only has element 0)
extend paks
  file_size 140 s32[16:40]
  file_on   133 s8[16:40]
extend pak
  char_table 12 u16[256]
#   the circuit-code bit buffer: code_bits_begin clears and the bit functions index at most 32 bytes (byte_count > 32 is refused)
extend code_bits_8012E618
  data 0 u8[32]
#   stunt score records (120 bytes): the per-trick counters prevcnt (+52) and hist (+72) are ten halfwords each; the generated block has one
extend stunt_scores
  prevcnt 52 s16[10]
  hist    72 s16[10]
#   high-score name table (game/frontend/name_table_find_or_add.c): 20 names of 13 bytes at 0x80151968 (ages: arr_80151A78), and the score
#   tables (12 records of 60 bytes: 3 x 5 name indexes, -1 = none)
struct HighName 13
  chars 0 u8[13]
root name_table 0x80151968 HighName 20 fixed
extend arr_80151690
  name_index 0 s32[15]
#   Controller Pak entry pool (game/save/pak_entry_alloc.c): 64 pointer slots at 0x8013F1F8, each bound to one of 64 entries of 44 bytes at 0x8013F390
#   (the entry fields are not touched by the allocator; the first word is a placeholder)
struct PakEntry 44
  unk_0 0 u32
root pak_entries 0x8013F390 PakEntry 64 fixed
struct PakEntrySlot 4
  entry 0 ptr PakEntry
root pak_entry_slots 0x8013F1F8 PakEntrySlot 64 fixed
#   ghost id lists (game/save/ghost_ref_replace.c): two list heads, each a pointer to a link record whose first word points to the next entry;
#   the id sits at +8 of an entry in the first list and at +4 in the second
struct GhostRefA 12
  next 0 ptr GhostRefA
  id   8 s32
struct GhostRefB 8
  next 0 ptr GhostRefB
  id   4 s32
struct GhostRefHeadA 4
  first 0 ptr GhostRefA
struct GhostRefHeadB 4
  first 0 ptr GhostRefB
root ghost_refs_a 0x8012E6E0 GhostRefHeadA 1
root ghost_refs_b 0x80152028 GhostRefHeadB 1
#   profile handles (game/save/profile_mode_get.c): a handle variable points at a slot record; the slot's link (+44) gives the slot whose first
#   word points at the profile data block; byte +71 of the block is the game mode. The chain is made of heap objects (no static block).
struct ProfileBlock 72
  mode 71 u8
struct ProfileSlot 48
  data 0  ptr ProfileBlock
  next 44 ptr ProfileSlot
struct ProfileRef 4
  slot 0 ptr ProfileSlot
#   Controller Pak note pool (game/save/pak_system_init.c, pak_port_dirty_refresh.c, pak_note_link.c): 64 note handles of 4 bytes (a pointer to the
#   note record) at 0x80144C60 and 64 note records of 76 bytes at 0x80144DC0. A list links handles (indirect list: the handle's first word
#   points at the record, whose first two words are the next and previous handles). The port of a note is byte +16, its file entry byte +17,
#   the enabled flag word +72. Lists: the free list at 0x801460E0 and the four port lists at 0x80144D60 (16 bytes each), same header.
struct PakNote 76
  next    0  ptr PakNoteHandle
  prev    4  ptr PakNoteHandle
  port    16 u8
  file    17 u8
  enabled 72 s32
struct PakNoteHandle 4
  note 0 ptr PakNote
root pak_note_handles 0x80144C60 PakNoteHandle 64 fixed
root pak_notes 0x80144DC0 PakNote 64 fixed
extend pak_note_lists
  indirect 0 u8
  head     8 ptr PakNoteHandle
  tail     12 ptr PakNoteHandle
extend pak_801460E0
  indirect 0 u8
  doubly   1 u8
  count    4 s32
  head     8 ptr PakNoteHandle
  tail     12 ptr PakNoteHandle
#   the 41 option bytes at 0x80146108 (options_defaults_init fills all of them): the bytes no session touched (byte 17 is the global unk_80146119)
extend options
  unk_19 25 s8
  unk_1A 26 s8
  unk_1D 29 s8
  unk_1E 30 s8
  unk_21 33 s8
  unk_24 36 s8
  unk_28 40 s8
#   resource slots (20 bytes, 64 of them: lang_res_swap clears and retypes one): the generated members of the block plus bytes +0, +1 (loaded), +4 and +6
#   (type), which the state map had under the track record
struct ResSlot 20
  f0       0  s8
  loaded   1  s8
  active   2  u8
  loaded_3 3  s8
  f4       4  s8
  sub      5  s8
  type     6  u8
  unk_8    8  u32
  p0C      12 u32
  w10      16 u32
root arr_80156D38 0x80156D38 ResSlot 64 fixed
#   the extra-cars halfword (options_defaults_init copies the option byte here): the state map splits it over two blocks by width
global unk_80142724 0x80142724 s16
#   car slot records (game/save/car_slot_nodes_init.c): one 64-byte record per car (six cars)
struct CarSlotRec 64
  id_0       0  s32[4]
  body_10    16 s32
  w14        20 s32
  unk_18     24 u32
  details_1C_ 28 s32[9]
root arr_80139320 0x80139320 CarSlotRec 6 fixed
#   screen background point lists (game/frontend/screen_point_lists_scroll.c): four list pointers at 0x80114628; a list is a count (+0) and
#   20-byte points (x, y halfwords at +0 / +2 of a point, from +20; four points at most: the copies in the velocity row hold four, and the next list starts 88 bytes on); the screen size record pointer at 0x80114638 (width +16, height +18); 16 velocity
#   rows of 56 bytes from 0x80114264 (dx +16, dy +20, four x copies +24, four y copies +40; row = (players - 1) * 4 + slot); a done flag
#   per player count at 0x8011463C
struct PointList 84
  count 0  s16
  x     20 s16[4:20]
  y     22 s16[4:20]
struct PointListSlot 4
  list 0 ptr PointList
root point_lists 0x80114628 PointListSlot 4 fixed
struct ScreenDims 20
  width  16 u16
  height 18 u16
struct ScreenDimsRef 4
  dims 0 ptr ScreenDims
root point_scroll_dims 0x80114638 ScreenDimsRef 1
struct ScrollPoint 56
  dx 16 f32
  dy 20 f32
  xs 24 f32[4]
  ys 40 f32[4]
root scroll_points 0x80114264 ScrollPoint 16 fixed
array scroll_done 0x8011463C s32 4
#   the language name table the lang_res_swap reload fills (six words of a loaded block in the sessions' layout)
array unk_8019E068 0x8019E068 u32 6
#   text state (the text_* functions): the character-to-glyph table is 256 halfwords at text+0xF8 (the generated block holds the first one)
extend text
  char_to_glyph 248 s16[256]
