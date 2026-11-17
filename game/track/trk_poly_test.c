/*
 * trk_poly_test — tests a point against a collision polygon.
 *
 * Decodes the polygon's vertex indices (trk_vidx_decode) and builds its local
 * matrix (trk_poly_mat). The point is moved into the polygon's frame relative
 * to vertex 0; it fails when its height is not above zmin or is above the
 * bound. For each polygon edge (last to first, first to second, then the rest)
 * the cross product sign says which side the point is on; a point outside an
 * edge is accepted only if trk_edge_near finds it within the edge tolerance
 * (0x80123F70, 0x80123F74, 0x80123F78). Returns 0 when outside, -1 when it is
 * inside only by tolerance and 1 when inside. outIdx receives the vertex count
 * from trk_vidx_decode.
 *
 * ROM: 0x800C3AD0 (1448 bytes)
 */
#include "pp_rt.h"

s16 pp_trk_poly_test(u32 poly, u32 wp, u32 q, u32 pt, u32 bound, u32 outIdx, u32 mat, f32 zmin);

/* trk_poly_test @ 0x800C3AD0 */
s16 pp_trk_poly_test(u32 poly, u32 wp, u32 q, u32 pt, u32 bound, u32 outIdx, u32 mat, f32 zmin)
{
    PP_FRAME(_fp, 96);
    {
        s32 res;
        s32 i;
        u32 e;
        s32 k;
        u32 n;
        f32 c;
        n = (u32)(pp_ld_u16(poly + 2 /*Poly.cnt*/) & 15);
        res = 1;
        pp_st_s16(outIdx, (s16)(s32)pp_call_i(0x800AD5D0u, "iii", "trk_vidx_decode", 3, pp_ai((u32)(pp_ld_s32(0x80152568u) + pp_ld_u16(poly + 22 /*Poly.off*/))), pp_ai((u32)(s32)n), pp_ai(_fp + 60)));
        pp_call_v(0x800AD650u, "ii", "trk_poly_mat", 2, pp_ai(poly + 4 /*Poly.body*/), pp_ai(mat));
        i = pp_ld_u16(_fp + 60 + 0 * 2u);
        e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
        pp_st_f32(_fp + 12 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
        pp_st_f32(_fp + 12 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
        pp_st_f32(_fp + 12 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(wp + 0 * 4u) - pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(wp + 1 * 4u) - pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(wp + 2 * 4u) - pp_ld_f32(_fp + 12 + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(pt), pp_ai(mat));
        if (pp_ld_f32(pt + 1 * 4u) <= zmin || pp_ld_f32(bound) < pp_ld_f32(pt + 1 * 4u))
            {
                return 0;
            }
        i = pp_ld_u16(_fp + 60 + (n - 1) * 2u);
        e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
        pp_st_f32(_fp + 12 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
        pp_st_f32(_fp + 12 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
        pp_st_f32(_fp + 12 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
        c = (pp_ld_f32(_fp + 12 + 2 * 4u) - pp_ld_f32(pt + 2 * 4u)) * pp_ld_f32(_fp + 12 + 0 * 4u) - (pp_ld_f32(_fp + 12 + 0 * 4u) - pp_ld_f32(pt + 0 * 4u)) * pp_ld_f32(_fp + 12 + 2 * 4u);
        if (c < (f32)0)
            {
                if ((s32)pp_call_i(0x800AD4C8u, "iiif", "race_frame_edge_near", 4, pp_ai(_fp + 12), pp_ai(pt), pp_ai(_fp + 24), pp_af(pp_ld_f32(0x80123F70u))) == 0)
                    {
                        return 0;
                    }
                res = -1;
                goto done;
            }
        i = pp_ld_u16(_fp + 60 + 1 * 2u);
        e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
        pp_st_f32(_fp + 12 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
        pp_st_f32(_fp + 12 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
        pp_st_f32(_fp + 12 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
        c = pp_ld_f32(pt + 2 * 4u) * pp_ld_f32(_fp + 12 + 0 * 4u) - pp_ld_f32(pt + 0 * 4u) * pp_ld_f32(_fp + 12 + 2 * 4u);
        if (c < (f32)0)
            {
                if ((s32)pp_call_i(0x800AD4C8u, "iiif", "race_frame_edge_near", 4, pp_ai(_fp + 12), pp_ai(pt), pp_ai(_fp + 24), pp_af(pp_ld_f32(0x80123F74u))) == 0)
                    {
                        return 0;
                    }
                res = -1;
                goto done;
            }
        for (k = 2; (u32)k < n; k++)
            {
                pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
                pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u));
                i = pp_ld_u16(_fp + 60 + (u32)k * 2u);
                e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
                pp_st_f32(_fp + 12 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
                pp_st_f32(_fp + 12 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
                pp_st_f32(_fp + 12 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u));
                pp_st_f32(_fp + 0 + 1 * 4u, 0.0f);
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u));
                pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(pt + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u));
                pp_st_f32(_fp + 36 + 1 * 4u, 0.0f);
                pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(pt + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u));
                c = pp_ld_f32(_fp + 36 + 2 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) - pp_ld_f32(_fp + 36 + 0 * 4u) * pp_ld_f32(_fp + 0 + 2 * 4u);
                if (c < (f32)0)
                    {
                        if ((s32)pp_call_i(0x800AD4C8u, "iiif", "race_frame_edge_near", 4, pp_ai(_fp + 0), pp_ai(_fp + 36), pp_ai(_fp + 24), pp_af(pp_ld_f32(0x80123F78u))) == 0)
                            {
                                return 0;
                            }
                        res = -1;
                        goto done;
                    }
            }
done:
        pp_st_f32(bound, pp_ld_f32(pt + 1 * 4u));
        if (q != 0 && ((pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 5 || (pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 6))
            {
                i = pp_ld_u16(_fp + 60 + 0 * 2u);
                e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
                pp_st_f32(_fp + 12 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
                pp_st_f32(_fp + 12 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
                pp_st_f32(_fp + 12 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(q + 0 * 4u) - pp_ld_f32(_fp + 12 + 0 * 4u));
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(q + 1 * 4u) - pp_ld_f32(_fp + 12 + 1 * 4u));
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(q + 2 * 4u) - pp_ld_f32(_fp + 12 + 2 * 4u));
                pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(mat));
                if (pp_ld_f32(_fp + 12 + 1 * 4u) <= pp_ld_f32(bound) || pp_ld_f32(_fp + 12 + 1 * 4u) < pp_ld_f32(0x80123F7Cu))
                    {
                        return 0;
                    }
            }
        return (s16)res;
    }
}

PPRet pp_thunk_trk_poly_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_trk_poly_test(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i, a[7].v.f);
    return r;
}
const PPPortInfo pp_info_trk_poly_test = { "trk_poly_test", 0x800C3AD0u, "iiiiiiif", 'i', 16, pp_thunk_trk_poly_test, 'g' };
