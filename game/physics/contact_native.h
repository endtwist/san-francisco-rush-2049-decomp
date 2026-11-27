/*
 * contact_native.h -- the car-versus-track collision pass on native records: the contact record the wall pre-pass shares between faces, and the
 * readers of the road's collision data that the model keeps as untyped bytes.
 *
 * ContactRecord is the record phys_wheel_pre_pass owns for the length of one pass: the face that is pending (NULL: none), the face basis (nine floats;
 * the corner's face-space offset is m[3..5]), the corner and the edge that made the contact, and its depth. The functions that take it are
 * phys_face_contact (stores into it), phys_contact_apply (applies it) and phys_wheel_pre_pass (owns it).
 *
 * The collision grid cells, the polygon lists and the vertex-index lists of the road are big-endian bytes of the loaded road block (g_grid_base,
 * g_polylists and g_vidx point into it; the callees that decode them, coll_quad_find, trk_polylist_decode, trk_vidx_decode, take them as decoded
 * copies, which coll_native.c makes for the physics code), so a byte or halfword of them is read at its place (coll_u8, coll_u16). The faces
 * (CollPoly, g_polys) and the vertex table (CollVert, g_verts) are typed.
 */
#ifndef CONTACT_NATIVE_H
#define CONTACT_NATIVE_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_table.h"

typedef struct ContactRecord {
    const CollPoly *poly;     /* the pending face, NULL when there is none */
    f32 m[9];                 /* the face basis; the corner's face-space offset is m[3..5] */
    s16 idx;                  /* the corner */
    s16 edge;                 /* the box edge that crossed the face */
    f32 k;                    /* the depth */
} ContactRecord;

/* the native functions of the pass */
void phys_face_contact(Car *car, const CollPoly *face, ContactRecord *hit);
void phys_contact_apply(Car *car, const ContactRecord *col);

/* face `index` of the road's collision polygon table and vertex `index` of its vertex table (24- and 8-byte records: nat_table.h) */
static inline CollPoly *coll_face(u32 index)
{
    return NAT_TABLE_RECORD(CollPoly, g_polys, index, 24u);
}
static inline CollVert *coll_vert(u32 index)
{
    return NAT_TABLE_RECORD(CollVert, g_verts, index, 8u);
}

/* a byte / big-endian halfword of the road's collision data at its place in the road block */
static inline u32 coll_u8(const u8 *p)
{
    return p[0];
}
static inline u32 coll_u16(const u8 *p)
{
    return ((u32)p[0] << 8) | p[1];
}

/* the road queries of the pass on typed arguments (coll_native.c): the cell is the place of a grid node in the grid bytes (the pointer the car keeps
 * for each wheel) */
const u8 *coll_cell_find(const u8 *cell, s16 x, s16 y, s16 *slot);                     /* the node holding (x, y) from `cell` (NULL: the root), its quadrant slot; NULL: none */
void coll_list_decode(const u8 *src, s32 n, u16 *out, u32 marker);                      /* the n face indices of the polygon list at `src` */
s32 coll_grid_count(void);                                                              /* the grid nodes of the loaded road */
void coll_poly_decode(const u8 *bytes, CollPoly *out);                                 /* a polygon of the road block's bytes as a CollPoly */
s32 coll_vertex_indices(const CollPoly *face, u16 *index);                              /* the face's vertex indices: index[0 .. cnt); returns the stream's count */
s16 coll_poly_test(const CollPoly *face, const f32 wp[3], const f32 *last, f32 point[3], f32 *depth, s16 *vertex, f32 basis[9], f32 limit);
void coll_road_tube(u16 vertex, const f32 position[3], f32 point[3], f32 basis[9], f32 limit);
void coll_path_interp(u16 vertex, const f32 position[3], f32 point[3], f32 basis[9]);

/* floor of a coordinate as the game computes it: a negative non-integer is one lower than its truncation */
static inline f32 coll_floor(f32 f)
{
    if (f < 0.0f && (f32)pp_f2i_s32(f) != f)
        return f - 1.0f;
    return f;
}
#endif
