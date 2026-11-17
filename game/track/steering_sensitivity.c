/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : steering_sensitivity
 *   ROM addr : 0x800AD128   size: 928 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_steering_sensitivity/group.c (byte-matched; lock src/blob/groups/frontier_steering_sensitivity/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/steering_sensitivity.c (see docs/058). */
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
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(position + 0 * 4u) - pp_ld_f32(origin + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(position + 1 * 4u) - pp_ld_f32(origin + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(position + 2 * 4u) - pp_ld_f32(origin + 2 * 4u));
        pp_func_800A61B0(_fp + 0, out, basis);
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
        r0 = pp_ld_u32(0x80152034u) + idx * 132u;
        if (idx + 1 < pp_ld_u16(pp_ld_u32(0x801526F0u)))
            {
                r1 = r0 + 1 * 132u;
            }
        else
            {
                r1 = pp_ld_u32(0x80152034u);
            }
        pp_math_utility(r0 + 12 /*.uvs*/, outMatrix);
        pp_vector_diff_process(r0 + 0 /*.pos*/, r0 + 12 /*.uvs*/ + 0 * 12u, position, _fp + 0);
        frac = pp_ld_f32(r0 + 96 /*.skew1*/);
        z = pp_ld_f32(_fp + 0 + 2 * 4u);
        if (pp_ld_f32(_fp + 0 + 2 * 4u) < 0.0f)
            {
                z = (f32)0;
            }
        else
            if (frac < pp_ld_f32(_fp + 0 + 2 * 4u))
                {
                    z = frac;
                }
        frac = z / frac;
        width = pp_ld_f32(r0 + 88 /*.len0*/) + (pp_ld_f32(r1 + 88 /*.len0*/) - pp_ld_f32(r0 + 88 /*.len0*/)) * frac;
        height = pp_ld_f32(r0 + 84 /*.halfWidth*/) + (pp_ld_f32(r1 + 84 /*.halfWidth*/) - pp_ld_f32(r0 + 84 /*.halfWidth*/)) * frac;
        height = height - width;
        height = height - 2.5f;
        x = pp_ld_f32(_fp + 0 + 0 * 4u);
        x = x + pp_ld_f32(r0 + 92 /*.skew0*/);
        y = pp_ld_f32(_fp + 0 + 1 * 4u);
        if (pp_ld_f32(outMatrix + 1 * 12u + 1 * 4u) < 0.0f)
            {
                pp_call_v(0x800AD090u, "ffi", "func_800AD090", 3, pp_af(0.0f), pp_af(-1.0f), pp_ai(outMatrix));
                x = -x;
                y = (height - y) + 5.0f;
            }
        else
            {
                y = pp_ld_f32(_fp + 0 + 1 * 4u) - height;
            }
        if (x < -width)
            {
                x = x + width;
            }
        else
            if (width < x)
                {
                    x = x - width;
                }
            else
                {
                    if (0.0f < y)
                        {
                            pp_st_f32(outPosition + 1 * 4u, height - y);
                            pp_call_v(0x800AD090u, "ffi", "func_800AD090", 3, pp_af(0.0f), pp_af(-1.0f), pp_ai(outMatrix));
                        }
                    else
                        {
                            pp_st_f32(outPosition + 1 * 4u, height + y);
                        }
                    return;
                }
        dist = sqrtf(x * x + y * y);
        if (dist < 0.01f)
            {
                pp_st_f32(outPosition + 1 * 4u, pp_ld_f32(outPosition + 1 * 4u) + height);
                return;
            }
        pp_st_f32(outPosition + 1 * 4u, height - dist);
        if (pp_ld_f32(outPosition + 1 * 4u) < threshold)
            {
                width = pp_ld_f32(r1 + 88 /*.len0*/) - pp_ld_f32(r0 + 88 /*.len0*/);
                height = ((pp_ld_f32(r1 + 84 /*.halfWidth*/) - pp_ld_f32(r1 + 88 /*.len0*/)) - pp_ld_f32(r0 + 84 /*.halfWidth*/)) + pp_ld_f32(r0 + 88 /*.len0*/);
                if (fabsf(height) > 1.0f)
                    {
                        z = sqrtf(height * height + pp_ld_f32(r0 + 96 /*.skew1*/) * pp_ld_f32(r0 + 96 /*.skew1*/));
                        pp_call_v(0x800ACFF8u, "ffi", "func_800ACFF8", 3, pp_af(-height / z), pp_af(pp_ld_f32(r0 + 96 /*.skew1*/) / z), pp_ai(outMatrix));
                    }
                pp_call_v(0x800AD090u, "ffi", "func_800AD090", 3, pp_af(-x / dist), pp_af(-y / dist), pp_ai(outMatrix));
                if (fabsf(width) > 1.0f)
                    {
                        width = (fabsf(x) * width) / dist;
                        len = sqrtf(width * width + pp_ld_f32(r0 + 96 /*.skew1*/) * pp_ld_f32(r0 + 96 /*.skew1*/));
                        pp_call_v(0x800ACFF8u, "ffi", "func_800ACFF8", 3, pp_af(-width / len), pp_af(pp_ld_f32(r0 + 96 /*.skew1*/) / len), pp_ai(outMatrix));
                    }
                if (fabsf(height) > 1.0f)
                    {
                        pp_call_v(0x800ACFF8u, "ffi", "func_800ACFF8", 3, pp_af(height / z), pp_af(pp_ld_f32(r0 + 96 /*.skew1*/) / z), pp_ai(outMatrix));
                    }
            }
    }
}

PPRet pp_thunk_steering_sensitivity(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_steering_sensitivity((s32)a[0].v.i, (u16)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.f);
    return r;
}
const PPPortInfo pp_info_steering_sensitivity = { "steering_sensitivity", 0x800AD128u, "iiiiif", 'v', 32, pp_thunk_steering_sensitivity, 'g' };

static /* func_800A61B0 @ 0x800A61B0: mechanically ported by port.py */
void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg1 + 0 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 0 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 1 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 2 * 4u));
        pp_st_f32(arg1 + 1 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 3 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 4 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 5 * 4u));
        pp_st_f32(arg1 + 2 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 6 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 7 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 8 * 4u));
    }
}

static /* math_utility @ 0x8008D6B0: mechanically ported by port.py */
void pp_math_utility(u32 arg0, u32 arg1)
{
    {
        pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 0 * 1u));
        pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 4 * 1u));
        pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 8 * 1u));
        pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 12 * 1u));
        pp_st_f32(arg1 + 16 * 1u, pp_ld_f32(arg0 + 16 * 1u));
        pp_st_f32(arg1 + 20 * 1u, pp_ld_f32(arg0 + 20 * 1u));
        pp_st_f32(arg1 + 24 * 1u, pp_ld_f32(arg0 + 24 * 1u));
        pp_st_f32(arg1 + 28 * 1u, pp_ld_f32(arg0 + 28 * 1u));
        pp_st_f32(arg1 + 32 * 1u, pp_ld_f32(arg0 + 32 * 1u));
    }
}
