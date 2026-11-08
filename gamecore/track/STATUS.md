# gamecore/track — STATUS

Doc: `docs/044-track-render-collision.md`. Test: `gamecore/track/test.sh` (green).
Fixtures: `fixtures/coll_*.pages|txt` (wheel queries, consecutive-frame race
dumps), `fixtures/render_*.pages(.start)` (Track 1 + Track 4 frame state).

Validation key:
- **PAIR** = re-run on dump A's wheel contact points, compared with what the ROM
  wrote in dump B (next frame) for every AI wheel whose car took exactly one
  integrator step (B.prevPos == A.pos bit-for-bit): grid leaf, hit poly,
  surface codes, 9-float ground frame and height, all bit-exact.
  380/380 across 20 frame pairs (`/tmp/m64-track/b1`), 36 in-repo fixtures.
- **DLMTX** = matrix rebuilt and compared byte-for-byte (64 bytes) against
  the G_MTX the game emitted in the same frame's display list.
- **DLLOD** = per-node LOD/distance decision compared with which model DL the
  frame display list actually calls for that node.
- **FLAGS** = node flag words re-derived and compared bit-exact (403/403 T1,
  426/426 T4).

| function | addr | tier | validation | state |
|---|---|---|---|---|
| wheel ground query (`trk_wheel_ground`) | 0x800C6AA0 | T1 | PAIR | done (special-surface side effects types 3/4/7 STUB) |
| grid leaf find | 0x800ACA9C | T1 | PAIR (grid leaf) | done |
| grid descend | 0x800AC9BC | T1 | PAIR | done |
| poly-list decode | 0x800ADCE0 | T1 | PAIR (hint ordering) | done |
| vertex-index decode | 0x800AD5D0 | T1 | PAIR | done |
| poly matrix decode | 0x800AD650 | T1 | PAIR (flat-poly frames) | done |
| point-over-poly test (non-ABI) | 0x800C3AD0 | T1 | PAIR (wheel path, prev==NULL); body path (prev!=NULL) compiled, unvalidated | done / partial |
| edge proximity | 0x800AD4C8 | T1 | PAIR (edge-zone hits occur in fixtures) | done |
| 3x3 * vec | 0x800A61B0 | T1 | PAIR | done |
| segment-local transform (t0 arg) | 0x800ACB74 | T1 | PAIR | done |
| lerp3 | 0x800ACBC4 | T1 | PAIR | done |
| smooth road surface (flag 0x1000) | 0x800ACC18 | T1 | PAIR (heights + frames, 12+ wheels/pair) | done |
| tube/half-pipe surface (flag 0x2000) | 0x800AD128 | T1 | **compiled, UNVALIDATED** (AI routes never cross the 72 tube polys) | partial |
| matrix row rotate (1,2) | 0x800ACFF8 | T1 | unvalidated (tube path only) | compiled |
| matrix row rotate (0,1) | 0x800AD090 | T1 | unvalidated (tube path only) | compiled |
| node chain visible | 0x8009DC50 | T1 | DLLOD consistency (no drawn node fails it) | done (necessary-condition validation only) |
| node visible | 0x8009DD18 | T1 | same | done (necessary-condition validation only) |
| scenery cull | 0x8009EBC0 | T1 | FLAGS (T1, T4, 6 game states) | done |
| LOD select (front of track_geometry_process) | 0x8009C8F0 (0x8009C8F0-0x8009CBE4) | T1 | DLLOD: 0 mismatches over 1,481 drawn nodes, 14 dumps (T1+T4) | done for depth-0 nodes; DL emission tail not decompiled |
| instance matrix | 0x8009D45C | T1 | DLMTX | done |
| axes matrix (flags 0x10000/0x8000) | 0x8009D99C | T1 | DLMTX (0x10000 path incl. scaled-copy, e.g. 91 nodes in a_00) | done |
| far-backdrop matrix (flag 0x400000) | 0x8009D708 | T1 | DLMTX (2-8 nodes per dump) | done |
| walker matrix-path excerpt | 0x8009DD88 (0x8009DF48-0x8009E158) | T1 | DLMTX; 0x8000 branch (R=0x80124F30) has no nodes on T1/T4 → unexercised | done (rest of walker not decompiled) |
| body/wall collision | 0x800C6404 (+0x800C5644, 0x800C36A0) | — | — | NOT STARTED (next) |
| scene walker (full) | 0x8009DD88 | — | — | NOT STARTED |
| track_geometry_process DL emission | 0x8009C8F0 tail | — | — | NOT STARTED |
| 0x800A377C ("track_render_process") | 0x800A377C | — | — | NOT TRACK: controller-pak/save service (osPfs*), see doc 044 |
| 0x80096734 ("interpreter") | 0x80096734 | — | — | NOT TRACK: F3DEX2 DL relocator in the loader thread (doc 041), spot-confirmed |
| 0x800992AC | 0x800992AC | — | — | NOT TRACK: music/loader thread entry (doc 041 verdict) |

Integration: `trk_mem_attach(gc_rdram)` (core mirror, big-endian) and call
`trk_wheel_ground(car_va, contact, out, &surf, mat, wheel)` per wheel; the
track collision tables must be resident in the mirror at the ROM addresses
(today: from a race dump; ROM-side loader not decompiled).
