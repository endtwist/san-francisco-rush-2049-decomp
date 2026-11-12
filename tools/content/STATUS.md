# tools/content — STATUS (M6 content, docs/050; TMEM texture model, docs/062)

Area owner: content agent. Run `tools/content/test.sh` (2026-11-08: test_content.py 723 checks, glb_compare.py incl. props,
test_frames.py 96 checks; content_stunt/test.sh 100; exit 0 = all executed checks pass; dump/Rice/screenshot-backed checks SKIP when absent).
Regenerate everything: `python3 export_all.py` (31 assets from dumps/). Stunt/obstacle: `tools/content_stunt/test.sh`.

## docs/062 third pass (2026-11-08, extractor follow-ups) — fixes to the second pass
- The second pass left 69 failing checks; fixed: re-extraction compared mesh JSON incl. `m` (now p/c/uv/tex
  + the material record of every triangle, with the export's observations); UV-scroll `keys` had one more
  entry than `offsets` (export offset now one of the enumerated offsets); coin test expected the coin body
  blended (ROM: body = cut-out C8113278, glow = blended C8104A50); mip dims gate rejected authored
  shift-scaled / degenerate tail tiles; glb_compare crashed on `<venue>_props`.
- `observe.camera` scale-invariant (far objects MV·k): Stunt 2 camera solved -> its coins resolve, sky verified.
- Props drawn only in another dump walked in that dump (Track 3 flags: 38 stale tris -> 0).
- Sky exported only when the frame DL draws it (Battle 8 SKYSKY / Stunt 4 STUNTSKYSKY are not drawn);
  Stunt 1 SKYSKY keeps its own z test+write (C8112230).
- `Resources/textures/aliases.json` (renderer format) merged from the venue files; animation state PNGs
  also written to `textures/`. Test `t_global_aliases`.
- `capture.py drive`: driven-race dumps (tracks 1-6, battles 1-8) archived in `dumps/content/drive/`,
  scanned by the observation index -> more objects with observed render state / resolved props.
- `doc062_tables.py` prints the docs/062 tables; `fixtures/mip_summary_last.json` written by t_reextract.

## docs/062 second pass (2026-11-08) — sec. 7-12
- Resources: exporters write the textures into the app's single resources folder `Rush2049-Mac/Resources`
  (`textures/<KEY>.png`, `textures/aliases.json`) and the meshes into `tools/content/meshes/` (`<name>_mesh.json`,
  `<name>_textures.json` with `png` = `textures/<KEY>.png` relative to the resources folder, `<name>_aliases.json`;
  moved out of `Rush2049-Mac/Resources/meshes/` in batch 12: the app does not read them, docs/056 sec. 9 "App
  cleanup", docs/084), paths in `paths.py`.
- Captures archived under `dumps/content/` (rice/{user,content,stunt}, shots/{content,stunt}); tests read them.
- `material.py` + `observe.py`: per-triangle material (`m`) from the render state the frame DL gives each object
  (blend/translucency, alpha compare, depth, fog, texgen, combiner); GLB alphaMode + extras.
- `texanim_alias.py`: `<name>_aliases.json` (flipbook frame keys -> canonical; UV scroll keeps one key + scroll params).
- `track_mesh.build_extras` / `venue_extras.py`: `<name>_props_mesh.json` (shared-catalog props at their
  placement records, mapping observed in frame DLs) and `<name>_sky_mesh.json` (SKYSKY, camera-anchored).
- `car_NN_sheen.json`: SHEEN walked from its own call (env map key, normals, LookAt, texgen material).
- `mipcheck.py` + `t_mip_mutant` + `framerender.mip_eval`: mip chains tested (G_TEXTURE level-0 mutant fails).

## docs/062 (2026-11-08) — supersedes the texture parts below
- `rdp.py` (RDP texture state + emulated 4 KB TMEM, per-tile decode, texture key), `dlwalk.py` (F3DEX2
  interpreter, stream + frame mode), `texexport.py` (shared manifest/PNG/rgba writer), `texkey.c` (C key reference),
  `framerender.py` + `validate_frames.py` (frame replay vs emulator, per-object crops), `tile_census.py`,
  `export_all.py`. `track_mesh.py` / `car_extract.py` / `car_export.py` / `track_export.py` and
  `tools/content_stunt/export.py` now use them.
- Fixes the wheel tread (tile 2, 32x8 CI4 palette 1 of the same TMEM load as the hubcap) on all 13 cars.
- Keys are 16-hex per-tile hashes (not program addresses); untextured = `SHADE`; manifest cms/cmt are effective modes.
- Census: no other venue/prop/car uses a non-zero tile or a multi-texture load. Details and the full report: docs/062.
- Legacy (kept for the negative-control test / helpers only): `f3dex2.py`, `textures.py`, `framedl.py`.

The tables below are the docs/050 state (address keys); current per-asset numbers: `tools/content/fixtures/export_summary.json`
and each `report.json`.

## Pipeline pieces

| piece | file | tier | validation | state |
|---|---|---|---|---|
| RDRAM loader (auto de-swap) | rdram.py | T1 | exception-vector word check; T1 swapped/unswapped dumps byte-equal | done |
| strict F3DEX2 object walker (fails loudly) | f3dex2.py | T1 | legacy T1/T4 meshes reproduced 18,663/18,663 + 19,825/19,825 tris; synthetic-stream unit tests incl. unknown-opcode / G_MTX / branch; G_QUAD 0x07 fixed to (b1,b2,b3)+(b5,b6,b7) per gbi.h, synthetic gSP1Quadrangle test (fails on the old decode). 0x07 never occurs in real streams: that path is validated only synthetically | done |
| track locator (instance header + catalog) | locate.py | T1 | finds T1 (802ADD30/80345B60) and T4 tables of docs 017/025; 12 new tracks/arenas, render-verified | done |
| GBI texture decoder (all formats from the DL) | textures.py | T1 | Rice dumps: T1 274/278, T4 236/261 pixel-identical; 7 self-contained fixtures (CI4/CI8 x dxt0/dxt>0, RGBA32, IA8, I4) | done |
| Rice comparison (content + Rice CRC) | rice_compare.py | T1 | Rice CalculateRDRAMCRC reproduced for 1387/1412 exact textures (rest = dumps of another copy of the same image); verdicts exact / indices / mismatch / none; row-swapped copies of 1211/1211 CRC-backed exact textures caught as mismatch; decoder mutation (no dxt==0 row swap) -> 183 T2 mismatches. 'none' = Rice never dumped those bytes = UNVALIDATED | done |
| frame-DL walker (matrix stack, TLUT, tex state) | framedl.py | T1 | car body/wheel placement + paint TLUT; GLB/JSON renders vs emulator race frames (13 cars) | done |
| track exporter | track_export.py | — | test.sh integrity + determinism | done |
| car race-model extractor/exporter | car_extract.py, car_export.py | T1 | 13/13 cars: 268/268 textures Rice-exact; renders vs emulator race frames | done |
| GLB writer + read-back | glb.py, glb_readback.py, glb_compare.py | — | test: every GLB decodes to its mesh JSON tri-by-tri (pos/uv/colour/material/sampler/PNG), comparator rejects wrong-mirror and swapped-wrap GLBs. Pixel diff vs JSON render, same camera: cars 0 %; battles <= 0.0026 %; T5 0.010 %; T6 0.027 %; T2 1.43 % (0.26 % >4 levels); T3 2.78 % (0.77 % >4) -- equal to the float32-rounding floor of the JSON scene itself (T2 1.39/0.27, T3 2.54/0.66) | done |
| software renderer | render.py | — | used for every validation montage | done |
| emulator capture (private copy) | emu.py, capture.py, emu/ | — | screen-index driven; savestates in /tmp/m64-content/states; extract_all.sh covers all 12 tracks/arenas incl. DM7/DM8 (BATTLE-mode route) -- re-run unattended for DM7/DM8 into /tmp/m64-content/repro: identical meshes | done |

## Assets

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

Rice mismatches: 0 for every asset. Battles total 303 textures, 292 exact, 11 never
dumped. "no Rice dump" textures (T2 13, T3 21, T5 17, T6 26, battles 11) are decoded by
the same rules but NOT validated.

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

Staged replacements for tracks the app already ships (not wired in; integration step):
`assets/tracks/track1/` and `assets/tracks/track4/` (mesh incl. 5/3 previously dropped
instances, GBI-decoded textures as rgba/ + PNG, GLB). T1 legacy textures: only 52/296
RGB-match Rice; GBI decoder: 274/278.

## Not done / open
- T1/T4 staged sets re-exported (read-only /tmp/m64ctl dumps) with CRC verdicts: T1
  274 exact / 4 never dumped, T4 236 / 25, 0 mismatch; mesh/rgba/GLB bytes unchanged.
- CI alpha: compared only where Rice wrote ci_by_png RGBA (manifest `rice_alpha`); one
  T4 texture (802A20A8) differs in entry-0 alpha because the game holds two copies of
  that palette differing only in the alpha bit -- recorded as 'differs', not a mismatch.
- DM8 has 6 textures animated in RDRAM (Finding 13, docs/050); export = one snapshot.
- Car-select showcase models (cylinder tires, ENGINE/FRAME parts) — not extracted; part
  placement would need the car-select frame DL (no hand placement allowed).
- Props/pickups placed by instance tables but held in shared catalogs (GOLDCOIN, CONE1,
  METER, flags, windmills, F1FLAG start gantries) are listed per track in report.json
  `unplaced_instances`, not merged into meshes.
- `*_branch_skipped.json`: geometry behind G_DL_NOPUSH branches (T6: 700 tris of road-edge
  markers) — not in the meshes; whether the game ever draws it is unverified.
- 'indices' Rice verdicts (index image exact, palette differs) = runtime palette dimming;
  palettes exported are the dump-time palettes.
- App integration (Renderer looks for `textures.json`; new manifests are
  `<name>_textures.json`; `RUSH_TRACK=track2` etc.) is the integration agent's job.
