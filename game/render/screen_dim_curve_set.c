/*
 * screen_dim_curve_set — sets the screen dimming level through a lookup curve.
 *
 * Sets the screen dimming level through a lookup curve. The curve is a table
 * of (x, y) float pairs at 0x80114750, ended by an x of 32000 or more. The input
 * is interpolated linearly between the two pairs around it (left unchanged if
 * it is at or below the first x) and the result is stored at 0x80114744. A
 * result above zero sets bit 0x10 of the render flags 0x80149B88 and passes the
 * level, as a u16, to 0x8008A644; otherwise the bit is cleared.
 *
 * ROM: 0x800F6928 (400 bytes)
 */
#include "pp_rt.h"

void pp_screen_dim_curve_set(f32 value);

void pp_screen_dim_curve_set(f32 value)
{
    {
        s32 i;
        f32 a;
        f32 b;
        f32 d;
        i = 0;
        while (value > pp_ld_f32(0x80114750u + (u32)i * 8u + 0 /*.x*/) && pp_ld_f32(0x80114750u + (u32)i * 8u + 0 /*.x*/) < 3.2e4f)
            {
                i++;
            }
        if (i > 0)
            {
                d = pp_ld_f32(0x80114750u + (u32)i * 8u + 0 /*.x*/) - pp_ld_f32(0x80114750u + (u32)(i - 1) * 8u + 0 /*.x*/);
                b = pp_ld_f32(0x80114750u + (u32)i * 8u + 4 /*.y*/) - pp_ld_f32(0x80114750u + (u32)(i - 1) * 8u + 4 /*.y*/);
                a = value - pp_ld_f32(0x80114750u + (u32)(i - 1) * 8u + 0 /*.x*/);
                value = (a * b) / d;
                value = value + pp_ld_f32(0x80114750u + (u32)(i - 1) * 8u + 4 /*.y*/);
            }
        pp_st_f32(0x80114744u, value);
        if (value > 0.0f)
            {
                pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) | 16);
                pp_call_v(0x8008A644u, "i", "ui_prim_depth_set", 1, pp_ai(pp_f2i_u16(value)));
            }
        else
            {
                pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) & (u32)~16);
            }
    }
}

PPRet pp_thunk_screen_dim_curve_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_screen_dim_curve_set(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_screen_dim_curve_set = { "screen_dim_curve_set", 0x800F6928u, "f", 'v', 32, pp_thunk_screen_dim_curve_set, 'g' };
