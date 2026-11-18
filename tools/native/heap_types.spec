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
root time_digits 0x801439D8 TimeDigitRow 6
