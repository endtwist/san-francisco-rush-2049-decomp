# 050 — M6 content: all tracks, battle arenas and cars extracted (automated)

**Outcome.** The proven T1/T4/ROCKET ZX recipe (docs 017–019, 029–031) is now an
automated, strict pipeline in `tools/content/`, and it has produced every remaining
piece of M6 content in the app's formats plus GLB:

- **Tracks 2, 3, 5, 6** and **Battle 1–8** (`DM1`–`DM8`): mesh JSON + RGBA textures +
  manifest in `Rush2049-Mac/Sources/Resources/<name>_*`, PNG/GLB/report in `assets/tracks/<name>/`.
- **All 13 cars** (race models, `car_00`…`car_12` = the game's car index = `CARn`−1):
  body + 4 wheels placed from the game's own frame display list, paint palette from the
  frame DL; `car_NN_*` in Resources, GLB in `assets/cars/car_NN/`.
- Corrected **T1/T4** replacement sets staged in `assets/tracks/track1|track4/`.

Every texture was compared against Rice texture dumps (by content AND by Rice's own
texture CRC, so a wrong decode of a dumped texture is a `mismatch`, not "no dump");
every mesh was rendered from the player car's pose in its own dump and placed beside
the emulator frame of the same session; every GLB is decoded back and compared with
its mesh JSON triangle by triangle, and its read-back render is pixel-diffed against
the JSON render with the same camera. `tools/content/test.sh`: 207 checks + 25 GLB
pixel diffs, 0 failures (2026-11-07, after the wave-1 review corrections below).

There are **13 cars, not 14** (see Findings 1).

## Results

| asset | ROM id | tris (drawn) | branch-skipped | textures | Rice exact | Rice index-only | no Rice dump | GLB KB |
|---|---|---|---|---|---|---|---|---|
| track2 | TRACK2 | 18562 | 18 | 262 | 249 | 0 | 13 | 2584 |
| track3 | TRACK3 | 17734 | 36 | 214 | 183 | 10 | 21 | 2428 |
| track5 | TRACK5 | 20200 | 158 | 214 | 195 | 2 | 17 | 2699 |
| track6 | TRACK6 | 36346 | 700 | 251 | 225 | 0 | 26 | 4571 |
| battle1 | DM1 | 885 | 0 | 20 | 20 | 0 | 0 | 138 |
| battle2 | DM2 | 576 | 0 | 24 | 24 | 0 | 0 | 110 |
| battle3 | DM3 | 1168 | 0 | 31 | 30 | 0 | 1 | 200 |
| battle4 | DM4 | 1011 | 0 | 25 | 24 | 0 | 1 | 163 |
| battle5 | DM5 | 993 | 0 | 75 | 71 | 0 | 4 | 256 |
| battle6 | DM6 | 976 | 0 | 45 | 44 | 0 | 1 | 201 |
| battle7 | DM7 | 1049 | 0 | 51 | 47 | 0 | 4 | 228 |
| battle8 | DM8 | 1022 | 0 | 32 | 32 | 0 | 0 | 172 |

Battle arenas together: 303 textures (20+24+31+25+75+45+51+32), 292 Rice-exact,
11 not dumped by Rice. Mismatches: 0 everywhere (the `mismatch` verdict exists since
the review fix; see "Corrections").

| asset | car | body tris | total tris | textures | Rice exact | wheel centres (car units, 1/16 ft) | GLB KB |
|---|---|---|---|---|---|---|---|
| car_00 | FORMULA 1 | 181 | 357 | 21 | 21/21 | (±44, 8.02, 62.8) / (±44, 8, -62.8) | 66 |
| car_01 | 8-BALL | 168 | 344 | 26 | 26/26 | (±44, 8.03, 62.8) / (±44, 8, -62.8) | 73 |
| car_02 | ROCKET ZX | 195 | 371 | 20 | 20/20 | (±44, 7.74, 62.8) / (±44, 7.75, -62.8) | 70 |
| car_03 | MAGNUM | 167 | 343 | 24 | 24/24 | (±44, 8.02, 62.8) / (±44, 8, -62.8) | 73 |
| car_04 | SUPER GT | 172 | 348 | 26 | 26/26 | (±44, 8.02, 62.8) / (±44, 8, -62.8) | 73 |
| car_05 | BRUISER | 172 | 348 | 25 | 25/25 | (±44, 7.42, 70.8) / (±44, 8.53, -54.8) | 72 |
| car_06 | LOCUST LX | 166 | 342 | 21 | 21/21 | (±44, 7.74, 62.8) / (±44, 7.75, -62.8) | 67 |
| car_07 | GX-2 | 158 | 334 | 21 | 21/21 | (±44, 8.02, 62.8) / (±44, 8, -62.8) | 66 |
| car_08 | MINI XS | 156 | 332 | 21 | 21/21 | (±40, 8.25, 48) / (±40, 7.36, -62.8) | 65 |
| car_09 | VENOM | 168 | 344 | 25 | 25/25 | (±52, 7.86, 76) / (±52, 8.13, -70.8) | 70 |
| car_10 | CRUSHER | 273 | 449 | 15 | 15/15 | (±48, 8.09, 88) / (±60, 7.92, -89.6) | 71 |
| car_11 | EURO LX | 274 | 450 | 7 | 7/7 | (±44, 8.63, 54.8) / (±44, 7.48, -70.8) | 63 |
| car_12 | PANTHER | 176 | 352 | 16 | 16/16 | (±44, 7.74, 62.8) / (±44, 7.75, -62.8) | 61 |

"Rice exact" = the decoded texture is pixel-identical to a Rice dump: CI textures on RGB
of index→palette (Rice's BMP has no alpha; alpha is additionally compared against
`ci_by_png/*_ciByRGBA.png` where Rice wrote one — 0 alpha differences; the manifest's
`rice_alpha` says per texture whether alpha was compared), non-CI on RGBA. "index-only" =
the same index image (up to Rice's merging of equal palette entries) under a different,
runtime-dimmed palette (Finding 9). "no Rice dump" = **no Rice dump has this texture's
CRC**, i.e. Rice never saw these RDRAM bytes; these textures are decoded by the same rules
but are **not validated** — a wrong decode of one of them would also read "no Rice dump".
A wrong decode of a texture Rice DID dump reads `mismatch` (Finding 12). Rice sources:
the user's archive (`~/Library/Application Support/Mupen64plus/texture_dump/Rush 2049`,
4,655 CI dumps) plus this agent's private same-session dumps (one ~14 s race per track
and arena incl. DM7/DM8, `HOME` redirected to `/tmp/m64-content/home`). Cars: 268/268
textures exact.

Validation artifacts (per asset): `assets/tracks/<n>/validation/{emulator.png,
render_player_view.png, emulator_vs_render.png, render_top.png, glb_readback.png,
glb_vs_json_diff.png, camera.json}`, `assets/cars/car_NN/validation/{render_vs_emulator.png,
glb_readback.png, glb_vs_json_diff.png}` (diff image = JSON render | GLB render | |diff|×16;
numbers in `tools/content/fixtures/glb_compare_last.json`),
`report.json` (section addresses, census, Rice verdict per texture in the manifest).

## The pipeline (tools/content)

| step | tool | notes |
|---|---|---|
| capture | `capture.py` (+ `emu.py`, `emu/` sources) | private mupen64plus copy in `/tmp/m64-content`; screen index 0x801613AC drives navigation; track/car chosen by poking the game's own selection variables (below) |
| locate | `locate.py` | placement table found by its header, catalog = the OBHD run its names resolve into |
| geometry | `f3dex2.py`, `track_mesh.py` | strict walker; unknown opcode → `UnknownCommand` |
| textures | `textures.py` | every parameter from the texture program's GBI commands |
| cars | `framedl.py`, `car_extract.py` | per-frame DL interpreter (matrix stack, TLUT, texture state) |
| export | `track_export.py`, `car_export.py`, `glb.py` | unique resource basenames (SwiftPM flattens dirs) |
| validate | `validate_render.py`, `validate_car.py`, `glb_readback.py`, `glb_compare.py`, `rice_compare.py`, `test.sh` | renders need `/opt/homebrew/bin/python3.13` (numpy+PIL) |
| recipe | `extract_all.sh capture|export|validate [name]` | all 12 tracks/arenas incl. DM7/DM8 (BATTLE-mode route) + 13 cars |
| all | `extract_all.sh capture|export|validate` | |

### Selection variables (found by diffing dumps, used by capture.py)
- Track index (0–5 TRACK 1–6, 6–13 BATTLE 1–8, 14+ STUNT; confirmed by the on-screen
  label after each poke): u32 `0x803BA84C`, `0x803BAC78`, `0x803BAC90`; u8 `0x8013A074`,
  `0x801427A0`, `0x8014978C`. Poking all six at SELECT TRACK loads locked tracks.
- Car index (CARn−1): u8 `0x8013A075`, `0x803B9FD0`; u16 `0x803BA018`.
- BATTLE mode unlock: activity byte `0x803B4679 + 7*progress + 6` (`0x803B4686`,
  progress `0x8014A108`=1; from gamecore/frontend/fe_mode_select.c); selection
  `0x803B469C`=6. Screen ids: SELECT MODE 0x03, battle SELECT TRACK 0x14, SELECT TRACK
  0x15, SELECT CAR 0x3C, race 0x66, battle race 0x17.

## Findings

1. **The "car dumps" `/tmp/m64ctl/cars/car_00..13.bin` are track-select dumps.** All 14
   have screen index 0x15 (SELECT TRACK) and contain the `TRK_*` icon catalog, no car
   part table (`car_dump.sh` presses one A too few). The game has 13 cars: ids `CAR1`–`CAR13`
   (0x8011F9F4) and 13 names (0x8011FA5C) follow each other; poking car index 13 hangs the game.
   CAR1 FORMULA 1, CAR2 8-BALL, CAR3 ROCKET ZX, CAR4 MAGNUM, CAR5 SUPER GT, CAR6 BRUISER,
   CAR7 LOCUST LX, CAR8 GX-2, CAR9 MINI XS, CAR10 VENOM, CAR11 CRUSHER, CAR12 EURO LX,
   CAR13 PANTHER. Fresh per-car race dumps were captured instead.

2. **Placement table header.** Every track's instance table is preceded by
   `u32 ptr, u32 4, u32 1, u32 (hdr+0x20), char name[16]` with the ROM track id
   (`TRACK1`…`TRACK6`, `DM1`…`DM8`; the id string list sits around 0x80122550 — DM1 at 0x8012255C in the track2 dump). On T1 that is 0x80345B40.
   "Longest OBHD run" (the doc-025 scan) picks the weapon/FX catalog on battle arenas and
   breaks on 13-char names (`TRACK2WATER01` overlays the format word), so the locator now
   goes header → instance names → catalog. OBHD LOD records are 16 B from +0x1C
   (switch distance, cmds, pool, flags); e.g. CAR3FRAME1 LOD1 at 600.0.

3. **Legacy meshes dropped instances.** The old builders filtered OBHD streams to
   `0x80200000 < cmds < 0x80340000`; T1 lost TRACK1L54086/54089/54132/54144/54145 (1,099
   tris, incl. a 916-ft-radius piece next to the start line), T4 lost 3 (452 tris). The
   new pipeline reproduces every legacy triangle exactly (test.sh) and adds these.

4. **`DE01` is a G_DL branch, not a UV-scroll hook (doc 039).** In track streams every
   `DE01` jumps a few commands forward inside the same stream; standard F3DEX2 never
   executes the block in between. T1: 29 blocks / 462 tris (overhead trolley wires,
   render mode C8112230); T6: 700 tris (road-edge markers). The value is static across
   T1 dumps 15 s apart (not patched per frame) and no frame-DL call targets a skipped
   block. Meshes now follow the branch; skipped geometry is kept in
   `<name>_branch_skipped.json` (not validated as visible either way — open item).

5. **Texture decoding from GBI semantics replaces the v2f heuristics (doc 029).**
   Render tile 0's F5 gives fmt/size/line/tmem/palette/wrap, F2 gives w×h, LOADBLOCK
   `dxt==0` means odd rows are stored pre-interleaved (swap 32-bit halves of each
   64-bit word; NO extra unswap4), 32-bit tiles use `line*16` bytes per row, TLUT type
   from the trailing E3 (G_MDSFT_TEXTLUT), TLUT banks modelled at TMEM 256+16·pal (the
   car wheel program loads two banks). Result on the legacy T1 dump: **274/278 mesh
   textures pixel-identical to Rice**; the app's current v2f track1 set matches Rice for
   only **52/296** (CI8 textures read as CI4, unswap4 scrambles 4-texel groups; e.g.
   802A0A98 is CI8 64×32, not CI4 128×16 — see
   `assets/tracks/track1/validation/legacy_v2f_vs_gbi_vs_rice.png`). The 16 "palette-less"
   textures doc 029 skipped are RGBA32/IA8/I4 and decode exactly too.

6. **World coordinates are left-handed.** Rendering raw (x, y, z) with a right-handed
   camera gives a mirror image of the emulator (track2: "COMMUNITY HEALTH" reversed).
   Negating one axis fixes it (the app's (x, z, y) mapping already does; its meta label
   "z south" is wrong — z is north). GLBs negate z (tracks) / x (cars) and reverse
   winding. The old `rocket_zx.glb` did not, which is why its "2049" decal needed the
   u→−u hack (doc 030/031); the new car GLBs read correctly with authored UVs.

7. **Car race model = CAR<n>FRAME1 + 4 × WHEELWHEEL1_LOD.** In the frame DL the car is:
   paint TLUT load (FD10 + F0; ROCKET ZX 0x80384C60) → `DE CAR<n>FRAME1` →
   texgen setup → `DE CAR<n>SHEEN` → 4 × (`DA` push-mul wheel matrix, texture program
   call, `DE WHEELWHEEL1_LOD`). Wheel matrices are pushed on top of the body matrix, so
   inv(body)·wheel is the exact placement in car units (ROCKET ZX: (±44, ≈7.7, ±62.8);
   other cars differ, table above). The legacy car_mesh.json's hand-placed discs and
   blob shadow are not needed. **SHEEN is not a "mirrored half" (doc 019)**: same bbox
   as FRAME1, drawn with G_TEXTURE_GEN, its vertex "colours" are normals → exported to
   `parts.json`, not the solid mesh (doc 030 already saw it as a "dark shell").
   CAR<n>HOOD is not drawn in race frames observed → `parts.json`. Car textures have
   no LOADTLUT of their own; the decoder takes the frame DL's TLUT.

8. **Player heading comes from the orientation matrix, not velocity.** Car struct
   +0x2EC `M[9]`: row 2 is the nose (verified: velLocal (0,0,33.5) ↔ velWorld
   (−33.5,0,0) on track2). Track 5's car was rolling backwards; a velocity heading
   rendered the wrong street.

9. **Runtime palette dimming.** All "index-only" Rice verdicts (now T3: 10, T5: 2) have
   the identical index image with every palette entry ≈0.82× darker in the Rice dump:
   palettes are rewritten at runtime. Exported palettes are the dump's. Rice merges
   palette entries that become equal after dimming (entries one 5-bit step apart, and
   once two steps in one channel), so its BMP index image is our index image up to that
   merge (the comparator checks Rice index = f(our index) and Rice colour ≈ k·our colour
   per channel, within 12 levels). The earlier DM4/DM7 index-only verdicts became exact
   once same-session Rice dumps of DM7/DM8 existed.

10. **BATTLE 7/8 hang when started from SINGLE RACE**; they load in real BATTLE mode
    (recipe above; race screen id 0x17). DM1–DM6 load from either.

11. Frame-DL roots: projection load `DA380007` at 0x80062488 and 0x80073E48 in every
    race dump; object draws are `01 bbox VTX, 03 G_CULLDL, DE object`.

12. **Rice's texture CRC is reproducible, so "never dumped" can be told from "decoded
    wrong".** `rice_compare.rice_crc` is Rice's `CalculateRDRAMCRC` C loop (the path used
    when `DumpTexturesToFiles=1`): over the texture rows at `src + tmem·8`, pitch
    `line·8` (`line·16` for 32-bit), bytes/line `((w<<size)+1)/2`, u32 words read
    host-endian from mupen's word-swapped RDRAM. It reproduces the CRC in the file name
    of the content-matched dump for 1387 of 1412 exact textures (all assets). The 25
    others matched a dump of a *different copy* of the same image (e.g. track2/track6/
    battle5 hold the same picture once stored `dxt==0` pre-interleaved and once plain,
    which changes the raw bytes and so the CRC). Verdict without a content match: Rice
    dump with our CRC/fmt/size/dims → `mismatch` (or index-only if the index image is the
    same up to merging); none → "no Rice dump".

13. **Some battle textures are animated in RDRAM.** Re-capturing DM8 through
    `extract_all.sh` gave the same mesh but 6 textures with different texels (RGBA32
    8023CAF8, CI8 8023D330/8023D588, IA8 8023DA60/DAA8/DAF0): the game rewrites those
    images at runtime. Both frames' decodes are Rice-exact against their own sessions.
    The export is the frame-480 snapshot of the original capture.

## Corrections after the wave-1 review (docs/051 "content")
- **GLB read-back numbers.** The earlier "cars 0 px different, tracks < 0.4 %" was never
  computed (glb_readback.py only rendered). Now: `test_content.py t_glb_geometry` decodes
  every GLB (stdlib) and compares it with its mesh JSON triangle by triangle — positions
  (scale, mirror, reversed winding), UVs, colours, material→texture, sampler wrap vs
  cms/cmt, embedded PNG vs the app .rgba — 25/25 identical up to float32 rounding; the
  test proves it can fail by rewriting a GLB with the wrong mirror and with swapped U/V
  wrap modes. `glb_compare.py` (run by test.sh) pixel-diffs the GLB read-back render
  against the JSON render with the SAME camera (track: validation/camera.json; car:
  validate_car's 3/4 view; near plane scaled with the geometry). Measured: cars 0.0000 %
  of pixels; battles ≤ 0.0026 % (≤ 0.0013 % by > 4 levels); T5 0.0101 % / 0.0042 %;
  T6 0.0267 % / 0.0179 %; **T2 1.4320 % / 0.2611 %; T3 2.7780 % / 0.7721 %** (the
  reviewer's T2/T3 figures). These are the scenes' sensitivity to float32 rounding, not
  GLB defects: rendering the JSON mesh with its positions/colours/UVs rounded through
  float32 the way the GLB stores them differs from the plain JSON render by T2 1.3874 % /
  0.2715 %, T3 2.5420 % / 0.6605 % (z-fighting decals, UVs on texel boundaries). Pass
  rule: > 4-level diff ≤ 1 % and ≤ 2 × that float32 floor + 0.05 %. Mutation check: a
  car GLB written with swapped wrap modes → 0.2266 % and `BAD`.
- **"None mismatches" could not be shown.** The old comparator only looked a texture up
  by content, so a wrong decode and a never-dumped texture both read "none", and CI
  alpha was never compared. Fixed as described in Finding 12 and the "Rice exact"
  definition; test_content.py re-runs the comparison for every export from its dump and
  requires 0 `mismatch`, verdicts equal to the manifests, CRC reproduction ≥ 97 %, and
  that a copy of every CRC-backed exact texture with two rows swapped is caught as
  `mismatch` (1211/1211). Mutation check: disabling the decoder's `dxt==0` odd-row swap
  turns T2 into 183 mismatches (previously those would have read "none"). Remaining
  "no Rice dump" textures (T2 13, T3 21, T5 17, T6 26, battles 11; staged T1 4, T4 25)
  are **unvalidated**. The staged T1/T4 sets were re-exported with the CRC comparator
  (0 mismatch; mesh/texture/GLB bytes unchanged). CI alpha is compared only where Rice
  wrote a `ciByRGBA` dump; one T4 texture (802A20A8) differs there in palette entry 0's
  alpha bit because RDRAM holds two copies of that palette (0x80282270: 0x6319,
  0x80368548: 0x6318) and Rice's RGBA dump came from the other copy — recorded as
  `rice_alpha: differs`, not a mismatch (Rice's palette CRC does not separate them).
- **Battle Rice total.** It was 277/303, not 277/304; with DM7/DM8 Rice sessions it is now
  292/303.
- **Recipe covered only DM1–DM6.** `extract_all.sh` now includes DM7/DM8 via the
  BATTLE-mode route (`capture.py battle <idx> <name> [--rice]`), and takes an optional
  asset name. Verified by running `CONTENT_DUMPS=/tmp/m64-content/repro/dumps
  ./extract_all.sh capture battle7` and `... battle8`: both dumps (+ Rice sessions) were
  produced unattended; the re-extracted meshes equal the exports (1049 / 1022 tris), DM7
  textures are identical, DM8 differs only in the animated textures (Finding 13).
- **G_QUAD (0x07) was decoded wrongly** as (b1,b2,b3)+(b1,b3,b4). In F3DEX2 gbi.h
  `gSP1Quadrangle` packs the second triangle (v0,v2,v3) into w1 bits 0-23 with the
  G_TRI2 layout, so it is (b1,b2,b3)+(b5,b6,b7). Fixed; a synthetic stream encoded with
  the gbi.h macro (flag 0 and 1) is in the test and fails with the old decode. No 0x07
  occurs in any census, so no export changed. (The decomp tree has no gbi.h quad macro to
  cite; the encoding is the libultra F3DEX_GBI_2 one.)

## Constraints / gotchas
- New resource basenames are unique (`track2_tex_<KEY>.rgba`, `track2_textures.json`)
  because SwiftPM `.process` flattens directories; the Renderer still asks for
  `textures.json` — integration must load `<name>_textures.json` (and `car_NN_*` for cars).
- Mesh JSON keeps the legacy app schema (`meta/instances/triangles`, `p/c/uv/tex`);
  manifests add `fmt,bits,src,dxt,cms,cmt,tlut,sha1,rice,rice_alpha` (extra keys are ignored by the app).
  `cms/cmt` (0 wrap, 1 mirror, 2 clamp) are the tile wrap modes — doc 031's lesson, now data.
- Props held in shared catalogs (coins, cones, meters, flags, F1FLAG start gantry, windmills,
  GONDOLA/TRAIN objects) are NOT merged; `report.json: unplaced_instances` lists them.
- `untextured_tris` (drawn before any texture bind) are dropped as in the legacy builders.
- Emulator use: one instance, private dir `/tmp/m64-content`, Rice dumps kept private via
  `HOME`; `/tmp/m64ctl` was only read.

## Open items
1. Car-select showcase models (cylinder tires etc., doc 030): needs the car-select frame
   DL for part placement; not done.
2. Shared-catalog props/animated objects per track (unplaced_instances; PTHD paths, doc 017).
3. Whether branch-skipped blocks are ever drawn (try an emulator frame next to T6's road
   markers / T1's trolley wires, or a G_DL trace).
4. Sky (`SKYSKY`) is drawn by the frame DL, not placed — not in the track meshes.
5. Stunt arenas (`STUNT1`–`STUNT4`, track index 14+) and `OBSTACLE1` were not captured.
6. App integration: load the new meshes/manifests, swap in the staged T1/T4 sets, and
   replace car_mesh.json with car_NN (wheels+body; drop SHEEN from the solid pass).
