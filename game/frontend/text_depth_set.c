/*
 * text_depth_set — sets the depth used for text.
 *
 * Stores the value in 0x80114744. A positive value sets bit 0x10 of 0x80149B88 and passes the value to ui_prim_depth_set; otherwise the bit is cleared.
 *
 * ROM: 0x800B65B4 (232 bytes)
 */
#include "pp_rt.h"

void pp_text_depth_set(f32 value);

void pp_text_depth_set(f32 value)
{
    {
        pp_st_f32(0x80114744u, value);
        if (value > 0.0f)
            {
                pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) | 16);
                pp_call_v(0x8008A644u, "i", "ui_prim_depth_set", 1, pp_ai((u16)pp_f2i_u32(value)));
            }
        else
            {
                pp_st_u32(0x80149B88u, pp_ld_u32(0x80149B88u) & (u32)~16);
            }
    }
}

PPRet pp_thunk_text_depth_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_depth_set(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_text_depth_set = { "text_depth_set", 0x800B65B4u, "f", 'v', 32, pp_thunk_text_depth_set, 'g' };
