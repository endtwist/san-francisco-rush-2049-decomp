# 094: Extra tracks ("xtrack"): the two unseen arcade courses as opt-in playable tracks

**Extra, non-original content.** These are opt-in only and off by default. With the setting off,
the game is the ROM-faithful build: no resource, table, code path or gate changes. The courses
are the unfinished SE/TE arcade courses decoded in docs/092:
- `assets/arcade_cut/track8_sf`: `/TRACKS/TRACK8`, collision block `STUNT_TRACK2`, a San
  Francisco loop;
- `assets/arcade_cut/dev_track8_isleman`: `/TRACKS/DEV/TRACK8`, block `ISLE_MAN`, an Isle of
  Man-style circuit.

Lane files: `tools/xtrack/**`, `docs/093-n64-road-format.md`, `docs/094-xtrack-plan.md` (this doc; first numbered 093, renumbered by the batch 12 audit). Phase 1 (this batch) built the collision pipeline
and checked it against ground truth. The format and the rules are in
**docs/093-n64-road-format.md**. No gamecore or app code was written. The hooks the later phases
need are specified in sec. 4 for the owning lanes.

## 1. Approach (option B of docs/091, made low-risk by ground truth)

Arcade TRACK1–5 are the N64 track1–5 courses (docs/091; drone paths match at 1.00). That makes
the N64 ROM's own resources an answer key for every converter. Phase 1 found that the N64 road
resource is a **re-encoding of the arcade roaddat**:
- segments = the arcade PATH floats;
- polys = arcade SURF records;
- the same quadtree descent rule;
- the N64 smooth-road routine 0x800ACC18 = arcade `fPathInterp`.

The frame change is an exact signed permutation with no offset. So the "high risk" road
converter of docs/091 sec. 6 is now a measured, mostly mechanical conversion. The quadtree, the
segment order and the movers are synthesized; each is justified in the format doc.

## 2. Phase 1 results (done)

| item | result |
|---|---|
| N64 road format | fully mapped: header, 8 sections, every segment field, movers table (docs/093-n64-road-format.md sec. 1–2); all 19 levels parse to the exact file size |
| frame change | N64 = T·road, T = [[0,1,0],[0,0,−1],[1,0,0]], no translation; frames T·Uᵀ·Tᵀ; arcade vertex k = v0 + uvs·v_k (sec. 3) |
| segment conversion | 261 forward TRACK1 pairs: origin, frame, ve, fwidth, m1l/m1r exact; vl/vr ≤ 1.4·10⁻³; wl/wr ≤ 0.09 ft (p99 0.03); the "halve, ¼/¾" re-parameterisation is measured |
| quadtree synthesis | N64 track1 with only its quadtree rebuilt: 1,407 vs 1,413 nodes. The ground query is **bit-identical at 7,454 of 7,455 test points**; the one exception is a poly that the rebuilt list includes and the N64 list leaves out (the N64 lists miss the exact-overlap set on 13 of 4,022 leaves) |
| ground, shared road | converted arcade TRACK1 vs N64 track1, decompiled query: **97.5% of 1,566 road points within 1/32 ft**, normals median 0.04° (97.7% < 1°), surface type 99.1% |
| ground, all drivable N64 polys | 76.9% within 1/32 ft, 86.7% within 0.5 ft. The rest is the consumer re-work (tube, reversed and re-derived sections, re-made terrain) |
| cut courses converted | TRACK8 204 KB (2,589 polys, 221 segs), DEV 383 KB (4,935 polys, 486 segs). Self-query finds ground at 99.97% / 99.99% of poly points. Within every N64 field limit |
| driving test | sec. 5: on converted arcade TRACK1, AI cars race the same distance as on N64 track1 (within 0.1–0.8% over 3,600 ticks, 0 faults, nobody falls out); the only fall-outs are in the N64-only tube section |
| bug found outside the lane | `tools/arcade/export_gltf.py` places non-first collision vertices with `uvsᵀ·v` instead of `uvs·v`, so the docs/092 collision glTFs are wrong away from vertex 0. One-line fix plus a re-rip (owner of tools/arcade) |

**Synthesized in phase 1** (each justified in the format doc sec. 4.2):
- the quadtree and poly lists (validated by the requad control);
- the segment re-indexing when `pathloop > 0` (one duplicated record);
- poly attr upper bits = 0;
- arcade boost bits dropped;
- degenerate surfaces dropped and >15-vertex surfaces fan-split;
- no movers.

Everything else comes straight from the data.

## 3. Remaining phases

Efforts are for one focused engineer. "Hook" means code another lane owns; the hooks are
specified here.

### Phase 2: route / AI path (dpath / xpath → N64 route `0x9E+L`), 4–6 d

- **The N64 route format must be mapped first**, in the same way: arcade TRACK1 `dpath.rom` /
  `xpath1.rwm` against `158_route_TRACK1.bin` (30,626 B). What is known so far:
  - u16 k at +0, u16 n at +8, then n × 0x50-byte nodes (f32 pos[3], heading, links);
  - then tables that are not decoded (docs/069 sec. 2.5);
  - TRACK1 starts `0013 0000 0000 0000 0006 …`.
- The decomp side: the AI driver (docs/032, docs/067) and its route readers.
- **Sources per course:**
  - TRACK8 has no drone path of its own (its dpath is the TRACK6 placeholder, docs/091). Its
    route must come from the roaddat PATH loop (nodes 14→219, closed, 21,247 ft) plus the
    segment frames, for heading and width. This is synthesis, justified by the arcade's own use
    of PATH as the road centre spline. The AI speeds are unknown: derive them from curvature
    with the N64 track1 route's own speed / curvature relation, measured on track1.
  - DEV/TRACK8: `xpath8.rwm` points 0..796 (on the collision, median 0.2 ft). Only the position
    fields of XPATH are decoded; decoding the rest against xpath1 / track1 is part of this
    phase.
- **Check:** AI cars lap the course in the headless runner with no resets, and in track1 the
  converted route is equivalent to the real one (AI lap times within a few %).

### Phase 3: checkpoints, progress, laps, 4–7 d

- **TRACK8:** `CHK_01..06` are placed objects in worlds.rom; they lie within 14 ft of
  rushtherock "track 2" `InitTrack1CPs` (docs/091). Positions come straight from the data. The
  checkpoint planes or radii must use the N64 checkpoint record format; map that against N64
  track1's own checkpoint tables (per-level code tables, docs/066 race completion).
- **DEV/TRACK8:** decode `progress.rom` (3,216 B). The head is `u32 2, u32 63`, then records
  with u16 ids and float plane-like triples (for example (0.596, 0.804, 108.8)), which suggests
  progress planes. Decode against the arcade TRACK6/7 progress files and their N64 track5/6
  counterparts (the ground-truth pair, docs/091). Checkpoints are otherwise inferred from the
  START / CKPT / FINISH banner objects, and that inference would be labelled.
- **N64 progress / wrong-way** come from the road segments, which phase 1 already supplies.
  Check that the segment order gives monotone progress around the loop. The re-indexing in
  phase 1 keeps the loop contiguous from segment 0.
- Lap count and times: host-side table rows for the new levels. TE's operator default for
  "Track 8" laps is 8 (docs/091). Use 3 like every other track, or follow TE; this is an owner
  choice.

### Phase 4: placement and geometry: host-side model substitution, 4–6 d

- The arcade art is far over the N64 budget (200 / 100 textures up to 256², 28k / 9.6k
  triangles; docs/091 sec. 4). Draw it **host side**:
  - substitute GLB + PNG from `assets/arcade_cut/<course>/` (generated, local) through the app's
    model substitution (docs/065 sec. 6);
  - one placement resource with a minimal BE container naming one root object, as docs/069 sec. 5
    option 2 does for DM9/DM10.
- The glTF is in feet, frame (east, up, south). The N64 world is (east, up, north), so the
  substitution transform is z → −z: an exact mirror in z, with triangle winding flipped.
- Sky: the TRACK8 sky box objects (`SKY0xA`, `SKYTOP1`) and DEV `M_CLD*` are already in the glTF;
  draw them as a backdrop (no far-clip).
- Visual scenery cull (the 0x8009EBC0 road-stretch masks) is not needed for host draws: set all
  visible.
- **Hook (app / renderer lane):** substitution keyed by level id ≥ 19 with a whole-course GLB
  and no per-node DLs.

### Phase 5: new level slots 19 / 20 through the docs/069 shim, 3–4 d

- The four resources per level are geometry `0x65+L`, placement `0x78+L`, road `0x8B+L` and
  route `0x9E+L`. Ids are dense, so levels 19 and 20 cannot extend the ROM table.
- **Hook (loader lane, gamecore/boot `boot_res.c` / core `gc_res_*`):** when the extras setting
  is on, map (family, level ≥ 19) to `Resources/extra/<course>/{geom,place,road,route}.bin`.
  These are generated locally by `tools/xtrack/build_extra.py` (phase 5 deliverable) and never
  enter `MANIFEST.txt` or the ROM-faithful set.
- **Hook (gamecore core / race lane):** the per-level code tables (names, props `0x52+track`,
  texture animation 0x8011A840, flipbooks 0x8011A31C, cull masks, laps / checkpoints / times,
  music, sky / fog) need rows 19 and 20:
  - in a host-side extension table consulted only for level ≥ 19;
  - alias props, animation and flipbooks to "none", cull masks to all-visible, and music to an
    existing track's song (owner choice).
- **Check:** with the setting off, the full gate set is byte-identical (no new code path is
  reached). With it on, the race load reaches the first race frame on level 19 with 0 faults.

### Phase 6: menu entry behind an app setting, 2–3 d

- A new `Settings.extraTracks` (`RUSH_EXTRA_TRACKS=1` / user default `ExtraTracks`), modelled
  on the "Show EXIT GAME" extra (`Rush2049-Mac/Sources/Core/Settings.swift`, docs/084 sec. 3b).
  Off: SELECT TRACK is the ROM's own.
- On: SELECT TRACK gets two extra entries after TRACK 6, with names "SF LOOP" and "ISLE"
  (labelled extra). Minimap: TRACK8 has no minimap texture, so draw an outline from the
  converted road (synthesized, labelled). Track icon: a frame from the previews.
- **Hook (frontend lane):** the track-count and name tables in the select-track screen
  (docs/076), extended only when the setting is on.

### Phase 7: sky and fog, 1–2 d

- Lighting and fog are not in the arcade files (docs/092 sec. 4). Use the N64 per-level fog /
  sky colour row of the closest N64 track (TRACK8 → track2's daylight look; DEV → a daylight
  row), as table rows in the phase 5 extension.
- Owner-tunable. Labelled as chosen, not recovered.

### Phase 8: validation and polish, 4–6 d

- Headless: AI laps and player script laps on both courses: no resets, laps counted, the
  wrong-way logic correct.
- Collision parity on arcade TRACK2–5 vs N64 track2–5, using the same `validate_track1.py`
  method (more ground truth, cheap).
- Moving collision: none on these courses.
- Water: type 0x22 on 16 TRACK8 surfaces. Check the N64 water handling on track1's 16 water
  polys.

### Effort

| phase | effort |
|---|---|
| 1 collision pipeline (done) | — |
| 2 route | 4–6 d |
| 3 checkpoints / progress | 4–7 d |
| 4 geometry substitution | 4–6 d |
| 5 level slots + tables (hooks in 3 lanes) | 3–4 d |
| 6 menu + setting | 2–3 d |
| 7 sky / fog | 1–2 d |
| 8 validation | 4–6 d |
| **total remaining** | **~4.5–7 weeks** |

## 4. Milestones

1. **M1 (first drivable target): "drive the SF loop's converted collision with geometry
   drawn."** Needs phase 4 and a reduced phase 5: the road resource only, through the shim, on a
   dev switch. Route and placement stay aliased to an existing track, so the AI is off. Size:
   **~1.5 weeks** after phase 1.
   - Dev path: the existing `drive_cmp` mechanism already swaps a road resource into a running
     race. The same swap in the app behind a dev env var (for example
     `RUSH_XTRACK_ROAD=<file>` at the first race frame, with the car moved to PATH node 14) gives
     a drivable collision test with no menu or table work.
2. **M2:** AI laps on both courses (phases 2 and 3).
3. **M3:** a selectable menu entry behind the setting, with a full race (phases 5–7).
4. **M4:** validated and documented (phase 8). The gate set with the setting off is unchanged.

## 5. Phase-1 driving test

`tools/xtrack/drive_cmp.sh 0 3600 0 real /tmp/xtrack-out/track1_requad.bin
/tmp/xtrack-out/track1_conv2.bin`, run through `tools/harvest/slot.sh`, log in
`/tmp/xtrack-out/logs/drive_t1_s0.txt`. Analysis: `tools/xtrack/drive_stats.py`.

Same harness style as `tools/gate/walls_rom.c` / `SelfTest.walls()`:
- the game's own TRACK 1 start (first race frame, car 0), AI on, 3,600 ticks;
- the player at full throttle, either straight (stick 0) or with constant stick −40;
- for each variant the road resource is swapped in at tick 0 and the ground caches of every car
  are cleared;
- the watched free RDRAM range stays zero through the `real` run, and every variant has 0
  faults.

One run of all three variants takes about 7 s.

Positions are compared with `real` per car. "|d|" is the 3-D position difference, "race dist"
is the game's own race distance (`GcbCar.raceDist`, from the unchanged route), and "driven" is
path length. Stick 0:

| car | requad: first \|d\|>1 ft (tick) | requad: \|d\| at 3600 | conv: driven (real) ft | conv: race dist (real) ft | conv: \|d\| at 1200 / 3600 ft | conv: min y |
|---|---|---|---|---|---|---|
| 1 (AI) | never | 0.15 | 11,206 (11,215) | 11,323 (11,332) | 6.1 / 8.5 | 496.4 |
| 2 (AI) | never | 0.10 | 10,898 (10,825) | 10,943 (10,872) | 2.6 / 71.0 | 500.1 |
| 3 (AI) | never | 0.19 | 10,734 (10,661) | 10,679 (10,606) | 3.9 / 73.3 | 500.1 |
| 4 (AI) | never | 0.02 | 9,734 (9,705) | 9,692 (9,664) | 25.0 / 28.0 | 498.0 |
| 5 (AI) | 2,100 (chaotic split) | 556 | 8,487 (8,425) | 8,530 (8,468) | 23.2 / 62.9 | 496.1 |
| 0 (player, straight) | 2,800 (chaotic split) | 391 | 9,058 (7,308) | 8,361 (6,588) | 43.5 / 1,785 | 500.2 |

**Reading the table.**
- **requad (control: N64 track1, quadtree rebuilt).** Four of the six cars stay on the reference
  path to ≤ 0.2 ft over 3,600 ticks (~2 miles each). The other two split late at one contact.
  The rebuilt lists hold the same polys in a different order, so the order only matters at exact
  ties. This is the noise floor of the method.
- **Converted arcade TRACK1.**
  - Every AI car drives the course on the converted collision: driven distance and race
    distance are within 0.1–0.8% of the real run, nobody falls out (min y equals the real run),
    and there are 0 faults.
  - Positions stay within 8–73 ft (AI) after a minute of racing. That is the same race with
    slightly different contacts, as expected from the shared-road ground match (97.5% within
    1/32 ft) and the consumer re-work elsewhere.
- **Stick −40 (the player circles).**
  - AI race distances are within 0.8–10% of real. The 10% is car 4 (+818 ft), whose real run had
    an incident; requad shows the same car splitting.
  - **The player falls out (min y −177)**, repeatedly, at x 2,410–3,850, z 1,330–1,570, and the
    game's own car reset brings it back each time. That is **the N64-only tube section**
    (docs/044: tube polys at x 2,500–2,700, z 1,350–1,750; N64 segments 0–49 match no arcade
    PATH). Arcade TRACK1 has no collision there, so this is the expected course difference, not
    a converter fault.

**Verdict.** The converted collision is functionally equivalent where the two courses are the
same: identical ground for 97.5% of shared-road points, and AI cars race the same distances to
within 1%. The places where they differ are the N64 consumer additions.

## 6. Blockers and risks

- **None for phase 1.**
- The later phases need hooks in the loader, frontend and core lanes (sec. 3), which this lane
  must not write.
- The N64 route format and the checkpoint tables are not mapped. They are the main unknowns for
  phases 2 and 3, and the same ground-truth method applies.
- Licensing: generated outputs (converted resources, GLBs) stay local, as with docs/069 and
  docs/092. Raw `.rom` bytes are never committed. The converters and docs are what get shipped.
