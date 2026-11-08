# 044 — Track collision and track render: ground query + node visibility decompiled and validated

**Status**: the per-wheel road/ground query the car physics runs every tick
is decompiled 1:1 (13 functions) and matches the game **bit-for-bit on 380/380
wheel queries** across 20 consecutive-frame race dump pairs. On the render
side, the scenery cull, LOD choice and all three instance-matrix builders are
decompiled and reproduce the game's own frame state exactly (node flags
bit-exact; every drawn node's 64-byte G_MTX bit-exact; zero LOD mismatches) on
Track 1 and Track 4. Code: `gamecore/track/`, tools: `tools/track/`, test:
`gamecore/track/test.sh` (green).

Three of the four addresses this workstream was given are **not what their
names say** (details below): 0x8009DC50 is a scene-node flag walk, 0x800A377C is
a controller-pak service, 0x80096734 is a display-list relocator.

## 1. What was found

### 1.1 The address names were wrong — what is actually where

| addr | name in symbol_addrs / plan | what the code does (evidence) |
|---|---|---|
| 0x8009DC50 | `track_collision` | Recursive walk over the 0x44-byte scene nodes at 0x8012E700: returns 1 if any node in the chain (child +0x16, sibling +0x18) lacks hidden-bit `0x100<<viewport`. 50 instructions, no geometry. Used by 0x8009DD18 (node visible) from the scene walker 0x8009DD88. |
| 0x800A377C | `track_render_process` | Calls `osPfsFreeBlocks` 0x8000B240 (×3), `osPfsFileState` 0x8000A520, `memcpy`, `osCreateMesgQueue`/`osSendMesg`/`osRecvMesg`; single caller `jal` at 0x800C816C. A controller-pak/save service, not rendering → modes (ghost/save) workstream. |
| 0x80096734 | "interpreter" | F3DEX2 DL relocator in the loader thread (doc 041); spot-confirmed here: compares opcodes 0xDA/0xDC/0xE1, rewrites with 0xDE01 branches. |
| 0x800992AC | `track_render` / `music_thread_main` | Thread entry (id 10) — doc 041 verdict, not track. |
| 0x8009C8F0 | `track_geometry_process` | Correct: per-node LOD/distance decision + DL emission (non-ABI: node in s7). |

### 1.2 The real ground query (car physics → road)

Found by following car physics phase A (0x800CF06C, doc 024): its 4-wheel loop
calls **0x800C6AA0** per wheel with the wheel contact point `car+0x244[w]`,
and uses the returned height as suspension input
(`car+0x5CC = car+0x5DC_old − out.y`, `car+0x5EC = −that`, 0x800CF150).
Call tree (all decompiled in `track_collision.c`):

```
0x800C6AA0 wheel ground query
  floor(x), floor(z) via trunc.w.s (inline)
  0x800ACA9C grid_find  (start from car+0x3A0[w] cached leaf, climb parents)
    0x800AC9BC grid_descend (quadtree of 0x14-byte nodes, root [0x80124EEC])
  leaf.u16[6+q] (+0x10000 if leaf.byte3 & 0x10<<q) -> offset into [0x80152460]
  0x800ADCE0 polylist_decode (run-length u16s: 3-bit run, 13-bit index;
             last frame's poly car+0x5A0[w] is moved to the front)
  for each poly (skip types 5, 6, 15):
    0x800C3AD0 poly_test  (NON-ABI: reads caller s0/s2/s4/s5/s6/s7/fp/f20)
      0x800AD5D0 vidx_decode (trailing u16 = road segment index)
      0x800AD650 poly frame = s16[9] * 2^-14
      0x800A61B0 local = M * (pt - v0); reject if y <= -5 or y >= best
      edge tests in the poly plane; 0x800AD4C8 edge proximity (0.1 ft)
    keep lowest height in (-5, best)
  flag 0x2000 -> 0x800AD128 tube/half-pipe surface (+0x800ACFF8/0x800AD090)
  flag 0x1000 -> 0x800ACC18 smooth road (+0x800ACB74, 0x800ACBC4)
  write *surf = flags&0xF, car+0x61C/0x624/0x62C[w], car+0x648, frame -> car+0x310[w]
```

Data layout (pointers are RDRAM globals set at track load):

| global | table | format |
|---|---|---|
| [0x80124EEC] | grid nodes | 0x14 B: s16 parent, u8 childmask(bits0-3)+bigoffset(bits4-7) at +3, s16 xmin/xmax/zmin/zmax at +4..+0xA, u16[4] child-or-polylist at +0xC |
| [0x80152460] | poly lists | u8 count, then run-length u16 indices |
| [0x801497F8] | polys (4383 on T1) | 24 B: u16 flags (type 0-3, 0xF0 → car+0x61C, 0xF00 bank → car+0x624 with sign 0x8000, 0x1000 smooth, 0x2000 tube, 0x4000 visited), u16 attr (nverts low nibble), s16[9] plane frame, u16 vidx offset |
| [0x80152568] | vertex index lists | run-length (0xE0|n continuation byte), trailing u16 = road segment |
| [0x8015201C] | vertices | 8 B: s16 x,y,z + 5:5:5 fractions; **vertex 0 is world space, vertices 1..n-1 are in the poly's plane frame (y = 0) relative to vertex 0** |
| [0x80152034] | road segments (594 on T1) | 0x84 B: origin, 3x3 frame, lateral axis, edge normals, width/length/shear/taper/crown terms; count u16 at [[0x801526F0]] |

Surface semantics: the smooth-road path rebuilds the wheel frame from the
segment spline (normals lerped laterally and longitudinally, cross product for
up) and adds a cubic crown term — this is why the game's wheel frames differ
from the flat poly frames (doc 020's "slope physics" gap). Body/wall collision
is a separate, larger routine (0x800C6404, reached from phase A before the
wheel loop) — not decompiled yet.

### 1.3 Scene nodes, scenery cull, LOD, matrices

Scene nodes: 0x44-byte records at 0x8012E700 (403 on T1, 426 on T4); +0x08
points at the OBJS instance record (doc 040's 0x68-byte records), +0x14 is a
model id into the per-group model tables at 0x801161F4. Model record 0x58 B:
level count at +0x16, per-level switch distance at +0x0C+16k, level DL at
+0x20+16k, cull distance at +0x0C+16n.

- **0x8009EBC0 scenery cull** (doc 034 described it; now decompiled): nearest
  road-stretch box to the eye (0x68-byte boxes, list at [0x80149B80], x/z
  extents and a y floor, score = horizontal distance + height excess) → that
  stretch's 128-bit mask in the per-track table (jump table 0x80123B14, T1
  0x8011B898) → bit31 set/clear on the track's scenery nodes (T1 117, T4 121).
- **0x8009C8F0 front half — LOD**: distance eye→instance; skip if
  `cull × node.scale < d`; level = highest k with `d ≥ switch_k × scale`;
  forced level when node flag 4.
- **Matrix builders** (called by the walker 0x8009DD88 per node flags):
  0x8009D45C instance (rotation from the instance record), 0x8009D99C axes
  (global 4x4 at 0x80124EF0/0x80124F30, flags 0x10000/0x8000, optional scale
  copy to 0x801403D8), 0x8009D708 far backdrop (flag 0x400000: beyond 1600 ft
  pulled in to 1600 and shrunk). Output: RSP s15.16 Mtx with translation =
  (instance − eye) × 16. **Any |component| ≥ 2048 ft returns 0 and the node
  (and its subtree) is skipped — this is the game's effective draw distance
  in single-screen play** (the 2000 sentinel far-distance test in the walker,
  [0x80151AA0], only arms in split screen).

## 2. How it was validated

### 2.1 Wheel ground query — consecutive-frame RDRAM pairs

A private copy of the headless harness (`tools/track/m64/`, runs in
`/tmp/m64-track`) gained a burst trigger that dumps full RDRAM on N consecutive
frames. From `player_race.st`, 4 bursts × 6 frames were captured while
driving (`/tmp/m64-track/b1`).

Timing proof, not assumption: the integrator writes `car+0x238` (prevPos)
before moving the car, so a car took exactly one physics step between dump A
and dump B iff `B.prevPos == A.pos` bit-for-bit. For those cars, A's contact
points `car+0x244[w]` are exactly what B's query consumed. Harness
(`test_collision.c`) restores A's query inputs (cached grid leaf, previous
poly hint) and compares against B:

- grid leaf `+0x3A0[w]`, hit poly `+0x5A0[w]`, bank `+0x624[w]`, attr
  `+0x62C[w]` — exact;
- the 9-float ground frame `+0x310[w]` — **bit-exact**;
- height: `fl(A.+0x5DC[w] − out.y)` negated must equal `B.+0x5EC[w]`
  **bit-exact** (pins the query point and the smooth-road math exactly).

Result: **380/380** single-step wheel queries exact over 20 pairs
(paths: flat 0x0000 polys and smooth 0x1000 road both exercised, e.g. 8 flat +
8 smooth per pair in burst b). The 36 queries of two pairs are in-repo
fixtures (`coll_b0b1`, `coll_c4c5`, 270 KB of touched pages) and run in
`test.sh`. The stationary-countdown dump `rdram_new_true.bin` also reproduces
24/24 frames/polys/codes.

Finding along the way: **the player car runs two 1/60 s physics substeps per
frame (`car+0x634` = 1/60, `+0x638` = 60) while AI cars run one ≈1/30 s step**
(per-car dt 0.0322–0.0334); `prevPos` of the player sits exactly between the
two dumps. So the player's per-frame query uses an intermediate contact point
that no dump contains — player wheels are reported, not asserted.
Relevant to the physics integration (doc 028's "validate exact tick rate").

### 2.2 Render side — the game's own frame display list

`test_render.c` walks the frame display list the game built (found by its
`DB060000 00000000 / DE000000` header; two double-buffered lists at
0x80062390/0x80073D50), records every model-DL call with its preceding G_MTX,
and for every scene node:

1. rebuilds the node matrix with the decompiled builder and looks for a G_MTX
   with identical 64 bytes calling one of the node's level DLs
   → **every drawn node's matrix is bit-exact** (e.g. 142/142 a_00, 62/62 T4;
   all three builders exercised — a_00: 43 instance, 91 axes incl. the
   scaled-copy path, 8 far-backdrop; the flag-0x8000 axes variant has no nodes
   on T1/T4 and is unexercised);
2. compares the decompiled LOD choice with the level DL actually called
   → **0 mismatches** (1,481 drawn-node decisions over the 14 dumps, each with a bit-exact matrix), and no
   distance-culled node is drawn;
3. accounts for every LOD-visible node that is not drawn: scenery-masked
   (bit31), range-culled by the matrix builder (|d| ≥ 2048), or under a
   masked/culled ancestor; the remainder are depth≥1 child nodes
   (parent-relative transforms, walker recursion not decompiled) — **0
   unexplained** nodes, asserted;
4. inverts bit31 on all scenery nodes, re-runs 0x8009EBC0 with camera 0's
   eye: **all node flag words bit-exact** (403/403 T1, 426/426 T4);
5. DD18/DC50: no drawn node tests invisible (necessary condition only).

Passed on 14 dumps: 4 burst frames, `rdram_race2_true`, `rdram_race`,
`rdram_race3`, `rdram_menu`, `rdram_new_true`, `fr_1500`, `fr_1800`,
`full_a`, `full_b` (T1) and `rdram_T4` (T4).
In-repo fixtures: `render_t1_a00`, `render_t4` (≈460 KB).

## 3. Constraints / gotchas

- Build with `-ffp-contract=off`; every float op mirrors the MIPS op order
  (fused multiply-add breaks bit-exactness of the smooth-road frames).
- 0x800C3AD0 and 0x800ACB74 are **non-ABI** (caller s-registers / t0 carry
  arguments; 0x800AD4C8 takes its tolerance in f18 and clobbers f20). The C
  versions take explicit parameters; both ROM callers reload what is clobbered.
- The game code runs on RDRAM addresses: `track_mem.h` is a tiny local mirror
  so the track code did not depend on core while it was being written. On
  integration call `trk_mem_attach(gc_rdram)` (core mirror is big-endian, same
  layout) — no other change.
- Never compare a dump's contact points with the same dump's results: they
  are one integrator step apart (that alone produced the early ~1e-4 "diffs").
- Collision tables must be resident at their ROM addresses; today they come
  from race RDRAM (fixtures are ROM-derived bytes). The ROM-side loader that
  places them is not decompiled.

## 4. Open items (in priority order)

1. **Body/wall collision 0x800C6404** (+0x800C5644 per poly, 0x800C36A0
   resolve; uses 0x800C3AD0's prev-point path, which is compiled but
   unvalidated). This is what keeps the car on the road at walls — the main
   missing piece for M3's "cannot leave the road" acceptance. Same PAIR method
   applies (watch `car+0x22C` corrections and the 0x4000 visited bit).
2. **Tube surface 0x800AD128** (72 polys on T1, flags 0x2F00, around
   x 2500–2700, z 1350–1750): compiled, unvalidated — AI routes never enter
   it. Needs a scripted player drive or savestate on the tube.
3. Special-surface side effects in 0x800C6AA0 (types 3/4/7 with height
   < 0.25: ovl call 0x803914B4, 0x800C54F0, sound 0x80092360) — STUB (prints).
4. Rest of the scene walker 0x8009DD88 (recursion, child transforms with the
   rel flag, light/fog setup, CULLDL bbox emission) and the DL-emission tail of
   0x8009C8F0 — would let the Mac renderer reproduce the exact draw list
   including children; the depth-0 decisions here already give the visible
   set and matrices for top-level nodes.
5. ROM loader for the collision/scene tables per track (so the native build
   doesn't need dump-derived tables), and Tracks 2/3/5/6 runs of `test.sh`
   once dumps exist (T4 render already passes).

## 5. Integration recipe (Mac app, when the integration pass runs)

- Ground: per wheel per physics substep call
  `trk_wheel_ground(car_va, &car->contactsWorld1[w], out, &surf, car->wheelMat[w], w)`
  from the phase-A loop position; use `out[1]` as the height above ground,
  `surf` / `car+0x624/0x62C` as surface codes. Replaces `ground_path.json`
  (`groundHeight(e:s:)`, doc 020).
- Draw set: each frame run `trk_scenery_cull(0, eye, 0)`, then per top-level
  node skip bit31, `trk_node_visible`, `trk_node_matrix` (0 = beyond 2048 ft),
  `trk_node_lod_select` (0 = distance-culled) → draw the returned level DL with
  the returned matrix. This is the game's own pop-in/draw distance.
