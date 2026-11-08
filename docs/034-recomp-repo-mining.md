# 034 — rush-2049-recomp mining (option A)

User decision: our hand-built Swift/Metal app stays the product ("I want to be able to
screw around with the code after we decomp"). The public static recomp
[github.com/n64hub/rush-2049-recomp](https://github.com/n64hub/rush-2049-recomp)
(N64Recomp + N64ModernRuntime + RT64, AI-written, play-tested end-to-end) becomes a
**mining source**, not the shipped product. Cloned to `/tmp/rush-recomp`.

## What we took

### 1. Complete function-boundary map — `SFRush2049-decomp/data/rom_symbols.json`

Parsed from their `syms/rush2049.us.syms.toml`: **2,153 functions with exact sizes**.

| section | vram | functions |
|---|---|---|
| boot | 0x80000400 | 681 |
| main | 0x80086A50 | 1,229 |
| ovl1 (front-end/menus) | 0x8038A400 | 193 |
| ovl2 (battle/stunt HUD+weapons) | 0x8038A400 | 49 |

Every address we've identified independently matches their boundaries — physics chain
(0x800E4B58 → 0x800E3724 → 0x800E2A64 → 0x800D0424), track_geometry_process
0x8009C8F0 (they hook its LOD logic!), menu functions ovl1_func_803A6B50 /
ovl1_func_80399D10. Their named functions are few but dense:

- `inflate_rom` 0x80006814 — raw-deflate stream loader from cart ROM
- `draw_tex_rect` 0x80087110 — **every textured screen rectangle (HUD, menus, fonts)**
- `audio_thread_main` 0x8008AA40 — one MusyX audio frame per scheduler task
- `music_thread_main` 0x800992AC — music commands via queue @ 0x801427A8
- `game_load_overlay` 0x800A11E4 — inflates ovl1/ovl2 to 0x8038A400
- `hud_draw_race_timer` 0x8010761C — runs every race frame

**Correction to our map**: what doc 011 labeled `track_render @ 0x800992AC` is
actually **music_thread_main** (queue at 0x801427A8 confirmed by their analysis).
Our real track pipeline remains: `track_geometry_process` 0x8009C8F0,
`track_render_process` 0x800A377C, plus the functions below.

### 2. ovl2 — the second overlay we didn't know existed

Both overlays inflate to **0x8038A400** from ROM raw-deflate streams
(`overlay_rom_table` @ 0x8002B020):

| module | ROM deflate | inflated size | purpose |
|---|---|---|---|
| main | 0x00B0CB10 | 647,072 B | game code (RAM 0x80086A50+) |
| ovl1 | 0x00B5C534 | 194,128 B | front-end/menus (our frontend_module.bin ✓) |
| ovl2 | 0x00B6FEC4 | 43,888 B | **battle/stunt HUD + weapons** |

ovl2 strings identify it: STNT_FLIP/ROLL/HELI/MULTI/2WHL stunt names, TACHOMETER,
HEALTHBAR, mines/missiles/rockets/shields (WPR_*, WFX_*), battle coins. 49 functions.
Extracted to `SFRush2049-decomp/src/ovl2_battle_hud_module.bin`.

### 3. The track-render pipeline — documented by their draw-distance work

Their `src/draw_distance.cpp` + us.toml hooks are a validated map of exactly the
rendering internals we planned to decompile next (`track_render` workstream):

- **Far plane** — built in `func_8009F058` (projection, once per camera/frame);
  camera +0x3C far, +0x38 near; cull distance @ 0x80151AA0, tested by
  `func_8009DD88` (game sets it below its 2000 sentinel only for split screen).
- **Matrix limit** — 2048-unit test in node matrix builders `func_8009D99C` /
  `func_8009D45C` (s15.16 can't hold ≥2048·16 translations).
- **Depth clamp** — 1600-unit clamp in far-node matrix builder `func_8009D708`
  (node flag 0x400000 = distant flat backdrop boards, e.g. the painted forest
  across Track 1's bay; Track 1's reach is 2115 > 2000 far).
- **LOD cutoff + level choice** — inside `func_8009C8F0` (= our
  track_geometry_process): last-level distance × node scale cutoff at 0x8009CB48;
  level switch distances at 0x8009CBA8 / 0x8009CBCC.
- **Scenery culling** — `func_8009EBC0` (called by func_8009F058 per camera): finds
  the road stretch (box list @ 0x80149B80, 0x68-byte boxes), reads that stretch's
  16-byte record from the per-track table (track index @ 0x8014978C; Track 1's
  table @ 0x8011B898), 128-bit mask over the track's scenery objects
  (count = byte @ 0x8011E748 + track; **Track 1 = 117 — matches our 117 instances**);
  objects whose bit is clear get disable bit 31 in node flags. Byte @ 0x8014061A
  disables everything. Hook-off point: 0x8009EFEC.

### 4. Race-loop intelligence

- Thread 5 (`func_800E7808`) steps the race 60×/s: waits for retrace, reads
  controllers, calls `func_800E6AF8` (the tick).
- Audio thread spin-waits on scheduler task @ 0x8002AFA0 (sched +0x274).
- Sound command pool: 128 × 24 B entries @ 0x80142DD8, allocator func_80091B00.
- GSM 06.10 speech decoder asm islands @ 0x800277D0/0x800278C4/0x80027B44
  (translated to C in their src/gsm_decoder.cpp — a reference implementation).
- Datasyms: `current_song` @ 0x80110240, `dl_head` @ 0x80149438 (draw_tex_rect
  append point), `gfx_tasks_pending` @ 0x8002EB70.

## Where this accelerates us

1. **track_render decomp (next step)** — their analysis gives us the full function
   list, semantics, and ground-truth constants before we disassemble a line.
2. **Race logic decomp** — thread 5 + tick identified; hud_draw_race_timer named.
3. **ovl2 port** — battle/stunt modes now have a module image + function map.
4. **Symbol hygiene** — boundaries for 2,153 functions; our decompiled files can
   adopt consistent names from rom_symbols.json.

## Provenance rule (unchanged)

Their map is *evidence*, not ground truth: every function we ship still gets
validated against RDRAM dumps / emulator behavior as before. Their overlay sizes,
culling tables, and thread analysis already passed that bar here.
