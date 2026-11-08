# 053 — Stunt arenas 1–4 and the obstacle course extracted

**Outcome.** `STUNT1`–`STUNT4` and `OBSTACLE1` are exported in the docs/050 app
formats plus GLB, from race-resident RDRAM dumps captured with a private emulator
copy, and validated three ways. `tools/content_stunt/test.sh` passes: 102 checks
+ 5 GLB pixel diffs + ROM provenance, 0 failures (2026-11-07).

1. **Textures vs Rice.** Every texture was compared pixel for pixel with Rice dumps
   from this agent's own same-session dumps, CRC-backed. 160 are exact, 7 are
   exact on the visible crop, 1 was never dumped, and 0 contradict a Rice dump.
2. **Render vs emulator.** Each mesh was rendered with **the game's own camera
   matrices** from the frame display list of the dump, then pixel-diffed against
   the emulator screenshot of the same frame. The diff uses a metric, an alignment
   scan and three controls.
3. **GLB vs JSON.** Each GLB was decoded back triangle by triangle, and its
   read-back render was pixel-diffed against the JSON render.

Each exported vertex record and texel block was also found in the arena's inflated
ROM stream.

| asset | ROM id | ROM stream | tris | SHADE tris | instances | textures | Rice exact / crop / none | GLB KB |
|---|---|---|---|---|---|---|---|---|
| stunt1 | STUNT1 | 0x812BE0 | 3172 | 1 | 45 | 26 | 21 / 5 / 0 | 411 |
| stunt2 | STUNT2 | 0x823B10 | 3446 | 0 | 49 | 26 | 26 / 0 / 0 | 435 |
| stunt3 | STUNT3 | 0x833840 | 3412 | 0 | 57 | 25 | 25 / 0 / 0 | 443 |
| stunt4 | STUNT4 | 0x84B5B0 | 4035 | 2 | 49 | 39 | 36 / 2 / 1 | 533 |
| obstacle1 | OBSTACLE1 | 0x864F40 | 11769 | 134 | 25 | 52 | 52 / 0 / 0 | 1421 |

Render vs emulator. Pixels are 640×480, minus the HUD and player-car mask. mae is
the mean |diff| over RGB in 0–255. p32 is the share of pixels within 32 levels.
ncc is the normalized cross-correlation of gradient magnitudes:

| asset | mae / p32 / ncc | shift 16 px | camera yawed 2° | another arena's camera | best shift (scan ±12 px) |
|---|---|---|---|---|---|
| stunt1 | 10.9 / 84.6 % / 0.580 | 14.3 / 0.468 | 13.4 / 0.471 | 42.1 / −0.008 | (0, −2) |
| stunt2 | 13.8 / 77.2 % / 0.482 | 15.9 / 0.401 | 16.6 / 0.419 | 62.9 / 0.295 | (0, −2) |
| stunt3 | 12.2 / 91.6 % / 0.360 | 15.1 / 0.243 | 16.0 / 0.261 | 27.7 / 0.003 | (0, −2) |
| stunt4 | 5.6 / 96.4 % / 0.596 | 7.9 / 0.405 | 6.5 / 0.429 | 21.5 / 0.065 | (0, −2) |
| obstacle1 | 10.2 / 87.9 % / 0.519 | 18.1 / 0.108 | 15.7 / 0.083 | (no overlap) | (0, −2) |

GLB read-back vs JSON render with the same game camera: ≤ 0.0072 % of pixels differ
by more than 4 levels, against a float32 noise floor of ≤ 0.0049 %.

Where things are:
- Exports: `Rush2049-Mac/Sources/Resources/<name>_mesh.json` and
  `<name>_textures/{<name>_tex_<KEY>.rgba, <name>_textures.json}`.
- Assets: `assets/tracks/<name>/{<name>.glb, textures/*.png, report.json,
  <name>_textures.json, <name>_branch_skipped.json}`.
- Validation artifacts:
  - In `assets/tracks/<name>/validation/`: `emulator.png`, `render_gamecam.png`,
    `emulator_vs_render.png` (emu | render | |diff|×2), `pixel_diff.json`,
    `camera.json` (game world→clip matrix), `glb_readback.png`,
    `glb_vs_json_diff.png`, `render_top.png`, `select_track_label.png` and
    `capture.json`.
  - In `assets/tracks/stunt1/validation/`: `select_track_idx13_20.png` and
    `select_mode_items0_6.png`.
  - In `tools/content_stunt/fixtures/`: `glb_compare_last.json` and
    `rom_provenance.json`.

## Pipeline (`tools/content_stunt/`)

`tools/content` belongs to another agent, so this pipeline does not edit it.
`lib/` holds copies of its modules plus the changes listed below.

| step | file | notes |
|---|---|---|
| emulator | `emu/` (`build.sh`), `lib/emu.py` | Private copy in `/tmp/m64-stunt`. `emu.snap()` writes the screenshot and the RDRAM dump from the **same frame callback**. |
| capture | `capture.py`, `extract_all.sh capture` | Track index poked into the six docs/050 mirrors. |
| Rice | `extract_all.sh rice` | One texture-dump session per arena (45 s drive). Two extra straight drives: `obstacle1_b` (100 s) and `stunt4_b` (60 s). Saved to `/tmp/m64-stunt/rice/<name>[_b]`. |
| export | `export.py` | `lib/track_mesh.py`, `lib/textures.py` (`hw_dims=True`), `lib/glb.py`. |
| validate | `validate_render.py`, `lib/gamecam.py`, `glb_compare.py` | Game-camera render, pixel metric, controls. |
| provenance | `rom_provenance.py` | ROM raw-deflate scan and vertex/texel search. |
| test | `test.sh` → `test_stunt.py` | Dump- and Rice-backed checks print SKIP if `/tmp/m64-stunt` is gone. |

Changes in the lib copies, relative to tools/content:
- `f3dex2.py`: G_QUAD (0x07) follows gbi.h. Triangle 1 comes from w0 bytes 1–3 and
  triangle 2 from w1 bytes 5–7. The test encodes all four `gSP1Quadrangle` flags
  with the gbi.h macros, and the old (b1,b3,b4) decode fails 3 of the 4. No 0x07
  occurs in any of these arenas (census in `report.json`).
- `track_mesh.py`: optional `shade_untextured` (Finding 4).
- `textures.py`: optional `hw_dims` (Finding 5).
- `rice_compare.py`: the `crop` verdict (Finding 6).
- `render.py`: a `clip=` world→clip matrix and optional bilinear sampling. Bilinear
  is used only for the emulator diff.

## Selection / route

- Track index (docs/050 variables): 14 STUNT 1, 15 STUNT 2, 16 STUNT 3,
  17 STUNT 4, **18 OBSTACLE**. Indices 19 and 20 show TRACK1 and TRACK2 again.
  Evidence: the label after each poke, in `select_track_idx13_20.png`.
- **STUNT 2–4 hang when started from SINGLE RACE.** The emulator stops advancing
  after A on SELECT CAR, as BATTLE 7/8 do (docs/050 Finding 10). All four stunt
  arenas are therefore captured through real STUNT mode:
  - SELECT MODE activity byte `0x803B4679 + 7*1 + 4` set to 1, and selection
    `0x803B469C` = 4. Item 4 is STUNT (`select_mode_items0_6.png`).
  - Screens: mode track select 0x14, then car select 0x3C, then the stunt race
    screen **0x23**.
- STUNT 1 also loads from SINGLE RACE (race screen 0x66). Its mesh is identical to
  the STUNT-mode one: 3172/3172 triangles equal.
- OBSTACLE loads from SINGLE RACE (race screen 0x66). It is a 3-lap course, with
  "LAP 1/3" and the 0/8 coin counters on the HUD.
- In all five arenas the placement-table header carries the ROM id (`STUNT1`…,
  `OBSTACLE1`), so `locate.find_track` works unchanged.

## Findings

1. **The game camera can be read from the frame DL.** It replaces the app
   chase-cam guess that docs/050 used.
   - Order in the frame DL: `DA380007 P0` (load projection), `DA380005 M1` (mul
     projection), `DA380003 M2` (load modelview), `DA380000 M3` (push+mul), sky.
     Then per object: `D8380002 40` (pop), `DA380000 Mobj`, a wrapper `01 bbox /
     03 G_CULLDL / DE stream`, and a `DE01` branch to the next object.
   - `gamecam.py` walks this with an N64 Mtx (s15.16) stack. For each object it
     gets local→clip `C = Mobj·MV·P` (row vectors) and recovers
     `world→clip = W⁻¹·C` from the instance placement W.
   - The frame-DL viewport is 320×220 centred at (160,110) (G_MOVEMEM at
     0x80062438). The VI shows it full-height, so NDC maps to the whole 640×480
     frame.
   - Residual offset: the alignment scan is best at (0, −2) px in every arena. That
     is one N64 line, presumably the VI's vertical start. It is not corrected, and
     it is within the ±2 px test bound.
2. **Far objects are drawn scaled toward the eye.**
   - When an object's camera-relative translation would exceed about 25,600 units
     (1/16 ft, about 1,600 ft), the game multiplies Mobj (rotation and translation)
     by k < 1. Example: stunt2 L2, k = 0.852, |t| = 25,585. This keeps the s15.16
     translation from overflowing.
   - Clip x, y and w all scale by k, so the image is unchanged. Only depth differs.
   - So only some instances give the exact matrix: stunt1 15/29, stunt2 16/33,
     stunt3 32/33, stunt4 33/33, obstacle1 3/3. `gamecam` takes the largest
     mutually agreeing set.
   - Every drawn instance, scaled or not, projects like its static placement: max
     NDC deviation ≤ 1.0e-3 (≤ 0.3 px). This is checked per frame DL in the test.
     It also validates every visible static placement.
3. **ROM provenance; the race tracks ARE plain raw deflate.**
   - A ROM scan for raw-deflate streams whose output is ≥ 64 KB (16-byte aligned,
     no output cap) finds every level stream. Instance names identify each one:
     - TRACK1–6: 0x43FE80, 0x4D2FA0, 0x555850, 0x5D6160, 0x65D410, 0x6E3080
       (1.05–1.58 MB inflated each).
     - DM1–8: 0x791700 … 0x803510.
     - STUNT1–4: 0x812BE0, 0x823B10, 0x833840, 0x84B5B0.
     - OBSTACLE1: 0x864F40.
   - This corrects the coordinator's note that race-track data "is NOT plain
     deflate". The 0x410000–0x791700 gap is the six track streams. The earlier scan
     most likely capped output size.
   - Every vertex record that an exported instance loads (2,328 G_VTX loads in all)
     occurs in its arena's inflated stream. The only exception is the per-vertex
     `flag` short (bytes 6–7, ignored by F3DEX2): ROM 0x8000 becomes RAM 0xC000 or
     0x4000 at load.
   - Every exported texture's texel block and TLUT also occur in the stream
     (168/168).
   - The streams for TRACK1–6 were only identified here, not parsed.
4. **Untextured shade geometry is real and visible.** It is kept as `tex: "SHADE"`.
   - 137 triangles (OBSTACLE1 134, STUNT1 1, STUNT4 2) are drawn before the first
     texture bind. The stream turns texturing off (`D7000000`, on = 0) and sets the
     combiner `FCFFFFFF FFFE7C38`. That is cycle 0 colour = SHADE with alpha 1.0;
     cycle 1 = COMBINED.
   - docs/050 dropped such triangles. On OBSTACLE1 that left a hole in the tunnel
     wall right next to the start (visible in the first render).
   - `shade_prefix()` keeps them only when every G_SETCOMBINE before the first bind
     is exactly that one and G_TEXTURE is off. Otherwise they stay dropped. A
     different combiner or texture-on is rejected in the test.
   - The key "SHADE" has no manifest entry. The app's Renderer loads such a group
     with `texture = nil`; `MeshTriangle.tex` stays a String. The GLB gives them an
     "untextured" material. Vertex alpha is set to 255 to follow the combiner.
5. **Wrapped textures are 2^mask texels, not the F2 tile size.** This also applies
   to tools/content.
   - The RDP masks a wrap/mirror coordinate to 2^mask texels and clamps at the tile
     size only when the clamp bit is set.
   - Six textures have a tile smaller than their mask, and their UVs run past the
     tile:
     - stunt1 8022FD10: tile 8×32, masks 6, u 0..64.
     - stunt2 8022F1B8: 56×32 → 64×32.
     - stunt3 802358E8: 32×58 → 32×64.
     - stunt3 80235998: 64×52 → 64×64.
     - stunt3 80236410: 48×32 → 64×32, with a 48-texel line, so s runs on into
       the next TMEM row.
     - obstacle1 80245C40: 32×12 → 32×64.
   - The docs/050 decoder wraps these at the tile size, which is wrong on screen.
     `textures.decode(hw_dims=True)` reads them with hardware addressing (byte
     `tmem*8 + t*row + s*bits/8` of the loaded block, odd rows ^4 when dxt == 0).
   - Result: **all 6 become Rice-exact**, and none of the 6 is exact at tile dims
     (checked in the test). stunt3's render mae drops from 13.4 to 12.2.
   - The same decode is kept at tile dims when the extra rows were never loaded,
     because those rows would be stale TMEM. That is the case for:
     - six 64×24 CI8 textures with maskt 5, whose UVs stay within 24 rows, so
       there is no visible effect;
     - stunt4 80234F80 (64×31, maskt 5), whose UVs pass row 31. On hardware, row
       31 of each 32-row repeat shows whatever an earlier load left in TMEM. This is
       not modelled; it is listed in `report.json: hw_dims` and the manifest.
   - tools/content probably has the same issue on T1–T6 and the battle arenas. Not
     checked here (not owned).
6. **Rice files those 64×24 tiles as 64×32.** Rice sizes a texture from its mask
   and computes its CRC over w′×h′ rows of the same RDRAM bytes.
   - `rice_compare._crop_check` recomputes the CRC for each larger power-of-two
     size (up to 256). If a dump has that CRC/fmt/size/dims, our image must equal
     its top-left w×h region; if not, the verdict is `mismatch`.
   - 7 textures are validated this way: 5 in stunt1 and 2 in stunt4. Swapping two
     rows of each is caught as `mismatch`. That holds for all 155 CRC-backed
     textures, crop included.
   - Rice's CRC model reproduces the dump file CRC for 160/160 exact textures.
7. **Coverage.** Only stunt4 80233D00 (CI8 32×32, 16 triangles) has no Rice dump,
   even after a second straight-line drive. It is decoded by the same rules but is
   **unvalidated**.
8. **Unplaced props.** Instances that live in shared catalogs are not merged
   (docs/050 open item 2), as `report.json: unplaced_instances` lists:
   - 8 GOLDCOIN and 8 SILVERCOIN per stunt arena (the HUD's 0/8 and 0/8);
   - 8 CACTUS in STUNT3;
   - the obstacle course's rolling spiked mace, an animated object, not in the
     placement table (visible in its emulator frame).

   Skies (`SKYSKY`) are drawn by the frame DL and are not in the meshes; they show
   magenta in the renders.
9. The 64×24 and 64×31 textures show that some stunt texture programs use LOADBLOCK
   counts that are not a whole number of tile rows (2040 of 2048 bytes). Those
   decodes stay at tile dims (Finding 5).

## Open items
- stunt4 80233D00: still no Rice dump.
- stunt4 80234F80: row 31 comes from stale TMEM on hardware; not modelled.
- Coins, cactus, the mace and the sky are not in the meshes. The app has to place
  them from the shared catalogs and PTHD paths.
- App integration: load `<name>_mesh.json` and `<name>_textures.json`, draw
  "SHADE" groups untextured, and add a STUNT / OBSTACLE selection.
- Back-port to tools/content: Findings 4, 5 and 6, and possibly the
  game-camera validation (Finding 1).
- The (0, −2) px residual: decode the VI vertical start.
- The dumps (`/tmp/m64-stunt/dumps`, 8 MB each) and Rice sessions are not in the
  repo. Their checks SKIP without them. The render diff, the GLB diff and the
  export-integrity checks run from repo files only.
