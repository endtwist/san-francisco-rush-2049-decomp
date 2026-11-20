# tools/loaders/layouts.spec -- record layouts of the ROM resource formats (pointer-free records).
#
# Input of tools/loaders/gen_layouts.py, which writes game/native/loaders/nl_gen.h: one native struct per
# record with a reader and a writer (big-endian file bytes <-> host fields) and the count of named bytes.
# Records that hold pointers are written by hand next to the loader that resolves them (nl_objs.c ...).
#
#   struct <Name> <size in file bytes>
#     <offset> <kind> <field> [<count>]
#   kinds: u8 s8 u16 s16 u32 s32 f32 chr (bytes of a name; count = length)
# Bytes of a record that no field covers are kept as `pad_<offset>` byte runs (counted as raw, not named).
# Sources: references/*.md, plus the game code that reads the field (named in the loader's header comment).

# ---- level placement (ids 120..138, a WHDR / WOBJ / GTLD / GDAT chunk container) -----------------------
# WOBJ: one model instance (references/tracks-and-roads.md "Placement files")
struct WObj 104
  0   chr  name 16
  16  f32  rot 9
  52  f32  pos 3
  64  u32  w40
  68  u32  w44
  72  u32  w48
  76  s32  w4c
  80  f32  bbox 6
# GDAT: one spatial cell (28 bytes), 5..65 per level
struct GCell 28
  0   s16  a
  2   u16  b
  4   f32  f 4
  20  u16  idx 4

# ---- road and collision (ids 139..157) (references/tracks-and-roads.md "The road and collision file") ---
struct RoadHeader 16
  0   u16  count 6
  12  u32  polylist_bytes
struct RoadSeg 132
  0   f32  origin 3
  12  f32  frame 9
  48  f32  ve 3
  60  f32  vl 3
  72  f32  vr 3
  84  f32  width
  88  f32  w
  92  f32  m0
  96  f32  m1
  100 f32  wl
  104 f32  ml
  108 f32  wr
  112 f32  mr
  116 f32  m0l
  120 f32  m0r
  124 f32  m1l
  128 f32  m1r
struct RoadNode 20
  0   s16  parent
  2   u8   zero
  3   u8   bits
  4   s16  xmin
  6   s16  xmax
  8   s16  zmin
  10  s16  zmax
  12  u16  child 4
struct RoadPoly 24
  0   u16  flags
  2   u16  attr
  4   s16  frame 9
  22  u16  vofs
struct RoadVert 8
  0   s16  x
  2   s16  y
  4   s16  z
  6   u16  frac
struct RoadMover 32
  0   u16  tag
  2   u16  poly
  4   s16  rot 9
  22  u16  vert
  24  s16  pos 3
  30  u16  frac

# ---- font metrics (ids 38..53) ---------------------------------------------------------------------
struct FontHdr 16
  0   u8   b0
  1   u8   mode
  2   u8   b2
  3   u8   b3
  4   u8   b4
  5   u8   b5
  6   u8   fixed_width
  7   u8   space_width
  8   u8   char_gap
  9   u8   monospace
  10  u8   kerning
  11  u8   b11
  12  u8   table_count
  13  u8   b13
  14  u8   b14
  15  u8   b15
# glyph record: the first word is filled at run time with the glyph's image address (0 in the file)
struct FontGlyph 12
  0   u32  image
  4   u8   code
  5   u8   b5
  6   u8   b6
  7   u8   b7
  8   u8   b8
  9   u8   b9
  10  u8   b10
  11  u8   b11

# ---- MusyX data (ids 6..8, 10..21) (references/audio-musyx.md) --------------------------------------
# sample directory entry (id 8)
struct SdirEnt 28
  0   u16  id
  2   u16  refcount
  4   u32  sample_off
  8   u32  cart_addr
  12  u8   base_key
  13  u8   z0d
  14  u16  rate
  16  u32  fmt_len
  20  u32  loop_start
  24  u32  loop_len
# project file (id 6): group header and SFX entry
struct ProjGroupHdr 8
  0   u32  length
  4   u16  id
  6   u16  type
struct ProjSfx 12
  0   u16  id
  2   u16  macro
  4   u8   priority
  5   u8   max_voices
  6   u8   velocity
  7   u8   pan
  8   u8   key
  9   u8   flag
  10  u16  z0a
# macro pool (id 7): object header and 8-byte macro command
struct PoolObjHdr 8
  0   u32  size
  4   u16  id
  6   u16  z06
struct MacroCmd 8
  0   u32  w0
  4   u32  w1
# songs (ids 10..21)
struct SongHdr 24
  0   u32  track_idx
  4   u32  region_idx
  8   u32  chan_map
  12  u32  tempo_table
  16  u32  tempo_raw
  20  u32  z14
struct SongSeg 12
  0   u32  start_tick
  4   u16  u4
  6   u16  u6
  8   s16  region
  10  s16  loop_to
struct SongRegionHdr 12
  0   u32  w0
  4   u32  pitch_off
  8   u32  mod_off

# ---- route (ids 158..182): checkpoint header and the AI path graph (references/ai-drivers.md; game/audio/road_data_load.c) ----
# the 812-byte checkpoint header is read by hand (nl_route): s16 fields, ten 80-byte sections
struct RouteNet 16
  0   u16  point_count
  2   u16  b2
  4   u32  points_file
  8   u8   sections
  9   u8   b9
  10  u8   b10
  11  u8   b11
  12  u32  records_file
struct RouteSection 16
  0   u16  w0
  2   u16  w2
  4   u16  w4
  6   u16  w6
  8   u16  w8
  10  u16  npoints
  12  u32  file_ptr
struct RoutePt6 6
  0   s16  x
  2   s16  y
  4   s16  z
struct RoutePt8 8
  0   s16  x
  2   s16  y
  4   s16  z
  6   u8   speed
  7   u8   type
struct RoutePathHdr 8
  0   u16  count
  2   u16  w2
  4   u32  file_ptr

# ---- Controller Pak saves (references/controller-pak-and-saves.md; game/frontend/fe10_ptpak.c "check / repair") ----
# the 0x810-byte player profile is a run of blocks, each starting with its checksum word (pak_block_checksum of the
# bytes after it); every block below is one of them
struct ProfHead 72
  0   u32  cs_head
  12  u8   version
  13  chr  name 15
  28  u32  cs_opts
  32  u8   opts 21
  56  u32  cs_ctl
  60  u8   ctl 11
  71  u8   mode
struct ProfMode20 20
  0   u32  cs
  4   u8   track
  5   u8   car
  6   u8   colour
  7   u8   view
  8   u8   opts 10
struct ProfMode16 16
  0   u32  cs
  4   u8   track
  5   u8   car
  6   u8   colour
  7   u8   view
  8   u8   opts 8
struct ProfMode12 12
  0   u32  cs
  4   u8   track
  5   u8   car
  6   u8   colour
  7   u8   view
  8   u8   opts 4
struct ProfTrack 96
  0   u32  cs
  4   f32  best 15
  88  s32  mileage
  92  u16  coins
struct ProfStunt 64
  0   u32  cs
  12  s32  points
  60  u16  coins
struct ProfBattle 12
  0   u32  cs
  8   u16  points
struct ProfOther 24
  0   u32  cs
struct ProfCircuit 28
  0   u32  cs
  4   u16  races
  6   u16  first
  8   u16  second
  10  u16  third
struct ProfSession 76
  0   u32  cs
  5   u8   b5
  6   u8   f6
  7   u8   b7
  8   s8   b8
  9   s8   b9
  12  u32  w12
  20  u8   bits 54
struct ProfCar 16
  0   u32  cs
  4   u8   opts 12
# ghost save block header (88 bytes) and the compressed frame data that follows
struct GhostHdr 88
  0   u32  cs
  4   u8   format
  5   u8   loaded
  60  u32  csize
  64  u32  isize
  68  u32  cs_a
  72  u32  cs_b
  76  u32  buffer
  84  u32  count
