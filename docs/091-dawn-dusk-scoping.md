# 091: Arcade Dawn / Dusk — scoping for an optional extra track pair

**Scoping only. Nothing was ported.** Scratch outputs, scripts and plots are in `/tmp/dawndusk/`
(not in the repo). No arcade binaries were copied into the repo.

## Verdict and estimate

**Feasible, but Dawn and Dusk are not new courses.** They are arcade builds of the
**N64 track5 and track6 layouts**, redone with arcade art and lighting.

- **Dawn is `/TRACKS/TRACK6`** and **Dusk is `/TRACKS/TRACK7`** on SE and TE. This
  corrects the earlier guess of TRACK7/TRACK8, which came from file sizes. The proof is
  in the TE executable (sec. 1). TRACK8 has no display name and is something else: its
  collision is tagged `STUNT_TRACK2`.
- Their collision files say where they came from. Dawn's main road block is named
  **`CONSUMERT6`** and Dusk's is **`CONSUMERT5`** ("consumer" = the home versions).
  Their drone paths lie on N64 **track5** (Dawn, 1.00 of points) and **track6** (Dusk, 0.91).
  Dusk has a short loop section and a longer southern straight that the N64 track6 mesh
  does not have (sec. 2).
- **Every arcade format a track needs is either documented in the rushtherock headers or
  parses cleanly with small 2049 deltas.** That covers `objects.rom`, `worlds.rom`,
  `roaddat.rom`, `dpath.rom`, and the Glide NCC textures. Three small files are not
  understood: `progress.rom`, `dobs.rom`, and `vlut`/`vl_zpath`. The hard part is the
  **N64 side**. The N64 track road resource, with its 0x84-byte road segments, has no
  encoder, and my spot-check could not lay it out (sec. 3).

Because the courses already exist on N64, there are two sensible scopes:

| option | what the player gets | effort (1 engineer, focused) |
|---|---|---|
| **A. "Arcade skin" variants** (recommended) | Dawn = N64 track5 gameplay data (road, route, checkpoints, laps) with the arcade geometry, textures and dawn lighting drawn through model substitution. Dusk = the same over track6. | **~2–3 weeks** |
| **B. Faithful arcade port** | The arcade collision, drone paths and placement converted to N64 resources. Dusk's arcade-only sections become drivable. Native or substituted visuals. | **~6–10 weeks**, high risk in the road converter |

**Cheapest useful first milestone (3–5 days):** draw Dawn's arcade geometry with decoded
NCC textures as a substituted GLB. Align it over N64 track5 with the measured transform
(rotate 270°, then a fixed translation) and drive it on N64 track5's own collision and
route. This proves the objects and texture decode, the alignment, and the substitution
path with no new gameplay data. The milestone suggested in the brief, "drive Dawn's
collision with no textures", is a worse first step. It needs the arcade-roaddat → N64
road converter, which is the riskiest piece.

## 1. Identification (TE executable `/CODE/vmunix`, MIPS-III ELF, base VA 0x80000000 at file 0xB4)

- Message lookup `0x8004ED6C(idx, lang)` reads table `0x801413BC` with 117 entries per
  language. Entry 17 is "Track", and entries 18–24 are **Morning, Noon, Sunset, The ROCK,
  Night, Dawn, Dusk**.
- `0x8009FEA0(t)` is a 7-way jump table (`0x8014D798`) that maps **t = 0..6 → messages
  18..24**. The callers (`0x800458D0`, `0x80062868`) print "Track %d" with t+1, then
  that name. Valid for t < 7, so the 8th slot has no name.
- Check that t is the slot number: the slot→minimap table at `0x80145B78` is TRACK1,
  TRACK3, TRACK2, **ALCATRAZ**, TRACK4, TRACK6, TRACK7, TRACK8. Every slot's
  `objects.rom` holds a texture of exactly that name (slot 4 holds `ALCATRAZ`, which
  matches "The ROCK" at t = 3). So **t = 5 = TRACK6 = Dawn** and **t = 6 = TRACK7 = Dusk**.
- SE: the same strings and table ("Dusk Dawn Night The ROCK Sunset Noon Morning Track").
  SE and TE track files are **byte-identical** for slots 1–8, except `TRACK7/worlds.rom`
  and the vlut/vl_zpath files I did not hash. Original 2049: no Dawn/Dusk strings. Its
  TRACK6 and TRACK7 were placeholders (19 and 17 textures, `LANDTEX`, 0.76 MB and 0.37 MB
  of textures), and TRACK8 was a 34-byte stub. Original TRACK6's `dpath.rom` is
  byte-identical to SE/TE **TRACK8**'s.
- Not verified: the "Advanced" difficulty label for these two tracks. I did not find a
  per-slot difficulty table.

## 2. Characterisation

| | Dawn (TE TRACK6) | Dusk (TE TRACK7) | N64 track5 | N64 track6 (largest N64 track) |
|---|---|---|---|---|
| objects (lod0 tris / verts) | 678 obj, 18,325 / 30,729 | 1,271 obj, 36,887 / 56,050 | 20,236 tris (mesh json) | 36,391 tris |
| textures | 312, 3.84 Mtexel, 5.9 MB `textures.rom` | 352, 4.53 Mtexel, 7.2 MB | 213 | 244 |
| collision blocks | JACKRAMP, **CONSUMERT6** (5,857 surf, 20,341 v, 615 path), BARGE, SOUNDPOLY, PORTCULLIS | **CONSUMERT5** (16,487 surf, 53,373 v, 5,386 path), BGBLDBLOCKER, BLOCKER, FAN, FANBLOCKER, VATOR1 | | |
| extra files | progress.rom (82 rec), vlut, dobs | progress.rom (111 rec), vlut, dobs | | |

- **Geometry is the N64 layout, not a relight of another arcade track.** Drone path on
  the N64 mesh: Dawn 1.00 on track5 (runner-up track3 0.82); Dusk 0.91 on track6
  (runner-up 0.51). Both use the same orientation as every original arcade track (orient
  3). Their collision vertices land on the N64 mesh at the same rate as the known pairs
  (TE TRACK1 → N64 track1, and so on). Plots:
  - `/tmp/dawndusk/verts_TRACK6_vs_track5.png`: Dawn's route and collision follow N64
    track5 end to end.
  - `/tmp/dawndusk/verts_TRACK7_vs_track6.png`: Dusk follows track6. It also has an
    **arcade-only loop/ramp section** off the north-west leg, and a southern straight that
    runs past the end of the N64 mesh.
  - Calibration plots: `verts_TRACK1_vs_track1.png` and `verts_TRACK{2,5}_vs_track{2,4}`.
  - Scores: `verts_scores.txt`, `overlay_scores.txt`.
- The tags are crossed: CONSUMERT6 ↔ N64 track5 and CONSUMERT5 ↔ N64 track6. That
  suggests the consumer team numbered these two tracks differently at the time. This is
  an observation only.
- **Art:** no files are byte-identical to other slots. The art draws on the shared arcade
  texture library:
  - Dawn shares 240 of 312 texture names with other slots (169 with TRACK3), and 72 are
    unique to it.
  - Dusk shares 257 of 352, and 95 are unique to it.
  - Dawn and Dusk share 126 texture names with each other.
  - Object names are mostly new (Dawn 108 of 675 shared, Dusk 17 of 1,271).
  - Skies: Dawn uses `TS_BLUSKY*` and `KA_SKY*`; Dusk uses `AL_GRNSKY*`.
  - Each has its own minimap texture: `TRACK6` and `TRACK7`, 256².
- TRACK8, for completeness: its texture vocabulary differs from every other slot, it has
  no progress.rom, and its dobs file is empty. The collision tag is `STUNT_TRACK2`, but its
  collision does not match N64 stunt2 (0.06). Out of scope.

## 3. Format distance

Under "status", "documented" means the layout is in the rushtherock headers (read only,
not copied) and every file I parsed (track slots 1–8) consumed exactly.

| arcade file | status | spot-check | N64 counterpart | conversion difficulty |
|---|---|---|---|---|
| `objects.rom` (geometry) | **documented**: `MB/mb_struct.h` RomObjectList (104-byte header), RomObject (140 B, 4 LODs), RomTex (80 B), ObjDef (24 B), TexDef (20 B) | header, object and texture counts, names and sizes all parse for slots 1–8, HUD, SELECT and STATIC | geometry `0x65+L`: OBJS container, F3DEX2 display lists, TXLD | **substitution (GLB): low**, 2–3 d. **Native F3DEX2: high**, 1.5–2 wk (the encoder, CI quantizer and TMEM downscale from docs/069 sec. 5 do not exist yet) |
| `textures.rom` | **documented elsewhere**: RomTex.Format is Glide `1` = YIQ_422 (NCC 8-bit) or `9` = AYIQ_8422. TexPal[12] = NCC table. HighLOD/LowLOD give mip chains. TexBase = offset into `textures.rom`. The decoder is public Glide/Voodoo knowledge | format histogram on slots 1, 6 and 7: only formats 1 and 9; bases span the file | TXLD + CI4/CI8 + TLUT, 4 KB TMEM | **decode to PNG: low–medium**, 1–2 d. **Native: high**, 256² NCC down to ≤64² CI |
| `roaddat.rom` (collision) | **documented with 2049 deltas**: `game/stree.h` STHEADER, STREE (36), SURF (28), SVERT (S32, 40 units/ft), PATH, slist, vlist (count + indices). 2049 changes: **PATH is 164 B** (not 188); startpos holds a block-name string; files are **several concatenated blocks** (track plus moving-object collision) | all slots parse to exactly EOF | road `0x8B+L`: s16 vertices, 24-B polys with plane frames, quadtree nodes, **0x84-B road segments**, plus an unidentified 32-B table on tracks | **high**: different representation, segments must be synthesized from PATH (spline, crown, width terms). The N64 *track* road layout is not fully pinned: `tools/dc/road.py` handles arenas only, and my block-order search for track5 failed. 2–3+ wk |
| `dpath.rom` (AI) | **documented**: `maxpath.h` MPATH 24 B (pos, speed, hints, base/path links), MPHEADER, up to 8 paths × 2000 | already read by `tools/arcade/dpath_plot.py` | route `0x9E+L` (PATH; tables after the start nodes not decoded, docs/069 sec. 7) | **medium**, 3–5 d. Hints semantics need care |
| `XPATH/xpath{6,7}.rwm` | partly understood: 100-B records, variable header (`dpath_plot.py`) | used by `match_n64` | same route | medium. Optional (dpath suffices) |
| `worlds.rom` (placement) | **documented**: `game/world.h` NWORLDS, WORLDHDR{woff, name16}, WOBJ (name16, 3×3 matrix, pos, dlflags, …, 80-B stride) | TRACK6 = 1 world "TEMP", records G3356… | placement `0x78+L` (BE WORLDS with GTLD/GDAT cells) | **low–medium**, 2–3 d (synthesize cells as in docs/069) |
| checkpoints / laps / time | **in code**: rushtherock compiles them in (`cpinit.c`: InitCheckPoint, Track_Data). The 2049 location was not found; there is a checkpoint editor in vmunix | not done | N64 per-level tables in game code | for option A, **reuse N64 track5/6**: none. For option B, 2–4 d of MIPS work, or reuse N64 data |
| `progress.rom` (slots 6/7 only) | **unknown**: u32 count (82 / 111), records with u16 ids and float plane-like triples. Guess: forward-progress / wrong-way planes | head only | N64 progress comes from the road segments | 2–4 d to understand. Option A skips it |
| `dobs.rom` | partly: text-like dynamic-object script ("ARROWANIM flipbook 3") | head only | N64 texture-animation / flipbook tables | 1–2 d; can drop or hand-map |
| `vlut.rom`, `vl_zpath.rom` | unknown: visibility / zone tables (object-name lists G3356…) | head only | N64 cull masks | **skip**: draw everything on Mac; N64 cull masks all-visible |
| moving collision blocks (BARGE, PORTCULLIS, JACKRAMP, FAN, VATOR1) | roaddat format, driven by unknown arcade code | parse | N64 animated objects (docs/045) | medium–high if wanted. Option A ignores them (N64 track5/6 have their own) |

## 4. Engine fit

- **Track slot.** There are 19 levels. Resource ids are dense (`0x65 + 19` is already the
  first placement id), so new levels 19 and 20 need the **host-side resource shim and
  level-table extension already designed in docs/069 sec. 5** (2–3 d). Option A can
  alias Dawn and Dusk to levels 4 and 5 (track5/track6) for road, route, placement and
  every per-level code table, so only the menu entry and the visual substitution change.
- **Per-track tables** (laps, checkpoints, times, music, sky, fog, texture animation,
  cull): for option A, inherit them from track5/track6 and override sky and fog colour
  for the dawn/dusk look. For option B, they need new rows, and the checkpoint data must
  come from vmunix or be re-derived.
- **Budgets.**
  - Dawn's polygon count (18.3k) is below N64 track5's (20.2k).
  - Dusk's (36.9k) roughly equals N64 track6 (36.4k), the largest N64 track.
  - Textures are far over the N64 budget: 312–352 textures up to 256², 3.8–4.5 Mtexel,
    and 5.9–7.2 MB of NCC data, against 4 KB TMEM and a 1.1–1.6 MB inflated N64 geometry
    resource for track5/6.
  - A native N64-format conversion would not fit the 8 MB RDRAM model without heavy
    downscaling. Host-side substitution (GLB + PNG) avoids the limit, keeps the 8 MB
    mirror unchanged, and leaves the oracle gates untouched.
- **Rule from docs/069:** keep it labelled as extra, non-original content. Make it opt-in,
  and keep it out of the ROM-faithful resource set and the gates.

## 5. Phased plan

| phase | option A | option B |
|---|---|---|
| 1. Format work: objects / NCC / worlds / roaddat deltas / dpath | 2–3 d (objects + NCC + worlds only) | 4–6 d, plus 3–6 d for progress, dobs and the 2049 checkpoint tables |
| 2. Converters | GLB + PNG emitter, alignment transform, sky and fog overrides: 4–6 d | add roaddat → N64 road with segments (2–3 wk), dpath → route (3–5 d), worlds → placement (2–3 d), native geometry optional (+1.5–2 wk) |
| 3. Loader integration | menu-level alias to track5/6 plus substitution hook: 2–3 d | level 19/20 shim and table extension: 2–3 d |
| 4. Menu | names, minimap from the arcade `TRACK6`/`TRACK7` textures, select icon: 1–2 d | same |
| 5. Validation | visual alignment, drive-through, AI laps on N64 route: 2–3 d | collision parity checks, AI laps, checkpoint and lap logic, wrong-way: 1–2 wk |
| **total** | **~2–3 weeks** | **~6–10 weeks** |

## 6. Main risks

1. **The N64 track road encoder** (option B). The 0x84-byte segment records drive smooth-road
   physics and progress (docs/044). They must be synthesized from the arcade PATH data,
   and an error shows up as car-feel bugs. The N64 track road layout, including the extra
   32-byte table, is not mapped yet.
2. **Visual and collision mismatch** (option A). The arcade art will not exactly match
   N64 track5/6 collision. Dusk's arcade-only loop and the extended straight will be
   visible but not drivable unless they are hidden or blocked.
3. **Unknown files** (progress, dobs, vlut). These are low risk for option A and medium
   for option B.
4. **Checkpoint and time data** for slots 6 and 7 are not on disk in a known form.
5. **Texture fidelity.** NCC decode is well defined, but the arcade relies on Voodoo
   blending, fog tables and chroma-key. Matching the dawn/dusk look needs tuning.
6. **Licensing and provenance.** This is arcade content in a project that publishes
   extracted data. Ship converters and keep the outputs local, as the DC cut-arena work
   does.

## Scratch artefacts (`/tmp/dawndusk/`)

- `te/`, `se/`, `orig/`: extracted track files and vmunix.
- `scripts/`: objects.rom, roaddat and overlay parsers, MIPS xref helpers.
- `verts_*.png` and `*_scores.txt`: plots and scores.
- `hashes.txt`: md5 of every track file across the three editions.

## TRACK8

Added after a time-boxed follow-up, which was read-only like the rest of this doc. Scratch scripts,
plots, disassembly and extracted files are in `/tmp/track8/` (not in the repo). Coordinates are
roaddat world feet (S32 / 40), with x and y horizontal and z vertical.

### Verdict

- **SE/TE `/TRACKS/TRACK8` is a Rush The Rock / SF Rush course rebuilt in the 2049 engine.**
  It is a **looped race circuit**, not an arena or a stunt bowl. Its six checkpoint objects
  (`CHK_01`..`CHK_06` in `worlds.rom`) sit within a median of **14 ft** of the
  rushtherock source's **"track 2"** checkpoint list (`game/cpinit.c` `InitTrack1CPs`), in
  the same world frame. Every other rushtherock list is 800–2100 ft off. The art is San
  Francisco themed (`BAYBRIGE`, `COIT`, `EMBARC_01`, `GG1C`/`GG2B..4B`, `PRESID*`, `POFA*`,
  `MARINTX2`, `SMRUSHLOGO`, `AGAMES`). 186 of its 200 texture names occur in no other 2049
  slot. Which SF Rush course this is by name is **not established**, because the rushtherock
  source does not name it.
- **It is unfinished as a 2049 track.**
  - No drone path of its own: `dpath.rom` is the original-2049 TRACK6 placeholder, already
    noted in sec. 1, and covers 4% of TRACK8's collision.
  - `/XPATH/xpath8.rwm` (98% on the collision) and `dev_xpath8.rwm` (79%) belong to
    DEV/TRACK8 (below), not to this track. Each covers ≤9% of TRACK8.
  - No `progress.rom`. `dobs.rom` is 2 bytes. `vlut.rom` and `vl_zpath.rom` are
    preallocated all-zero files (6 MB and 8 MB).
  - Its `objects.rom` has **no `TRACK8` minimap texture**. This corrects sec. 1: the
    slot→minimap table names one, but only slots 1–7 carry the texture.
- **Normal play cannot reach it** (sec. "Reachability"). The only code path that selects track
  index 7 also switches the loader to `/TRACKS/DEV/`. That path loads **DEV/TRACK8, a different
  course (`ISLE_MAN`)**, not this one.

### Layout (plot: `/tmp/track8/track8_topdown.png`)

> **Correction (docs/092 sec. 2).** roaddat is x = north, y = east, z = **down**. The plots in
> this doc (x right, y up) are therefore mirror images, and the "southern spur" below actually
> runs west. Both courses are now extracted to `assets/arcade_cut/` (docs/092).

- **Collision:** a single block `STUNT_TRACK2` with 2,583 surfaces, 9,898 vertices and 220
  PATH nodes (`pathstart/end/loop = 14/219/14`). The extent is about 6,200 × 10,400 ft.
- **2049 roaddat delta found here:** in each surface's vertex list, only the **first** vertex
  is a world position. The others are offsets in the surface frame. Rotate them by the
  surface `uvs` (S16, 1.0 = 0x4000) and add the first vertex. This matches rushtherock
  `stree.c` `mInSurf`.
- **Shape:**
  - The road is a narrow ribbon. PATH nodes 14→219 form one closed loop of about
    **21,200 ft (~4 mi) per lap**, running anticlockwise around the plot.
  - Nodes 0–13 are a separate short descending segment on a southern spur at (2876,
    −3900..−4500). The spur runs about 3,000–3,500 ft further south to a large flat pad,
    roughly 1,700 × 600 ft as measured from the plot, inside an oval band of flag-0 surfaces
    about 3,400 ft wide. The purpose of the spur and pad is unknown. A start or attract staging
    area is a guess.
  - The `worlds.rom` placement (653 instances, one world `TEMP`) lies along the road.
    Mapping: road (x, y) = worlds (pos[2], pos[0]). The same mapping scores 0.88–0.91 on TE
    slots 1 and 6. XPATH maps the same way: road (x, y) = xpath (z, x), which scores 0.99
    on slots 1 and 6.
- **Comparison** (`/tmp/track8/cmp_scores.txt`):
  - **Method:** 1,500 surface-centroid samples, scored on the N64 mesh with 8
    orientations plus a translation search. Calibration: true pairs score 0.97 (TE
    TRACK6→N64 track5, TRACK2→track2), and wrong pairs score 0.67–0.72.
  - **N64:** TRACK8's best scores are track2 0.65, track3 0.56, track6 0.53, track5 0.52,
    stunt1/stunt3 0.35, obstacle1 0.25, and battle arenas ≤0.22. **It matches no N64
    level.** The `STUNT_TRACK2` tag does not mean N64 stunt arena 2 (0.25 here, and 0.06 in
    sec. 2).
  - **Arcade:** identity overlap with TE slots 1–7 is ≤0.30, so it is not a variant of
    another arcade slot.

### Theme

- **Objects:** 653 objects, all `G####` except `CHK_01..06`.
- **Textures (200):** SF landmarks (Golden Gate `GG*`, Bay Bridge, Coit Tower, Embarcadero,
  Presidio, Palace of Fine Arts, Marina), `COMMTOP/COMMBOT` and `HSETOP/HSEBOT` building
  sets, `TUN*` tunnels, `SHORE*`, `WATER2`, `SKY0xA`/`SKYSIDE*`, `CROWD_NOCLAMP`, the
  `CHKPOINT` and `CHECKPOINTLOD` checkpoint art, and in-joke textures (`ASTEVEFACE`,
  `AXEBLOOD`, `EVILBUNG`, `DEATHSIGN`, `SWEATSHP`).
- **Overlap with other slots:** 2–8 texture names with each 2049 slot (1–7), and 0 with
  DEV/TRACK8.

### DEV/TRACK8 is a different course (plot: `/tmp/track8/dev_track8_topdown.png`)

- **Contents:** SE/TE `/TRACKS/DEV/TRACK8` holds a complete-looking course whose collision
  block is named **`ISLE_MAN`**.
  - Collision: 4,935 surfaces, 485 PATH nodes, `start/end/loop 481/484/483`, with a large
    looped circuit and surrounding terrain.
  - Its `progress.rom` is 3,216 B.
  - Its 100 textures include `START`, `FINISH`, `CKPT`, and `M_*` village art (`M_PUB*`,
    `M_CHCH*`, `M_CAST01`, `M_STNW*`).
  - Its `dpath.rom` is byte-identical to TRACK1's, and **both** `xpath8.rwm` files trace its
    road.
- The Isle of Man theme is read from the block name and art only, so it is a guess. It
  shares no texture names with TRACK8.

### Reachability in the TE executable (`/tmp/track8/te.dis`, llvm-objdump mipsel)

- **Track loader** `0x8002A82C(n)` formats `"TRACKS%sTRACK%ld"`. Every caller passes
  `trackno+1`, where `trackno` is the S16 at `0x810B1588`. The `%s` is `"/DEV/"` when
  `0x80028714()` is true.
- **`0x80028714()` is the dev-track flag.** It returns false when `gstate`
  (`0x810B16A4`) is `ATTRACT` (0). Otherwise it returns the override byte at `0x801697FC`
  if that is ≥0. That byte is −1 in `.data`, and I found no direct store to it. Failing
  that, it returns bit 11 of `dlevels` (`0x810B1610`). This matches rushtherock
  `dnl.c get_path()`, where `dlevels & SW_DEBUG11` selects `TRACKS/DEV/`.
- **Available-track count** `0x8009FD5C()`:
  - The byte `0x81151856` is set → 7. This byte is written only in the `0x800A30xx`
    module. Tournament mode is a guess.
  - `dlevels & 8` → 5.
  - **The dev flag → 8.**
  - A player-record path (`0x8007020C`) returns 3–7 by thresholds. These match the
    "Track 4/5 now available" unlocks.
  - Otherwise → 3.
  - Callers: the linked-cabinet track vote `0x8007EDA4` rejects any node choice ≥ count, the
    fallback random pick in `0x8007EF60`, and three sites in `0x800A9xxx`/`0x800AAxxx`.
- **Writers of `trackno`** (10 stores):
  - Attract/demo `0x800598E8` sets n only if n < 7. Its cycling counter `0x801F28D8`
    wraps at 7.
  - The command dispatcher `0x800156A4` (51-entry jump table) has "set track" cases for
    0..6 only, through `0x80046504`.
  - Game start `0x8007EF60` takes the vote or random pick, bounded by the count above.
  - `0x800A3790` takes a track byte from a 0x250-byte record list at `0x801FCCB8`. Its
    per-track counters are 8 bytes. The source of these records was not identified.
  - `0x800A3A44` takes a byte at `0x80F77743`. Its source was not identified.
  - `0x8004652C`: link/menu argument. The rest store −1 or 0.
- **The name function `0x8009FEA0` bounds t < 7** (sec. 1), so slot 8 has no display name.
- **TE operator menu entries:** TE adds `Track 8 (A-H)` (difficulty) and `Track 8 (1-8)`
  (laps), in three copies of the options text, with their own option bit fields. SE and
  the original stop at Track 7 and Track 6.
  - The default lap entry for Track 8 is marked `*8`. Every other track defaults to `*3`.
  - These are option definitions only. I did not trace whether the menu shows them.
- **The original 2049** has `TRACK8` in the minimap name table too, but no count-8 branch.
  I did not decode the original's count logic. A search of SE found **no** "dev flag → 8"
  branch next to SE's 12 dev-flag calls. That search was heuristic, so the TE-only status
  of this branch is likely but not proven.
- **Net:**
  - Track index 7 is selectable only with debug switch 11 on. Raising the count to 8
    switches the loader to `/TRACKS/DEV/TRACK8` (`ISLE_MAN`) for every non-attract load.
  - **`/TRACKS/TRACK8` (`STUNT_TRACK2`) loads only if `trackno` = 7 while the dev flag is
    off.** That needs attract mode, which is capped at 0..6, or one of the two unidentified
    data sources (`0x801FCCB8` records, `0x80F77743`).
  - No normal operator setting reaches it.
  - Unproven: whether those two sources can ever hold 7.

### Presence across editions (file sizes in bytes; md5 from `/tmp/dawndusk/hashes.txt` and `/tmp/track8/`)

| file | original 2049 | SE | TE |
|---|---|---|---|
| `TRACKS/TRACK8/roaddat.rom` | 34 (text stub: build stamp: host, login and date; omitted) | 338,944 | = SE |
| `TRACKS/TRACK8/dpath.rom` | 34 (same stub) | 384,000 (= original TRACK6 dpath) | = SE |
| `TRACKS/TRACK8/objects.rom` | absent | 1,905,832 | = SE |
| `TRACKS/TRACK8/textures.rom` | absent | 4,970,952 | = SE |
| `TRACKS/TRACK8/worlds.rom` | absent | 49,652 | = SE |
| `TRACKS/TRACK8/dobs.rom` | absent | 2 | = SE |
| `TRACKS/TRACK8/vlut.rom`, `vl_zpath.rom` | absent | 6,291,456 / 8,388,608, all zero | = SE |
| `TRACKS/DEV/TRACK8/*` | roaddat and dpath 34-byte stubs only | objects 972,384; textures 3,866,456; roaddat 605,264; worlds 62,344; progress 3,216; dpath 384,000 (= TRACK1); dobs 2 | = SE (all 7 hashed files) |
| `XPATH/xpath8.rwm`, `dev_xpath8.rwm` | absent (no XPATH dir) | 102,400 each | = SE |

"= SE" means byte-identical by md5. TRACK8 therefore entered in SE as unfinished content
and was carried unchanged into TE. TE's only TRACK8-related additions are the operator
options and the count-8 dev branch.
