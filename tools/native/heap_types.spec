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

# ---- lane r1-B1 (round 1, batch B1: game/audio/musyx). Tables the code indexes at run time that the state map holds as one element
# (only the bytes some session touched have members). Struct and member names are the decomp record names of
# game/audio/musyx/native_record_fields.tsv (ResourceRange, ResourceEntry) where there is one; the rest are proposals for the naming lane.
#   curve table: 2048 entries {payload, id, references} sorted by id (0x80038610 .. 0x8003C610), count at 0x80038608
struct CurveEntry 8
  payload     0  u32
  id          4  u16
  references  6  u16
root curve_table 0x80038610 CurveEntry 2048
#   macro range index: 512 {count, first} pairs selected by id >> 6 (0x8003DA28 .. 0x8003E228)
struct ResourceRange 4
  count 0 u16
  first 2 u16
root macro_ranges 0x8003DA28 ResourceRange 512
#   MIDI controller state: 134 bytes per channel, 16 channels per set and 8 sets (0x80050D00 .. 0x80055000), then the default set (set 255)
#   with 32 channels (0x80055000 .. 0x800560C0): one table of 160 channels, set s channel c at s * 16 + c, the default set at 128 + c.
#   Last note per channel: 16 bytes per set (0x80050C60 .. 0x80050CE0), the default set 32 bytes (0x80050CE0 .. 0x80050D00): one table of 160 bytes
struct MidiChannelControls 134
  ctrl 0 u8[134]
root midi_ctrl_channels 0x80050D00 MidiChannelControls 160
array midi_last_note 0x80050C60 u8 160
#   volume gain curve of hw_volume_calc: 129 floats (0x8002CA40 .. 0x8002CC44) read from the game's data
array hw_gain_curve 0x8002CA40 f32 129
#   audio voices: the voice block of hw_voices_alloc (32 voices of 104 bytes, 3328 bytes, allocated at 0x801A8540 in every session).
#   Members are those of the heap record heap_8010FC80_3328 (same names) plus the bytes hwBreak, hwSetVolume, hw_voice_reset and
#   hw_voices_alloc touch (decomp record AudioState: fields18, value40 .. value46, bit_index, changed).
struct AudioState 104
  active         0  u8
  held           1  u8
  flags          2  u16
  rate           4  u16
  position       8  f64
  current       16  u32
  position14    20  u32
  fields18      24  u16[4]
  initial_count 32  u16
  decay_count   34  u16
  sustain       36  f32
  release_count 40  u16
  unk_2c        44  u32
  length        48  u32
  loop_start    52  u32
  loop_length   56  u32
  stop_loop     60  u32
  value40       64  u16
  value42       66  u16
  value44       68  u16
  value46       70  u16
  count         72  u16
  value         76  f32
  step          80  u32
  scale         84  f32
  saved_value   88  f32
  env_state     92  u8
  format        93  u8
  bit_index     96  u8
  changed       97  u8
root audio_voices 0x801A8540 AudioState 32
#   node pools of hw_codebook_cache_init (96 nodes of 20 bytes at 0x801ADB00) and hw_sample_cache_init (256 nodes of 24 bytes at
#   0x802142E0): the heap records of the nodes (heap_8010FC80_1920, heap_8010FC80_6144) as arrays; the previous link of a codebook node is a pointer
root audio_buffer_nodes 0x801ADB00 heap_8010FC80_1920 96 20
ptrfield heap_8010FC80_1920 4 heap_8010FC80_1920
root audio_cache_nodes 0x802142E0 heap_8010FC80_6144 256 24
#   sample directory: the 28-byte records of the loaded sdir (0x801A5380, 195 records and the terminator whose identifier is 0xFFFF), decomp
#   records SampleRecord and SamplePayload (the payload starts at +12)
struct SampleRecord 28
  identifier       0  u16
  references       2  u16
  offset           4  u32
  data             8  u32
  frequency       12  u32
  payload_offset  16  u32
  payload_data    20  u32
  looplength      24  u32
root sample_records 0x801A5380 SampleRecord 196
#   SFX group descriptors of the three groups the sessions register (12 bytes each: 74, 13 and 10 entries)
struct FxDescriptor 12
  key        0  u16
  unk_2                    2     u16
  flags      8  u8
  parameter  9  u8
root fx_descriptors_801A1B38 0x801A1B38 FxDescriptor 74
root fx_descriptors_801A1F18 0x801A1F18 FxDescriptor 13
root fx_descriptors_801A2014 0x801A2014 FxDescriptor 17
#   sequence engine: the note pool (256 nodes of 24 bytes, decomp record SequenceNode) and the 8 sequence contexts (4088 bytes each,
#   decomp record SequenceContext: the members the sequence functions of batch B1 use, named as in the state map where there is one)
struct SequenceNode 24
  next      0  ptr SequenceNode
  previous  4  ptr SequenceNode
  identifier 8 u32
root seq_nodes 0x800426B0 SequenceNode 256
ptrfield seq_80043EB0_t 0 SequenceNode
struct SequenceContext 4088
  identifier     0      u32
  bank_b                   136   u32
  enabled                  272   u32
  second114                276   u32
  half120      288      u32
  rate124      292      u32
  streams_vj_streams       296   u32
  raw_12C                  300   u32[3]
  channels528_vj_channels528 1320  u8
  tracks_3_vj_tracks       1384  u32[4]
  raw_578                  1400  u32[2]
  timingStartF68 3944   u32
  currentF6C   3948     u32
  lowF70       3952     u32
  highF74      3956     u32
  note_head    3960     ptr SequenceNode
  note_tail    3964     ptr SequenceNode
  programs_vj_programs     3968  u32
  activeFC0    4032     u8
  inactiveFC1  4033     u8
  channelFC4   4036     u8
  state                    4037  u8
  valueFE0                 4064  u8
  firstFE4                 4068  u32
  secondFE8                4072  u32
  valueFEC                 4076  u16
  flags        4078     u8
  pendingFF0   4080     u32
  pending_FF4              4084  u8
root seq_contexts 0x80043EB8 SequenceContext 8
ptrfield seq_t 8 SequenceContext
global unk_8004F808 0x8004F808 u32
#   synth voices: 32 voices of 416 bytes (0x8004BEB8 .. 0x8004F2B8), decomp record VoiceState. Members: the ones the voice input functions
#   of batch B1 use (inpInit sets the first 9 of the control inputs: ControlInput = 4 sources of {controller, combine, scale} and a count at
#   +16, 18 bytes each from +196; only source 0 is written), named as in the state map where there is one
struct VoiceState 416
  command00                0     u32
  current04                4     u32
  saved08                  8     u32
  saved0C                  12    u32
  # r1-U5: sources 1..3 of the nine control inputs (synth_input_select appends up to four sources; B1 named source 0)
  input0_controller_1 200 u8
  input0_combine_1 201 u8
  input0_scale_1 202 u16
  input0_controller_2 204 u8
  input0_combine_2 205 u8
  input0_scale_2 206 u16
  input0_controller_3 208 u8
  input0_combine_3 209 u8
  input0_scale_3 210 u16
  input1_controller_1 218 u8
  input1_combine_1 219 u8
  input1_scale_1 220 u16
  input1_controller_2 222 u8
  input1_combine_2 223 u8
  input1_scale_2 224 u16
  input1_controller_3 226 u8
  input1_combine_3 227 u8
  input1_scale_3 228 u16
  input2_controller_1 236 u8
  input2_combine_1 237 u8
  input2_scale_1 238 u16
  input2_controller_2 240 u8
  input2_combine_2 241 u8
  input2_scale_2 242 u16
  input2_controller_3 244 u8
  input2_combine_3 245 u8
  input2_scale_3 246 u16
  input3_controller_1 254 u8
  input3_combine_1 255 u8
  input3_scale_1 256 u16
  input3_controller_2 258 u8
  input3_combine_2 259 u8
  input3_scale_2 260 u16
  input3_controller_3 262 u8
  input3_combine_3 263 u8
  input3_scale_3 264 u16
  input4_controller_1 272 u8
  input4_combine_1 273 u8
  input4_scale_1 274 u16
  input4_controller_2 276 u8
  input4_combine_2 277 u8
  input4_scale_2 278 u16
  input4_controller_3 280 u8
  input4_combine_3 281 u8
  input4_scale_3 282 u16
  input5_controller_1 290 u8
  input5_combine_1 291 u8
  input5_scale_1 292 u16
  input5_controller_2 294 u8
  input5_combine_2 295 u8
  input5_scale_2 296 u16
  input5_controller_3 298 u8
  input5_combine_3 299 u8
  input5_scale_3 300 u16
  input6_controller_1 308 u8
  input6_combine_1 309 u8
  input6_scale_1 310 u16
  input6_controller_2 312 u8
  input6_combine_2 313 u8
  input6_scale_2 314 u16
  input6_controller_3 316 u8
  input6_combine_3 317 u8
  input6_scale_3 318 u16
  input7_controller_1 326 u8
  input7_combine_1 327 u8
  input7_scale_1 328 u16
  input7_controller_2 330 u8
  input7_combine_2 331 u8
  input7_scale_2 332 u16
  input7_controller_3 334 u8
  input7_combine_3 335 u8
  input7_scale_3 336 u16
  input8_controller_1 344 u8
  input8_combine_1 345 u8
  input8_scale_1 346 u16
  input8_controller_2 348 u8
  input8_combine_2 349 u8
  input8_scale_2 350 u16
  input8_controller_3 352 u8
  input8_combine_3 353 u8
  input8_scale_3 354 u16
  trap1C                   28    u32
  trap20                   32    u32
  originalVolume34         52    u32
  panDelta3C               60    u32
  sample5C                 92    u32
  time90                   144   u32
  next_identifier          16    u32
  parent_identifier        20    u32
  entry18                  24    u32
  flags          36  u32
  age28                    40    u32
  ageSpeed2C               44    u16
  channel2E                46    u8
  volume_curve             47    u8
  volume30                 48    u32
  panning38                56    u32
  words40                  64    u32[2]
  pitch_step_reload_48_    72    u8
  status49                 73    u8
  channel        74  u8
  set            75  u8
  external4C               76    u8
  base_key                 78    u16
  key                      80    u16
  volume52                 82    u8
  panning53                83    u8
  channel54                84    u8
  channel55                85    u8
  section56                86    u8
  identifier     96  u32
  macro64                  100   u16
  loop68                   104   u16
  bend_range_down          106   u8
  bend_range_up            107   u8
  vibrato_phase            108   u32
  vibrato_period           112   u32
  vibrato_value            116   u32
  vibrato_depth_keys       120   u8
  vibrato_depth_cents      121   u8
  pitch_step_delta         124   u32
  volume_target            136   u32
  glide                    140   u32
  pitch                    148   u32
  state98                  152   u8
  depth99                  153   u8
  flag9A                   154   u8
  deadline9C               156   u32
  pan_ramp_time            168   u32
  pan_target               172   u32
  pitch_step_count         176   u8
  volume_ramp_time         180   u32
  pitch_bend               184   u16
  allocationBA             186   u16
  activeBD                 189   u8
  groupBE                  190   u8
  groupBF                  191   u8
  cents                    192   s8
  original_key             193   u8
  output_level             194   u8
  output_level_lo          195   u8
  input0_controller 196 u8
  input0_combine 197 u8
  input0_scale 198 u16
  input0_count 212 u8
  input1_controller 214 u8
  input1_combine 215 u8
  input1_scale 216 u16
  input1_count 230 u8
  input2_controller 232 u8
  input2_combine 233 u8
  input2_scale 234 u16
  input2_count 248 u8
  input3_controller 250 u8
  input3_combine 251 u8
  input3_scale 252 u16
  input3_count 266 u8
  input4_controller 268 u8
  input4_combine 269 u8
  input4_scale 270 u16
  input4_count 284 u8
  input5_controller 286 u8
  input5_combine 287 u8
  input5_scale 288 u16
  input5_count 302 u8
  input6_controller 304 u8
  input6_combine 305 u8
  input6_scale 306 u16
  input6_count 320 u8
  input7_controller 322 u8
  input7_combine 323 u8
  input7_scale 324 u16
  input7_count 338 u8
  input8_controller 340 u8
  input8_combine 341 u8
  input8_scale 342 u16
  input8_count 356 u8
  lfo_vj_phase             360   u32
  lfo_vj_period_16C        364   u32
  lfo170        368  s16
  lfo_1_period             376   u32
  lfo17C        380  s16
root synth_voice_table 0x8004BEB8 VoiceState 32

# ---- lane r1-U5-pointers-audio-core
#   a SoundMacro command: two big-endian words (the loader's words, as host u32 here). The per-opcode views (which bytes mean what) are
#   bit lanes of the two words, written out in each synth_mcmd_* function; the stream is an array of these 8-byte commands
#   (VoiceState.current04 walks it).
struct MacroCommand 8
  word0 0 u32
  word1 4 u32
#   semitone ratio table of synth_mcmd_set_pitch: 13 u16 entries (0x8002D460 .. 0x8002D47A), table[i] ~ 4096 * 2^(i / 12), read from the game's data
array synth_pitch_ratio 0x8002D460 u16 13
