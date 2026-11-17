/*
 * camera_follow_path — works out a car's orientation from its route.
 *
 * Given a mode, an index, a path and a matrix, it reads the route's points
 * (0x801407F4, road records at 0x80151CE8, 0x8012E5E8), calls
 * camera_trigger_check for the road under the car, and builds the heading with
 * matrix_heading, sinf, cosf, asin_acos_kernel and mat3_rot02, normalising with
 * vec3_normalize_safe.
 *
 * ROM: 0x800C46D0 (1484 bytes)
 */
#include "pp_rt.h"

void pp_camera_follow_path(s32 mode, s32 idx, s32 path, u32 m);

/* camera_follow_path @ 0x800C46D0 */
void pp_camera_follow_path(s32 mode, s32 idx, s32 path, u32 m)
{
    PP_FRAME(_fp, 48);
    {
        u32 v0;
        u32 v1;
        u32 br;
        u32 rec;
        u32 pts;
        s32 t;
        s32 a1;
        f32 ang;
        f32 s;
        f32 c;
        f32 len;
        if (path < 0)
            {
                v0 = pp_ld_u32(0x801407F4u) + (u32)(idx * 6) * 1u;
                pp_st_f32(_fp + 0 + 0 * 4u, (f32)pp_ld_s16(v0 + 0 * 2u));
                pp_st_f32(_fp + 0 + 1 * 4u, (f32)pp_ld_s16(v0 + 1 * 2u));
                pp_st_f32(_fp + 0 + 2 * 4u, (f32)pp_ld_s16(v0 + 2 * 2u));
                if (idx + 1 == pp_ld_u16(0x801407F0u))
                    {
                        t = pp_ld_s16(0x80151CE8u + (u32)(pp_ld_s16(0x80151CEAu) * 80) * 1u + 46 * 1u);
                        v1 = pp_ld_u32(0x801407F4u) + (u32)(t * 6) * 1u;
                        pp_st_f32(_fp + 12 + 0 * 4u, (f32)(pp_ld_s16(v1 + 0 * 2u) - pp_ld_s16(v0 + 0 * 2u)));
                        pp_st_f32(_fp + 12 + 1 * 4u, (f32)(pp_ld_s16(v1 + 1 * 2u) - pp_ld_s16(v0 + 1 * 2u)));
                        pp_st_f32(_fp + 12 + 2 * 4u, (f32)(pp_ld_s16(v1 + 2 * 2u) - pp_ld_s16(v0 + 2 * 2u)));
                    }
                else
                    {
                        pp_st_f32(_fp + 12 + 0 * 4u, (f32)(pp_ld_s16(v0 + 3 * 2u) - pp_ld_s16(v0 + 0 * 2u)));
                        pp_st_f32(_fp + 12 + 1 * 4u, (f32)(pp_ld_s16(v0 + 4 * 2u) - pp_ld_s16(v0 + 1 * 2u)));
                        pp_st_f32(_fp + 12 + 2 * 4u, (f32)(pp_ld_s16(v0 + 5 * 2u) - pp_ld_s16(v0 + 2 * 2u)));
                    }
            }
        else
            if (mode == 0)
                {
                    pts = pp_ld_u32(0x8012E5E8u + (u32)(path * 8) * 1u + 4 * 1u);
                    v0 = pts + (u32)(idx * 4) * 2u;
                    pp_st_f32(_fp + 0 + 0 * 4u, (f32)pp_ld_s16(v0 + 0 * 2u));
                    pp_st_f32(_fp + 0 + 1 * 4u, (f32)pp_ld_s16(v0 + 1 * 2u));
                    pp_st_f32(_fp + 0 + 2 * 4u, (f32)pp_ld_s16(v0 + 2 * 2u));
                    if (idx + 1 == pp_ld_u16(0x8012E5E8u + (u32)(path * 8) * 1u))
                        {
                            t = pp_ld_s16(0x80151CE8u + (u32)(pp_ld_s16(0x80151CEAu) * 80) * 1u + 48 * 1u + (u32)(path * 2) * 1u);
                            v1 = pts + (u32)(t * 4) * 2u;
                            pp_st_f32(_fp + 12 + 0 * 4u, (f32)(pp_ld_s16(v1 + 0 * 2u) - pp_ld_s16(v0 + 0 * 2u)));
                            pp_st_f32(_fp + 12 + 1 * 4u, (f32)(pp_ld_s16(v1 + 1 * 2u) - pp_ld_s16(v0 + 1 * 2u)));
                            pp_st_f32(_fp + 12 + 2 * 4u, (f32)(pp_ld_s16(v1 + 2 * 2u) - pp_ld_s16(v0 + 2 * 2u)));
                        }
                    else
                        {
                            pp_st_f32(_fp + 12 + 0 * 4u, (f32)(pp_ld_s16(v0 + 4 * 2u) - pp_ld_s16(v0 + 0 * 2u)));
                            pp_st_f32(_fp + 12 + 1 * 4u, (f32)(pp_ld_s16(v0 + 5 * 2u) - pp_ld_s16(v0 + 1 * 2u)));
                            pp_st_f32(_fp + 12 + 2 * 4u, (f32)(pp_ld_s16(v0 + 6 * 2u) - pp_ld_s16(v0 + 2 * 2u)));
                        }
                }
            else
                {
                    br = pp_ld_u32(0x801407FCu) + (u32)(path * 16) * 1u;
                    v0 = pp_ld_u32(br + 12 * 1u) + (u32)(idx * 6) * 1u;
                    pp_st_f32(_fp + 0 + 0 * 4u, (f32)pp_ld_s16(v0 + 0 * 2u));
                    pp_st_f32(_fp + 0 + 1 * 4u, (f32)pp_ld_s16(v0 + 1 * 2u));
                    pp_st_f32(_fp + 0 + 2 * 4u, (f32)pp_ld_s16(v0 + 2 * 2u));
                    if (idx + 1 == pp_ld_u16(br + 10 * 1u))
                        {
                            a1 = pp_ld_s8(br + 4 * 1u);
                            if (a1 >= 0)
                                {
                                    rec = pp_ld_u32(0x801407FCu) + (u32)(a1 * 16) * 1u;
                                    v1 = pp_ld_u32(rec + 12 * 1u) + (u32)(pp_ld_u16(br + 6 * 1u) * 6) * 1u;
                                }
                            else
                                {
                                    v1 = pp_ld_u32(0x801407F4u) + (u32)(pp_ld_u16(br + 6 * 1u) * 6) * 1u;
                                }
                            pp_st_f32(_fp + 12 + 0 * 4u, (f32)pp_ld_s16(v1 + 0 * 2u) - pp_ld_f32(_fp + 0 + 0 * 4u));
                            pp_st_f32(_fp + 12 + 1 * 4u, (f32)pp_ld_s16(v1 + 1 * 2u) - pp_ld_f32(_fp + 0 + 1 * 4u));
                            pp_st_f32(_fp + 12 + 2 * 4u, (f32)pp_ld_s16(v1 + 2 * 2u) - pp_ld_f32(_fp + 0 + 2 * 4u));
                        }
                    else
                        {
                            pp_st_f32(_fp + 12 + 0 * 4u, (f32)pp_ld_s16(v0 + 3 * 2u) - pp_ld_f32(_fp + 0 + 0 * 4u));
                            pp_st_f32(_fp + 12 + 1 * 4u, (f32)pp_ld_s16(v0 + 4 * 2u) - pp_ld_f32(_fp + 0 + 1 * 4u));
                            pp_st_f32(_fp + 12 + 2 * 4u, (f32)pp_ld_s16(v0 + 5 * 2u) - pp_ld_f32(_fp + 0 + 2 * 4u));
                        }
                }
        pp_call_v(0x80098A54u, "i", "vec3_normalize_safe", 1, pp_ai(_fp + 12));
        if ((s32)pp_call_i(0x800C4200u, "iii", "camera_trigger_check", 3, pp_ai(_fp + 0), pp_ai(_fp + 24), pp_ai(m)) != 0)
            {
                ang = pp_call_f(0x8009C3F8u, "fi", "asin_acos_kernel", 2, pp_af(pp_ld_f32(_fp + 12 + 0 * 4u)), pp_ai(0));
                if (pp_ld_f32(_fp + 12 + 2 * 4u) < 0.0f)
                    {
                        ang = pp_ld_f32(0x80123F84u) - ang;
                    }
                pp_call_v(0x800C4180u, "ii", "matrix_heading", 2, pp_ai(m), pp_ai(_fp + 40));
                s = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(ang + pp_ld_f32(_fp + 40)));
                c = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(ang + pp_ld_f32(_fp + 40)));
            }
        else
            {
                len = sqrtf(pp_ld_f32(_fp + 12 + 2 * 4u) * pp_ld_f32(_fp + 12 + 2 * 4u) + pp_ld_f32(_fp + 12 + 0 * 4u) * pp_ld_f32(_fp + 12 + 0 * 4u));
                s = pp_ld_f32(_fp + 12 + 1 * 4u);
                if (pp_ld_f32(_fp + 12 + 2 * 4u) < 0.0f)
                    {
                        s = -pp_ld_f32(_fp + 12 + 1 * 4u);
                    }
                pp_st_f32(m + 0 * 4u, 1.0f);
                pp_st_f32(m + 5 * 4u, -s);
                pp_st_f32(m + 1 * 4u, 0.0f);
                pp_st_f32(m + 2 * 4u, 0.0f);
                pp_st_f32(m + 3 * 4u, 0.0f);
                pp_st_f32(m + 4 * 4u, len);
                pp_st_f32(m + 6 * 4u, 0.0f);
                pp_st_f32(m + 7 * 4u, s);
                pp_st_f32(m + 8 * 4u, len);
                s = pp_ld_f32(_fp + 12 + 0 * 4u);
                c = pp_ld_f32(_fp + 12 + 2 * 4u);
            }
        pp_call_v(0x800C40E8u, "ffi", "mat3_rot02", 3, pp_af(-s), pp_af(c), pp_ai(m));
    }
}

PPRet pp_thunk_camera_follow_path(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_follow_path((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_camera_follow_path = { "camera_follow_path", 0x800C46D0u, "iiii", 'v', 32, pp_thunk_camera_follow_path, 'g' };
