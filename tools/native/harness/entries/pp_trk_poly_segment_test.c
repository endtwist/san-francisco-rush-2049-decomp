/*
 * pp_trk_poly_segment_test -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the native function takes the vertex table and the vertex index stream as parameters that the
 * original read from the state (g_verts, g_vidx). The entry gathers what the call reads: the points and the polygon record, the index stream of the
 * polygon and the vertices its indices name (the table itself is loader data of unknown length), and writes the results back by word.
 */
#include <stdlib.h>
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"
#include "../tools/native/harness/n64_thunk_b6.h"

typedef struct TrkVert { s16 x, y, z; u16 w; } TrkVert;

s32 trk_vidx_decode(const u8 *input, s32 n, s16 *out);
s16 pp_trk_poly_segment_test(const f32 *p1, const f32 *p2, f32 *out, const CollPoly *poly, s16 *out_idx, s32 flag, f32 *vc_out,
                             f32 *mat, f32 rad2, const TrkVert *verts, const u8 *vidx);

#define DC_IDX_MAX 48

static PPRet dc_thunk_pp_trk_poly_segment_test(const PPArg *args)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 ad_p1 = args[0].v.i, ad_p2 = args[1].v.i, ad_out = args[2].v.i, ad_poly = args[3].v.i, ad_idx = args[4].v.i;
    u32 ad_vc = args[6].v.i, ad_mat = args[7].v.i;
    u32 verts_base = n64_map(g_verts);
    f32 p1[3], p2[3], out[3], vc[3], mat[9], vc0[3];
    CollPoly poly;
    s16 out_idx;
    u8 *stream;
    TrkVert *verts;
    s16 tmp[DC_IDX_MAX];
    u32 n, i, hi = 0;
    s32 k;

    for (k = 0; k < 3; k++) {
        p1[k] = nt_get_f32(ad_p1 + 4 * (u32)k);
        p2[k] = nt_get_f32(ad_p2 + 4 * (u32)k);
        out[k] = nt_get_f32(ad_out + 4 * (u32)k);
        vc0[k] = vc[k] = nt_get_f32(ad_vc + 4 * (u32)k);
    }
    for (k = 0; k < 9; k++)
        mat[k] = nt_get_f32(ad_mat + 4 * (u32)k);
    memset(&poly, 0, sizeof poly);
    poly.type = nt_get_u16(ad_poly + 0);
    poly.cnt = nt_get_u16(ad_poly + 2);
    for (k = 0; k < 9; k++)
        poly.body[k] = nt_get_s16(ad_poly + 4 + 2 * (u32)k);
    poly.off = nt_get_s16(ad_poly + 22);
    out_idx = (s16)nt_get_s16(ad_idx);
    n = (u32)(poly.cnt & 15);
    stream = (u8 *)calloc((size_t)(u16)poly.off + 128u, 1);
    memcpy(stream + (u16)poly.off, g_vidx + (u16)poly.off, 128);     /* g_vidx is the host pointer of the decoded index stream (road_tables_init) */
    memset(tmp, 0, sizeof tmp);
    trk_vidx_decode(stream + (u16)poly.off, (s32)n, tmp);
    for (i = 0; i < n && i < DC_IDX_MAX; i++)
        if ((u16)tmp[i] > hi)
            hi = (u16)tmp[i];
    verts = (TrkVert *)calloc((size_t)hi + 1u, sizeof *verts);
    for (i = 0; i < n && i < DC_IDX_MAX; i++) {
        u32 at = verts_base + (u32)(u16)tmp[i] * 8u;
        verts[(u16)tmp[i]].x = nt_get_s16(at + 0);
        verts[(u16)tmp[i]].y = nt_get_s16(at + 2);
        verts[(u16)tmp[i]].z = nt_get_s16(at + 4);
        verts[(u16)tmp[i]].w = nt_get_u16(at + 6);
    }
    r.i = (u32)(s32)pp_trk_poly_segment_test(p1, p2, out, &poly, &out_idx, (s32)args[5].v.i, vc, mat, args[8].v.f, verts, stream);
    nt_put_s16(ad_idx, out_idx);
    for (k = 0; k < 3; k++)
        nt_put_f32(ad_out + 4 * (u32)k, out[k]);
    for (k = 0; k < 9; k++)
        nt_put_f32(ad_mat + 4 * (u32)k, mat[k]);
    for (k = 0; k < 3; k++)
        if (memcmp(&vc[k], &vc0[k], 4) != 0)
            nt_put_f32(ad_vc + 4 * (u32)k, vc[k]);
    free(stream);
    free(verts);
    return r;
}
const PPPortInfo dc_info_pp_trk_poly_segment_test = { "trk_poly_segment_test", 0x800AD734u, "iiiiiiiif", 'i', 16, dc_thunk_pp_trk_poly_segment_test, 'g' };
