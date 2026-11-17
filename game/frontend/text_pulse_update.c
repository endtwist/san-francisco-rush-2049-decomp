/*
 * text_pulse_update — frame callback that animates the pulsing text colour.
 *
 * Adds the frame time (0x8002EB94) to 0x80118E30 and turns it into a triangle wave between 0 and 1 stored in 0x8017A630 (read by text_color_set mode 22).
 *
 * ROM: 0x800947F0 (152 bytes)
 */
#include "pp_rt.h"

void pp_text_pulse_update(void);

void pp_text_pulse_update(void)
{
    {
        f32 t;
        f32 u;
        pp_st_f32(0x80118E30u, pp_ld_f32(0x80118E30u) + pp_ld_f32((u32)(s32)0x8002EB94u));
        t = pp_ld_f32(0x80118E30u);
        pp_st_f32(0x8017A630u, t + t);
        u = pp_ld_f32(0x8017A630u);
        pp_st_f32(0x8017A630u, u - (f32)pp_f2i_s32(u));
        u = pp_ld_f32(0x8017A630u);
        if (u > 0.5f)
            {
                pp_st_f32(0x8017A630u, 1.0f - u);
                u = pp_ld_f32(0x8017A630u);
            }
        pp_st_f32(0x8017A630u, u + u);
    }
}

PPRet pp_thunk_text_pulse_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_pulse_update();
    return r;
}
const PPPortInfo pp_info_text_pulse_update = { "text_pulse_update", 0x800947F0u, "", 'v', 32, pp_thunk_text_pulse_update, 'g' };
