/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : steering_sensitivity
 *   ROM addr : 0x800AD128   size: 928 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_steering_sensitivity/group.c (byte-matched; lock src/blob/groups/frontier_steering_sensitivity/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/steering_sensitivity.c (see docs/058). */
#include "pp_rt.h"

static void pp_vector_diff_process(u32 origin, u32 basis, u32 position, u32 out);
void pp_steering_sensitivity(s32 arg0, u16 idx, u32 position, u32 outPosition, u32 outMatrix, f32 threshold);
static void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2);
static void pp_math_utility(u32 arg0, u32 arg1);

static /* vector_diff_process @ 0x800ACB74: mechanically ported by port.py */
void pp_vector_diff_process(u32 origin, u32 basis, u32 position, u32 out)
{
    PP_FRAME(_fp, 16);
    {
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32((position + (u32)(0) * 4u)) - pp_ld_f32((origin + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((position + (u32)(1) * 4u)) - pp_ld_f32((origin + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32((position + (u32)(2) * 4u)) - pp_ld_f32((origin + (u32)(2) * 4u))));
        pp_func_800A61B0((_fp + 0), out, basis);
    }
}

/* steering_sensitivity @ 0x800AD128: mechanically ported by port.py */
void pp_steering_sensitivity(s32 arg0, u16 idx, u32 position, u32 outPosition, u32 outMatrix, f32 threshold)
{
    PP_FRAME(_fp, 16);
    {
        u32 r0;
        u32 r1;
        f32 height;
        f32 frac;
        f32 dist;
        f32 width;
        f32 x;
        f32 y;
        f32 z;
        f32 len;
        (r0 = (u32)((pp_ld_u32(0x80152034u) + (u32)(idx) * 132u)));
        if (((((s32)(idx)) + 1) < ((s32)(pp_ld_u16(pp_ld_u32(0x801526F0u))))))
            {
                (r1 = (u32)(((u32)(r0) + (u32)(1) * 132u)));
            }
        else
            {
                (r1 = (u32)(pp_ld_u32(0x80152034u)));
            }
        pp_math_utility(((u32)((r0 + 12 /*.uvs*/))), ((u32)(outMatrix)));
        pp_vector_diff_process((r0 + 0 /*.pos*/), ((r0 + 12 /*.uvs*/) + (u32)(0) * 12u), position, (_fp + 0));
        (frac = (f32)(pp_ld_f32((r0 + 96 /*.skew1*/))));
        (z = (f32)(pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
        if ((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) < 0x0.0p+0f))
            {
                (z = (f32)(((f32)(0))));
            }
        else
            if ((frac < pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))))
                {
                    (z = (f32)(frac));
                }
        (frac = (f32)((z / frac)));
        (width = (f32)((pp_ld_f32((r0 + 88 /*.len0*/)) + (((pp_ld_f32((r1 + 88 /*.len0*/)) - pp_ld_f32((r0 + 88 /*.len0*/)))) * frac))));
        (height = (f32)((pp_ld_f32((r0 + 84 /*.halfWidth*/)) + (((pp_ld_f32((r1 + 84 /*.halfWidth*/)) - pp_ld_f32((r0 + 84 /*.halfWidth*/)))) * frac))));
        (height = (f32)((f32)height - (f32)(width)));
        (height = (f32)((f32)height - (f32)(0x1.4000000000000p+1f)));
        (x = (f32)(pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
        (x = (f32)((f32)x + (f32)(pp_ld_f32((r0 + 92 /*.skew0*/)))));
        (y = (f32)(pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
        if ((pp_ld_f32(((outMatrix + (u32)(1) * 12u) + (u32)(1) * 4u)) < 0x0.0p+0f))
            {
                pp_call_v(0x800AD090u, "ffi", "func_800AD090", 3, pp_af(0x0.0p+0f), pp_af((-0x1.0000000000000p+0f)), pp_ai((u32)(((u32)(outMatrix)))));
                (x = (f32)((-x)));
                (y = (f32)(((height - y) + 0x1.4000000000000p+2f)));
            }
        else
            {
                (y = (f32)((pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) - height)));
            }
        if ((x < (-width)))
            {
                (x = (f32)((f32)x + (f32)(width)));
            }
        else
            if ((width < x))
                {
                    (x = (f32)((f32)x - (f32)(width)));
                }
            else
                {
                    if ((0x0.0p+0f < y))
                        {
                            pp_st_f32((outPosition + (u32)(1) * 4u), (height - y));
                            pp_call_v(0x800AD090u, "ffi", "func_800AD090", 3, pp_af(0x0.0p+0f), pp_af((-0x1.0000000000000p+0f)), pp_ai((u32)(((u32)(outMatrix)))));
                        }
                    else
                        {
                            pp_st_f32((outPosition + (u32)(1) * 4u), (height + y));
                        }
                    return;
                }
        (dist = (f32)(sqrtf(((x * x) + (y * y)))));
        if ((dist < 0x1.47ae140000000p-7f))
            {
                ({ u32 _t1 = (outPosition + (u32)(1) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(height))); });
                return;
            }
        pp_st_f32((outPosition + (u32)(1) * 4u), (height - dist));
        if ((pp_ld_f32((outPosition + (u32)(1) * 4u)) < threshold))
            {
                (width = (f32)((pp_ld_f32((r1 + 88 /*.len0*/)) - pp_ld_f32((r0 + 88 /*.len0*/)))));
                (height = (f32)((((pp_ld_f32((r1 + 84 /*.halfWidth*/)) - pp_ld_f32((r1 + 88 /*.len0*/))) - pp_ld_f32((r0 + 84 /*.halfWidth*/))) + pp_ld_f32((r0 + 88 /*.len0*/)))));
                if ((fabsf(height) > 0x1.0000000000000p+0f))
                    {
                        (z = (f32)(sqrtf(((height * height) + (pp_ld_f32((r0 + 96 /*.skew1*/)) * pp_ld_f32((r0 + 96 /*.skew1*/)))))));
                        pp_call_v(0x800ACFF8u, "ffi", "func_800ACFF8", 3, pp_af(((-height) / z)), pp_af((pp_ld_f32((r0 + 96 /*.skew1*/)) / z)), pp_ai((u32)(((u32)(outMatrix)))));
                    }
                pp_call_v(0x800AD090u, "ffi", "func_800AD090", 3, pp_af(((-x) / dist)), pp_af(((-y) / dist)), pp_ai((u32)(((u32)(outMatrix)))));
                if ((fabsf(width) > 0x1.0000000000000p+0f))
                    {
                        (width = (f32)(((fabsf(x) * width) / dist)));
                        (len = (f32)(sqrtf(((width * width) + (pp_ld_f32((r0 + 96 /*.skew1*/)) * pp_ld_f32((r0 + 96 /*.skew1*/)))))));
                        pp_call_v(0x800ACFF8u, "ffi", "func_800ACFF8", 3, pp_af(((-width) / len)), pp_af((pp_ld_f32((r0 + 96 /*.skew1*/)) / len)), pp_ai((u32)(((u32)(outMatrix)))));
                    }
                if ((fabsf(height) > 0x1.0000000000000p+0f))
                    {
                        pp_call_v(0x800ACFF8u, "ffi", "func_800ACFF8", 3, pp_af((height / z)), pp_af((pp_ld_f32((r0 + 96 /*.skew1*/)) / z)), pp_ai((u32)(((u32)(outMatrix)))));
                    }
            }
    }
}

PPRet pp_thunk_steering_sensitivity(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_steering_sensitivity((s32)a[0].v.i, (u16)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i, (f32)a[5].v.f);
    return r;
}
const PPPortInfo pp_info_steering_sensitivity = { "steering_sensitivity", 0x800AD128u, "iiiiif", 'v', 32, pp_thunk_steering_sensitivity, 'g' };

static /* func_800A61B0 @ 0x800A61B0: mechanically ported by port.py */
void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32((arg1 + (u32)(0) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(0) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(1) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(2) * 4u)))));
        pp_st_f32((arg1 + (u32)(1) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(3) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(4) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(5) * 4u)))));
        pp_st_f32((arg1 + (u32)(2) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(6) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(7) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(8) * 4u)))));
    }
}

static /* math_utility @ 0x8008D6B0: mechanically ported by port.py */
void pp_math_utility(u32 arg0, u32 arg1)
{
    {
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((0)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((4)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((8)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((12)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((12)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((16)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((20)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((24)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((24)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((28)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((28)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((32)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((32)) * 1u))))))));
    }
}
