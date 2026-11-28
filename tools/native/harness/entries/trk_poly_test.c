/*
 * trk_poly_test -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_track_b5.h"
#include "../tools/native/harness/nat_thunk_b6.h"

s32 trk_vidx_decode(const u8 *input, s32 n, s16 *out);

s16 trk_poly_test(const CollPoly *poly, const VertV *verts, s32 vert_count, const u8 *vidx, const f32 wp[3], const f32 *q, f32 pt[3],
                  f32 *bound, s16 *outIdx, f32 mat[9], f32 zmin);

static PPRet dc_thunk_trk_poly_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s32 vert_count = 65536;           /* the decoded indices are u16: the whole range the table can be indexed by (the call does not read the header's count) */
        u32 poly_n64 = a[0].v.i, wp_n64 = a[1].v.i, q_n64 = a[2].v.i, pt_n64 = a[3].v.i, bound_n64 = a[4].v.i, idx_n64 = a[5].v.i, mat_n64 = a[6].v.i;
        CollPoly poly;
        VertV *verts = (VertV *)calloc((size_t)vert_count, sizeof *verts);     /* only the vertices the call reads are filled in (below) */
        f32 wp[3], q[3], pt[3], bound, mat[9];
        s16 out_idx = nt_get_s16(idx_n64);
        u8 stream[15 * 3 + 16];
        s32 j;

        poly.type = nt_get_u16(poly_n64);
        poly.cnt = nt_get_u16(poly_n64 + 2);
        for (j = 0; j < 9; j++)
            poly.body[j] = nt_get_s16(poly_n64 + 4 + 2u * (u32)j);
        poly.off = nt_get_u16(poly_n64 + 22);
        {   /* the polygon's decoded vertex indices name the vertices the call reads: the table is read at those only (the whole table is 512 KB).
             * The call reads the first two decoded indices whatever the polygon's count (0 when it names none). */
            u32 names = (u32)(poly.cnt & 15);
            u32 read = names > 2 ? names : 2;
            s16 decoded[15 + 32];
            u32 base = nat_map_n64(g_verts);

            memcpy(stream, g_vidx + (u16)poly.off, names * 3 + 16);     /* g_vidx is the host pointer of the decoded index stream (road_tables_init) */
            memset(decoded, 0, sizeof decoded);
            trk_vidx_decode(stream, (s32)names, decoded);
            for (j = 0; j < (s32)read; j++) {
                u32 v = (u16)decoded[j];
                u32 p = base + 8u * v;

                verts[v].x = nt_get_s16(p);
                verts[v].y = nt_get_s16(p + 2);
                verts[v].z = nt_get_s16(p + 4);
                verts[v].w = nt_get_u16(p + 6);
            }
        }
        nat_ld_f32v(wp_n64, wp, 3);
        if (q_n64)
            nat_ld_f32v(q_n64, q, 3);
        nat_ld_f32v(pt_n64, pt, 3);
        nat_ld_f32v(mat_n64, mat, 9);
        bound = nt_get_f32(bound_n64);
        nat_foreign_add(poly_n64, sizeof poly, &poly, sizeof poly, 0, 0, "poly");
        nat_foreign_add(pt_n64, sizeof pt, pt, sizeof pt, 0, 0, "pt");
        nat_foreign_add(mat_n64, sizeof mat, mat, sizeof mat, 0, 0, "mat");
        r.i = (u32)(s32)trk_poly_test(&poly, verts, vert_count, stream, wp, q_n64 ? q : NULL, pt, &bound, &out_idx, mat, a[7].v.f);
        nat_foreign_remove(&poly);
        nat_foreign_remove(pt);
        nat_foreign_remove(mat);
        nat_st_f32v(pt_n64, pt, 3);
        nat_st_f32v(mat_n64, mat, 9);
        nt_put_s16(idx_n64, out_idx);
        nt_put_f32(bound_n64, bound);
        free(verts);
    }
    return r;
}
const PPPortInfo dc_info_trk_poly_test = { "trk_poly_test", 0x800C3AD0u, "iiiiiiif", 'i', 16, dc_thunk_trk_poly_test, 'g' };