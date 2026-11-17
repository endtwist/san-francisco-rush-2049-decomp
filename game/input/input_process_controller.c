/*
 * input_process_controller — tests a segment against one track polygon and returns the crossing point.
 *
 * p1 and p2 are the segment ends in world space, poly is a track polygon record (up to 15 vertex indices, run-length coded,
 * into the vertex table at 0x8015201C; the polygon's nine frame values are scaled by 2^-14 into a 3x3 matrix, mat). Both
 * points are moved into the polygon's frame; if p1 is below the polygon plane or p2 above it the result is 0. Otherwise the segment
 * is cut at the plane, and the crossing is tested against every polygon edge. Returns 1 with the crossing point in out (world
 * space), -1 with the nearest edge point in vcOut when the crossing lies outside an edge by less than rad2 (and flag is not
 * positive), else 0. outIdx receives the polygon's last vertex index. The helpers are lsq, race_frame_edge_near (nearest point
 * on an edge), trk_vidx_decode (run-length vertex index list) and trk_poly_mat.
 *
 * ROM: 0x800AD734 (1452 bytes)  input_process_controller
 * ROM: 0x800AD4C8 (264 bytes)  race_frame_edge_near
 * ROM: 0x800AD5D0 (128 bytes)  trk_vidx_decode
 * ROM: 0x800AD650 (228 bytes)  trk_poly_mat
 */
#include "pp_rt.h"

static f32 pp_lsq(u32 v);
static s32 pp_race_frame_edge_near(u32 a, u32 p, u32 out, f32 rad2);
static s32 pp_trk_vidx_decode(u32 arg0, s32 arg1, u32 arg2);
static void pp_trk_poly_mat(u32 arg0, u32 arg1);
s16 pp_input_process_controller(u32 p1, u32 p2, u32 out, u32 poly, u32 outIdx, s32 flag, u32 vcOut, u32 mat, f32 rad2);

static
f32 pp_lsq(u32 v)
{
    {
        return pp_ld_f32(v + 0 * 4u) * pp_ld_f32(v + 0 * 4u) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(v + 2 * 4u);
    }
}

static
s32 pp_race_frame_edge_near(u32 a, u32 p, u32 out, f32 rad2)
{
    {
        f32 t;
        t = (pp_ld_f32(a + 2 * 4u) * pp_ld_f32(p + 2 * 4u) + pp_ld_f32(p + 0 * 4u) * pp_ld_f32(a + 0 * 4u)) / pp_lsq(a);
        if (t < 0.0f)
            {
                pp_st_f32(out + 0 * 4u, pp_ld_f32(0x8011418Cu + 3 * 12u + 0 * 4u) - pp_ld_f32(p + 0 * 4u));
                pp_st_f32(out + 1 * 4u, 0.0f);
                pp_st_f32(out + 2 * 4u, pp_ld_f32(0x8011418Cu + 3 * 12u + 2 * 4u) - pp_ld_f32(p + 2 * 4u));
            }
        else
            if (t > 1.0f)
                {
                    pp_st_f32(out + 0 * 4u, pp_ld_f32(a + 0 * 4u) - pp_ld_f32(p + 0 * 4u));
                    pp_st_f32(out + 1 * 4u, 0.0f);
                    pp_st_f32(out + 2 * 4u, pp_ld_f32(a + 2 * 4u) - pp_ld_f32(p + 2 * 4u));
                }
            else
                {
                    pp_st_f32(out + 0 * 4u, pp_ld_f32(a + 0 * 4u) * t - pp_ld_f32(p + 0 * 4u));
                    pp_st_f32(out + 1 * 4u, 0.0f);
                    pp_st_f32(out + 2 * 4u, pp_ld_f32(a + 2 * 4u) * t - pp_ld_f32(p + 2 * 4u));
                }
        if (rad2 <= pp_ld_f32(out + 0 * 4u) * pp_ld_f32(out + 0 * 4u) + pp_ld_f32(out + 2 * 4u) * pp_ld_f32(out + 2 * 4u))
            {
                return 0;
            }
        return 1;
    }
}

static
s32 pp_trk_vidx_decode(u32 arg0, s32 arg1, u32 arg2)
{
    {
        u32 val;
        s32 cnt;
        s32 t;
        if (arg1 > 0)
            {
                do
                    {
                        val = (u32)((pp_ld_u8(arg0 + 0 * 1u) << 8) + pp_ld_u8(arg0 + 1 * 1u));
                        arg0 += 2 * 1u;
                        if (arg1 >= 2 && (t = pp_ld_u8(arg0), t >= 224))
                            {
                                cnt = t & ~224;
                                arg0 += 1 * 1u;
                            }
                        else
                            {
                                cnt = 0;
                            }
                        arg1 = arg1 - cnt - 1;
                        do
                            {
                                pp_st_s16(arg2, (s16)val);
                                cnt = cnt - 1;
                                val = val + 1;
                                arg2 += 1 * 2u;
                            }
                        while (cnt >= 0);
                    }
                while (arg1 > 0);
            }
        val = (u32)((pp_ld_u8(arg0 + 0 * 1u) << 8) + pp_ld_u8(arg0 + 1 * 1u));
        return (s32)(val & 65535);
    }
}

static
void pp_trk_poly_mat(u32 arg0, u32 arg1)
{
    {
        u32 o = arg1;
        u32 p = arg0;
        pp_st_f32(o + 0 * 4u, (f32)pp_ld_s16(p + 0 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 1 * 4u, (f32)pp_ld_s16(p + 1 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 2 * 4u, (f32)pp_ld_s16(p + 2 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 3 * 4u, (f32)pp_ld_s16(p + 3 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 4 * 4u, (f32)pp_ld_s16(p + 4 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 5 * 4u, (f32)pp_ld_s16(p + 5 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 6 * 4u, (f32)pp_ld_s16(p + 6 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 7 * 4u, (f32)pp_ld_s16(p + 7 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 8 * 4u, (f32)pp_ld_s16(p + 8 * 2u) * 6.1035156e-5f);
    }
}

s16 pp_input_process_controller(u32 p1, u32 p2, u32 out, u32 poly, u32 outIdx, s32 flag, u32 vcOut, u32 mat, f32 rad2)
{
    PP_FRAME(_fp, 120);
    {
        s32 k;
        u32 n;
        s32 res;
        f32 t;
        f32 c;
        s32 i;
        u32 e;
        res = 1;
        pp_trk_poly_mat(poly + 4 /*Poly.body*/, mat);
        n = (u32)(pp_ld_u16(poly + 2 /*Poly.cnt*/) & 15);
        pp_st_s16(outIdx, (s16)pp_trk_vidx_decode((u32)(pp_ld_s32(0x80152568u) + pp_ld_u16(poly + 22 /*Poly.off*/)), (s32)n, _fp + 0));
        i = pp_ld_u16(_fp + 0 + 0 * 2u);
        e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
        pp_st_f32(_fp + 80 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
        pp_st_f32(_fp + 80 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
        pp_st_f32(_fp + 80 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
        pp_st_f32(_fp + 56 + 0 * 4u, pp_ld_f32(p1 + 0 * 4u) - pp_ld_f32(_fp + 80 + 0 * 4u));
        pp_st_f32(_fp + 56 + 1 * 4u, pp_ld_f32(p1 + 1 * 4u) - pp_ld_f32(_fp + 80 + 1 * 4u));
        pp_st_f32(_fp + 56 + 2 * 4u, pp_ld_f32(p1 + 2 * 4u) - pp_ld_f32(_fp + 80 + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 56), pp_ai(_fp + 32), pp_ai(mat));
        if (pp_ld_f32(_fp + 32 + 1 * 4u) < 0.0f)
            {
                return 0;
            }
        pp_st_f32(_fp + 56 + 0 * 4u, pp_ld_f32(p2 + 0 * 4u) - pp_ld_f32(_fp + 80 + 0 * 4u));
        pp_st_f32(_fp + 56 + 1 * 4u, pp_ld_f32(p2 + 1 * 4u) - pp_ld_f32(_fp + 80 + 1 * 4u));
        pp_st_f32(_fp + 56 + 2 * 4u, pp_ld_f32(p2 + 2 * 4u) - pp_ld_f32(_fp + 80 + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 56), pp_ai(_fp + 44), pp_ai(mat));
        if (pp_ld_f32(_fp + 44 + 1 * 4u) > 0.0f)
            {
                return 0;
            }
        pp_st_f32(_fp + 56 + 0 * 4u, pp_ld_f32(_fp + 44 + 0 * 4u) - pp_ld_f32(_fp + 32 + 0 * 4u));
        pp_st_f32(_fp + 56 + 1 * 4u, pp_ld_f32(_fp + 44 + 1 * 4u) - pp_ld_f32(_fp + 32 + 1 * 4u));
        pp_st_f32(_fp + 56 + 2 * 4u, pp_ld_f32(_fp + 44 + 2 * 4u) - pp_ld_f32(_fp + 32 + 2 * 4u));
        if (pp_ld_f32(_fp + 56 + 1 * 4u) > 0.0f)
            {
                return 0;
            }
        if (pp_ld_f32(_fp + 56 + 1 * 4u) < 0.0f)
            {
                t = pp_ld_f32(_fp + 32 + 1 * 4u) / pp_ld_f32(_fp + 56 + 1 * 4u);
                pp_st_f32(_fp + 32 + 0 * 4u, pp_ld_f32(_fp + 32 + 0 * 4u) - pp_ld_f32(_fp + 56 + 0 * 4u) * t);
                pp_st_f32(_fp + 32 + 1 * 4u, pp_ld_f32(_fp + 32 + 1 * 4u) - pp_ld_f32(_fp + 56 + 1 * 4u) * t);
                pp_st_f32(_fp + 32 + 2 * 4u, pp_ld_f32(_fp + 32 + 2 * 4u) - pp_ld_f32(_fp + 56 + 2 * 4u) * t);
            }
        i = pp_ld_u16(_fp + 0 + (n - 1) * 2u);
        e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
        pp_st_f32(_fp + 68 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
        pp_st_f32(_fp + 68 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
        pp_st_f32(_fp + 68 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
        c = (pp_ld_f32(_fp + 68 + 2 * 4u) - pp_ld_f32(_fp + 32 + 2 * 4u)) * pp_ld_f32(_fp + 68 + 0 * 4u) - (pp_ld_f32(_fp + 68 + 0 * 4u) - pp_ld_f32(_fp + 32 + 0 * 4u)) * pp_ld_f32(_fp + 68 + 2 * 4u);
        if (c < (f32)0)
            {
                if (flag > 0)
                    {
                        return 0;
                    }
                if (pp_race_frame_edge_near(_fp + 68, _fp + 32, vcOut, rad2) == 0)
                    {
                        return 0;
                    }
                res = -1;
                goto done;
            }
        i = pp_ld_u16(_fp + 0 + 1 * 2u);
        e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
        pp_st_f32(_fp + 68 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
        pp_st_f32(_fp + 68 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
        pp_st_f32(_fp + 68 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
        c = pp_ld_f32(_fp + 32 + 2 * 4u) * pp_ld_f32(_fp + 68 + 0 * 4u) - pp_ld_f32(_fp + 32 + 0 * 4u) * pp_ld_f32(_fp + 68 + 2 * 4u);
        if (c < (f32)0)
            {
                if (flag > 0)
                    {
                        return 0;
                    }
                if (pp_race_frame_edge_near(_fp + 68, _fp + 32, vcOut, rad2) == 0)
                    {
                        return 0;
                    }
                res = -1;
                goto done;
            }
        for (k = 2; (u32)k < n; k++)
            {
                pp_st_f32(_fp + 92 + 0 * 4u, pp_ld_f32(_fp + 68 + 0 * 4u));
                pp_st_f32(_fp + 92 + 2 * 4u, pp_ld_f32(_fp + 68 + 2 * 4u));
                i = pp_ld_u16(_fp + 0 + (u32)k * 2u);
                e = (u32)i * 8u + pp_ld_u32(0x8015201Cu);
                pp_st_f32(_fp + 68 + 0 * 4u, (f32)((pp_ld_s16(e + 0 /*PV.x*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 31744) >> 10)) * 0.03125f);
                pp_st_f32(_fp + 68 + 1 * 4u, (f32)((pp_ld_s16(e + 2 /*PV.y*/) << 5) + ((pp_ld_u16(e + 6 /*PV.w*/) & 992) >> 5)) * 0.03125f);
                pp_st_f32(_fp + 68 + 2 * 4u, (f32)((pp_ld_s16(e + 4 /*PV.z*/) << 5) + (pp_ld_u16(e + 6 /*PV.w*/) & 31)) * 0.03125f);
                pp_st_f32(_fp + 56 + 0 * 4u, pp_ld_f32(_fp + 68 + 0 * 4u) - pp_ld_f32(_fp + 92 + 0 * 4u));
                pp_st_f32(_fp + 56 + 1 * 4u, 0.0f);
                pp_st_f32(_fp + 56 + 2 * 4u, pp_ld_f32(_fp + 68 + 2 * 4u) - pp_ld_f32(_fp + 92 + 2 * 4u));
                pp_st_f32(_fp + 104 + 0 * 4u, pp_ld_f32(_fp + 32 + 0 * 4u) - pp_ld_f32(_fp + 92 + 0 * 4u));
                pp_st_f32(_fp + 104 + 1 * 4u, 0.0f);
                pp_st_f32(_fp + 104 + 2 * 4u, pp_ld_f32(_fp + 32 + 2 * 4u) - pp_ld_f32(_fp + 92 + 2 * 4u));
                c = pp_ld_f32(_fp + 104 + 2 * 4u) * pp_ld_f32(_fp + 56 + 0 * 4u) - pp_ld_f32(_fp + 104 + 0 * 4u) * pp_ld_f32(_fp + 56 + 2 * 4u);
                if (c < (f32)0)
                    {
                        if (flag > 0)
                            {
                                return 0;
                            }
                        if (pp_race_frame_edge_near(_fp + 56, _fp + 104, vcOut, rad2) == 0)
                            {
                                return 0;
                            }
                        res = -1;
                        goto done;
                    }
            }
done:
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 32), pp_ai(out), pp_ai(mat));
        pp_st_f32(out + 0 * 4u, pp_ld_f32(out + 0 * 4u) + pp_ld_f32(_fp + 80 + 0 * 4u));
        pp_st_f32(out + 1 * 4u, pp_ld_f32(out + 1 * 4u) + pp_ld_f32(_fp + 80 + 1 * 4u));
        pp_st_f32(out + 2 * 4u, pp_ld_f32(out + 2 * 4u) + pp_ld_f32(_fp + 80 + 2 * 4u));
        return (s16)res;
    }
}

PPRet pp_thunk_input_process_controller(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_input_process_controller(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, (s32)a[5].v.i, a[6].v.i, a[7].v.i, a[8].v.f);
    return r;
}
const PPPortInfo pp_info_input_process_controller = { "input_process_controller", 0x800AD734u, "iiiiiiiif", 'i', 16, pp_thunk_input_process_controller, 'g' };
