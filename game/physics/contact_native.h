/*
 * contact_native.h -- the car-versus-track collision pass on native records: the contact record the wall pre-pass shares between faces, and the
 * readers of the road's collision data that the model keeps as untyped bytes.
 *
 * ContactRecord is the 48-byte record phys_wheel_pre_pass owns for the length of one pass: the face that is pending (0: none), the face basis
 * (nine floats; the corner's face-space offset is m[3..5]), the corner and the edge that made the contact, and its depth. The functions that
 * take it are phys_face_contact (stores into it), phys_contact_apply (applies it) and phys_wheel_pre_pass (owns it).
 *
 * The collision grid cells, the polygon lists and the vertex-index lists of the road are loader-owned bytes the model has no typed members for
 * (g_grid_base, g_polylists and g_vidx are plain words; the callees that decode them, coll_quad_find, trk_polylist_decode, trk_vidx_decode,
 * take them as gathered copies, which coll_native.c makes for the physics code), so a byte or halfword of them is read by its N64 address (coll_u8, coll_u16).
 * The faces (CollPoly, g_polys) and the vertex table (CollVert, g_verts) are typed.
 */
#ifndef CONTACT_NATIVE_H
#define CONTACT_NATIVE_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"

typedef struct ContactRecord {
    const CollPoly *poly;     /* +0: the pending face, NULL when there is none */
    f32 m[9];                 /* +4: the face basis; the corner's face-space offset is m[3..5] */
    s16 idx;                  /* +40: the corner */
    s16 edge;                 /* +42: the box edge that crossed the face */
    f32 k;                    /* +44: the depth */
} ContactRecord;

/* the native functions of the pass */
void phys_face_contact(Car *car, const CollPoly *face, ContactRecord *hit);
void phys_contact_apply(Car *car, const ContactRecord *col);

/* face `index` of the road's collision polygon table (24 bytes each) and vertex `index` of its vertex table (8 bytes each): the tables are loader
 * data the model has no array for, so each record is made at its N64 address, as the movcoll functions do */
static inline CollPoly *coll_face(u32 index)
{
    return (CollPoly *)nat_obj_at(NAT_SID_CollPoly, nat_map_n64(g_polys) + index * 24u);
}
static inline CollVert *coll_vert(u32 index)
{
    return (CollVert *)nat_obj_at(NAT_SID_CollVert, nat_map_n64(g_verts) + index * 8u);
}

/* a byte / big-endian halfword of the road's collision data at an N64 address (untyped loader bytes) */
static inline u32 coll_u8(u32 n64)
{
    return (nat_ld_u32(n64 & ~3u) >> (24 - 8 * (n64 & 3u))) & 0xFFu;
}
static inline u32 coll_u16(u32 n64)
{
    return (nat_ld_u32(n64 & ~3u) >> (16 - 8 * (n64 & 2u))) & 0xFFFFu;
}

/* the road queries of the pass on typed arguments (coll_native.c): the cell is the address of a grid node (the word the car keeps for each wheel) */
u32 coll_cell_find(u32 cell, s16 x, s16 y, s16 *slot);                                  /* the node holding (x, y) from `cell` (0: the root), its quadrant slot; 0: none */
void coll_list_decode(u32 src, s32 n, u16 *out, u32 marker);                            /* the n face indices of the polygon list at `src` */
s32 coll_vertex_indices(const CollPoly *face, u16 *index);                              /* the face's vertex indices: index[0 .. cnt); returns the stream's count */
s16 coll_poly_test(const CollPoly *face, const f32 wp[3], const f32 *last, f32 point[3], f32 *depth, s16 *vertex, f32 basis[9], f32 limit);
void coll_road_tube(u16 vertex, const f32 position[3], f32 point[3], f32 basis[9], f32 limit);
void coll_path_interp(u16 vertex, const f32 position[3], f32 point[3], f32 basis[9]);

/* floor as the ROM computes it for a coordinate: a negative non-integer is one lower than its truncation */
static inline f32 coll_floor(f32 f)
{
    if (f < 0.0f && (f32)pp_f2i_s32(f) != f)
        return f - 1.0f;
    return f;
}
#endif
