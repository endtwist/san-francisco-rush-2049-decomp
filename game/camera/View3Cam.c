/*
 * View3Cam — camera views 2 and 3, the chase (hover) camera.
 *
 * Uses the per-view rear offsets at 0x801526E0 and 0x801526F8 (reduced by 2 and
 * 6 for a car in mode 3), grows them with the car's speed and smooths the
 * camera's follow distance and lift with the timers at 0x801551D8 and 0x80155210,
 * which rise or fall by the frame time depending on speed and the car's
 * state. car_matrix_frame_scale copies the car matrix, scales three elements by
 * the entry of 0x801106C0 chosen by 0x801613AB, and passes it to
 * scene_node_pose_set. vec3_length, vector_copy_scale (normalise) and interpolate
 * (linear blend of n floats between lo and hi) are private copies of ROM helpers.
 *
 * ROM: 0x800EA3F4 (3048 bytes)  View3Cam
 * ROM: 0x8008B3C8  vec3_length
 * ROM: 0x8008B474  vector_copy_scale
 * ROM: 0x800CFDEC  interpolate
 * ROM: 0x800E8CB8  car_matrix_frame_scale
 */
#include "pp_rt.h"

static f32 pp_vec3_length(u32 v);
static void pp_vector_copy_scale(u32 a, u32 b);
static void pp_interpolate(u32 a, u32 b, s16 n, f32 lo, f32 hi, f32 t, u32 out);
static void pp_car_matrix_frame_scale(u32 car, u32 vel, u32 mat);
void pp_View3Cam(u32 arg0, u32 arg1);

static /* vec3_length @ 0x8008B3C8 */
f32 pp_vec3_length(u32 v)
{
    {
        return sqrtf((pp_ld_f32(v + 0 * 4u) * pp_ld_f32(v + 0 * 4u) + pp_ld_f32(v + 1 * 4u) * pp_ld_f32(v + 1 * 4u)) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(v + 2 * 4u));
    }
}

static /* vector_copy_scale @ 0x8008B474 */
void pp_vector_copy_scale(u32 a, u32 b)
{
    {
        f32 s = pp_call_f(0x8008B424u, "i", "vec3_inv_len", 1, pp_ai(a));
        pp_st_f32(b + 0 * 4u, pp_ld_f32(a + 0 * 4u) * s);
        pp_st_f32(b + 1 * 4u, pp_ld_f32(a + 1 * 4u) * s);
        pp_st_f32(b + 2 * 4u, pp_ld_f32(a + 2 * 4u) * s);
    }
}

static /* interpolate @ 0x800CFDEC */
void pp_interpolate(u32 a, u32 b, s16 n, f32 lo, f32 hi, f32 t, u32 out)
{
    {
        f32 k;
        s16 i;
        k = hi - lo;
        if (hi != lo)
            {
                k = (t - lo) / k;
            }
        for (i = 0; i < n; i++)
            {
                pp_st_f32(out + (u32)i * 4u, (pp_ld_f32(b + (u32)i * 4u) - pp_ld_f32(a + (u32)i * 4u)) * k + pp_ld_f32(a + (u32)i * 4u));
            }
    }
}

static /* car_matrix_frame_scale @ 0x800E8CB8 */
void pp_car_matrix_frame_scale(u32 car, u32 vel, u32 mat)
{
    PP_FRAME(_fp, 40);
    {
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(mat), pp_ai(_fp + 0));
        if (pp_ld_s8(0x801613ABu) != 0)
            {
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(0x801106C0u + (u32)pp_ld_s8(0x801613ABu) * 4u));
                pp_st_f32(_fp + 0 + 4 * 4u, pp_ld_f32(_fp + 0 + 4 * 4u) * pp_ld_f32(0x801106C0u + (u32)pp_ld_s8(0x801613ABu) * 4u));
                pp_st_f32(_fp + 0 + 7 * 4u, pp_ld_f32(_fp + 0 + 7 * 4u) * pp_ld_f32(0x801106C0u + (u32)pp_ld_s8(0x801613ABu) * 4u));
            }
        if (pp_ld_s32(car + 244 * 1u) >= 0)
            {
                pp_call_v(0x8008D6FCu, "iii", "scene_node_pose_set", 3, pp_ai((u32)(s16)pp_ld_s32(car + 244 * 1u)), pp_ai(vel), pp_ai(_fp + 0));
            }
    }
}

/* View3Cam @ 0x800EA3F4 */
void pp_View3Cam(u32 arg0, u32 arg1)
{
    PP_FRAME(_fp, 64);
    {
        s32 idx;
        f32 len;
        f32 sp94;
        f32 sp90;
        s32 i;
        s32 unused;
        f32 sp84;
        f32 f2;
        f32 f12;
        idx = pp_ld_s8(arg0 + 860 * 1u);
        sp94 = pp_ld_f32(0x801526F8u + (u32)idx * 4u);
        sp90 = pp_ld_f32(0x801526E0u + (u32)idx * 4u);
        pp_car_matrix_frame_scale(arg0, arg1, arg0 + 80 * 1u);
        if (pp_ld_s8(arg0 + 861 * 1u) == 3)
            {
                sp94 = sp94 - 6.0f;
                sp90 = sp90 - 2.0f;
            }
        len = pp_vec3_length(arg0 + 20 * 1u);
        if (len > 1.0e2f)
            {
                f2 = 0.25f;
            }
        else
            {
                f2 = len * pp_ld_f32(0x801244ECu);
            }
        sp84 = sqrtf(sp94 * sp94 + sp90 * sp90) * (1.0f + f2);
        sp94 = sp94 * (1.0f + f2);
        if (pp_ld_s8(0x80152574u + (u32)idx * 1u) != 0 || pp_ld_s32(0x8014A110u) == 6)
            {
                f12 = (f32)0.0;
            }
        else
            if (len < 1.4e2f)
                {
                    f12 = pp_ld_f32(0x801244F4u) - (len / 1.4e2f) * pp_ld_f32(0x801244F0u);
                }
            else
                {
                    f12 = pp_ld_f32(0x801244F8u);
                }
        pp_st_s8(0x80152574u + (u32)idx * 1u, 0);
        if (pp_ld_s8(0x801525F8u + (u32)idx * 1u) >= 3 && pp_ld_f32(0x80152680u + (u32)idx * 4u) > 0.5f)
            {
                pp_st_f32(0x801551D8u + (u32)idx * 4u, pp_ld_f32(0x801551D8u + (u32)idx * 4u) + pp_ld_f32(0x8002EB94u));
            }
        else
            if (len < 3.0e1f)
                {
                    pp_st_f32(0x801551D8u + (u32)idx * 4u, pp_ld_f32(0x801551D8u + (u32)idx * 4u) + pp_ld_f32(0x8002EB94u) * 1.0e1f);
                }
            else
                {
                    pp_st_f32(0x801551D8u + (u32)idx * 4u, pp_ld_f32(0x801551D8u + (u32)idx * 4u) - pp_ld_f32(0x8002EB94u));
                }
        if (pp_ld_f32(0x801551D8u + (u32)idx * 4u) < 0.0f)
            {
                pp_st_f32(0x801551D8u + (u32)idx * 4u, 0.0f);
            }
        else
            if (pp_ld_f32(0x801551D8u + (u32)idx * 4u) > 1.0f)
                {
                    pp_st_f32(0x801551D8u + (u32)idx * 4u, 1.0f);
                }
        if (pp_ld_s8(0x801525F8u + (u32)idx * 1u) < 3)
            {
                pp_st_f32(0x80155210u + (u32)idx * 4u, pp_ld_f32(0x80155210u + (u32)idx * 4u) - pp_ld_f32(0x8002EB94u));
            }
        else
            {
                if (pp_ld_f32(0x80152680u + (u32)idx * 4u) > 1.5f)
                    {
                        pp_st_f32(0x80155210u + (u32)idx * 4u, pp_ld_f32(0x80155210u + (u32)idx * 4u) + pp_ld_f32(0x8002EB94u) * 1.0e1f);
                    }
                else
                    if (pp_ld_f32(0x80152680u + (u32)idx * 4u) > 0.5f)
                        {
                            pp_st_f32(0x80155210u + (u32)idx * 4u, pp_ld_f32(0x80155210u + (u32)idx * 4u) + pp_ld_f32(0x8002EB94u) / (pp_ld_f32(0x80124500u) + (1.5f - pp_ld_f32(0x80152680u + (u32)idx * 4u)) * pp_ld_f32(0x801244FCu)));
                        }
                    else
                        {
                            pp_st_f32(0x80155210u + (u32)idx * 4u, pp_ld_f32(0x80155210u + (u32)idx * 4u) + pp_ld_f32(0x8002EB94u));
                        }
            }
        if (pp_ld_f32(0x80155210u + (u32)idx * 4u) < 0.0f)
            {
                pp_st_f32(0x80155210u + (u32)idx * 4u, 0.0f);
            }
        else
            if (pp_ld_f32(0x80155210u + (u32)idx * 4u) > 1.0f)
                {
                    pp_st_f32(0x80155210u + (u32)idx * 4u, 1.0f);
                }
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(_fp + 0 + (u32)i * 4u, -pp_ld_f32(arg0 + (u32)(68 + i * 4) * 1u));
            }
        if (pp_ld_f32(0x801551D8u + (u32)idx * 4u) < 1.0f)
            {
                if (len < 1.0f)
                    {
                        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                    }
                else
                    if (pp_ld_f32(arg0 + 172 * 1u) < (f32)0 && pp_ld_s8(0x801525F8u + (u32)idx * 1u) >= 3)
                        {
                            pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(arg0 + 20 * 1u) * ((f32)1 / len));
                            pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(arg0 + 24 * 1u) * ((f32)1 / len));
                            pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(arg0 + 28 * 1u) * ((f32)1 / len));
                        }
                    else
                        {
                            pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(arg0 + 20 * 1u) * ((f32)-1 / len));
                            pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(arg0 + 24 * 1u) * ((f32)-1 / len));
                            pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(arg0 + 28 * 1u) * ((f32)-1 / len));
                        }
            }
        if (pp_ld_f32(0x801551D8u + (u32)idx * 4u) == 0.0f)
            {
                pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
                pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 12 + 1 * 4u));
                pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u));
            }
        else
            if (pp_ld_f32(0x801551D8u + (u32)idx * 4u) == 1.0f)
                {
                    pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                    pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                    pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                }
            else
                {
                    pp_interpolate(_fp + 12, _fp + 0, 3, 0.0f, 1.0f, pp_ld_f32(0x801551D8u + (u32)idx * 4u), _fp + 24);
                    len = pp_vec3_length(_fp + 24);
                    if (len < pp_ld_f32(0x80124504u))
                        {
                            pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                            pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                            pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                        }
                    else
                        {
                            pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u) * (1.0f / len));
                            pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u) * (1.0f / len));
                            pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u) * (1.0f / len));
                        }
                }
        if (f12 > (f32)0)
            {
                pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u) * (1.0f - f12));
                pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u) * (1.0f - f12));
                pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u) * (1.0f - f12));
                pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u) + pp_ld_f32(0x80155178u + (u32)idx * 12u + 0 * 4u) * f12);
                pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u) + pp_ld_f32(0x80155178u + (u32)idx * 12u + 1 * 4u) * f12);
                pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u) + pp_ld_f32(0x80155178u + (u32)idx * 12u + 2 * 4u) * f12);
                len = pp_vec3_length(_fp + 24);
                if (len < pp_ld_f32(0x80124508u))
                    {
                        pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                        pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                        pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                    }
                else
                    {
                        pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u) * (1.0f / len));
                        pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u) * (1.0f / len));
                        pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u) * (1.0f / len));
                    }
            }
        pp_st_f32(0x80155178u + (u32)idx * 12u + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u));
        pp_st_f32(0x80155178u + (u32)idx * 12u + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u));
        pp_st_f32(0x80155178u + (u32)idx * 12u + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u));
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(_fp + 0 + (u32)i * 4u, pp_ld_f32(arg0 + (u32)(56 + i * 4) * 1u));
            }
        if (pp_ld_f32(0x80155210u + (u32)idx * 4u) < 1.0f)
            {
                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(0x801141BCu + 0 * 4u));
                pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(0x801141BCu + 1 * 4u));
                pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(0x801141BCu + 2 * 4u));
            }
        if (pp_ld_f32(0x80155210u + (u32)idx * 4u) == (f32)0)
            {
                pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
                pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 12 + 1 * 4u));
                pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u));
            }
        else
            if (pp_ld_f32(0x80155210u + (u32)idx * 4u) == 1.0f)
                {
                    pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                    pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                    pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                }
            else
                {
                    pp_interpolate(_fp + 12, _fp + 0, 3, (f32)0, 1.0f, pp_ld_f32(0x80155210u + (u32)idx * 4u), _fp + 36);
                    len = pp_vec3_length(_fp + 36);
                    if (len < pp_ld_f32(0x8012450Cu))
                        {
                            pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                            pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                            pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                        }
                    else
                        {
                            pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u) * (1.0f / len));
                            pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 36 + 1 * 4u) * (1.0f / len));
                            pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u) * (1.0f / len));
                        }
                }
        if (f12 > (f32)0)
            {
                pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u) * (1.0f - f12));
                pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 36 + 1 * 4u) * (1.0f - f12));
                pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u) * (1.0f - f12));
                pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u) + pp_ld_f32(0x801551A8u + (u32)idx * 12u + 0 * 4u) * f12);
                pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 36 + 1 * 4u) + pp_ld_f32(0x801551A8u + (u32)idx * 12u + 1 * 4u) * f12);
                pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u) + pp_ld_f32(0x801551A8u + (u32)idx * 12u + 2 * 4u) * f12);
                len = pp_vec3_length(_fp + 36);
                if (len < pp_ld_f32(0x80124510u))
                    {
                        pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                        pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                        pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                    }
                else
                    {
                        pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u) * (1.0f / len));
                        pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 36 + 1 * 4u) * (1.0f / len));
                        pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u) * (1.0f / len));
                    }
            }
        pp_st_f32(0x801551A8u + (u32)idx * 12u + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u));
        pp_st_f32(0x801551A8u + (u32)idx * 12u + 1 * 4u, pp_ld_f32(_fp + 36 + 1 * 4u));
        pp_st_f32(0x801551A8u + (u32)idx * 12u + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u));
        pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u) * sp94);
        pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u) * sp94);
        pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u) * sp94);
        pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 48 + 0 * 4u) + pp_ld_f32(_fp + 36 + 0 * 4u) * sp90);
        pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) + pp_ld_f32(_fp + 36 + 1 * 4u) * sp90);
        pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 48 + 2 * 4u) + pp_ld_f32(_fp + 36 + 2 * 4u) * sp90);
        pp_vector_copy_scale(_fp + 48, 0x80150B70u + (u32)idx * 152u + 120 * 1u);
        pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 120 * 1u) * sp84);
        pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 124 * 1u) * sp84);
        pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 128 * 1u) * sp84);
        if (pp_ld_s8(arg0 + 861 * 1u) == 2)
            {
                pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 48 + 0 * 4u) + pp_ld_f32(_fp + 36 + 0 * 4u) * 4.0f);
                pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) + pp_ld_f32(_fp + 36 + 1 * 4u) * 4.0f);
                pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 48 + 2 * 4u) + pp_ld_f32(_fp + 36 + 2 * 4u) * 4.0f);
            }
        else
            if (pp_ld_s8(arg0 + 861 * 1u) == 3)
                {
                    pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 48 + 0 * 4u) + pp_ld_f32(_fp + 36 + 0 * 4u) * 4.0f);
                    pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) + pp_ld_f32(_fp + 36 + 1 * 4u) * 4.0f);
                    pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 48 + 2 * 4u) + pp_ld_f32(_fp + 36 + 2 * 4u) * 4.0f);
                }
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 132 * 1u, pp_ld_f32(arg1 + 0 * 1u) + pp_ld_f32(_fp + 48 + 0 * 4u));
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 136 * 1u, pp_ld_f32(arg1 + 4 * 1u) + pp_ld_f32(_fp + 48 + 1 * 4u));
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 140 * 1u, pp_ld_f32(arg1 + 8 * 1u) + pp_ld_f32(_fp + 48 + 2 * 4u));
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 120 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 120 * 1u) * -1.0f);
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 124 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 124 * 1u) * -1.0f);
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 128 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 128 * 1u) * -1.0f);
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 96 * 1u, pp_ld_f32(_fp + 36 + 1 * 4u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 128 * 1u) - pp_ld_f32(_fp + 36 + 2 * 4u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 124 * 1u));
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 100 * 1u, pp_ld_f32(_fp + 36 + 2 * 4u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 120 * 1u) - pp_ld_f32(_fp + 36 + 0 * 4u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 128 * 1u));
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 104 * 1u, pp_ld_f32(_fp + 36 + 0 * 4u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 124 * 1u) - pp_ld_f32(_fp + 36 + 1 * 4u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 120 * 1u));
        len = pp_vec3_length(0x80150B70u + (u32)idx * 152u + 96 * 1u);
        if (len < pp_ld_f32(0x80124514u))
            {
                pp_st_f32(0x80150B70u + (u32)idx * 152u + 96 * 1u, pp_ld_f32(0x801141C8u + 0 * 4u));
                pp_st_f32(0x80150B70u + (u32)idx * 152u + 100 * 1u, pp_ld_f32(0x801141C8u + 1 * 4u));
                pp_st_f32(0x80150B70u + (u32)idx * 152u + 104 * 1u, pp_ld_f32(0x801141C8u + 2 * 4u));
            }
        else
            {
                pp_st_f32(0x80150B70u + (u32)idx * 152u + 96 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 96 * 1u) * (1.0f / len));
                pp_st_f32(0x80150B70u + (u32)idx * 152u + 100 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 100 * 1u) * (1.0f / len));
                pp_st_f32(0x80150B70u + (u32)idx * 152u + 104 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 104 * 1u) * (1.0f / len));
            }
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 108 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 124 * 1u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 104 * 1u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 128 * 1u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 100 * 1u));
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 112 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 128 * 1u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 96 * 1u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 120 * 1u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 104 * 1u));
        pp_st_f32(0x80150B70u + (u32)idx * 152u + 116 * 1u, pp_ld_f32(0x80150B70u + (u32)idx * 152u + 120 * 1u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 100 * 1u) - pp_ld_f32(0x80150B70u + (u32)idx * 152u + 124 * 1u) * pp_ld_f32(0x80150B70u + (u32)idx * 152u + 96 * 1u));
    }
}

PPRet pp_thunk_View3Cam(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_View3Cam(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_View3Cam = { "View3Cam", 0x800EA3F4u, "ii", 'v', 32, pp_thunk_View3Cam, 'g' };
