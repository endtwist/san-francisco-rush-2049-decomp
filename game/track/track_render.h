/*
 * track_render — declarations for scene-node visibility and level of detail.
 *
 * Scene nodes are 0x44-byte records at 0x8012E700. +0x00 is the flag word (bit
 * 31: scenery mask disabled; 0x100 << vp: hidden in viewport vp; bit 2: forced
 * level, level = flags & 3; bit 3: always measure). +0x08 points at the 0x68-byte
 * instance record (translation at +0x24), +0x0C is the level-of-detail distance
 * scale, +0x14 the model id (table at 0x801161F4 + (id >> 10) * 8, record (id &
 * 0x3FF) * 0x58), +0x16 the first child and +0x18 the next sibling (-1 for none).
 * A model record (0x58 bytes) has the level count n at +0x16, level k's switch
 * distance at +0x0C + 16k, its display list at +0x20 + 16k, and the cull distance
 * at +0x0C + 16n (0 never culls by distance). Camera k is at 0x80150B70 + k *
 * 0x98 with the eye position at +0x24.
 *
 * ROM: none (C helper)
 */
#ifndef TRACK_RENDER_H
#define TRACK_RENDER_H

#include "track_mem.h"

#define TRK_NODES        0x8012E700u
#define TRK_NODE_STRIDE  0x44u
#define TRK_MODEL_TABS   0x801161F4u
#define TRK_CAMERAS      0x80150B70u
#define TRK_CAMERA_STRIDE 0x98u
#define TRK_SCENE_BOXES  0x80149B80u   /* ptr to 0x68-byte road-stretch boxes  */
#define TRK_TRACK_INDEX  0x8014978Cu   /* s8 track index                        */
#define TRK_SCENERY_CNT  0x8011E748u   /* u8[track] scenery node count          */
#define TRK_SCENERY_FIRST 0x80149D90u  /* s16 first scenery node index          */
#define TRK_SCENERY_OFF  0x8014061Au   /* s8: nonzero disables all scenery       */
#define TRK_SCENERY_JT   0x80123B14u   /* jump table: per-track mask table bases */

/* 0x8009DC50: 1 if any node in the chain starting at `node` (following child
 * +0x16 recursively and sibling +0x18 iteratively) lacks hidden bit vp. */
s32 trk_node_chain_visible(u32 node, s32 vp);
/* 0x8009DD18: 1 if node lacks hidden bit vp, else whether any descendant does */
s32 trk_node_visible(u32 node, s32 vp);

/* 0x8009EBC0 on the RDRAM mirror (the converted function, native state, is trk_scenery_cull in trk_scenery_cull.c): scenery culling. Finds the road-stretch box nearest `pos`
 * (camera eye), reads that stretch's 128-bit mask from the per-track table
 * and sets/clears node flag bit31 for the track's scenery nodes. Returns the
 * stretch ordinal chosen (-1 if none) for diagnostics (ROM returns void). */
s32 trk_scenery_cull_mirror(s32 vp, const f32 pos[3], s32 force_all);

/* Front half of 0x8009C8F0 (scene_node_model_draw): distance cull + LOD
 * level choice for one node, case depth a2 == 0 (node position relative to
 * camera vp). Returns the chosen level display list (0 = node skipped) and
 * writes the distance the ROM stores at [0x80124EE8] to *dist_out. The DL
 * emission that follows (matrix, fog, geometry mode) is NOT decompiled yet. */
u32 trk_node_lod_select(u32 node, s32 vp, s32 *level_out, f32 *dist_out);

/* ---- node matrix builders (RSP s15.16 Mtx, 64 bytes big-endian) ---------
 * All return 0 when any |pos - eye| component reaches 2048 (s15.16 limit
 * after the x16 world scale) — this is the game's effective draw-distance
 * cull for single-screen play. rel != 0: position already camera-relative. */
/* 0x8009D99C: rotation from a 4x4 float matrix at R (rows 0..2 transposed) */
s32  trk_mtx_axes(s32 vp, u32 R, u32 pos, u8 out[64], f32 scale, s32 rel);
/* 0x8009D45C: instance matrix from the 0x68-byte instance record */
s32  trk_mtx_instance(s32 vp, u32 obj, u8 out[64], f32 scale, s32 rel);
/* 0x8009D708: far backdrop (node flag 0x400000): beyond 1600 ft the whole
 * object is pulled in to 1600 and shrunk by the same factor. Never culls. */
void trk_mtx_far(s32 vp, u32 obj, u8 out[64], f32 scale, s32 rel);
/* 0x8009DD88 excerpt 0x8009DF48..0x8009E158: matrix path selection per node
 * flags. Returns 1 built, 0 culled (range), -1 node has no matrix (0x80). */
s32  trk_node_matrix(u32 node, s32 vp, u8 out[64], s32 rel);

#endif
